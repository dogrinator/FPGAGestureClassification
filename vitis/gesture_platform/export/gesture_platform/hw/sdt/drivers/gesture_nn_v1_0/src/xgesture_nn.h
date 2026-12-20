// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2026.1 (64-bit)
// Tool Version Limit: 2026.06
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2026 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XGESTURE_NN_H
#define XGESTURE_NN_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#ifndef __linux__
#include "xil_types.h"
#include "xil_assert.h"
#include "xstatus.h"
#include "xil_io.h"
#else
#include <stdint.h>
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stddef.h>
#endif
#include "xgesture_nn_hw.h"

/**************************** Type Definitions ******************************/
#ifdef __linux__
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#else
typedef struct {
#ifdef SDT
    char *Name;
#else
    u16 DeviceId;
#endif
    u64 Ctrl_BaseAddress;
} XGesture_nn_Config;
#endif

typedef struct {
    u64 Ctrl_BaseAddress;
    u32 IsReady;
} XGesture_nn;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XGesture_nn_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XGesture_nn_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XGesture_nn_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XGesture_nn_ReadReg(BaseAddress, RegOffset) \
    *(volatile u32*)((BaseAddress) + (RegOffset))

#define Xil_AssertVoid(expr)    assert(expr)
#define Xil_AssertNonvoid(expr) assert(expr)

#define XST_SUCCESS             0
#define XST_DEVICE_NOT_FOUND    2
#define XST_OPEN_DEVICE_FAILED  3
#define XIL_COMPONENT_IS_READY  1
#endif

/************************** Function Prototypes *****************************/
#ifndef __linux__
#ifdef SDT
int XGesture_nn_Initialize(XGesture_nn *InstancePtr, UINTPTR BaseAddress);
XGesture_nn_Config* XGesture_nn_LookupConfig(UINTPTR BaseAddress);
#else
int XGesture_nn_Initialize(XGesture_nn *InstancePtr, u16 DeviceId);
XGesture_nn_Config* XGesture_nn_LookupConfig(u16 DeviceId);
#endif
int XGesture_nn_CfgInitialize(XGesture_nn *InstancePtr, XGesture_nn_Config *ConfigPtr);
#else
int XGesture_nn_Initialize(XGesture_nn *InstancePtr, const char* InstanceName);
int XGesture_nn_Release(XGesture_nn *InstancePtr);
#endif

void XGesture_nn_Start(XGesture_nn *InstancePtr);
u32 XGesture_nn_IsDone(XGesture_nn *InstancePtr);
u32 XGesture_nn_IsIdle(XGesture_nn *InstancePtr);
u32 XGesture_nn_IsReady(XGesture_nn *InstancePtr);
void XGesture_nn_EnableAutoRestart(XGesture_nn *InstancePtr);
void XGesture_nn_DisableAutoRestart(XGesture_nn *InstancePtr);

void XGesture_nn_Set_input_r(XGesture_nn *InstancePtr, u64 Data);
u64 XGesture_nn_Get_input_r(XGesture_nn *InstancePtr);
void XGesture_nn_Set_n_samples(XGesture_nn *InstancePtr, u32 Data);
u32 XGesture_nn_Get_n_samples(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_prediction(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_prediction_vld(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_model_id(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_model_id_vld(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_status(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_status_vld(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_spike_count(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_spike_count_vld(XGesture_nn *InstancePtr);
void XGesture_nn_Set_weights(XGesture_nn *InstancePtr, u64 Data);
u64 XGesture_nn_Get_weights(XGesture_nn *InstancePtr);
void XGesture_nn_Set_n_weights(XGesture_nn *InstancePtr, u32 Data);
u32 XGesture_nn_Get_n_weights(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_abi_id(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_abi_id_vld(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_scores_BaseAddress(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_scores_HighAddress(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_scores_TotalBytes(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_scores_BitWidth(XGesture_nn *InstancePtr);
u32 XGesture_nn_Get_scores_Depth(XGesture_nn *InstancePtr);
u32 XGesture_nn_Write_scores_Words(XGesture_nn *InstancePtr, int offset, word_type *data, int length);
u32 XGesture_nn_Read_scores_Words(XGesture_nn *InstancePtr, int offset, word_type *data, int length);
u32 XGesture_nn_Write_scores_Bytes(XGesture_nn *InstancePtr, int offset, char *data, int length);
u32 XGesture_nn_Read_scores_Bytes(XGesture_nn *InstancePtr, int offset, char *data, int length);

void XGesture_nn_InterruptGlobalEnable(XGesture_nn *InstancePtr);
void XGesture_nn_InterruptGlobalDisable(XGesture_nn *InstancePtr);
void XGesture_nn_InterruptEnable(XGesture_nn *InstancePtr, u32 Mask);
void XGesture_nn_InterruptDisable(XGesture_nn *InstancePtr, u32 Mask);
void XGesture_nn_InterruptClear(XGesture_nn *InstancePtr, u32 Mask);
u32 XGesture_nn_InterruptGetEnabled(XGesture_nn *InstancePtr);
u32 XGesture_nn_InterruptGetStatus(XGesture_nn *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
