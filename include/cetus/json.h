/* Cetus CtJson — JSON value tree, parser and serializer. C++20, C ABI. */
#ifndef CETUS_JSON_H_INCLUDED
#define CETUS_JSON_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtJsonImpl* CtJson;

typedef enum CtJsonType {
    CT_JSON_NULL = 0,
    CT_JSON_BOOL = 1,
    CT_JSON_NUMBER = 2,
    CT_JSON_STRING = 3,
    CT_JSON_ARRAY = 4,
    CT_JSON_OBJECT = 5
} CtJsonType;

/* parse: returns NULL on error; `errorOut` (if given) gets a static message */
CT_API CtJson ct_json_parse(const char* text, const char** errorOut) CT_NOEXCEPT;
CT_API void   ct_json_free(CtJson v) CT_NOEXCEPT;

/* constructors */
CT_API CtJson ct_json_null(void) CT_NOEXCEPT;
CT_API CtJson ct_json_bool(int b) CT_NOEXCEPT;
CT_API CtJson ct_json_number(double n) CT_NOEXCEPT;
CT_API CtJson ct_json_string(const char* s) CT_NOEXCEPT;
CT_API CtJson ct_json_array(void) CT_NOEXCEPT;
CT_API CtJson ct_json_object(void) CT_NOEXCEPT;

/* inspect */
CT_API CtJsonType ct_json_type(CtJson v) CT_NOEXCEPT;
CT_API int        ct_json_is_null(CtJson v) CT_NOEXCEPT;
CT_API int        ct_json_bool_value(CtJson v) CT_NOEXCEPT;
CT_API double     ct_json_number_value(CtJson v) CT_NOEXCEPT;
CT_API const char* ct_json_string_value(CtJson v) CT_NOEXCEPT; /* "" if not string */
CT_API size_t     ct_json_size(CtJson v) CT_NOEXCEPT;          /* array len or object count */

/* array */
CT_API CtJson ct_json_at(CtJson v, size_t index) CT_NOEXCEPT;
CT_API int    ct_json_push(CtJson v, CtJson item) CT_NOEXCEPT; /* takes ownership; returns 1 ok */

/* object */
CT_API CtJson      ct_json_get(CtJson v, const char* key) CT_NOEXCEPT;
CT_API const char* ct_json_key_at(CtJson v, size_t index) CT_NOEXCEPT;
CT_API CtJson      ct_json_value_at(CtJson v, size_t index) CT_NOEXCEPT;
CT_API int         ct_json_set(CtJson v, const char* key, CtJson item) CT_NOEXCEPT; /* takes ownership; replaces */
CT_API int         ct_json_remove(CtJson v, const char* key) CT_NOEXCEPT;

/* serialize; caller frees returned buffer with ct_json_free_string */
CT_API char* ct_json_serialize(CtJson v) CT_NOEXCEPT;
CT_API void  ct_json_free_string(char* s) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_JSON_H_INCLUDED */
