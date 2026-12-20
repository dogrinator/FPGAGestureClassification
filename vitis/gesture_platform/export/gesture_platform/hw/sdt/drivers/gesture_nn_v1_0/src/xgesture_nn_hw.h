// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2026.1 (64-bit)
// Tool Version Limit: 2026.06
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2026 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// CTRL
// 0x00 : Control signals
//        bit 0  - ap_start (Read/Write/COH)
//        bit 1  - ap_done (Read/COR)
//        bit 2  - ap_idle (Read)
//        bit 3  - ap_ready (Read/COR)
//        bit 7  - auto_restart (Read/Write)
//        bit 9  - interrupt (Read)
//        others - reserved
// 0x04 : Global Interrupt Enable Register
//        bit 0  - Global Interrupt Enable (Read/Write)
//        others - reserved
// 0x08 : IP Interrupt Enable Register (Read/Write)
//        bit 0 - enable ap_done interrupt (Read/Write)
//        bit 1 - enable ap_ready interrupt (Read/Write)
//        others - reserved
// 0x0c : IP Interrupt Status Register (Read/TOW)
//        bit 0 - ap_done (Read/TOW)
//        bit 1 - ap_ready (Read/TOW)
//        others - reserved
// 0x10 : Data signal of input_r
//        bit 31~0 - input_r[31:0] (Read/Write)
// 0x14 : Data signal of input_r
//        bit 31~0 - input_r[63:32] (Read/Write)
// 0x18 : reserved
// 0x1c : Data signal of n_samples
//        bit 31~0 - n_samples[31:0] (Read/Write)
// 0x20 : reserved
// 0x24 : Data signal of prediction
//        bit 31~0 - prediction[31:0] (Read)
// 0x28 : Control signal of prediction
//        bit 0  - prediction_ap_vld (Read/COR)
//        others - reserved
// 0x60 : Data signal of model_id
//        bit 31~0 - model_id[31:0] (Read)
// 0x64 : Control signal of model_id
//        bit 0  - model_id_ap_vld (Read/COR)
//        others - reserved
// 0x70 : Data signal of status
//        bit 31~0 - status[31:0] (Read)
// 0x74 : Control signal of status
//        bit 0  - status_ap_vld (Read/COR)
//        others - reserved
// 0x80 : Data signal of spike_count
//        bit 31~0 - spike_count[31:0] (Read)
// 0x84 : Control signal of spike_count
//        bit 0  - spike_count_ap_vld (Read/COR)
//        others - reserved
// 0x90 : Data signal of weights
//        bit 31~0 - weights[31:0] (Read/Write)
// 0x94 : Data signal of weights
//        bit 31~0 - weights[63:32] (Read/Write)
// 0x98 : reserved
// 0x9c : Data signal of n_weights
//        bit 31~0 - n_weights[31:0] (Read/Write)
// 0xa0 : reserved
// 0xb0 : Data signal of abi_id
//        bit 31~0 - abi_id[31:0] (Read)
// 0xb4 : Control signal of abi_id
//        bit 0  - abi_id_ap_vld (Read/COR)
//        others - reserved
// 0x40 ~
// 0x5f : Memory 'scores' (5 * 32b)
//        Word n : bit [31:0] - scores[n]
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XGESTURE_NN_CTRL_ADDR_AP_CTRL          0x00
#define XGESTURE_NN_CTRL_ADDR_GIE              0x04
#define XGESTURE_NN_CTRL_ADDR_IER              0x08
#define XGESTURE_NN_CTRL_ADDR_ISR              0x0c
#define XGESTURE_NN_CTRL_ADDR_INPUT_R_DATA     0x10
#define XGESTURE_NN_CTRL_BITS_INPUT_R_DATA     64
#define XGESTURE_NN_CTRL_ADDR_N_SAMPLES_DATA   0x1c
#define XGESTURE_NN_CTRL_BITS_N_SAMPLES_DATA   32
#define XGESTURE_NN_CTRL_ADDR_PREDICTION_DATA  0x24
#define XGESTURE_NN_CTRL_BITS_PREDICTION_DATA  32
#define XGESTURE_NN_CTRL_ADDR_PREDICTION_CTRL  0x28
#define XGESTURE_NN_CTRL_ADDR_MODEL_ID_DATA    0x60
#define XGESTURE_NN_CTRL_BITS_MODEL_ID_DATA    32
#define XGESTURE_NN_CTRL_ADDR_MODEL_ID_CTRL    0x64
#define XGESTURE_NN_CTRL_ADDR_STATUS_DATA      0x70
#define XGESTURE_NN_CTRL_BITS_STATUS_DATA      32
#define XGESTURE_NN_CTRL_ADDR_STATUS_CTRL      0x74
#define XGESTURE_NN_CTRL_ADDR_SPIKE_COUNT_DATA 0x80
#define XGESTURE_NN_CTRL_BITS_SPIKE_COUNT_DATA 32
#define XGESTURE_NN_CTRL_ADDR_SPIKE_COUNT_CTRL 0x84
#define XGESTURE_NN_CTRL_ADDR_WEIGHTS_DATA     0x90
#define XGESTURE_NN_CTRL_BITS_WEIGHTS_DATA     64
#define XGESTURE_NN_CTRL_ADDR_N_WEIGHTS_DATA   0x9c
#define XGESTURE_NN_CTRL_BITS_N_WEIGHTS_DATA   32
#define XGESTURE_NN_CTRL_ADDR_ABI_ID_DATA      0xb0
#define XGESTURE_NN_CTRL_BITS_ABI_ID_DATA      32
#define XGESTURE_NN_CTRL_ADDR_ABI_ID_CTRL      0xb4
#define XGESTURE_NN_CTRL_ADDR_SCORES_BASE      0x40
#define XGESTURE_NN_CTRL_ADDR_SCORES_HIGH      0x5f
#define XGESTURE_NN_CTRL_WIDTH_SCORES          32
#define XGESTURE_NN_CTRL_DEPTH_SCORES          5

