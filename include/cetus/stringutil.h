/* Cetus CtStringUtil — string helpers. C++20, C ABI. */
#ifndef CETUS_STRINGUTIL_H_INCLUDED
#define CETUS_STRINGUTIL_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

CT_API char* ct_str_trim(const char* s) CT_NOEXCEPT;
CT_API char* ct_str_to_lower(const char* s) CT_NOEXCEPT;
CT_API char* ct_str_to_upper(const char* s) CT_NOEXCEPT;
CT_API char* ct_str_replace(const char* s, const char* find, const char* replacement) CT_NOEXCEPT;
CT_API int  ct_str_starts_with(const char* s, const char* prefix) CT_NOEXCEPT;
CT_API int  ct_str_ends_with(const char* s, const char* suffix) CT_NOEXCEPT;
CT_API int  ct_str_contains(const char* s, const char* needle) CT_NOEXCEPT;
CT_API int  ct_str_case_equal(const char* a, const char* b) CT_NOEXCEPT;
CT_API char* ct_str_repeat(const char* s, size_t n) CT_NOEXCEPT;
CT_API char* ct_str_join(const char* const* parts, size_t count, const char* sep) CT_NOEXCEPT;
CT_API size_t ct_str_levenshtein(const char* a, const char* b) CT_NOEXCEPT;   /* edit distance */
CT_API size_t ct_str_word_count(const char* s) CT_NOEXCEPT;          /* whitespace-separated words */
CT_API size_t ct_str_line_count(const char* s) CT_NOEXCEPT;           /* number of lines */
CT_API void ct_str_free(char* s) CT_NOEXCEPT;
/* split; returns count; out array (caller frees each + array via ct_str_split_free) */
CT_API size_t ct_str_split(const char* s, const char* delim, char*** out) CT_NOEXCEPT;
CT_API void ct_str_split_free(char** parts, size_t count) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_STRINGUTIL_H_INCLUDED */
