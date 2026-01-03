#pragma once
#include <ntifs.h>

#include "../../../../CPUDef.h"

namespace VMCall
{
	void HandleVMCall(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext);
}
