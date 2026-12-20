#pragma once
#include <stdint.h>
#include <limits.h>

/* Rounding is nearest, ties away from zero. Avoid implementation-defined signed shifts. */
static inline int64_t g_divround(int64_t v, int64_t d) {
    return v >= 0 ? (v + d/2)/d : -((-v + d/2)/d);
}
static inline int32_t g_sat32(int64_t x, uint32_t *clips) {
    if (x > INT32_MAX) { ++*clips; return INT32_MAX; }
    if (x < INT32_MIN) { ++*clips; return INT32_MIN; }
    return (int32_t)x;
}
static inline int16_t g_sat16(int64_t x, uint32_t *clips) {
    if (x > INT16_MAX) { ++*clips; return INT16_MAX; }
    if (x < INT16_MIN) { ++*clips; return INT16_MIN; }
    return (int16_t)x;
}
