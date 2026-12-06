/* Cetus CtColor — color-space math. C++20, C ABI. */
#ifndef CETUS_COLOR_H_INCLUDED
#define CETUS_COLOR_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtColorRGBA { float r, g, b, a; } CtColorRGBA;
typedef struct CtColorHSL { float h, s, l; } CtColorHSL;   /* h in [0,360), s/l in [0,1] */
typedef struct CtColorHSV { float h, s, v; } CtColorHSV;

CT_API CtColorRGBA ct_color_hsl_to_rgb(CtColorHSL c, float a) CT_NOEXCEPT;
CT_API CtColorHSL  ct_color_rgb_to_hsl(CtColorRGBA c) CT_NOEXCEPT;
CT_API CtColorRGBA ct_color_hsv_to_rgb(CtColorHSV c, float a) CT_NOEXCEPT;
CT_API CtColorHSV  ct_color_rgb_to_hsv(CtColorRGBA c) CT_NOEXCEPT;

/* sRGB <-> linear */
CT_API float ct_color_srgb_to_linear(float c) CT_NOEXCEPT;
CT_API float ct_color_linear_to_srgb(float c) CT_NOEXCEPT;
CT_API CtColorRGBA ct_color_srgb_to_linear_rgba(CtColorRGBA c) CT_NOEXCEPT;
CT_API CtColorRGBA ct_color_linear_to_srgb_rgba(CtColorRGBA c) CT_NOEXCEPT;

/* parse "#rgb"/"#rrggbb"/"#rrggbbaa"/"rgb()"/"rgba()"; returns 1 ok */
CT_API int ct_color_parse(const char* s, CtColorRGBA* out) CT_NOEXCEPT;
/* format #rrggbb / #rrggbbaa; caller frees */
CT_API char* ct_color_to_hex(CtColorRGBA c, int includeAlpha) CT_NOEXCEPT;
CT_API void  ct_color_free_string(char* s) CT_NOEXCEPT;

/* mixing */
CT_API CtColorRGBA ct_color_mix(CtColorRGBA a, CtColorRGBA b, float t) CT_NOEXCEPT;
CT_API CtColorRGBA ct_color_with_alpha(CtColorRGBA c, float a) CT_NOEXCEPT;
CT_API float ct_color_luminance(CtColorRGBA c) CT_NOEXCEPT;     /* relative luminance */
CT_API float ct_color_contrast(CtColorRGBA a, CtColorRGBA b) CT_NOEXCEPT; /* WCAG ratio 1..21 */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_COLOR_H_INCLUDED */
