#pragma once
#include <ntifs.h>

#define LoggingEnabled true

class Logger
{
public:
	static void Log(PCSTR Level, PCSTR Format, ...);
};
