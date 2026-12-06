/* Cetus CtPath — path manipulation (not filesystem IO). C++20, C ABI. */
#ifndef CETUS_PATH_H_INCLUDED
#define CETUS_PATH_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

/* normalize separators to '/', collapse . and .. and duplicate slashes; caller frees */
CT_API char* ct_path_normalize(const char* path) CT_NOEXCEPT;
CT_API char* ct_path_join(const char* a, const char* b) CT_NOEXCEPT;        /* caller frees */
CT_API char* ct_path_dirname(const char* path) CT_NOEXCEPT;                 /* caller frees */
CT_API char* ct_path_basename(const char* path) CT_NOEXCEPT;                /* caller frees */
CT_API char* ct_path_extension(const char* path) CT_NOEXCEPT;               /* ".ext" or ""; caller frees */
CT_API char* ct_path_stem(const char* path) CT_NOEXCEPT;                    /* filename w/o ext; caller frees */
CT_API char* ct_path_with_extension(const char* path, const char* ext) CT_NOEXCEPT; /* caller frees */
CT_API int  ct_path_is_absolute(const char* path) CT_NOEXCEPT;
CT_API int  ct_path_has_extension(const char* path, const char* ext) CT_NOEXCEPT; /* case-insensitive */
CT_API void ct_path_free_string(char* s) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_PATH_H_INCLUDED */
