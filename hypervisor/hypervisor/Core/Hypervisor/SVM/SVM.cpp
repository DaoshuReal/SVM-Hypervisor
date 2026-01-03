#include "SVM.h"

#include "../../Paging/Paging.h"
#include "../../../Logger/Logger.h"
#include "../../Config.h"
#include "../../Protection/Protection.h"

#include <intrin.h>

namespace SVM
{
    typedef VOID(*VIRT_COMPLETION_ROUTINE)(PVIRTUAL_PROCESSOR_DATA vpData);
    static volatile LONG virtualizedProcessorNum = 0;
    static volatile VIRT_COMPLETION_ROUTINE virtualizationCompletionRoutine = nullptr;

    bool IsMachineSupported()
    {
        int registers[4];

        __cpuid(registers, 0);
        if (registers[1] != 'htuA' ||
            registers[3] != 'itne' ||
            registers[2] != 'DMAc')
            return false;

        __cpuid(registers, 0x80000001);
        if (!(registers[2] & (1 << 2)))
            return false;

        __cpuidex(registers, 0x8000000A, 0);
        if (!(registers[3] & (1 << 3)))
            return false;

        const ULONG64 vmcr = __readmsr(0xC0010114);
        if (vmcr & (1ULL << 4))
            return false;

        return true;
    }

    UINT16 GetSegmentAccessRights(const UINT16 segmentSelector, const ULONG_PTR gdtBase)
    {
        const PSEGMENT_DESCRIPTOR descriptor = reinterpret_cast<PSEGMENT_DESCRIPTOR>(gdtBase + (segmentSelector & ~RPL_MASK));

        SEGMENT_ATTRIBUTE attribute;
        attribute.Fields.Type = descriptor->Fields.Type;
        attribute.Fields.System = descriptor->Fields.System;
        attribute.Fields.Dpl = descriptor->Fields.Dpl;
        attribute.Fields.Present = descriptor->Fields.Present;
        attribute.Fields.Avl = descriptor->Fields.Avl;
        attribute.Fields.LongMode = descriptor->Fields.LongMode;
        attribute.Fields.DefaultBit = descriptor->Fields.DefaultBit;
        attribute.Fields.Granularity = descriptor->Fields.Granularity;
        attribute.Fields.Reserved1 = 0;

        return attribute.AsUInt16;
    }

    void SetupVPData(const PVIRTUAL_PROCESSOR_DATA vpData, const PSHARED_VIRTUAL_PROCESSOR_DATA sharedVpData, const PCONTEXT contextRecord)
    {
        const ULONG processorIndex = KeGetCurrentProcessorNumber();
        vpData->HostStackLayout.ProcessorIndex = processorIndex;

        DESCRIPTOR_TABLE_REGISTER gdtr, idtr;
        _sgdt(&gdtr);
        __sidt(&idtr);

        const PHYSICAL_ADDRESS guestVmcbPa = MmGetPhysicalAddress(&vpData->GuestVmcb);
        const PHYSICAL_ADDRESS hostVmcbPa = MmGetPhysicalAddress(&vpData->HostVmcb);
        const PHYSICAL_ADDRESS hostStateAreaPa = MmGetPhysicalAddress(&vpData->HostStateArea);

        vpData->GuestVmcb.ControlArea.InterceptMisc2 |= SVM_INTERCEPT_MISC2_VMRUN;
        vpData->GuestVmcb.ControlArea.InterceptMisc2 |= SVM_INTERCEPT_MISC2_VMCALL;

#if INTERCEPT_MSR
        const PHYSICAL_ADDRESS msrpmPa = MmGetPhysicalAddress(sharedVpData->MsrPermissionsMap);
        vpData->GuestVmcb.ControlArea.InterceptMisc1 |= SVM_INTERCEPT_MISC1_MSR_PROT;
        vpData->GuestVmcb.ControlArea.MsrpmBasePa = msrpmPa.QuadPart;
#endif

#if NESTED_PAGING
        const PHYSICAL_ADDRESS pml4BasePa = MmGetPhysicalAddress(sharedVpData->Pml4Entries);
        vpData->GuestVmcb.ControlArea.NpEnable |= SVM_NP_ENABLE_NP_ENABLE;
        vpData->GuestVmcb.ControlArea.NCr3 = pml4BasePa.QuadPart;
#endif

        vpData->GuestVmcb.ControlArea.GuestAsid = 1;

        vpData->GuestVmcb.StateSaveArea.GdtrBase = gdtr.Base;
        vpData->GuestVmcb.StateSaveArea.GdtrLimit = gdtr.Limit;
        vpData->GuestVmcb.StateSaveArea.IdtrBase = idtr.Base;
        vpData->GuestVmcb.StateSaveArea.IdtrLimit = idtr.Limit;

        vpData->GuestVmcb.StateSaveArea.CsLimit = GetSegmentLimit(contextRecord->SegCs);
        vpData->GuestVmcb.StateSaveArea.DsLimit = GetSegmentLimit(contextRecord->SegDs);
        vpData->GuestVmcb.StateSaveArea.EsLimit = GetSegmentLimit(contextRecord->SegEs);
        vpData->GuestVmcb.StateSaveArea.SsLimit = GetSegmentLimit(contextRecord->SegSs);
        vpData->GuestVmcb.StateSaveArea.CsSelector = contextRecord->SegCs;
        vpData->GuestVmcb.StateSaveArea.DsSelector = contextRecord->SegDs;
        vpData->GuestVmcb.StateSaveArea.EsSelector = contextRecord->SegEs;
        vpData->GuestVmcb.StateSaveArea.SsSelector = contextRecord->SegSs;
        vpData->GuestVmcb.StateSaveArea.CsAttrib = GetSegmentAccessRights(contextRecord->SegCs, gdtr.Base);
        vpData->GuestVmcb.StateSaveArea.DsAttrib = GetSegmentAccessRights(contextRecord->SegDs, gdtr.Base);
        vpData->GuestVmcb.StateSaveArea.EsAttrib = GetSegmentAccessRights(contextRecord->SegEs, gdtr.Base);
        vpData->GuestVmcb.StateSaveArea.SsAttrib = GetSegmentAccessRights(contextRecord->SegSs, gdtr.Base);

        vpData->GuestVmcb.StateSaveArea.Efer = __readmsr(IA32_MSR_EFER);
        vpData->GuestVmcb.StateSaveArea.Cr0 = __readcr0();
        vpData->GuestVmcb.StateSaveArea.Cr2 = __readcr2();
        vpData->GuestVmcb.StateSaveArea.Cr3 = __readcr3();
        vpData->GuestVmcb.StateSaveArea.Cr4 = __readcr4();
        vpData->GuestVmcb.StateSaveArea.Rflags = contextRecord->EFlags;
        vpData->GuestVmcb.StateSaveArea.Rsp = contextRecord->Rsp;
        vpData->GuestVmcb.StateSaveArea.Rip = contextRecord->Rip;
        vpData->GuestVmcb.StateSaveArea.GPat = __readmsr(IA32_MSR_PAT);

        __svm_vmsave(guestVmcbPa.QuadPart);

        vpData->HostStackLayout.Reserved1 = MAXUINT64;
        vpData->HostStackLayout.SharedVpData = sharedVpData;
        vpData->HostStackLayout.Self = vpData;
        vpData->HostStackLayout.HostVmcbPa = hostVmcbPa.QuadPart;
        vpData->HostStackLayout.GuestVmcbPa = guestVmcbPa.QuadPart;

        __writemsr(SVM_MSR_VM_HSAVE_PA, hostStateAreaPa.QuadPart);

        __svm_vmsave(hostVmcbPa.QuadPart);
    }

    bool SetupNPT(const PSHARED_VIRTUAL_PROCESSOR_DATA sharedData)
    {
        PVOID pml4eAllocation = Paging::AllocateContiguousMemory(sizeof(PML4E_64) * 512);
        if (!pml4eAllocation)
            return false;

        PVOID pdAllocation = Paging::AllocateContiguousMemory(sizeof(PDPTE_1GB) * 512 * 512);
        if (!pdAllocation)
            return false;

        sharedData->Pml4Entries = static_cast<PML4E_64*>(pml4eAllocation);
        sharedData->PdpEntries = static_cast<PDPTE_1GB(*)[512]>(pdAllocation);

        for (ULONG64 pml4Index = 0; pml4Index < 512; pml4Index++)
        {
            const ULONG64 pdpBasePa = MmGetPhysicalAddress(&sharedData->PdpEntries[pml4Index]).QuadPart;
            sharedData->Pml4Entries[pml4Index].Present = 1;
            sharedData->Pml4Entries[pml4Index].Write = 1;
            sharedData->Pml4Entries[pml4Index].Supervisor = 1;
            sharedData->Pml4Entries[pml4Index].PageFrameNumber = pdpBasePa >> PAGE_SHIFT;

            for (ULONG64 pdpIndex = 0; pdpIndex < 512; pdpIndex++)
            {
                const ULONG64 translationPa = (pml4Index * 512ULL + pdpIndex);
                sharedData->PdpEntries[pml4Index][pdpIndex].Present = 1;
                sharedData->PdpEntries[pml4Index][pdpIndex].Write = 1;
                sharedData->PdpEntries[pml4Index][pdpIndex].Supervisor = 1;
                sharedData->PdpEntries[pml4Index][pdpIndex].LargePage = 1;
                sharedData->PdpEntries[pml4Index][pdpIndex].PageFrameNumber = translationPa;
            }
        }

        Logger::Log("OK", "SetupNPT -> Initial NPT structure created (identity mapped)\n");

        return true;
    }

    void SetupMSRPermissions(const PVOID msrPermissionMap)
    {
        static const UINT32 BITS_PER_MSR = 2;
        static const UINT32 SECOND_MSR_RANGE_BASE = 0xc0000000;
        static const UINT32 SECOND_MSRPM_OFFSET = 0x800 * CHAR_BIT;

        RTL_BITMAP bitmapHeader;
        RtlInitializeBitMap(&bitmapHeader, static_cast<PULONG>(msrPermissionMap), SVM_MSR_PERMISSIONS_MAP_SIZE * CHAR_BIT);
        RtlClearAllBits(&bitmapHeader);

        const ULONG offsetFrom2ndBase = (IA32_MSR_EFER - SECOND_MSR_RANGE_BASE) * BITS_PER_MSR;
        const ULONG offset = SECOND_MSRPM_OFFSET + offsetFrom2ndBase;

        RtlSetBits(&bitmapHeader, offset + 1, 1);
    }

    bool VirtualizeProcessor(const PVOID pSharedVPData)
    {
        const ULONG cpuId = KeGetCurrentProcessorNumber();

        if (!pSharedVPData)
        {
            Logger::Log("ERROR", "[CPU %lu] VirtualizeProcessor -> Context Is Null!\n", cpuId);
            return false;
        }

        const PVOID contextAllocation = Paging::AllocateContiguousMemory(sizeof(CONTEXT));
        if (!contextAllocation)
        {
            Logger::Log("ERROR", "[CPU %lu] VirtualizeProcessor -> Failed To Allocate Context Record\n", cpuId);
            return false;
        }

        Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Allocated Context Record\n", cpuId);

        const PVOID vpDataAllocation = Paging::AllocateContiguousMemory(sizeof(VIRTUAL_PROCESSOR_DATA));
        if (!vpDataAllocation)
        {
            Logger::Log("ERROR", "[CPU %lu] VirtualizeProcessor -> Failed To Allocate VP Data\n", cpuId);
            return false;
        }

        Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Allocated VP Data\n", cpuId);

        const PSHARED_VIRTUAL_PROCESSOR_DATA sharedVpData = static_cast<PSHARED_VIRTUAL_PROCESSOR_DATA>(pSharedVPData);
        const PCONTEXT contextRecord = static_cast<PCONTEXT>(contextAllocation);
        const PVIRTUAL_PROCESSOR_DATA vpData = static_cast<PVIRTUAL_PROCESSOR_DATA>(vpDataAllocation);

        RtlCaptureContext(contextRecord);

        if (contextRecord->Rax == MAXUINT64)
        {
            Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Successfully Virtualized\n", cpuId);
            LONG count = InterlockedIncrement((volatile LONG*)&virtualizedProcessorNum);

            ULONG processorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
            if (count >= (LONG)processorCount)
            {
                VIRT_COMPLETION_ROUTINE routine = (VIRT_COMPLETION_ROUTINE)InterlockedExchangePointer((PVOID volatile*)&virtualizationCompletionRoutine, NULL);

                if (routine)
                    routine(vpData);
            }

            return true;
        }

        Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Captured Current Context\n", cpuId);

        __writemsr(IA32_MSR_EFER, __readmsr(IA32_MSR_EFER) | EFER_SVME);
        Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Enabled SVM (EFER.SVME)\n", cpuId);

        SetupVPData(vpData, sharedVpData, contextRecord);
        Logger::Log("OK", "[CPU %lu] VirtualizeProcessor -> Initialized VP State\n", cpuId);

        contextRecord->Rax = MAXUINT64;

        LaunchVM(&vpData->HostStackLayout.GuestVmcbPa);

        Logger::Log("ERROR", "[CPU %lu] VirtualizeProcessor -> VM Unexpectedly Quit\n", cpuId); // this should not happen
        return false;
    }

    bool ExecuteOnEachProcessor(bool(*callback)(PVOID), const PVOID context)
    {
        const ULONG numOfProcessors = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);

        for (ULONG i = 0; i < numOfProcessors; i++)
        {
            PROCESSOR_NUMBER processorNumber;
            const NTSTATUS status = KeGetProcessorNumberFromIndex(i, &processorNumber);
            if (!NT_SUCCESS(status))
                return false;

            GROUP_AFFINITY affinity;
            affinity.Group = processorNumber.Group;
            affinity.Mask = 1ULL << processorNumber.Number;
            affinity.Reserved[0] = affinity.Reserved[1] = affinity.Reserved[2] = 0;

            GROUP_AFFINITY oldAffinity;
            KeSetSystemGroupAffinityThread(&affinity, &oldAffinity);

            Logger::Log("OK", "ExecuteOnEachProcessor -> Executing Callback On CPU %u (Group %u)\n", processorNumber.Number, processorNumber.Group);
            const bool success = callback(context);

            KeRevertToUserGroupAffinityThread(&oldAffinity);

            if (!success)
            {
                Logger::Log("ERROR", "ExecuteOnEachProcessor -> Callback Failed On CPU %u (Group %u)\n", processorNumber.Number, processorNumber.Group);
                return false;
            }
        }

        return true;
    }

    VOID VirtualizationComplete(PVIRTUAL_PROCESSOR_DATA vpData)
    {
        UNREFERENCED_PARAMETER(vpData);
        ULONG processorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
        Logger::Log("OK", "VirtualizationComplete -> Successfully Virtualized %u CPUs\n", processorCount);
    }

    void StartVirtualization(PVOID)
    {
        const PVOID VPAllocation = Paging::AllocateContiguousMemory(sizeof(SHARED_VIRTUAL_PROCESSOR_DATA));
        if (!VPAllocation)
        {
            Logger::Log("ERROR", "StartVirtualization -> Failed To Allocate Shared VP Data\n");
            return;
        }

        Logger::Log("OK", "StartVirtualization -> Allocated Shared VP Data\n");

        const PSHARED_VIRTUAL_PROCESSOR_DATA sharedVPData = static_cast<PSHARED_VIRTUAL_PROCESSOR_DATA>(VPAllocation);

#if NESTED_PAGING
        if (!SetupNPT(sharedVPData))
        {
            Logger::Log("ERROR", "StartVirtualization -> Failed To Allocate NPT Entries\n");
            return;
        }
#endif

#if INTERCEPT_MSR
        sharedVPData->MsrPermissionsMap = Paging::AllocateContiguousMemory(SVM_MSR_PERMISSIONS_MAP_SIZE);
        if (!sharedVPData->MsrPermissionsMap)
        {
            Logger::Log("ERROR", "StartVirtualization -> Failed To Allocate MSR Permission Map\n");
            return;
        }

        Logger::Log("OK", "StartVirtualization -> Allocated MSR Permission Map\n");

        SetupMSRPermissions(sharedVPData->MsrPermissionsMap);
#endif

        virtualizedProcessorNum = 0;
        virtualizationCompletionRoutine = VirtualizationComplete;

        if (!ExecuteOnEachProcessor(VirtualizeProcessor, sharedVPData))
            return;
    }
}
