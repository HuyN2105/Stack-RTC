//
// Created by HuyN on 12/7/2026.
//

#pragma once

#ifndef STACK_RTC_LOGGER_H
#define STACK_RTC_LOGGER_H

#include <iostream>
#include <string>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <mutex>
#include <utility>

namespace logger {

    inline bool debugEnabled = true;
    inline bool colorEnabled = true;
    inline std::mutex logMutex;

    namespace color {
        constexpr const char* reset  = "\033[0m";
        constexpr const char* green  = "\033[32m";
        constexpr const char* blue   = "\033[34m";
        constexpr const char* yellow = "\033[33m";
        constexpr const char* red    = "\033[31m";
        constexpr const char* cyan   = "\033[36m";
    }

    inline std::string timestamp() {
        auto now = std::chrono::system_clock::now();
        std::time_t time = std::chrono::system_clock::to_time_t(now);

        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &time);
#else
        localtime_r(&time, &tm);
#endif

        std::ostringstream oss;
        oss << std::put_time(&tm, "%H:%M:%S");
        return oss.str();
    }

    template<typename... Args>
    void log(const char* level,
             const char* levelColor,
             Args&&... args) {

        std::ostringstream oss;
        (oss << ... << std::forward<Args>(args));

        // Serialize the timestamp, color and message so worker threads cannot interleave log lines.
        std::lock_guard<std::mutex> lock(logMutex);

        std::cout << "[" << timestamp() << "] ";

        if (colorEnabled)
            std::cout << levelColor;

        std::cout << "[" << level << "]";

        if (colorEnabled)
            std::cout << color::reset;

        std::cout << " " << oss.str() << std::endl;
    }

    template<typename... Args>
    void info(Args&&... args) {
        log("INFO", color::blue,
            std::forward<Args>(args)...);
    }

    template<typename... Args>
    void success(Args&&... args) {
        log("SUCCESS", color::green,
            std::forward<Args>(args)...);
    }

    template<typename... Args>
    void warn(Args&&... args) {
        log("WARN", color::yellow,
            std::forward<Args>(args)...);
    }

    template<typename... Args>
    void error(Args&&... args) {
        log("ERROR", color::red,
            std::forward<Args>(args)...);
    }

    template<typename... Args>
    void debug(Args&&... args) {
        if (!debugEnabled)
            return;

        log("DEBUG", color::cyan,
            std::forward<Args>(args)...);
    }

    inline void setDebug(bool enabled) {
        debugEnabled = enabled;
    }

    inline void setColor(bool enabled) {
        colorEnabled = enabled;
    }
}

#endif //STACK_RTC_LOGGER_H
