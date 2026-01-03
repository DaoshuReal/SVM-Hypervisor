#pragma once
#include <ntifs.h>

#include "../Hypervisor/CPUDef.h"

namespace Protection
{
	bool Preallocate();
	bool HideSelf(PVIRTUAL_PROCESSOR_DATA vpData);
}
