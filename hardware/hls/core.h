#pragma once
#include "generated.h"
#include "fixed.h"

static int32_t lif(int64_t current, int32_t &mem, uint32_t &clips) {
    bool reset = mem > G_THRESHOLD;
    mem = g_sat32(g_divround((int64_t)mem*G_BETA,128) + current - (reset ? G_THRESHOLD : 0), &clips);
    return mem > G_THRESHOLD;
}

static void cnn_core(const int16_t input[G_MAX_SAMPLES*6], unsigned n, const int16_t *weights, int32_t scores[G_CLASSES], uint32_t &clips) {
    int16_t layer1[G_MAX_SAMPLES][G_C1];
    int16_t pooled[G_MAX_SAMPLES/2][G_C1];
    int32_t sums[G_C2] = {}; /* <= 256 * 32767 */
    for(unsigned t=0;t<n;++t) {
#pragma HLS LOOP_TRIPCOUNT min=16 max=512 avg=128
        for(unsigned o=0;o<G_C1;++o) {
            int64_t acc=(int64_t)weights[240+o]*4096;
            for(unsigned i=0;i<6;++i) for(int k=0;k<5;++k) {
#pragma HLS PIPELINE II=1
                int p=(int)t+k-2;
                if(p>=0 && p<(int)n) acc+=(int64_t)input[p*6+i]*weights[o*30+i*5+k];
            }
            int16_t v=g_sat16(g_divround(acc,4096),&clips);
            layer1[t][o]=v>0?v:0;
        }
    }
    for(unsigned t=0;t<n/2;++t) for(unsigned i=0;i<G_C1;++i) {
#pragma HLS PIPELINE II=1
        pooled[t][i]=layer1[2*t][i]>layer1[2*t+1][i]?layer1[2*t][i]:layer1[2*t+1][i];
    }
    for(unsigned t=0;t<n/2;++t) {
#pragma HLS LOOP_TRIPCOUNT min=8 max=256 avg=64
        for(unsigned o=0;o<G_C2;++o) {
            int64_t acc=(int64_t)weights[632+o]*4096;
            for(unsigned i=0;i<G_C1;++i) for(int k=0;k<3;++k) {
#pragma HLS PIPELINE II=1
                int p=(int)t+k-1;
                if(p>=0 && p<(int)n/2) acc+=(int64_t)pooled[p][i]*weights[248+o*24+i*3+k];
            }
            int16_t v=g_sat16(g_divround(acc,4096),&clips);
            sums[o]+=v>0?v:0;
        }
    }
    for(unsigned o=0;o<G_CLASSES;++o) {
        int64_t acc=(int64_t)weights[728+o]*4096;
        for(unsigned i=0;i<G_C2;++i) {
#pragma HLS PIPELINE II=1
            int32_t average=(sums[i]+(int32_t)(n/4))/(int32_t)(n/2);
            acc+=(int64_t)average*weights[648+o*16+i];
        }
        scores[o]=g_sat32(g_divround(acc,4096),&clips);
    }
}

static void snn_core(const int16_t input[G_MAX_SAMPLES*6], unsigned n, const int16_t *weights, int32_t scores[G_CLASSES], uint32_t &clips, uint32_t &spikes) {
    int32_t reference[6], mem1[G_H1]={}, mem2[G_H2]={}, mem3[G_CLASSES]={};
    int64_t sums[G_CLASSES]={};
    int32_t encoded[12], sp1[G_H1], sp2[G_H2];
    for(unsigned c=0;c<6;++c) reference[c]=input[c];
    for(unsigned t=0;t<n;++t) {
#pragma HLS LOOP_TRIPCOUNT min=16 max=512 avg=128
        for(unsigned c=0;c<6;++c) {
            int32_t delta=(int32_t)input[t*6+c]-reference[c];
            encoded[c*2]=(delta>=G_DELTA); encoded[c*2+1]=(delta<=-G_DELTA);
            reference[c]+=(encoded[c*2]-encoded[c*2+1])*G_DELTA;
            spikes+=encoded[c*2]+encoded[c*2+1];
        }
        for(unsigned o=0;o<G_H1;++o) {
            int64_t acc=weights[384+o];
            for(unsigned i=0;i<12;++i) {
#pragma HLS PIPELINE II=1
                if(encoded[i]) acc+=weights[o*12+i];
            }
            sp1[o]=lif(acc,mem1[o],clips); spikes+=sp1[o];
        }
        for(unsigned o=0;o<G_H2;++o) {
            int64_t acc=weights[928+o];
            for(unsigned i=0;i<G_H1;++i) {
#pragma HLS PIPELINE II=1
                if(sp1[i]) acc+=weights[416+o*32+i];
            }
            sp2[o]=lif(acc,mem2[o],clips); spikes+=sp2[o];
        }
        for(unsigned o=0;o<G_CLASSES;++o) {
            int64_t acc=weights[1024+o];
            for(unsigned i=0;i<G_H2;++i) {
#pragma HLS PIPELINE II=1
                if(sp2[i]) acc+=weights[944+o*16+i];
            }
            spikes+=lif(acc,mem3[o],clips); sums[o]+=mem3[o];
        }
    }
    for(unsigned o=0;o<G_CLASSES;++o) scores[o]=g_sat32(g_divround(sums[o],n),&clips);
}
