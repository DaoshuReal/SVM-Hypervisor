#pragma once
#include <ntifs.h>

#include "../../../CPUDef.h"

namespace Exceptions
{
	void InjectUndefinedOpcodeException(PVIRTUAL_PROCESSOR_DATA vpData);
	void InjectGeneralProtectionException(PVIRTUAL_PROCESSOR_DATA vpData);
}
