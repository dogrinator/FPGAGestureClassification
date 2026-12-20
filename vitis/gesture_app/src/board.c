#include "hardware.h"
#include "xdevcfg.h"
#include "xil_io.h"
#include "xil_cache.h"
#include "xparameters.h"
#include "xiltimer.h"
#include <string.h>
#include "partials.h"

static XDcfg config;
static unsigned initialized;
static uint8_t dma_buffer[G_PARTIAL_MAX] __attribute__((aligned(64)));

uint64_t hw_us(void) {
    XTime now; XTime_GetTime(&now);
    uint64_t frequency=(uint64_t)(COUNTS_PER_SECOND);
    return ((uint64_t)now/frequency)*1000000ULL+(((uint64_t)now%frequency)*1000000ULL)/frequency;
}
uint32_t hw_read(uint32_t address) { return Xil_In32(address); }
void hw_write(uint32_t address,uint32_t value) {
    Xil_Out32(address,value); __asm__ volatile("dsb sy" ::: "memory");
}
int hw_partial(unsigned model) {
    if(!initialized) {
        XDcfg_Config *cfg=XDcfg_LookupConfig(XPAR_DEVCFG_BASEADDR);
        if(!cfg || XDcfg_CfgInitialize(&config,cfg,cfg->BaseAddr)!=XST_SUCCESS) return -1;
        initialized=1;
    }
    const uint8_t *image=model==1?cnn_bin:snn_bin;
    uint32_t bytes=model==1?sizeof(cnn_bin):sizeof(snn_bin);
    if(!bytes || bytes>sizeof(dma_buffer) || (bytes&3)) return -1;
    memcpy(dma_buffer,image,bytes); Xil_DCacheFlushRange((INTPTR)dma_buffer,bytes);
    XDcfg_EnablePCAP(&config); XDcfg_SelectPcapInterface(&config);
    XDcfg_WriteReg(config.Config.BaseAddr,XDCFG_MCTRL_OFFSET,
        XDcfg_ReadReg(config.Config.BaseAddr,XDCFG_MCTRL_OFFSET)&~XDCFG_MCTRL_PCAP_LPBK_MASK);
    XDcfg_IntrClear(&config,XDCFG_IXR_ALL_MASK);
    if(XDcfg_IsDmaBusy(&config)==XST_SUCCESS) return -1;
    if(XDcfg_Transfer(&config,dma_buffer,bytes/4,(void*)XDCFG_DMA_INVALID_ADDRESS,0,
                      XDCFG_NON_SECURE_PCAP_WRITE)!=XST_SUCCESS) return -1;
    const uint32_t done=XDCFG_IXR_DMA_DONE_MASK|XDCFG_IXR_D_P_DONE_MASK|XDCFG_IXR_PCFG_DONE_MASK;
    uint64_t start=hw_us();
    do {
        uint32_t irq=XDcfg_IntrGetStatus(&config);
        if(irq&XDCFG_IXR_ERROR_FLAGS_MASK) return -1;
        if((irq&done)==done) return (XDcfg_ReadReg(config.Config.BaseAddr,XDCFG_STATUS_OFFSET)&XDCFG_STATUS_PCFG_INIT_MASK)?0:-1;
    } while(hw_us()-start<5000000);
    return -1;
}
