#pragma once
#include <Windows.h>

namespace Data
{
	constexpr ULONG64 PRESENT = 0xBEEF;
	constexpr ULONG64 COMMUNICATION_KEY = 0xBEEF1;

	enum CommandId
	{
		ProtectHypervisor,
		Ping,
		FlushTlb
	};

	enum ErrorCodes
	{
		Success,
		Failed
	};
}
