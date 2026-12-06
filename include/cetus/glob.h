/* Cetus CtGlob — glob pattern matching. C++20, C ABI.
 * Supported: * ? [set] [^set] [a-z] ** ... plus braces {a,b} and leading ! */
#ifndef CETUS_GLOB_H_INCLUDED
#define CETUS_GLOB_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

/* match a string against a glob pattern. `/` handling depends on flags. */
#define CT_GLOB_NONE   0u
#define CT_GLOB_NOCASE 1u   /* case-insensitive */
#define CT_GLOB_PATH   2u   /* `*` does not match `/`; `**` matches across `/` */
CT_API int ct_glob_match(const char* pattern, const char* text, uint32_t flags) CT_NOEXCEPT;
/* simple one-shot */
CT_API int ct_glob_match_simple(const char* pattern, const char* text) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_GLOB_H_INCLUDED */
