/* Font loading: common formats via FreeType, SDF atlas generation. */
#ifndef CETUS_FONT_H_INCLUDED
#define CETUS_FONT_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtFontImpl* CtFont;

/* Loads TTF, OTF (CFF/TrueType), TTC, WOFF and WOFF2; falls back to stb_truetype
   for TTF/OTF-with-TrueType-outlines when FreeType is unavailable. */
CT_API CtFont ct_font_load(CtDevice device, const char* path, float pixelSize);
CT_API int    ct_font_supports(const char* path);
CT_API void   ct_font_destroy(CtFont font);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_FONT_H_INCLUDED */
