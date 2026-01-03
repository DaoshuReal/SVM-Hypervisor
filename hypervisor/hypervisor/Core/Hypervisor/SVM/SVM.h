#pragma once
#include <ntifs.h>

#include "../CPUDef.h"

namespace SVM
{
	EXTERN_C void _sgdt(PVOID descriptor);
	EXTERN_C void NTAPI LaunchVM(PVOID hostRsp);
	EXTERN_C void RunRdmsrPing();

	bool IsMachineSupported();

	UINT16 GetSegmentAccessRights(const UINT16 segmentSelector, const ULONG_PTR gdtBase);
	void SetupVPData(const PVIRTUAL_PROCESSOR_DATA vpData, const PSHARED_VIRTUAL_PROCESSOR_DATA sharedVpData, const PCONTEXT contextRecord);
	bool SetupNPT(const PSHARED_VIRTUAL_PROCESSOR_DATA sharedData);
	void SetupMSRPermissions(const PVOID msrPermissionMap);
	bool VirtualizeProcessor(const PVOID pSharedVPData);
	bool ExecuteOnEachProcessor(bool(*callback)(PVOID), const PVOID context);
	void StartVirtualization(const PVOID context);
}
