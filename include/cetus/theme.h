/* Cetus CtTheme — dark/light palette + metrics + apply to UI. C++20, C ABI. */
#ifndef CETUS_THEME_H_INCLUDED
#define CETUS_THEME_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/ui.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtThemeImpl* CtTheme;

typedef struct CtColor4 { float r, g, b, a; } CtColor4;

typedef enum CtThemeMode { CT_THEME_DARK = 0, CT_THEME_LIGHT = 1 } CtThemeMode;

CT_API CtTheme ct_theme_create(CtThemeMode mode) CT_NOEXCEPT;
CT_API void    ct_theme_destroy(CtTheme theme) CT_NOEXCEPT;
CT_API void    ct_theme_set_mode(CtTheme theme, CtThemeMode mode) CT_NOEXCEPT;
CT_API CtThemeMode ct_theme_mode(CtTheme theme) CT_NOEXCEPT;
CT_API void    ct_theme_toggle(CtTheme theme) CT_NOEXCEPT;

/* named roles */
CT_API CtColor4 ct_theme_color(CtTheme theme, const char* role) CT_NOEXCEPT;       /* window/base/text/button/... */
CT_API void     ct_theme_set_color(CtTheme theme, const char* role, CtColor4 color) CT_NOEXCEPT;

/* metrics */
CT_API float ct_theme_metric(CtTheme theme, const char* name) CT_NOEXCEPT;         /* padding/spacing/radius/fontSize */
CT_API void  ct_theme_set_metric(CtTheme theme, const char* name, float value) CT_NOEXCEPT;

/* apply palette + metrics to a widget subtree */
CT_API void ct_theme_apply(CtTheme theme, CtWidget root) CT_NOEXCEPT;

/* built-in palettes */
CT_API CtColor4 ct_theme_default_color(CtThemeMode mode, const char* role) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_THEME_H_INCLUDED */
