#include "Logger.h"

#include <stdarg.h>
#include <ntstrsafe.h>

void Logger::Log(PCSTR Level, PCSTR Format, ...)
{
#if LoggingEnabled
    char fullFormat[512];
    RtlStringCchPrintfA(fullFormat, sizeof(fullFormat), "[Hypervisor] (%s) -> %s", Level, Format);

    va_list args;
    va_start(args, Format);
    vDbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL, fullFormat, args);
    va_end(args);
#endif
}
