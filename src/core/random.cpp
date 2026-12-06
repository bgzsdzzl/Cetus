/* Cetus CtRandom. C++20, exception-safe across C ABI. */
#include "cetus/random.h"

#include <cmath>
#include <cstring>
#include <new>

namespace {
inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
}

struct CtRandomImpl { uint64_t s[4]; };

namespace {

void seed(CtRandomImpl* r, uint64_t seedv) {
    // splitmix64 to fill state
    uint64_t z = seedv;
    for (int i = 0; i < 4; ++i) {
        z += 0x9E3779B97F4A7C15ull;
        uint64_t x = z;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        x = x ^ (x >> 31);
        r->s[i] = x;
    }
    if (r->s[0] == 0 && r->s[1] == 0 && r->s[2] == 0 && r->s[3] == 0) r->s[0] = 1;
}

uint64_t next(CtRandomImpl* r) {
    const uint64_t result = rotl(r->s[1] * 5, 7) * 9;
    const uint64_t t = r->s[1] << 17;
    r->s[2] ^= r->s[0]; r->s[3] ^= r->s[1]; r->s[1] ^= r->s[2]; r->s[0] ^= r->s[3];
    r->s[2] ^= t; r->s[3] = rotl(r->s[3], 45);
    return result;
}

} // namespace

extern "C" {

CtRandom ct_random_create(uint64_t seedv) noexcept { CtRandomImpl* r = new (std::nothrow) CtRandomImpl(); if (r) seed(r, seedv); return r; }
void ct_random_destroy(CtRandom r) noexcept { delete r; }
void ct_random_reseed(CtRandom r, uint64_t seedv) noexcept { if (r) seed(r, seedv); }
uint64_t ct_random_u64(CtRandom r) noexcept { return r ? next(r) : 0; }
uint32_t ct_random_u32(CtRandom r) noexcept { return (uint32_t)(ct_random_u64(r) >> 32); }
double ct_random_double(CtRandom r) noexcept { return (double)(ct_random_u64(r) >> 11) * (1.0 / 9007199254740992.0); }
float ct_random_float(CtRandom r) noexcept { return (float)ct_random_double(r); }

int ct_random_range_i(CtRandom r, int lo, int hiInclusive) noexcept {
    if (!r || hiInclusive < lo) return lo;
    const uint64_t span = (uint64_t)((int64_t)hiInclusive - lo + 1);
    return lo + (int)(ct_random_u64(r) % span);
}

float ct_random_range_f(CtRandom r, float lo, float hi) noexcept { return lo + (hi - lo) * ct_random_float(r); }

double ct_random_normal(CtRandom r, double mean, double stddev) noexcept {
    if (!r) return mean;
    double u1 = ct_random_double(r); while (u1 <= 0.0) u1 = ct_random_double(r);
    const double u2 = ct_random_double(r);
    const double z = std::sqrt(-2.0 * std::log(u1)) * std::cos(6.283185307179586 * u2);
    return mean + stddev * z;
}

int ct_random_bool(CtRandom r, float probability) noexcept { return ct_random_float(r) < probability ? 1 : 0; }

void ct_random_shuffle(CtRandom r, void* array, size_t count, size_t elemSize) noexcept {
    if (!r || !array || count < 2 || elemSize == 0) return;
    uint8_t* a = (uint8_t*)array;
    // need temp; use no allocation -> swap bytes in place
    for (size_t i = count - 1; i > 0; --i) {
        const size_t j = (size_t)(ct_random_u64(r) % (i + 1));
        uint8_t* pi = a + i * elemSize; uint8_t* pj = a + j * elemSize;
        for (size_t k = 0; k < elemSize; ++k) { uint8_t t = pi[k]; pi[k] = pj[k]; pj[k] = t; }
    }
}

} /* extern "C" */
