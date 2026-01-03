#include "Exceptions.h"

namespace Exceptions
{
	void InjectUndefinedOpcodeException(PVIRTUAL_PROCESSOR_DATA vpData)
	{
        EVENTINJ event;
        event.AsUInt64 = 0;
        event.Fields.Vector = EXCEPTION_VECTOR_UNDEFINED_OPCODE;
        event.Fields.Type = INTERRUPT_TYPE_HARDWARE_EXCEPTION;
        event.Fields.ErrorCodeValid = 0;
        event.Fields.Valid = 1;
        vpData->GuestVmcb.ControlArea.EventInj = event.AsUInt64;
	}

    void InjectGeneralProtectionException(PVIRTUAL_PROCESSOR_DATA vpData)
    {
        EVENTINJ event;
        event.AsUInt64 = 0;
        event.Fields.Vector = EXCEPTION_VECTOR_GENERAL_PROTECTION_FAULT;
        event.Fields.Type = INTERRUPT_TYPE_HARDWARE_EXCEPTION;
        event.Fields.ErrorCodeValid = 1;
        event.Fields.Valid = 1;
        vpData->GuestVmcb.ControlArea.EventInj = event.AsUInt64;
    }
}
