/* Cetus CtImage. C++20, exception-safe across C ABI. */
#include "cetus/image.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <new>
#include <string>
#include <vector>

struct CtImageImpl {
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> px; // RGBA8
};

namespace {

int readToken(const uint8_t*& p, const uint8_t* end, std::string& out) {
    out.clear();
    // skip whitespace + comments
    while (p < end) {
        if (*p == '#') { while (p < end && *p != '\n') ++p; }
        else if (std::isspace(*p)) ++p;
        else break;
    }
    while (p < end && !std::isspace(*p) && *p != '#') { out += (char)*p; ++p; }
    return !out.empty();
}

CtImage makeImage(uint32_t w, uint32_t h) {
    CtImageImpl* img = new (std::nothrow) CtImageImpl();
    if (!img) return nullptr;
    img->w = w; img->h = h;
    try { img->px.assign((size_t)w * h * 4, 0); } catch (...) { delete img; return nullptr; }
    return img;
}

// PPM P6 / P3
CtImage loadPPM(const uint8_t* data, size_t size) {
    const uint8_t* p = data; const uint8_t* end = data + size;
    std::string tok; if (!readToken(p, end, tok)) return nullptr;
    bool ascii = tok == "P3";
    if (tok != "P6" && tok != "P3") return nullptr;
    int w, h, maxv;
    if (!readToken(p, end, tok)) return nullptr; w = std::atoi(tok.c_str());
    if (!readToken(p, end, tok)) return nullptr; h = std::atoi(tok.c_str());
    if (!readToken(p, end, tok)) return nullptr; maxv = std::atoi(tok.c_str());
    if (w <= 0 || h <= 0 || maxv <= 0 || maxv > 65535) return nullptr;
    if (p < end && std::isspace(*p)) ++p; // single whitespace after maxval
    CtImage img = makeImage((uint32_t)w, (uint32_t)h); if (!img) return nullptr;
    auto* impl = img;
    const size_t n = (size_t)w * h;
    if (!ascii) {
        for (size_t i = 0; i < n; ++i) {
            uint8_t r, g, b;
            if (maxv < 256) { if ((size_t)(end - p) < 3) { ct_image_destroy(img); return nullptr; } r = p[0]; g = p[1]; b = p[2]; p += 3; }
            else { if ((size_t)(end - p) < 6) { ct_image_destroy(img); return nullptr; } r = p[0]; g = p[2]; b = p[4]; p += 6; } // hi bytes
            r = (uint8_t)((r * 255) / maxv); g = (uint8_t)((g * 255) / maxv); b = (uint8_t)((b * 255) / maxv);
            impl->px[i * 4] = r; impl->px[i * 4 + 1] = g; impl->px[i * 4 + 2] = b; impl->px[i * 4 + 3] = 255;
        }
    } else {
        for (size_t i = 0; i < n; ++i) {
            int vals[3]; for (int k = 0; k < 3; ++k) { if (!readToken(p, end, tok)) { ct_image_destroy(img); return nullptr; } vals[k] = std::atoi(tok.c_str()); }
            impl->px[i * 4] = (uint8_t)((vals[0] * 255) / maxv); impl->px[i * 4 + 1] = (uint8_t)((vals[1] * 255) / maxv); impl->px[i * 4 + 2] = (uint8_t)((vals[2] * 255) / maxv); impl->px[i * 4 + 3] = 255;
        }
    }
    return img;
}

// PAM P7 RGBA
CtImage loadPAM(const uint8_t* data, size_t size) {
    const uint8_t* p = data; const uint8_t* end = data + size;
    // find ENDHDR
    std::string header((const char*)data, size);
    size_t hdrEnd = header.find("ENDHDR");
    if (hdrEnd == std::string::npos) return nullptr;
    // parse fields
    auto field = [&](const char* name) -> int {
        size_t pos = header.find(name);
        if (pos == std::string::npos) return -1;
        pos += std::strlen(name);
        while (pos < header.size() && (header[pos] == ' ' || header[pos] == '\t')) ++pos;
        return std::atoi(header.c_str() + pos);
    };
    int w = field("WIDTH"), h = field("HEIGHT"), depth = field("DEPTH"), maxv = field("MAXVAL");
    if (w <= 0 || h <= 0 || maxv != 255) return nullptr;
    const uint8_t* pix = data + hdrEnd + 6; if (pix < end && *pix == '\n') ++pix;
    CtImage img = makeImage((uint32_t)w, (uint32_t)h); if (!img) return nullptr;
    const size_t n = (size_t)w * h;
    if (depth == 4) { if ((size_t)(end - pix) < n * 4) { ct_image_destroy(img); return nullptr; } std::memcpy(img->px.data(), pix, n * 4); }
    else if (depth == 3) { for (size_t i = 0; i < n; ++i) { if ((size_t)(end - pix) < 3) break; img->px[i * 4] = pix[0]; img->px[i * 4 + 1] = pix[1]; img->px[i * 4 + 2] = pix[2]; img->px[i * 4 + 3] = 255; pix += 3; } }
    else { ct_image_destroy(img); return nullptr; }
    return img;
}

uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

// BMP 24/32 uncompressed
CtImage loadBMP(const uint8_t* data, size_t size) {
    if (size < 54 || data[0] != 'B' || data[1] != 'M') return nullptr;
    const uint32_t off = rd32(data + 10);
    const int32_t w = (int32_t)rd32(data + 18);
    int32_t h = (int32_t)rd32(data + 22);
    const uint16_t bpp = rd16(data + 28);
    const uint32_t compression = rd32(data + 30);
    if (w <= 0 || h == 0 || (bpp != 24 && bpp != 32) || compression != 0) return nullptr;
    bool topDown = h < 0; if (topDown) h = -h;
    const size_t rowSize = ((size_t)bpp * w + 31) / 32 * 4;
    CtImage img = makeImage((uint32_t)w, (uint32_t)h); if (!img) return nullptr;
    for (int32_t y = 0; y < h; ++y) {
        const int32_t sy = topDown ? y : (h - 1 - y);
        const uint8_t* row = data + off + (size_t)sy * rowSize;
        for (int32_t x = 0; x < w; ++x) {
            const uint8_t* px = row + (size_t)x * (bpp / 8);
            uint8_t b = px[0], g = px[1], r = px[2]; uint8_t a = (bpp == 32) ? px[3] : 255;
            const size_t di = ((size_t)y * w + x) * 4;
            img->px[di] = r; img->px[di + 1] = g; img->px[di + 2] = b; img->px[di + 3] = a;
        }
    }
    return img;
}

} // namespace

extern "C" {

CtImage ct_image_create(uint32_t width, uint32_t height, const uint8_t* rgba) noexcept {
    if (width == 0 || height == 0) return nullptr;
    CtImage img = makeImage(width, height); if (!img) return nullptr;
    if (rgba) std::memcpy(img->px.data(), rgba, (size_t)width * height * 4);
    return img;
}

void ct_image_destroy(CtImage img) noexcept { delete img; }
uint32_t ct_image_width(CtImage img) noexcept { return img ? img->w : 0; }
uint32_t ct_image_height(CtImage img) noexcept { return img ? img->h : 0; }
uint8_t* ct_image_data(CtImage img) noexcept { return img ? img->px.data() : nullptr; }
const uint8_t* ct_image_data_const(CtImage img) noexcept { return img ? img->px.data() : nullptr; }

void ct_image_clear(CtImage img, uint8_t r, uint8_t g, uint8_t b, uint8_t a) noexcept {
    if (!img) return;
    for (size_t i = 0; i + 3 < img->px.size(); i += 4) { img->px[i] = r; img->px[i + 1] = g; img->px[i + 2] = b; img->px[i + 3] = a; }
}

void ct_image_set_pixel(CtImage img, uint32_t x, uint32_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) noexcept {
    if (!img || x >= img->w || y >= img->h) return;
    const size_t i = ((size_t)y * img->w + x) * 4; img->px[i] = r; img->px[i + 1] = g; img->px[i + 2] = b; img->px[i + 3] = a;
}

int ct_image_get_pixel(CtImage img, uint32_t x, uint32_t y, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a) noexcept {
    if (!img || x >= img->w || y >= img->h) return 0;
    const size_t i = ((size_t)y * img->w + x) * 4;
    if (r) *r = img->px[i]; if (g) *g = img->px[i + 1]; if (b) *b = img->px[i + 2]; if (a) *a = img->px[i + 3];
    return 1;
}

void ct_image_flip_v(CtImage img) noexcept {
    if (!img) return;
    const size_t stride = (size_t)img->w * 4;
    std::vector<uint8_t> tmp(stride);
    for (uint32_t y = 0; y < img->h / 2; ++y) {
        uint8_t* top = img->px.data() + (size_t)y * stride;
        uint8_t* bot = img->px.data() + (size_t)(img->h - 1 - y) * stride;
        std::memcpy(tmp.data(), top, stride); std::memcpy(top, bot, stride); std::memcpy(bot, tmp.data(), stride);
    }
}

CtImage ct_image_load_memory(const uint8_t* data, size_t size) noexcept {
    if (!data || size < 2) return nullptr;
    try {
        if (data[0] == 'P' && (data[1] == '6' || data[1] == '3')) return loadPPM(data, size);
        if (data[0] == 'P' && data[1] == '7') return loadPAM(data, size);
        if (data[0] == 'B' && data[1] == 'M') return loadBMP(data, size);
    } catch (...) { return nullptr; }
    return nullptr;
}

CtImage ct_image_load(const char* path) noexcept {
    if (!path) return nullptr;
    try {
        std::ifstream f(path, std::ios::binary);
        if (!f) return nullptr;
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        return ct_image_load_memory(data.data(), data.size());
    } catch (...) { return nullptr; }
}

int ct_image_save_ppm(CtImage img, const char* path) noexcept {
    if (!img || !path) return 0;
    try {
        std::ofstream out(path, std::ios::binary); if (!out) return 0;
        out << "P6\n" << img->w << ' ' << img->h << "\n255\n";
        for (size_t i = 0; i + 3 < img->px.size(); i += 4) { const uint8_t rgb[3] = { img->px[i], img->px[i + 1], img->px[i + 2] }; out.write((const char*)rgb, 3); }
        return out.good() ? 1 : 0;
    } catch (...) { return 0; }
}

int ct_image_save_pam(CtImage img, const char* path) noexcept {
    if (!img || !path) return 0;
    try {
        std::ofstream out(path, std::ios::binary); if (!out) return 0;
        out << "P7\nWIDTH " << img->w << "\nHEIGHT " << img->h << "\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGBA\nENDHDR\n";
        out.write((const char*)img->px.data(), (std::streamsize)img->px.size());
        return out.good() ? 1 : 0;
    } catch (...) { return 0; }
}

int ct_image_save_bmp(CtImage img, const char* path) noexcept {
    if (!img || !path) return 0;
    try {
        std::ofstream out(path, std::ios::binary); if (!out) return 0;
        const uint32_t w = img->w, h = img->h, dataSize = w * h * 4, fileSize = 54 + dataSize;
        uint8_t hdr[54] = { 0 }; hdr[0] = 'B'; hdr[1] = 'M';
        auto put32 = [&](int off, uint32_t v) { hdr[off] = v & 0xFF; hdr[off + 1] = (v >> 8) & 0xFF; hdr[off + 2] = (v >> 16) & 0xFF; hdr[off + 3] = (v >> 24) & 0xFF; };
        put32(2, fileSize); put32(10, 54); put32(14, 40); put32(18, w); put32(22, h); hdr[26] = 1; hdr[28] = 32; put32(34, dataSize);
        out.write((const char*)hdr, 54);
        // bottom-up BGRA
        for (int32_t y = (int32_t)h - 1; y >= 0; --y) for (uint32_t x = 0; x < w; ++x) {
            const size_t i = ((size_t)y * w + x) * 4; const uint8_t bgra[4] = { img->px[i + 2], img->px[i + 1], img->px[i], img->px[i + 3] }; out.write((const char*)bgra, 4);
        }
        return out.good() ? 1 : 0;
    } catch (...) { return 0; }
}

CtTexture ct_image_upload(CtImage img, CtDevice device) noexcept {
    if (!img || !device) return nullptr;
    CtTexture tex = nullptr;
    if (ct_texture_create(device, img->w, img->h, img->px.data(), &tex) != CT_OK) return nullptr;
    return tex;
}

} /* extern "C" */
