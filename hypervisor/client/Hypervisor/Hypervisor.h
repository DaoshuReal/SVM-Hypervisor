#pragma once
#include <Windows.h>

namespace Hv
{
	ULONG64 CallHypervisor(ULONG64 arg1 = 0, ULONG64 arg2 = 0, ULONG64 arg3 = 0, ULONG64 arg4 = 0);

	bool HideDriver();
	bool IsPresent();
	bool FlushTlbSingleCore();
}
