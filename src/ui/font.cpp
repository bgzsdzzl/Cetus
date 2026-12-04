#include "font.h"
#include "core/cetus_internal.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace {

constexpr uint32_t kAtlasSize = 1024;
constexpr int kFirstChar = 32;
constexpr int kCharCount = 95;
constexpr int kCellSize = 64;
constexpr int kPadding = 8;
constexpr unsigned char kOnEdge = 128;
constexpr float kPixelDistScale = 32.0f;

float advanceOf(const CtFontImpl* font, unsigned char c) {
    if (c < kFirstChar || c >= kFirstChar + kCharCount) return font->scale * 8.0f;
    return font->glyphs[c - kFirstChar].advance;
}

} // namespace

const float kFontWhiteU = 0.0f;
const float kFontWhiteV = 0.0f;

CtFontImpl* fontCreate(CtDevice device, const char* ttfPath, float pixelSize) {
    if (!device || !ttfPath) return nullptr;

    FILE* file = std::fopen(ttfPath, "rb");
    if (!file) { cetus::setLastError("cannot open font file"); return nullptr; }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size <= 0) { fclose(file); cetus::setLastError("empty font file"); return nullptr; }

    auto* font = new CtFontImpl();
    font->fileData.resize(static_cast<size_t>(size));
    if (fread(font->fileData.data(), 1, static_cast<size_t>(size), file) != static_cast<size_t>(size)) {
        fclose(file); cetus::setLastError("cannot read font file"); delete font; return nullptr;
    }
    fclose(file);

    auto* info = new stbtt_fontinfo();
    if (!stbtt_InitFont(info, font->fileData.data(), stbtt_GetFontOffsetForIndex(font->fileData.data(), 0))) {
        cetus::setLastError("stbtt_InitFont failed"); delete info; delete font; return nullptr;
    }
    font->info = info;
    font->pixelHeight = pixelSize;
    font->scale = stbtt_ScaleForPixelHeight(info, pixelSize);

    std::vector<unsigned char> atlas(static_cast<size_t>(kAtlasSize) * kAtlasSize * 4, 0);
    const int columns = static_cast<int>(kAtlasSize) / kCellSize;
    for (int i = 0; i < kCharCount; ++i) {
        const int codepoint = kFirstChar + i;
        int width = 0, height = 0, xoff = 0, yoff = 0;
        unsigned char* sdf = stbtt_GetCodepointSDF(info, font->scale, codepoint,
                                                   kPadding, kOnEdge, kPixelDistScale,
                                                   &width, &height, &xoff, &yoff);
        if (!sdf) continue;
        if (width > kCellSize) width = kCellSize;
        if (height > kCellSize) height = kCellSize;

        const int cellX = (i % columns) * kCellSize;
        const int cellY = (i / columns) * kCellSize;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const size_t dst = (static_cast<size_t>(cellY + y) * kAtlasSize + cellX + x) * 4;
                atlas[dst + 0] = 255;
                atlas[dst + 1] = 255;
                atlas[dst + 2] = 255;
                atlas[dst + 3] = sdf[static_cast<size_t>(y) * width + x];
            }
        }
        stbtt_FreeSDF(sdf, nullptr);

        auto& glyph = font->glyphs[i];
        glyph.u0 = static_cast<float>(cellX) / kAtlasSize;
        glyph.v0 = static_cast<float>(cellY) / kAtlasSize;
        glyph.u1 = static_cast<float>(cellX + width) / kAtlasSize;
        glyph.v1 = static_cast<float>(cellY + height) / kAtlasSize;
        glyph.width = static_cast<float>(width);
        glyph.height = static_cast<float>(height);
        glyph.xoff = static_cast<float>(xoff);
        glyph.yoff = static_cast<float>(yoff);
        int advance = 0, leftBearing = 0;
        stbtt_GetCodepointHMetrics(info, codepoint, &advance, &leftBearing);
        glyph.advance = static_cast<float>(advance) * font->scale;
    }
    font->atlasWidth = kAtlasSize;
    font->atlasHeight = kAtlasSize;

    if (ct_texture_create(device, kAtlasSize, kAtlasSize, atlas.data(), &font->texture) != CT_OK) {
        cetus::setLastError("failed to create font atlas texture");
        delete info;
        font->info = nullptr;
        delete font;
        return nullptr;
    }
    return font;
}

void fontDestroy(CtFontImpl* font) {
    if (!font) return;
    if (font->texture) ct_texture_destroy(font->texture);
    delete static_cast<stbtt_fontinfo*>(font->info);
    delete font;
}

void fontBuildText(const CtFontImpl* font, const char* text, float x, float y,
                   float r, float g, float b, float a,
                   float viewWidth, float viewHeight, bool flipV,
                   float maxWidth, float lineHeight, CtTextAlign align, bool wrap,
                   std::vector<CtVertex>& out) {
    if (!font || !text || viewWidth <= 0.0f || viewHeight <= 0.0f) return;
    if (maxWidth <= 0.0f) maxWidth = 1.0f;
    if (lineHeight <= 0.0f) lineHeight = font->pixelHeight * 1.3f;

    struct Line { size_t begin, end; float width; };
    std::vector<Line> lines;
    const size_t length = std::strlen(text);
    size_t lineStart = 0;
    float lineWidth = 0.0f;
    size_t lastSpace = std::string::npos;

    for (size_t i = 0; i < length; ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        const float advance = advanceOf(font, c);
        if (wrap && lineWidth + advance > maxWidth && i > lineStart) {
            const size_t breakAt = (lastSpace != std::string::npos && lastSpace > lineStart)
                                   ? lastSpace : i;
            float width = 0.0f;
            for (size_t j = lineStart; j < breakAt; ++j) {
                width += advanceOf(font, static_cast<unsigned char>(text[j]));
            }
            lines.push_back({ lineStart, breakAt, width });
            lineStart = (breakAt == i) ? i : breakAt + 1;
            lineWidth = 0.0f;
            for (size_t j = lineStart; j <= i; ++j) {
                lineWidth += advanceOf(font, static_cast<unsigned char>(text[j]));
            }
            lastSpace = std::string::npos;
            continue;
        }
        lineWidth += advance;
        if (c == ' ') lastSpace = i;
    }
    lines.push_back({ lineStart, length, lineWidth });

    float cursorY = y;
    for (const auto& line : lines) {
        float startX = x;
        if (align == CT_TEXT_CENTER) startX += (maxWidth - line.width) * 0.5f;
        else if (align == CT_TEXT_RIGHT) startX += maxWidth - line.width;

        float penX = startX;
        const float baseline = cursorY + lineHeight * 0.82f;
        for (size_t i = line.begin; i < line.end; ++i) {
            const unsigned char c = static_cast<unsigned char>(text[i]);
            if (c == ' ') {
                penX += std::max(font->glyphs[0].advance, font->scale * 6.0f);
                continue;
            }
            if (c < kFirstChar || c >= kFirstChar + kCharCount) {
                penX += advanceOf(font, c);
                continue;
            }
            const auto& glyph = font->glyphs[c - kFirstChar];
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
