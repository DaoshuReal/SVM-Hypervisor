#include "Protection.h"

#include "../../Logger/Logger.h"
#include "../Paging/Paging.h"

#include <ntimage.h>
#include <intrin.h>

namespace Protection
{
    struct PreallocatedPool
    {
        PVOID BlankPage;
        PVOID PdTables[16];
        PVOID PtTables[16 * 512];
        ULONG PdTableCount;
        ULONG PtTableCount;
    };

    static PreallocatedPool* g_Pool = nullptr;

    bool Preallocate()
    {
#pragma warning(disable : 4996)
        g_Pool = (PreallocatedPool*)ExAllocatePoolWithTag(NonPagedPool, sizeof(PreallocatedPool), 'lPrP');
        if (!g_Pool)
        {
            Logger::Log("ERROR", "Preallocate -> Failed to allocate pool structure\n");
            return false;
        }

        RtlZeroMemory(g_Pool, sizeof(PreallocatedPool));

        g_Pool->BlankPage = Paging::AllocateContiguousMemory(PAGE_SIZE);
        if (!g_Pool->BlankPage)
        {
            Logger::Log("ERROR", "Preallocate -> Failed to allocate blank page\n");
            return false;
        }
        RtlZeroMemory(g_Pool->BlankPage, PAGE_SIZE);
        Logger::Log("OK", "Preallocate -> Allocated blank page at 0x%p\n", g_Pool->BlankPage);

        for (ULONG i = 0; i < 16; i++)
        {
            g_Pool->PdTables[i] = Paging::AllocateContiguousMemory(sizeof(PD_ENTRY_2MB) * 512);
            if (!g_Pool->PdTables[i])
            {
                Logger::Log("ERROR", "Preallocate -> Failed to allocate PD table %lu\n", i);
                return false;
            }
            RtlZeroMemory(g_Pool->PdTables[i], sizeof(PD_ENTRY_2MB) * 512);
        }
        Logger::Log("OK", "Preallocate -> Allocated %u PD tables\n", 16);

        for (ULONG i = 0; i < 16 * 512; i++)
        {
            g_Pool->PtTables[i] = Paging::AllocateContiguousMemory(sizeof(PT_ENTRY_4KB) * 512);
            if (!g_Pool->PtTables[i])
            {
                Logger::Log("ERROR", "Preallocate -> Failed to allocate PT table %lu\n", i);
                return false;
            }
            RtlZeroMemory(g_Pool->PtTables[i], sizeof(PT_ENTRY_4KB) * 512);
        }
        Logger::Log("OK", "Preallocate -> Allocated %u PT tables\n", 16 * 512);

        g_Pool->PdTableCount = 0;
        g_Pool->PtTableCount = 0;

        Logger::Log("OK", "Preallocate -> Total preallocated memory: ~%u MB\n", (16 * 512 * 512 * sizeof(PT_ENTRY_4KB) + 16 * 512 * sizeof(PD_ENTRY_2MB) + PAGE_SIZE) / (1024 * 1024));

        return true;
    }

    PVOID GetPreallocatedPdTable()
    {
        if (!g_Pool || g_Pool->PdTableCount >= 16)
            return nullptr;

        PVOID table = g_Pool->PdTables[g_Pool->PdTableCount++];
        Logger::Log("INFO", "GetPreallocatedPdTable -> Using PD table %lu at 0x%p\n", g_Pool->PdTableCount - 1, table);
        return table;
    }

    PVOID GetPreallocatedPtTable()
    {
        if (!g_Pool || g_Pool->PtTableCount >= (16 * 512))
            return nullptr;

        PVOID table = g_Pool->PtTables[g_Pool->PtTableCount++];
        Logger::Log("INFO", "GetPreallocatedPtTable -> Using PT table %lu at 0x%p\n", g_Pool->PtTableCount - 1, table);
        return table;
    }

    bool HideSelf(PVIRTUAL_PROCESSOR_DATA vpData)
    {
        static bool alreadyProtected = false;
        if (alreadyProtected)
            return true;

        alreadyProtected = true;

        PSHARED_VIRTUAL_PROCESSOR_DATA sharedVPData = vpData->HostStackLayout.SharedVpData;

        PVOID imageBase = nullptr;
        ULONG sizeOfImage = 0;

        PUCHAR currentAddress = (PUCHAR)HideSelf;
        currentAddress = (PUCHAR)((ULONG_PTR)currentAddress & ~0xFFF);

        const ULONG_PTR maxScanSize = 0x3200000;
        ULONG_PTR scannedSize = 0;

        Logger::Log("INFO", "HideSelf -> Starting scan for DOS header...\n");

        while (scannedSize < maxScanSize)
        {
            if (!MmIsAddressValid(currentAddress))
            {
                currentAddress -= 0x1000;
                scannedSize += 0x1000;
                continue;
            }

            PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)currentAddress;
            if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000)
            {
                PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(currentAddress + dos->e_lfanew);
                if (nt->Signature == IMAGE_NT_SIGNATURE)
                {
                    imageBase = currentAddress;
                    sizeOfImage = nt->OptionalHeader.SizeOfImage;
                    Logger::Log("INFO", "HideSelf -> Found NT header at 0x%p (size: 0x%lx)\n", imageBase, sizeOfImage);
                    break;
                }
            }

            currentAddress -= 0x1000;
            scannedSize += 0x1000;
        }

        if (!imageBase || !sizeOfImage)
        {
            Logger::Log("ERROR", "HideSelf -> Failed to find DOS header, hypervisor memory will not be hidden\n");
            return false;
        }

        Logger::Log("OK", "HideSelf -> Scanning complete, image base: 0x%p, size: 0x%lx\n", imageBase, sizeOfImage);

        const ULONG64 blankPagePhys = MmGetPhysicalAddress(g_Pool->BlankPage).QuadPart;
        Logger::Log("INFO", "HideSelf -> Blank page allocated at 0x%p (phys 0x%llx)\n", g_Pool->BlankPage, blankPagePhys);

        ULONG64 blankPFN = blankPagePhys >> PAGE_SHIFT;
        UNREFERENCED_PARAMETER(blankPFN);

        const ULONG64 imageBasePhys = (ULONG64)MmGetPhysicalAddress(imageBase).QuadPart - PAGE_SIZE;
        const ULONG64 imageEndPhys = imageBasePhys + sizeOfImage + (PAGE_SIZE * 2);

        bool found = false;
        for (ULONG64 pml4Index = 0; pml4Index < 512; pml4Index++)
        {
            for (ULONG64 pdpIndex = 0; pdpIndex < 512; pdpIndex++)
            {
                const ULONG64 mappingBase = (pml4Index * 512ULL + pdpIndex) * PAGE_SIZE_1GB;
                const ULONG64 mappingEnd = mappingBase + PAGE_SIZE_1GB;
                if (imageBasePhys < mappingEnd && imageEndPhys > mappingBase)
                {
                    PD_ENTRY_2MB* newPdTable = reinterpret_cast<PD_ENTRY_2MB*>(GetPreallocatedPdTable());
                    for (ULONG64 pdIndex = 0; pdIndex < 512; pdIndex++)
                    {
                        const ULONG64 pdMappingBase = mappingBase + pdIndex * PAGE_SIZE_2MB;
                        const ULONG64 pdMappingEnd = pdMappingBase + PAGE_SIZE_2MB;
                        if (imageBasePhys < pdMappingEnd && imageEndPhys > pdMappingBase)
                        {
                            PT_ENTRY_4KB* newPtTable = reinterpret_cast<PT_ENTRY_4KB*>(GetPreallocatedPtTable());
                            for (ULONG64 ptIndex = 0; ptIndex < 512; ptIndex++)
                            {
                                const ULONG64 pageMappingBase = pdMappingBase + ptIndex * PAGE_SIZE_4KB;
                                newPtTable[ptIndex].Present = 1;
                                newPtTable[ptIndex].Write = 1;
                                newPtTable[ptIndex].Supervisor = 1;

                                if (pageMappingBase >= imageBasePhys && pageMappingBase < imageEndPhys)
                                {
                                    newPtTable[ptIndex].PageFrameNumber = blankPagePhys >> PAGE_SHIFT;
                                    found = true;
                                }
                                else
                                    newPtTable[ptIndex].PageFrameNumber = pageMappingBase >> PAGE_SHIFT;
                            }

                            PDE_4KB* newPdTableNarrow = reinterpret_cast<PDE_4KB*>(newPdTable);
                            newPdTableNarrow[pdIndex].Present = 1;
                            newPdTableNarrow[pdIndex].Write = 1;
                            newPdTableNarrow[pdIndex].Supervisor = 1;
                            newPdTableNarrow[pdIndex].LargePage = 0;

                            const ULONG64 newPtTablePa = MmGetPhysicalAddress(newPtTable).QuadPart;
                            newPdTableNarrow[pdIndex].PageFrameNumber = newPtTablePa >> PAGE_SHIFT;
                        }
                        else
                        {
                            newPdTable[pdIndex].Present = 1;
                            newPdTable[pdIndex].Write = 1;
                            newPdTable[pdIndex].Supervisor = 1;
                            newPdTable[pdIndex].LargePage = 1;
                            newPdTable[pdIndex].PageFrameNumber = pdMappingBase >> PD_PAGE_SHIFT;
                        }
                    }

                    const ULONG64 newPdTablePa = MmGetPhysicalAddress(newPdTable).QuadPart;

                    PDPTE_2MB newEntry;
                    newEntry.AsUInt = sharedVPData->PdpEntries[pml4Index][pdpIndex].AsUInt;
                    newEntry.LargePage = 0;
                    newEntry.PageFrameNumber = newPdTablePa >> PAGE_SHIFT;

                    InterlockedExchange64(reinterpret_cast<volatile LONGLONG*>(&sharedVPData->PdpEntries[pml4Index][pdpIndex].AsUInt), static_cast<LONGLONG>(newEntry.AsUInt));
                }
            }
        }

        if (found)
        {
            Logger::Log("OK", "HideSelf -> Hypervisor memory successfully hidden\n");
            return true;
        }

        Logger::Log("WARN", "HideSelf -> No pages replaced, hypervisor memory not hidden\n");
        return false;
    }
}
