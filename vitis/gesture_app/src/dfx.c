#include "hardware.h"
#include "weights_generated.h"
static unsigned profile=2;
static uint32_t weight_us,pcap_us,init_us;
uint32_t dfx_pcap_us(void) { return pcap_us; }
uint32_t dfx_init_us(void) { return init_us; }
unsigned dfx_profile(void) { return profile; }
uint32_t dfx_weight_us(void) { return weight_us; }

static unsigned active, state=G_UNSELECTED, running;
static uint64_t inference_start;
static uint32_t transfer_us,inference_us;

unsigned dfx_model(void) { return active; }
unsigned dfx_state(void) { return state; }
uint32_t dfx_transfer_us(void) { return transfer_us; }
uint32_t dfx_inference_us(void) { return inference_us; }
static int fail(void) {
    hw_write(G_ADDR_CONTROL_SHUTDOWN,1); hw_write(G_ADDR_MEMORY_SHUTDOWN,1);
    state=G_FAILED; active=0; running=0;
    hw_pause_acquisition(); return -1;
}
static int wait_bits(uint32_t address,uint32_t mask,uint32_t expected,uint64_t timeout) {
    uint64_t start=hw_us();
    do { if((hw_read(address)&mask)==expected) return 0; } while(hw_us()-start<timeout);
    return -1;
}
static int load_weights(unsigned model,unsigned selected) {
    uint64_t start=hw_us();
    const int16_t *values=profile_weights[selected][model-1];
    unsigned n=weight_counts[selected][model-1];
    for(unsigned i=0;i<n;i+=2) {
        uint32_t v=(uint16_t)values[i];
        if(i+1<n) v|=(uint32_t)(uint16_t)values[i+1]<<16;
        hw_write(G_WEIGHT_ADDRESS+i*2,v);
    }
    uint32_t crc=0xffffffffU;
    for(unsigned i=0;i<n*2;++i) {
        uint32_t word=hw_read(G_WEIGHT_ADDRESS+(i&~3U));
        crc^=(word>>((i&3)*8))&255U;
        for(unsigned b=0;b<8;++b) crc=(crc>>1)^(0xedb88320U & (0U-(crc&1U)));
    }
    weight_us=(uint32_t)(hw_us()-start);
    return (crc^0xffffffffU)==weight_crcs[selected][model-1]?0:-1;
}
int dfx_select(unsigned model,uint32_t *elapsed) { return dfx_configure(model,profile,elapsed); }
int dfx_configure(unsigned model,unsigned selected,uint32_t *elapsed) {
    uint64_t start=hw_us(); *elapsed=0;
    if(model<1 || model>2 || selected>2 || state==G_FAILED || running) return -1;
    weight_us=pcap_us=init_us=0;
    if(state==G_READY && active==model && profile==selected) return 0;
    hw_pause_acquisition();
    if(state==G_READY) {
        hw_write(G_ADDR_ACCELERATOR+G_REG_CTRL,0);
        if(wait_bits(G_ADDR_ACCELERATOR+G_REG_CTRL,4,4,1000000)) return fail();
    }
    if(active!=model || state!=G_READY) {
        hw_write(G_ADDR_CONTROL_SHUTDOWN,1); hw_write(G_ADDR_MEMORY_SHUTDOWN,1);
        if(wait_bits(G_ADDR_CONTROL_SHUTDOWN,2,2,1000000) || wait_bits(G_ADDR_MEMORY_SHUTDOWN,2,2,1000000)) return fail();
        state=G_ISOLATED;
        uint64_t pcap_start=hw_us();
        if(hw_partial(model)) return fail();
        pcap_us=(uint32_t)(hw_us()-pcap_start);
        hw_write(G_ADDR_MEMORY_SHUTDOWN,0);
        if(wait_bits(G_ADDR_MEMORY_SHUTDOWN,15,0,1000000)) return fail();
        hw_write(G_ADDR_CONTROL_SHUTDOWN,0);
        if(wait_bits(G_ADDR_CONTROL_SHUTDOWN,15,0,1000000)) return fail();
        if(wait_bits(G_ADDR_ACCELERATOR+G_REG_CTRL,4,4,1000000)) return fail();
    }
    if(load_weights(model,selected)) return fail();
    active=model; profile=selected; running=0; state=G_READY;
    uint64_t init_start=hw_us();
    int16_t zeros[16*6]={};
    if(dfx_begin(zeros,16)) return fail();
    uint32_t pred,status,spikes; int32_t scores[G_CLASSES]; int result;
    do { result=dfx_poll(&pred,scores,&status,&spikes); } while(result==0);
    if(result<0 || pred!=selftest_prediction[profile][active-1] || spikes!=selftest_spikes[profile][active-1] || status!=selftest_status[profile][active-1]) return fail();
    for(unsigned c=0;c<G_CLASSES;++c) if(scores[c]!=selftest_scores[profile][active-1][c]) return fail();
    init_us=(uint32_t)(hw_us()-init_start);
    hw_reset_pipeline(); *elapsed=(uint32_t)(hw_us()-start); return 0;
}
int dfx_begin(const int16_t *input,unsigned n) {
    if(state!=G_READY || running || n<G_MIN_SAMPLES || n>G_MAX_SAMPLES || (n&1)) return -1;
    if(!(hw_read(G_ADDR_ACCELERATOR+G_REG_CTRL)&4)) return fail();
    uint64_t transfer_start=hw_us();
    for(unsigned i=0;i<n*6;i+=2)
        hw_write(G_ADDR_INPUT+i*2,(uint16_t)input[i] | ((uint32_t)(uint16_t)input[i+1]<<16));
    hw_write(G_ADDR_ACCELERATOR+G_REG_INPUT, G_ADDR_INPUT);
    hw_write(G_ADDR_ACCELERATOR+G_REG_INPUT+4,0);
    hw_write(G_ADDR_ACCELERATOR+G_REG_N_SAMPLES,n);
    hw_write(G_ADDR_ACCELERATOR+G_REG_WEIGHTS,G_WEIGHT_ADDRESS);
    hw_write(G_ADDR_ACCELERATOR+G_REG_WEIGHTS+4,0);
    hw_write(G_ADDR_ACCELERATOR+G_REG_N_WEIGHTS,weight_counts[profile][active-1]);
    (void)hw_read(G_ADDR_ACCELERATOR+G_REG_CTRL);
    transfer_us=(uint32_t)(hw_us()-transfer_start);
    hw_write(G_ADDR_TIMING_GPIO,1);
    inference_start=hw_us(); running=1;
    hw_write(G_ADDR_ACCELERATOR+G_REG_CTRL,1);
    return 0;
}
int dfx_poll(uint32_t *prediction,int32_t scores[G_CLASSES],uint32_t *status,uint32_t *spikes) {
    if(state!=G_READY || !running) return -1;
    if(!(hw_read(G_ADDR_ACCELERATOR+G_REG_CTRL)&2)) {
        if(hw_us()-inference_start>1000000) return fail();
        return 0;
    }
    hw_write(G_ADDR_TIMING_GPIO,0); running=0;
    inference_us=(uint32_t)(hw_us()-inference_start);
    if(hw_read(G_ADDR_ACCELERATOR+G_REG_ABI_ID)!=G_ABI_ID || hw_read(G_ADDR_ACCELERATOR+G_REG_MODEL_ID)!=active) return fail();
    *prediction=hw_read(G_ADDR_ACCELERATOR+G_REG_PREDICTION);
    *status=hw_read(G_ADDR_ACCELERATOR+G_REG_STATUS);
    *spikes=hw_read(G_ADDR_ACCELERATOR+G_REG_SPIKE_COUNT);
    if(*prediction>=G_CLASSES || (*status&~2U)) return fail();
    for(unsigned c=0;c<G_CLASSES;++c) scores[c]=(int32_t)hw_read(G_ADDR_ACCELERATOR+G_REG_SCORES+c*4);
    return 1;
}
