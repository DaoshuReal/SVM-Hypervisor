#include "Hypervisor.h"

#include "../Logger/Logger.h"
#include "Data.h"

inline PVOID Shellcode = nullptr;

namespace Hv
{
	ULONG64 CallHypervisor(ULONG64 arg1, ULONG64 arg2, ULONG64 arg3, ULONG64 arg4)
	{
		if (!Shellcode)
		{
			const BYTE code[] = { 0x0F, 0x01, 0xD9, 0xC3 }; //vmmcall, ret

			Shellcode = VirtualAlloc(nullptr, sizeof(code), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
			if (!Shellcode)
				return 0;

			memcpy(Shellcode, code, sizeof(code));
		}

		typedef ULONG64(__stdcall* CallFunc)(ULONG64 arg1, ULONG64 arg2, ULONG64 arg3, ULONG64 arg4);
		const CallFunc vmFunc = static_cast<CallFunc>(Shellcode);

		ULONG64 output;
		__try
		{
			output = vmFunc(arg1, arg2, arg3, arg4);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			output = 0xDEAD;
		}

		return output;
	}

	bool HideDriver()
	{
		const ULONG64 output = CallHypervisor(Data::COMMUNICATION_KEY, Data::CommandId::ProtectHypervisor);
		return output == Data::ErrorCodes::Success;
	}

	bool IsPresent()
	{
		const ULONG64 output = CallHypervisor(Data::COMMUNICATION_KEY, Data::CommandId::Ping);
		return output == Data::PRESENT;
	}

	bool FlushTlbSingleCore()
	{
		const ULONG64 output = CallHypervisor(Data::COMMUNICATION_KEY, Data::CommandId::FlushTlb);
		return output == Data::ErrorCodes::Success;
	}
}
