#pragma once

#include "cetus/cetus.h"
#include "cetus/ui.h"
#include <string>
#include <vector>

struct CtFontImpl {
    std::vector<unsigned char> fileData;
    void* info = nullptr;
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
    Glyph glyphs[95];
};

/* Rects sample a reserved white texel in the atlas. */
extern const float kFontWhiteU;
extern const float kFontWhiteV;

CtFontImpl* fontCreate(CtDevice device, const char* ttfPath, float pixelSize);
void fontDestroy(CtFontImpl* font);
void fontBuildText(const CtFontImpl* font, const char* text, float x, float y,
                   float r, float g, float b, float a,
                   float viewWidth, float viewHeight, bool flipV,
                   float maxWidth, float lineHeight, CtTextAlign align, bool wrap,
                   std::vector<CtVertex>& out);
