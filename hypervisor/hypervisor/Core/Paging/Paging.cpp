#include "Paging.h"

#include "../../Logger/Logger.h"

#include <intrin.h>

#pragma warning(disable : 4702)

namespace Paging
{
	ULONG64 PhysicalToVirtual(const ULONG64 physicalAddress)
	{
		PHYSICAL_ADDRESS currentPhysicalAddress;
		currentPhysicalAddress.QuadPart = physicalAddress;
		return reinterpret_cast<ULONG64>(MmGetVirtualForPhysical(currentPhysicalAddress));
	}

	PTE* GetPte(const ULONG64 virtualAddress)
	{
		VIRTUAL_ADDRESS currentVirtualAddress;
		currentVirtualAddress.Value = virtualAddress;

		PTE_CR3 cr3;
		cr3.Value = __readcr3();

		PML4E* pml4 = reinterpret_cast<PML4E*>(PhysicalToVirtual(PFN_TO_PAGE(cr3.Pml4)));
		const PML4E* pml4e = (pml4 + currentVirtualAddress.Pml4Index);
		if (!pml4e->Present)
			return nullptr;

		PDPTE* pdpt = reinterpret_cast<PDPTE*>(PhysicalToVirtual(PFN_TO_PAGE(pml4e->Pdpt)));
		const PDPTE* pdpte = (pdpt + currentVirtualAddress.PdptIndex);
		if (!pdpte->Present)
			return nullptr;

		//1GB page
		if (pdpte->PageSize)
			return nullptr;

		PDE* pd = reinterpret_cast<PDE*>(PhysicalToVirtual(PFN_TO_PAGE(pdpte->Pd)));
		const PDE* pde = (pd + currentVirtualAddress.PdIndex);
		if (!pde->Present)
			return nullptr;

		//2MB page
		if (pde->PageSize)
			return nullptr;

		PTE* pt = reinterpret_cast<PTE*>(PhysicalToVirtual(PFN_TO_PAGE(pde->Pt)));
		PTE* pte = (pt + currentVirtualAddress.PtIndex);
		if (!pte->Present)
			return nullptr;

		return pte;
	}

	PVOID AllocateContiguousMemory(const SIZE_T size)
	{
		PHYSICAL_ADDRESS boundary, lowest, highest;
		boundary.QuadPart = lowest.QuadPart = 0;
		highest.QuadPart = MAXULONG64;

		const PVOID allocated = MmAllocateContiguousMemorySpecifyCacheNode(size, lowest, highest, boundary, MmNonCached, MM_ANY_NODE_OK);

		if (allocated)
			memset(allocated, 0, size);

		return allocated;
	}
}
