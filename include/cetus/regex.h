/* Cetus CtRegex — compact backtracking regex. C++20, C ABI.
 * Supported: . * + ? [] [^..] () | ^ $ \d \D \w \W \s \S escapes, {n,m}, groups. */
#ifndef CETUS_REGEX_H_INCLUDED
#define CETUS_REGEX_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtRegexImpl* CtRegex;

CT_API CtRegex ct_regex_compile(const char* pattern, const char** errorOut) CT_NOEXCEPT;
CT_API void    ct_regex_free(CtRegex re) CT_NOEXCEPT;

/* full/partial match */
CT_API int ct_regex_match(CtRegex re, const char* text) CT_NOEXCEPT;          /* whole-string match */
CT_API int ct_regex_search(CtRegex re, const char* text) CT_NOEXCEPT;         /* anywhere */
CT_API int ct_regex_search_pos(CtRegex re, const char* text, size_t* start, size_t* end) CT_NOEXCEPT; /* locate first */

/* convenience one-shot */
CT_API int ct_regex_match_simple(const char* pattern, const char* text) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_REGEX_H_INCLUDED */
