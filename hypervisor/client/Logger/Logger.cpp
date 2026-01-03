#include "Logger.h"

#include <iostream>
#include <windows.h>

void Logger::Init()
{
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}

void Logger::log(const std::string& message, Level level) {
    static bool ansiEnabled = false;
    if (!ansiEnabled) {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD dwMode = 0;
        GetConsoleMode(hOut, &dwMode);
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
        ansiEnabled = true;
    }

    switch (level) {
    case Level::OK:
        std::cout << "[\033[32mOK\033[0m] " << message << std::endl;
        break;
    case Level::ERR:
        std::cout << "[\033[31mERROR\033[0m] " << message << std::endl;
        break;
    case Level::WARNING:
        std::cout << "[\033[33mWARNING\033[0m] " << message << std::endl;
        break;
    }
}
