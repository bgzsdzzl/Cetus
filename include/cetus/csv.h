/* Cetus CtCsv — CSV parse + serialize. C++20, C ABI. */
#ifndef CETUS_CSV_H_INCLUDED
#define CETUS_CSV_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtCsvImpl* CtCsv;

CT_API CtCsv ct_csv_parse(const char* text, char delimiter) CT_NOEXCEPT; /* delimiter 0 = ',' */
CT_API void  ct_csv_free(CtCsv csv) CT_NOEXCEPT;
CT_API size_t ct_csv_row_count(CtCsv csv) CT_NOEXCEPT;
CT_API size_t ct_csv_col_count(CtCsv csv, size_t row) CT_NOEXCEPT;
CT_API const char* ct_csv_cell(CtCsv csv, size_t row, size_t col) CT_NOEXCEPT; /* "" if OOB */
/* serialize; caller frees */
CT_API char* ct_csv_serialize(CtCsv csv, char delimiter) CT_NOEXCEPT;
CT_API void  ct_csv_free_string(char* s) CT_NOEXCEPT;
/* build */
CT_API CtCsv ct_csv_create(void) CT_NOEXCEPT;
CT_API int  ct_csv_add_row(CtCsv csv) CT_NOEXCEPT;
CT_API int  ct_csv_add_cell(CtCsv csv, size_t row, const char* text) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_CSV_H_INCLUDED */
