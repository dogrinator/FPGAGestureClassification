// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2026.1 (64-bit)
// Tool Version Limit: 2026.06
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2026 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef __linux__

#include "xstatus.h"
#ifdef SDT
#include "xparameters.h"
#endif
#include "xgesture_nn.h"

extern XGesture_nn_Config XGesture_nn_ConfigTable[];

#ifdef SDT
XGesture_nn_Config *XGesture_nn_LookupConfig(UINTPTR BaseAddress) {
	XGesture_nn_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XGesture_nn_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XGesture_nn_ConfigTable[Index].Ctrl_BaseAddress == BaseAddress) {
			ConfigPtr = &XGesture_nn_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XGesture_nn_Initialize(XGesture_nn *InstancePtr, UINTPTR BaseAddress) {
	XGesture_nn_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XGesture_nn_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XGesture_nn_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XGesture_nn_Config *XGesture_nn_LookupConfig(u16 DeviceId) {
	XGesture_nn_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XGESTURE_NN_NUM_INSTANCES; Index++) {
		if (XGesture_nn_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XGesture_nn_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XGesture_nn_Initialize(XGesture_nn *InstancePtr, u16 DeviceId) {
	XGesture_nn_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XGesture_nn_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XGesture_nn_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

