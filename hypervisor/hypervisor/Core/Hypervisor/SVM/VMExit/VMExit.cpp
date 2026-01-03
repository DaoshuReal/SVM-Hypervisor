#include "VMExit.h"

#include "../../../Utilities/Utilities.h"
#include "Exceptions/Exceptions.h"
#include "../../../../Logger/Logger.h"
#include "Handlers/Handlers.h"
#include "../../../Protection/Protection.h"

#include <intrin.h>

namespace VMExit
{
    bool HandleVMExit(PVIRTUAL_PROCESSOR_DATA vpData, PGUEST_REGISTERS guestRegisters)
    {
        GUEST_CONTEXT guestContext;
        guestContext.ExitVm = FALSE;
        guestContext.VpRegs = guestRegisters;

        __svm_vmload(vpData->HostStackLayout.HostVmcbPa);

        guestRegisters->Rax = vpData->GuestVmcb.StateSaveArea.Rax;

        vpData->HostStackLayout.TrapFrame.Rsp = vpData->GuestVmcb.StateSaveArea.Rsp;
        vpData->HostStackLayout.TrapFrame.Rip = vpData->GuestVmcb.ControlArea.NRip;

        switch (vpData->GuestVmcb.ControlArea.ExitCode)
        {
        case VMEXIT_VMMCALL:
            VMCall::HandleVMCall(vpData, &guestContext);
            break;

        case VMEXIT_MSR:
            MSR::HandleMSR(vpData, &guestContext);
            break;

        default:
            break;
        }

        vpData->GuestVmcb.StateSaveArea.Rax = guestContext.VpRegs->Rax;
        vpData->GuestVmcb.StateSaveArea.Rip = vpData->GuestVmcb.ControlArea.NRip;
        return false;
    }
}
