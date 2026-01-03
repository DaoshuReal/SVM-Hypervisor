#include "VMCall.h"

#include "../../../../../Protection/Protection.h"
#include "../../../../../../Logger/Logger.h"
#include "../../Exceptions/Exceptions.h"
#include "../../../SVM.h"
#include "../../../../../Config.h"

#include "Data.h"

namespace VMCall
{
	void HandleProtectHypervisor(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext)
	{
#if NESTED_PAGING
		if (Protection::HideSelf(vpData))
		{
			guestContext->VpRegs->Rax = Data::ErrorCodes::Success;
			return;
		}
#endif

		guestContext->VpRegs->Rax = Data::ErrorCodes::Failed;
	}

	void HandleFlushTlb(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext)
	{
		vpData->GuestVmcb.ControlArea.VmcbClean &= 0xFFFFFFEF;
		vpData->GuestVmcb.ControlArea.TlbControl = 2;

		guestContext->VpRegs->Rax = Data::ErrorCodes::Success;
	}

	void HandleVMCall(const PVIRTUAL_PROCESSOR_DATA vpData, const PGUEST_CONTEXT guestContext)
	{
		const ULONG64 Key = guestContext->VpRegs->Rcx;
		if (Key == Data::COMMUNICATION_KEY)
		{
			const ULONG64 command = guestContext->VpRegs->Rdx;
			switch (command)
			{
			case Data::CommandId::Ping:
				guestContext->VpRegs->Rax = Data::PRESENT;
				break;

			case Data::CommandId::ProtectHypervisor:
				HandleProtectHypervisor(vpData, guestContext);
				break;

			case Data::CommandId::FlushTlb:
				HandleFlushTlb(vpData, guestContext);
				break;

			default:
				guestContext->VpRegs->Rax = 0xFFFF;
				break;
			}
		}
		else
		{
			Exceptions::InjectGeneralProtectionException(vpData);
			return;
		}
	}
}
