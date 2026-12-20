// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2026.1 (64-bit)
// Tool Version Limit: 2026.06
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2026 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xgesture_nn.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XGesture_nn_CfgInitialize(XGesture_nn *InstancePtr, XGesture_nn_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Ctrl_BaseAddress = ConfigPtr->Ctrl_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XGesture_nn_Start(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL) & 0x80;
    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XGesture_nn_IsDone(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XGesture_nn_IsIdle(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XGesture_nn_IsReady(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XGesture_nn_EnableAutoRestart(XGesture_nn *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL, 0x80);
}

void XGesture_nn_DisableAutoRestart(XGesture_nn *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_AP_CTRL, 0);
}

void XGesture_nn_Set_input_r(XGesture_nn *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_INPUT_R_DATA, (u32)(Data));
    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_INPUT_R_DATA + 4, (u32)(Data >> 32));
}

u64 XGesture_nn_Get_input_r(XGesture_nn *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_INPUT_R_DATA);
    Data += (u64)XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_INPUT_R_DATA + 4) << 32;
    return Data;
}

void XGesture_nn_Set_n_samples(XGesture_nn *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_N_SAMPLES_DATA, Data);
}

u32 XGesture_nn_Get_n_samples(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_N_SAMPLES_DATA);
    return Data;
}

u32 XGesture_nn_Get_prediction(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_PREDICTION_DATA);
    return Data;
}

u32 XGesture_nn_Get_prediction_vld(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_PREDICTION_CTRL);
    return Data & 0x1;
}

u32 XGesture_nn_Get_model_id(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_MODEL_ID_DATA);
    return Data;
}

u32 XGesture_nn_Get_model_id_vld(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_MODEL_ID_CTRL);
    return Data & 0x1;
}

u32 XGesture_nn_Get_status(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_STATUS_DATA);
    return Data;
}

u32 XGesture_nn_Get_status_vld(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_STATUS_CTRL);
    return Data & 0x1;
}

u32 XGesture_nn_Get_spike_count(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_SPIKE_COUNT_DATA);
    return Data;
}

u32 XGesture_nn_Get_spike_count_vld(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_SPIKE_COUNT_CTRL);
    return Data & 0x1;
}

void XGesture_nn_Set_weights(XGesture_nn *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_WEIGHTS_DATA, (u32)(Data));
    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_WEIGHTS_DATA + 4, (u32)(Data >> 32));
}

u64 XGesture_nn_Get_weights(XGesture_nn *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_WEIGHTS_DATA);
    Data += (u64)XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_WEIGHTS_DATA + 4) << 32;
    return Data;
}

void XGesture_nn_Set_n_weights(XGesture_nn *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_N_WEIGHTS_DATA, Data);
}

u32 XGesture_nn_Get_n_weights(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_N_WEIGHTS_DATA);
    return Data;
}

u32 XGesture_nn_Get_abi_id(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_ABI_ID_DATA);
    return Data;
}

u32 XGesture_nn_Get_abi_id_vld(XGesture_nn *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_ABI_ID_CTRL);
    return Data & 0x1;
}

u32 XGesture_nn_Get_scores_BaseAddress(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_BASE);
}

u32 XGesture_nn_Get_scores_HighAddress(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_HIGH);
}

u32 XGesture_nn_Get_scores_TotalBytes(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return (XGESTURE_NN_CTRL_ADDR_SCORES_HIGH - XGESTURE_NN_CTRL_ADDR_SCORES_BASE + 1);
}

u32 XGesture_nn_Get_scores_BitWidth(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XGESTURE_NN_CTRL_WIDTH_SCORES;
}

u32 XGesture_nn_Get_scores_Depth(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XGESTURE_NN_CTRL_DEPTH_SCORES;
}

u32 XGesture_nn_Write_scores_Words(XGesture_nn *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XGESTURE_NN_CTRL_ADDR_SCORES_HIGH - XGESTURE_NN_CTRL_ADDR_SCORES_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(int *)(InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_BASE + (offset + i)*4) = *(data + i);
    }
    return length;
}

u32 XGesture_nn_Read_scores_Words(XGesture_nn *InstancePtr, int offset, word_type *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length)*4 > (XGESTURE_NN_CTRL_ADDR_SCORES_HIGH - XGESTURE_NN_CTRL_ADDR_SCORES_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(int *)(InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_BASE + (offset + i)*4);
    }
    return length;
}

u32 XGesture_nn_Write_scores_Bytes(XGesture_nn *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XGESTURE_NN_CTRL_ADDR_SCORES_HIGH - XGESTURE_NN_CTRL_ADDR_SCORES_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(char *)(InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_BASE + offset + i) = *(data + i);
    }
    return length;
}

u32 XGesture_nn_Read_scores_Bytes(XGesture_nn *InstancePtr, int offset, char *data, int length) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr -> IsReady == XIL_COMPONENT_IS_READY);

    int i;

    if ((offset + length) > (XGESTURE_NN_CTRL_ADDR_SCORES_HIGH - XGESTURE_NN_CTRL_ADDR_SCORES_BASE + 1))
        return 0;

    for (i = 0; i < length; i++) {
        *(data + i) = *(char *)(InstancePtr->Ctrl_BaseAddress + XGESTURE_NN_CTRL_ADDR_SCORES_BASE + offset + i);
    }
    return length;
}

void XGesture_nn_InterruptGlobalEnable(XGesture_nn *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_GIE, 1);
}

void XGesture_nn_InterruptGlobalDisable(XGesture_nn *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_GIE, 0);
}

void XGesture_nn_InterruptEnable(XGesture_nn *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_IER);
    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_IER, Register | Mask);
}

void XGesture_nn_InterruptDisable(XGesture_nn *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_IER);
    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_IER, Register & (~Mask));
}

void XGesture_nn_InterruptClear(XGesture_nn *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XGesture_nn_WriteReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_ISR, Mask);
}

u32 XGesture_nn_InterruptGetEnabled(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_IER);
}

u32 XGesture_nn_InterruptGetStatus(XGesture_nn *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XGesture_nn_ReadReg(InstancePtr->Ctrl_BaseAddress, XGESTURE_NN_CTRL_ADDR_ISR);
}

