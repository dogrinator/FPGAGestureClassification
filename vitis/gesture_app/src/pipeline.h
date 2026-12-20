#pragma once
#include "preprocess.h"

typedef struct {
    g_filter filter;
    int16_t ring[G_MAX_SAMPLES][6];
    unsigned n, position, count, warmup, since_prediction;
    uint32_t samples, skipped_windows;
} g_pipeline;

static inline void g_pipeline_reset(g_pipeline *p, unsigned filter, unsigned n) {
    memset(p,0,sizeof(*p)); g_filter_reset(&p->filter,filter);
    p->n=n; p->warmup=G_WARMUP;
}
static inline int g_pipeline_feed_normalized(g_pipeline *p,const int16_t normalized[6]) {
    ++p->samples;
    if(p->warmup) { --p->warmup; return 0; }
    memcpy(p->ring[p->position],normalized,sizeof(p->ring[0]));
    p->position=(p->position+1)%p->n;
    if(p->count<p->n) { ++p->count; return p->count==p->n; }
    return ++p->since_prediction==G_HOP ? (p->since_prediction=0,1) : 0;
}
static inline int g_pipeline_feed(g_pipeline *p,const int16_t raw[6]) {
    int16_t normalized[6]; g_preprocess(&p->filter,raw,normalized);
    return g_pipeline_feed_normalized(p,normalized);
}
static inline void g_snapshot(const g_pipeline *p,int16_t *destination) {
    for(unsigned t=0;t<p->n;++t)
        memcpy(destination+t*6,p->ring[(p->position+t)%p->n],6*sizeof(int16_t));
}
