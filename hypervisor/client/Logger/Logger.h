#pragma once

#include <string>

class Logger {
public:
    enum class Level {
        OK,
        ERR,
        WARNING
    };

    static void Init();
    static void log(const std::string& message, Level level);
};
