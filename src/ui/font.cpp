#include "font.h"
#include "core/cetus_internal.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <ft2build.h>
#include FT_FREETYPE_H

namespace {

constexpr uint32_t kAtlasSize = 1024;
constexpr int kFirstChar = 32;
constexpr int kCharCount = 95;
constexpr int kCellSize = 64;
constexpr int kColumns = static_cast<int>(kAtlasSize) / kCellSize;
constexpr int kMaxCells = kColumns * kColumns;
constexpr int kPadding = 8;
constexpr unsigned char kOnEdge = 128;
constexpr float kPixelDistScale = 32.0f;

const char* extensionOf(const char* path) {
    if (!path) return "";
    const char* dot = std::strrchr(path, '.');
    return dot ? dot + 1 : "";
}

bool isWebFormat(const char* ext) {
    return std::strcmp(ext, "woff") == 0 || std::strcmp(ext, "woff2") == 0;
}

/* 8SSEDT on an 8-bit coverage bitmap, producing a signed distance field. */
void makeSDF(const unsigned char* coverage, int width, int height,
             unsigned char* out, int outW, int outH) {
    std::vector<float> inner(static_cast<size_t>(width) * height);
    std::vector<float> outer(static_cast<size_t>(width) * height);
    const float big = 1e8f;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const size_t i = static_cast<size_t>(y) * width + x;
            const bool solid = coverage[i] >= 128;
            inner[i] = solid ? 0.0f : big;
            outer[i] = solid ? big : 0.0f;
        }
    }
    auto pass = [&](std::vector<float>& f, bool horizontal) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const size_t i = static_cast<size_t>(y) * width + x;
                if (horizontal) {
                    if (x > 0) f[i] = std::min(f[i], f[i - 1] + 1.0f);
                    if (x + 1 < width) f[i] = std::min(f[i], f[i + 1] + 1.0f);
                } else {
                    if (y > 0) f[i] = std::min(f[i], f[i - width] + 1.0f);
                    if (y + 1 < height) f[i] = std::min(f[i], f[i + width] + 1.0f);
                }
            }
        }
    };
    for (int i = 0; i < 2; ++i) { pass(inner, true); pass(inner, false); }
    for (int i = 0; i < 2; ++i) { pass(outer, true); pass(outer, false); }

    const float scale = 255.0f / static_cast<float>(2 * kPadding);
    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            const int sx = std::min(x, width - 1);
            const int sy = std::min(y, height - 1);
            const size_t si = static_cast<size_t>(sy) * width + sx;
            const float dist = (outer[si] - inner[si]) * (scale / 2.0f) + 128.0f;
            out[static_cast<size_t>(y) * outW + x] =
                static_cast<unsigned char>(std::max(0.0f, std::min(255.0f, dist)));
        }
    }
}

void putGlyph(std::vector<unsigned char>& atlas, int cellX, int cellY,
              const unsigned char* sdf, int width, int height) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const size_t dst = (static_cast<size_t>(cellY + y) * kAtlasSize + cellX + x) * 4;
            atlas[dst + 0] = 255;
            atlas[dst + 1] = 255;
            atlas[dst + 2] = 255;
            atlas[dst + 3] = sdf[static_cast<size_t>(y) * width + x];
        }
    }
}

std::vector<uint32_t> decodeUtf8(const char* text) {
    std::vector<uint32_t> out;
    if (!text) return out;
    const auto* bytes = reinterpret_cast<const unsigned char*>(text);
    for (size_t i = 0; bytes[i];) {
        const unsigned char b0 = bytes[i];
        uint32_t cp = 0;
        size_t count = 1;
        if (b0 < 0x80) {
            cp = b0;
        } else if ((b0 & 0xE0) == 0xC0) {
            cp = b0 & 0x1F; count = 2;
        } else if ((b0 & 0xF0) == 0xE0) {
            cp = b0 & 0x0F; count = 3;
        } else if ((b0 & 0xF8) == 0xF0) {
            cp = b0 & 0x07; count = 4;
        } else {
            cp = '?';
        }
        for (size_t j = 1; j < count; ++j) {
            if ((bytes[i + j] & 0xC0) != 0x80) { cp = '?'; break; }
            cp = (cp << 6) | (bytes[i + j] & 0x3F);
        }
        out.push_back(cp);
        i += count;
    }
    return out;
}

} // namespace

const float kFontWhiteU = 0.0f;
const float kFontWhiteV = 0.0f;

static CtFontImpl::Glyph* glyphFor(CtFontImpl* font, uint32_t codepoint) {
    if (!font) return nullptr;
    auto it = font->glyphs.find(codepoint);
    if (it != font->glyphs.end()) return &it->second;
    if (static_cast<int>(font->nextCell) >= kMaxCells) {
        if (codepoint == '?') return nullptr;
        return glyphFor(font, '?');
    }

    float width = 0.0f, height = 0.0f, xoff = 0.0f, yoff = 0.0f, advance = font->scale * 8.0f;
    std::vector<unsigned char> sdf;

    if (font->ftFace) {
        auto* face = static_cast<FT_Face>(font->ftFace);
        FT_UInt index = FT_Get_Char_Index(face, static_cast<FT_ULong>(codepoint));
        if (!index && codepoint != '?') index = FT_Get_Char_Index(face, '?');
        if (!index || FT_Load_Glyph(face, index, FT_LOAD_DEFAULT) != 0 ||
            FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) {
            if (codepoint == '?') return nullptr;
            return glyphFor(font, '?');
        }
        FT_Bitmap* bitmap = &face->glyph->bitmap;
        // Render into a PADDED buffer so the signed-distance field extends past the
        // glyph edges (matches the stb_truetype kPadding path). Without margin,
        // edges — especially the bottom — get truncated and look unsharp.
        const int gw = std::min<int>(bitmap->width, kCellSize - 2 * kPadding);
        const int gh = std::min<int>(static_cast<int>(bitmap->rows), kCellSize - 2 * kPadding);
        const int w = gw + 2 * kPadding;
        const int h = gh + 2 * kPadding;
        std::vector<unsigned char> coverage(static_cast<size_t>(w) * h, 0); // 0 = outside glyph
        const int pitch = std::abs(bitmap->pitch);
        for (int y = 0; y < gh; ++y) {
            std::memcpy(coverage.data() + static_cast<size_t>(y + kPadding) * w + kPadding,
                        bitmap->buffer + static_cast<size_t>(y) * pitch,
                        static_cast<size_t>(gw));
        }
        sdf.resize(static_cast<size_t>(w) * h);
        makeSDF(coverage.data(), w, h, sdf.data(), w, h);
        width = static_cast<float>(w);
        height = static_cast<float>(h);
        xoff = static_cast<float>(face->glyph->bitmap_left) - static_cast<float>(kPadding);
        yoff = -static_cast<float>(face->glyph->bitmap_top) - static_cast<float>(kPadding);
        advance = static_cast<float>(face->glyph->metrics.horiAdvance) / 64.0f;
    } else if (font->info) {
        auto* info = static_cast<stbtt_fontinfo*>(font->info);
        int w = 0, h = 0, ix = 0, iy = 0;
        unsigned char* pixels = stbtt_GetCodepointSDF(info, font->scale, static_cast<int>(codepoint),
            kPadding, kOnEdge, kPixelDistScale, &w, &h, &ix, &iy);
        if (!pixels && codepoint != '?') {
            pixels = stbtt_GetCodepointSDF(info, font->scale, '?',
                kPadding, kOnEdge, kPixelDistScale, &w, &h, &ix, &iy);
        }
        if (!pixels) return nullptr;
        w = std::min(w, kCellSize);
        h = std::min(h, kCellSize);
        sdf.assign(pixels, pixels + static_cast<size_t>(w) * h);
        stbtt_FreeSDF(pixels, nullptr);
        width = static_cast<float>(w);
        height = static_cast<float>(h);
        xoff = static_cast<float>(ix);
        yoff = static_cast<float>(iy);
        int adv = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(info, static_cast<int>(codepoint), &adv, &bearing);
        advance = static_cast<float>(adv) * font->scale;
    } else {
        return nullptr;
    }

    const int cellX = static_cast<int>(font->nextCell % kColumns) * kCellSize;
    const int cellY = static_cast<int>(font->nextCell / kColumns) * kCellSize;
    ++font->nextCell;
    putGlyph(font->atlas, cellX, cellY, sdf.data(), static_cast<int>(width), static_cast<int>(height));
    if (font->texture) ct_texture_update(font->texture, font->atlas.data());

    CtFontImpl::Glyph glyph;
    glyph.u0 = static_cast<float>(cellX) / kAtlasSize;
    glyph.v0 = static_cast<float>(cellY) / kAtlasSize;
    glyph.u1 = static_cast<float>(cellX + static_cast<int>(width)) / kAtlasSize;
    glyph.v1 = static_cast<float>(cellY + static_cast<int>(height)) / kAtlasSize;
    glyph.width = width;
    glyph.height = height;
    glyph.xoff = xoff;
    glyph.yoff = yoff;
    glyph.advance = advance;
    auto inserted = font->glyphs.emplace(codepoint, glyph);
    return &inserted.first->second;
}

static float advanceOf(CtFontImpl* font, uint32_t codepoint) {
    if (codepoint == ' ') return std::max(font->scale * 6.0f, font->pixelHeight * 0.3f);
    CtFontImpl::Glyph* glyph = glyphFor(font, codepoint);
    return glyph ? glyph->advance : font->scale * 8.0f;
}

CtFontImpl* fontCreate(CtDevice device, const char* path, float pixelSize) {
    if (!device || !path) return nullptr;

    FILE* file = nullptr;
#if defined(_MSC_VER)
    if (fopen_s(&file, path, "rb") != 0) file = nullptr;
#else
    file = std::fopen(path, "rb");
#endif
    if (!file) { cetus::setLastError("cannot open font file"); return nullptr; }
    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size <= 0) { std::fclose(file); cetus::setLastError("empty font file"); return nullptr; }

    auto* font = new CtFontImpl();
    font->fileData.resize(static_cast<size_t>(size));
    if (std::fread(font->fileData.data(), 1, static_cast<size_t>(size), file) != static_cast<size_t>(size)) {
        std::fclose(file);
        cetus::setLastError("cannot read font file");
        delete font;
        return nullptr;
    }
    std::fclose(file);
    font->pixelHeight = pixelSize;
    font->atlas.assign(static_cast<size_t>(kAtlasSize) * kAtlasSize * 4, 0);
    font->atlasWidth = kAtlasSize;
    font->atlasHeight = kAtlasSize;

    FT_Library library = nullptr;
    FT_Face face = nullptr;
    const char* ext = extensionOf(path);
    const bool useFreeType = !isWebFormat(ext);

    if (useFreeType && FT_Init_FreeType(&library) == 0) {
        if (FT_New_Memory_Face(library, font->fileData.data(),
                               static_cast<FT_Long>(font->fileData.size()), 0, &face) != 0) {
            FT_Done_FreeType(library);
            library = nullptr;
            face = nullptr;
        }
    }

    if (face) {
        font->ftLibrary = library;
        font->ftFace = face;
        FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(pixelSize));
        font->scale = static_cast<float>(face->size->metrics.x_ppem) /
                      static_cast<float>(face->units_per_EM);
    } else {
        auto* info = new stbtt_fontinfo();
        if (!stbtt_InitFont(info, font->fileData.data(), stbtt_GetFontOffsetForIndex(font->fileData.data(), 0))) {
            cetus::setLastError("unsupported font format");
            delete info;
            delete font;
            if (library) FT_Done_FreeType(library);
            return nullptr;
        }
        font->info = info;
        font->scale = stbtt_ScaleForPixelHeight(info, pixelSize);
    }

    if (ct_texture_create(device, kAtlasSize, kAtlasSize, font->atlas.data(), &font->texture) != CT_OK) {
        cetus::setLastError("failed to create font atlas texture");
        fontDestroy(font);
        return nullptr;
    }
    for (uint32_t cp = kFirstChar; cp < kFirstChar + kCharCount; ++cp) glyphFor(font, cp);
    return font;
}

void fontDestroy(CtFontImpl* font) {
    if (!font) return;
    if (font->texture) ct_texture_destroy(font->texture);
    if (font->ftFace) FT_Done_Face(static_cast<FT_Face>(font->ftFace));
    if (font->ftLibrary) FT_Done_FreeType(static_cast<FT_Library>(font->ftLibrary));
    delete static_cast<stbtt_fontinfo*>(font->info);
    delete font;
}

void fontBuildText(const CtFontImpl* fontConst, const char* text, float x, float y,
                   float r, float g, float b, float a,
                   float viewWidth, float viewHeight, bool flipV,
                   float maxWidth, float lineHeight, int align, bool wrap,
                   std::vector<CtVertex>& out) {
    if (!fontConst || !text || viewWidth <= 0.0f || viewHeight <= 0.0f) return;
    auto* font = const_cast<CtFontImpl*>(fontConst);
    if (maxWidth <= 0.0f) maxWidth = 1.0f;
    if (lineHeight <= 0.0f) lineHeight = font->pixelHeight * 1.3f;

    const std::vector<uint32_t> cps = decodeUtf8(text);
    struct Line { size_t begin, end; float width; };
    std::vector<Line> lines;
    size_t lineStart = 0;
    float lineWidth = 0.0f;
    size_t lastSpace = std::string::npos;

    for (size_t i = 0; i < cps.size(); ++i) {
        const uint32_t cp = cps[i];
        if (cp == '\n') {
            lines.push_back({ lineStart, i, lineWidth });
            lineStart = i + 1;
            lineWidth = 0.0f;
            lastSpace = std::string::npos;
            continue;
        }
        const float advance = advanceOf(font, cp);
        if (wrap && lineWidth + advance > maxWidth && i > lineStart) {
            const size_t breakAt = (lastSpace != std::string::npos && lastSpace > lineStart)
                                   ? lastSpace : i;
            float width = 0.0f;
            for (size_t j = lineStart; j < breakAt; ++j) width += advanceOf(font, cps[j]);
            lines.push_back({ lineStart, breakAt, width });
            lineStart = (breakAt == i) ? i : breakAt + 1;
            lineWidth = 0.0f;
            for (size_t j = lineStart; j <= i && j < cps.size(); ++j) lineWidth += advanceOf(font, cps[j]);
            lastSpace = std::string::npos;
            continue;
        }
        lineWidth += advance;
        if (cp == ' ') lastSpace = i;
    }
    lines.push_back({ lineStart, cps.size(), lineWidth });

    float cursorY = y;
    for (const auto& line : lines) {
        float startX = x;
        if (align == 1) startX += (maxWidth - line.width) * 0.5f;
        else if (align == 2) startX += maxWidth - line.width;

        float penX = startX;
        const float baseline = cursorY + lineHeight * 0.82f;
        for (size_t i = line.begin; i < line.end; ++i) {
            const uint32_t cp = cps[i];
            if (cp == ' ') {
                penX += std::max(font->scale * 6.0f, font->pixelHeight * 0.3f);
                continue;
            }
            CtFontImpl::Glyph* found = glyphFor(font, cp);
            if (!found) {
                penX += font->scale * 8.0f;
                continue;
            }
            const CtFontImpl::Glyph glyph = *found;
            if (glyph.width <= 0.0f || glyph.height <= 0.0f) {
                penX += glyph.advance;
                continue;
            }
            const float px0 = penX + glyph.xoff;
            const float px1 = px0 + glyph.width;
            const float py0 = baseline + glyph.yoff;
            const float py1 = py0 + glyph.height;
            const float x0 = (px0 / viewWidth) * 2.0f - 1.0f;
            const float x1 = (px1 / viewWidth) * 2.0f - 1.0f;
            float y0 = 1.0f - (py0 / viewHeight) * 2.0f;
            float y1 = 1.0f - (py1 / viewHeight) * 2.0f;
            if (flipV) std::swap(y0, y1);
            const float v0 = flipV ? glyph.v1 : glyph.v0;
            const float v1 = flipV ? glyph.v0 : glyph.v1;
            const CtVertex vertices[6] = {
                { x0, y0, r, g, b, a, glyph.u0, v0 },
                { x1, y0, r, g, b, a, glyph.u1, v0 },
                { x1, y1, r, g, b, a, glyph.u1, v1 },
                { x0, y0, r, g, b, a, glyph.u0, v0 },
                { x1, y1, r, g, b, a, glyph.u1, v1 },
                { x0, y1, r, g, b, a, glyph.u0, v1 },
            };
            out.insert(out.end(), std::begin(vertices), std::end(vertices));
            penX += glyph.advance;
        }
        cursorY += lineHeight;
    }
}
