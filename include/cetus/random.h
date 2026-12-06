/* Cetus CtRandom — deterministic PRNG (xoshiro256**). C++20, C ABI. */
#ifndef CETUS_RANDOM_H_INCLUDED
#define CETUS_RANDOM_H_INCLUDED

#include "cetus/cetus.h"
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtRandomImpl* CtRandom;

CT_API CtRandom ct_random_create(uint64_t seed) CT_NOEXCEPT;
CT_API void ct_random_destroy(CtRandom r) CT_NOEXCEPT;
CT_API void ct_random_reseed(CtRandom r, uint64_t seed) CT_NOEXCEPT;
CT_API uint64_t ct_random_u64(CtRandom r) CT_NOEXCEPT;
CT_API uint32_t ct_random_u32(CtRandom r) CT_NOEXCEPT;
CT_API double ct_random_double(CtRandom r) CT_NOEXCEPT;                 /* [0,1) */
CT_API float  ct_random_float(CtRandom r) CT_NOEXCEPT;                  /* [0,1) */
CT_API int    ct_random_range_i(CtRandom r, int lo, int hiInclusive) CT_NOEXCEPT;
CT_API float  ct_random_range_f(CtRandom r, float lo, float hi) CT_NOEXCEPT; /* [lo,hi) */
CT_API double ct_random_normal(CtRandom r, double mean, double stddev) CT_NOEXCEPT; /* Box-Muller */
CT_API int    ct_random_bool(CtRandom r, float probability) CT_NOEXCEPT;
CT_API void   ct_random_shuffle(CtRandom r, void* array, size_t count, size_t elemSize) CT_NOEXCEPT; /* Fisher-Yates */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_RANDOM_H_INCLUDED */
