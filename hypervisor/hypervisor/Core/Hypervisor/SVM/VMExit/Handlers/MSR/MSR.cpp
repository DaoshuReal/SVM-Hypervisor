#include "MSR.h"

#include "../../Exceptions/Exceptions.h"
#include "../../../../../Config.h"
#include "../../../../../../Logger/Logger.h"

#include <intrin.h>

namespace MSR
{
	void HandleMSR(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext)
	{
		const UINT32 msr = guestContext->VpRegs->Rcx & MAXUINT32;
		const BOOLEAN writeAccess = (vpData->GuestVmcb.ControlArea.ExitInfo1 != 0);

#if !NESTED_VIRTUALIZATION
        bool isValidMsr = (msr <= 0x00001FFF) || (msr >= 0xC0000000 && msr <= 0xC0001FFF);
        if (!isValidMsr)
        {
            Exceptions::InjectGeneralProtectionException(vpData);
            return;
        }
#endif

		ULARGE_INTEGER value;
		if (msr == IA32_MSR_EFER)
		{
			if (writeAccess)
			{
				value.LowPart = guestContext->VpRegs->Rax & MAXUINT32;
				value.HighPart = guestContext->VpRegs->Rdx & MAXUINT32;
				value.QuadPart |= EFER_SVME;

				vpData->GuestVmcb.StateSaveArea.Efer = value.QuadPart;
			}
			else
			{
				value.QuadPart = __readmsr(msr);
				value.QuadPart &= ~EFER_SVME;
				guestContext->VpRegs->Rax = value.LowPart;
				guestContext->VpRegs->Rdx = value.HighPart;
			}
		}
		else
		{
			if (writeAccess)
			{
				value.LowPart = guestContext->VpRegs->Rax & MAXUINT32;
				value.HighPart = guestContext->VpRegs->Rdx & MAXUINT32;
				__writemsr(msr, value.QuadPart);
			}
			else
			{
				value.QuadPart = __readmsr(msr);
				guestContext->VpRegs->Rax = value.LowPart;
				guestContext->VpRegs->Rdx = value.HighPart;
			}
		}
	}
}
