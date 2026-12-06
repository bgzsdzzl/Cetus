/* Cetus CtRichText — styled spans + word wrapping. C++20, C ABI. */
#ifndef CETUS_RICHTEXT_H_INCLUDED
#define CETUS_RICHTEXT_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtRichTextImpl* CtRichText;

typedef struct CtTextStyle {
    float r, g, b, a;     /* color */
    int   bold;
    int   italic;
    float size;           /* font size scale (1 = base) */
} CtTextStyle;

typedef struct CtSpan {
    const char* text;     /* owned by CtRichText */
    CtTextStyle style;
} CtSpan;

typedef struct CtLayoutLine {
    const char* text;     /* owned by CtRichText */
    CtTextStyle style;
    float width;          /* approx px at given font size */
} CtLayoutLine;

CT_API CtRichText ct_richtext_create(void) CT_NOEXCEPT;
CT_API void ct_richtext_destroy(CtRichText rt) CT_NOEXCEPT;
CT_API void ct_richtext_clear(CtRichText rt) CT_NOEXCEPT;
CT_API int  ct_richtext_add(CtRichText rt, const char* text, CtTextStyle style) CT_NOEXCEPT;
CT_API size_t ct_richtext_span_count(CtRichText rt) CT_NOEXCEPT;
CT_API int  ct_richtext_span(CtRichText rt, size_t index, CtSpan* out) CT_NOEXCEPT;
/* plain text (concatenated); caller frees */
CT_API char* ct_richtext_to_plain(CtRichText rt) CT_NOEXCEPT;
CT_API void ct_richtext_free_string(char* s) CT_NOEXCEPT;
/* total approx width */
CT_API float ct_richtext_width(CtRichText rt, float fontSize, float charWidthFactor) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_RICHTEXT_H_INCLUDED */
