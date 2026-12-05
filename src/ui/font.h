#pragma once

#include "cetus/font.h"
#include <string>
#include <unordered_map>
#include <vector>

struct CtFontImpl {
    std::vector<unsigned char> fileData;
    void* info = nullptr;          // stbtt_fontinfo* (fallback rasterizer)
    void* ftFace = nullptr;        // FT_Face (primary loader)
    void* ftLibrary = nullptr;     // FT_Library
    float scale = 1.0f;
    float pixelHeight = 16.0f;
    CtTexture texture = nullptr;
    float atlasWidth = 0.0f;
    float atlasHeight = 0.0f;

    struct Glyph {
        float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
        float width = 0.0f, height = 0.0f;
        float xoff = 0.0f, yoff = 0.0f;
        float advance = 0.0f;
    };
    std::unordered_map<uint32_t, Glyph> glyphs;
    std::vector<unsigned char> atlas;
    uint32_t nextCell = 0;
};

/* Rectangles sample UV (0,0) and use vertex color directly. */
extern const float kFontWhiteU;
extern const float kFontWhiteV;

CtFontImpl* fontCreate(CtDevice device, const char* ttfPath, float pixelSize);
void fontDestroy(CtFontImpl* font);
void fontBuildText(const CtFontImpl* font, const char* text, float x, float y,
                   float r, float g, float b, float a,
                   float viewWidth, float viewHeight, bool flipV,
                   float maxWidth, float lineHeight, int align, bool wrap,
                   std::vector<CtVertex>& out);
