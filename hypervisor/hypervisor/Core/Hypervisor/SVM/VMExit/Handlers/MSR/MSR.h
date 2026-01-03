#pragma once
#include <ntifs.h>

#include "../../../../CPUDef.h"

namespace MSR
{
	void HandleMSR(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext);
}
