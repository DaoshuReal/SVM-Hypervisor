#pragma once
#include <ntifs.h>

#include "PageDef.h"
#include "../Hypervisor/CPUDef.h"

namespace Paging
{
	ULONG64 PhysicalToVirtual(const ULONG64 physicalAddress);
	PTE* GetPte(const ULONG64 virtualAddress);
	PVOID AllocateContiguousMemory(const SIZE_T size);
}
