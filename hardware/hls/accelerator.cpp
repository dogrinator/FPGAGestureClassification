#include "core.h"
#ifndef G_MODEL
#error Specify G_MODEL=1 (CNN) or 2 (SNN)
#endif
extern "C" void gesture_nn(const int16_t *input, uint32_t n_samples,
                            uint32_t *prediction, int32_t scores[G_CLASSES],
                            uint32_t *model_id, uint32_t *status, uint32_t *spike_count,
                            const int16_t *weights, uint32_t n_weights, uint32_t *abi_id) {
#pragma HLS INTERFACE m_axi port=input offset=slave bundle=gmem depth=3072 max_read_burst_length=16 num_read_outstanding=1
#pragma HLS INTERFACE s_axilite port=input bundle=CTRL offset=0x10
#pragma HLS INTERFACE s_axilite port=n_samples bundle=CTRL offset=0x1c
#pragma HLS INTERFACE s_axilite port=prediction bundle=CTRL offset=0x24
#pragma HLS INTERFACE s_axilite port=scores bundle=CTRL offset=0x40
#pragma HLS INTERFACE s_axilite port=model_id bundle=CTRL offset=0x60
#pragma HLS INTERFACE s_axilite port=status bundle=CTRL offset=0x70
#pragma HLS INTERFACE s_axilite port=spike_count bundle=CTRL offset=0x80
#pragma HLS INTERFACE m_axi port=weights offset=slave bundle=gmem depth=1056 max_read_burst_length=16 num_read_outstanding=1
#pragma HLS INTERFACE s_axilite port=weights bundle=CTRL offset=0x90
#pragma HLS INTERFACE s_axilite port=n_weights bundle=CTRL offset=0x9c
#pragma HLS INTERFACE s_axilite port=abi_id bundle=CTRL offset=0xb0
#pragma HLS INTERFACE s_axilite port=return bundle=CTRL
    *abi_id=G_ABI_ID;
    *model_id=G_MODEL; *status=0; *spike_count=0; *prediction=4;
    for(unsigned c=0;c<G_CLASSES;++c) scores[c]=0;
    if(n_samples<G_MIN_SAMPLES || n_samples>G_MAX_SAMPLES || (n_samples&1)) { *status=1; return; }
    const unsigned count=G_MODEL==1?G_CNN_WEIGHTS:G_SNN_WEIGHTS;
    if(n_weights!=count) { *status=4; return; }
    int16_t parameters[G_MODEL==1?G_CNN_WEIGHTS:G_SNN_WEIGHTS];
    for(unsigned i=0;i<count;++i) {
#pragma HLS PIPELINE II=1
        parameters[i]=weights[i];
    }
    int16_t local[G_MAX_SAMPLES*6];
    for(unsigned i=0;i<n_samples*6;++i) {
#pragma HLS PIPELINE II=1
        local[i]=input[i];
    }
    int32_t result[G_CLASSES]; uint32_t clips=0, spikes=0;
#if G_MODEL == 1
    cnn_core(local,n_samples,parameters,result,clips);
#elif G_MODEL == 2
    snn_core(local,n_samples,parameters,result,clips,spikes);
#else
#error Invalid model
#endif
    unsigned best=0;
    for(unsigned c=0;c<G_CLASSES;++c) { scores[c]=result[c]; if(result[c]>result[best]) best=c; }
    *prediction=best; *spike_count=spikes; *status=clips?2:0;
}
