#pragma once
#include "generated.h"
#include "fixed.h"
#ifdef G_DYNAMIC_WEIGHTS
#include "profiles.h"
#endif
#include <math.h>
#include <string.h>

typedef struct {
    int32_t history[6][15], x1[6], x2[6], y1[6], y2[6];
    uint32_t clips, norm_clips;
    unsigned position, filter;
    unsigned initialized[6];
} g_filter;

static inline void g_filter_reset(g_filter *f, unsigned filter) {
    memset(f, 0, sizeof(*f)); f->filter = filter;
}
static inline int32_t g_filter_sample(g_filter *f, unsigned ch, int16_t raw) {
    int32_t x = (int32_t)raw * 32768; /* counts / 32768 in Q30 */
    int64_t acc = 0;
    if(!f->initialized[ch]) {
        for(unsigned k=0;k<15;++k) f->history[ch][k]=x;
        f->x1[ch]=f->x2[ch]=x;
        int64_t denominator=INT64_C(1073741824)+iir_a_q30[1]+iir_a_q30[2];
        int64_t numerator=(int64_t)iir_b_q30[0]+iir_b_q30[1]+iir_b_q30[2];
        f->y1[ch]=f->y2[ch]=g_sat32(g_divround(numerator*x,denominator),&f->clips);
        f->initialized[ch]=1;
    }
    if (f->filter == 1) {
        f->history[ch][f->position] = x;
        for (unsigned k=0;k<15;++k)
            acc += (int64_t)fir_q30[k] * f->history[ch][(f->position+15-k)%15];
        return g_sat32(g_divround(acc, INT64_C(1073741824)), &f->clips);
    }
    if (f->filter == 2) {
        acc = (int64_t)iir_b_q30[0]*x + (int64_t)iir_b_q30[1]*f->x1[ch]
            + (int64_t)iir_b_q30[2]*f->x2[ch] - (int64_t)iir_a_q30[1]*f->y1[ch]
            - (int64_t)iir_a_q30[2]*f->y2[ch];
        int32_t y = g_sat32(g_divround(acc, INT64_C(1073741824)), &f->clips);
        f->x2[ch]=f->x1[ch]; f->x1[ch]=x;
        f->y2[ch]=f->y1[ch]; f->y1[ch]=y;
        return y;
    }
    return x;
}
static inline void g_filter_frame(g_filter *f, const int16_t raw[6], int32_t filtered[6]) {
    for(unsigned c=0;c<6;++c) filtered[c]=g_filter_sample(f,c,raw[c]);
    f->position=(f->position+1)%15;
}
static inline void g_normalize(g_filter *f, const int32_t filtered[6], int16_t out[6]) {
    for (unsigned c=0;c<6;++c) {
#ifdef G_DYNAMIC_WEIGHTS
        double x = ((double)filtered[c]/1073741824.0 - profile_mean[f->filter][c])*profile_inverse_std[f->filter][c];
#else
        double x = ((double)filtered[c]/1073741824.0 - norm_mean[c])*norm_inverse_std[c];
#endif
        /* Bound before integer conversion, including invalid future constants. */
        if (!isfinite(x)) { ++f->norm_clips; out[c]=0; }
        else if (x*4096.0 > 32767) { ++f->norm_clips; out[c]=32767; }
        else if (x*4096.0 < -32768) { ++f->norm_clips; out[c]=-32768; }
        else out[c]=(int16_t)(x*4096.0+(x<0?-0.5:0.5));
    }
}
static inline void g_preprocess(g_filter *f, const int16_t raw[6], int16_t out[6]) {
    int32_t filtered[6]; g_filter_frame(f,raw,filtered); g_normalize(f,filtered,out);
}
