/* Cetus style system: QStyle-like palette and metrics, pure runtime C ABI. */
#ifndef CETUS_STYLE_H_INCLUDED
#define CETUS_STYLE_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/application.h"
#include "cetus/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtStyleImpl* CtStyle;

typedef enum CtStyleTheme {
    CT_STYLE_DARK = 0,
    CT_STYLE_LIGHT = 1
} CtStyleTheme;

typedef enum CtColorRole {
    CT_COLOR_WINDOW = 0,
    CT_COLOR_WINDOW_TEXT = 1,
    CT_COLOR_BASE = 2,
    CT_COLOR_TEXT = 3,
    CT_COLOR_BUTTON = 4,
    CT_COLOR_BUTTON_TEXT = 5,
    CT_COLOR_HIGHLIGHT = 6,
    CT_COLOR_HIGHLIGHT_TEXT = 7,
    CT_COLOR_BORDER = 8,
    CT_COLOR_DISABLED = 9,
    CT_COLOR_COUNT = 10
} CtColorRole;

CT_API CtStyle ct_style_create(CtStyleTheme theme);
CT_API void    ct_style_destroy(CtStyle style);
CT_API void    ct_style_set_color(CtStyle style, CtColorRole role,
                                  float r, float g, float b, float a);
CT_API int     ct_style_color(CtStyle style, CtColorRole role,
                              float* r, float* g, float* b, float* a);
CT_API void    ct_style_set_metrics(CtStyle style, float padding, float spacing, float radius);
CT_API void    ct_style_metrics(CtStyle style, float* padding, float* spacing, float* radius);
CT_API void    ct_style_set_font_size(CtStyle style, float size);
CT_API float   ct_style_font_size(CtStyle style);

CT_API void   ct_app_set_style(CtApplication app, CtStyle style);
CT_API CtStyle ct_app_style(CtApplication app);
CT_API void   ct_widget_set_style(CtWidget widget, CtStyle style);
CT_API CtStyle ct_widget_style(CtWidget widget);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_STYLE_H_INCLUDED */
