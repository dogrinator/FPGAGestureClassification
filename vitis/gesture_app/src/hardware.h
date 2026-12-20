#pragma once
#include <stdint.h>
#include "generated.h"
#include "registers.h"
enum { G_UNSELECTED, G_READY, G_ISOLATED, G_FAILED };
uint64_t hw_us(void);
uint32_t hw_read(uint32_t address);
void hw_write(uint32_t address,uint32_t value);
int hw_partial(unsigned model);
void hw_service_acquisition(void);
void hw_pause_acquisition(void);
void hw_reset_pipeline(void);
int dfx_configure(unsigned model,unsigned profile,uint32_t *elapsed);
unsigned dfx_profile(void);
uint32_t dfx_weight_us(void);
uint32_t dfx_pcap_us(void);
uint32_t dfx_init_us(void);
int dfx_select(unsigned model,uint32_t *elapsed);
int dfx_begin(const int16_t *input,unsigned n);
int dfx_poll(uint32_t *prediction,int32_t scores[G_CLASSES],uint32_t *status,uint32_t *spikes);
unsigned dfx_model(void);
unsigned dfx_state(void);
uint32_t dfx_transfer_us(void);
uint32_t dfx_inference_us(void);
