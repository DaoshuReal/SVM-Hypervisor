#include <ntifs.h>

#include "Core/Protection/Protection.h"
#include "Core/Hypervisor/SVM/SVM.h"
#include "Core/Config.h"

#include "Logger/Logger.h"

NTSTATUS DriverEntry()
{
	Logger::Log("OK", "DriverEntry -> Called At: 0x%p\n", &DriverEntry);

	if (!SVM::IsMachineSupported())
	{
		Logger::Log("ERROR", "Machine Is Not Supported\n");
		return STATUS_UNSUCCESSFUL;
	}

#if NESTED_PAGING
	if (!Protection::Preallocate())
	{
		Logger::Log("ERROR", "Failed To Preallocate Hypervisor Pages\n");
		return STATUS_UNSUCCESSFUL;
	}
#endif

	HANDLE threadHandle;
	NTSTATUS status = PsCreateSystemThread(&threadHandle, THREAD_ALL_ACCESS, nullptr, nullptr, nullptr, SVM::StartVirtualization, nullptr);
	if (!NT_SUCCESS(status))
		return status;

	return STATUS_SUCCESS;
}
