#pragma once
#include <ntifs.h>

#include "../../CPUDef.h"

namespace VMExit
{
	EXTERN_C bool HandleVMExit(PVIRTUAL_PROCESSOR_DATA vpData, PGUEST_REGISTERS guestRegisters);
}
