/* Cetus CtSemver — Semantic Versioning 2.0.0 parse + compare. C++20, C ABI. */
#ifndef CETUS_SEMVER_H_INCLUDED
#define CETUS_SEMVER_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtSemver {
    unsigned int major, minor, patch;
    const char* prerelease; /* "" if none; owned by caller copy */
    const char* build;      /* "" if none */
} CtSemver;

/* parse "MAJOR.MINOR.PATCH[-prerelease][+build]"; returns 1 ok.
 * prerelease/build strings (if non-null) get filled with caller-owned copies; free with ct_semver_free_string. */
CT_API int ct_semver_parse(const char* s, unsigned int* major, unsigned int* minor, unsigned int* patch,
                           char** prerelease, char** build) CT_NOEXCEPT;
CT_API void ct_semver_free_string(char* s) CT_NOEXCEPT;

/* compare two version strings: -1 a<b, 0 equal, 1 a>b. invalid -> 2. (build ignored per spec) */
CT_API int ct_semver_compare(const char* a, const char* b) CT_NOEXCEPT;
/* satisfies simple range: ">=1.2.3", "1.2.3", "^1.2.3", "~1.2.3", "*" */
CT_API int ct_semver_satisfies(const char* version, const char* range) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_SEMVER_H_INCLUDED */
