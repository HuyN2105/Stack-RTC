#pragma once

#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>

inline void check(bool condition, std::string_view message,
                  std::source_location location = std::source_location::current()) {
    if (!condition) {
        throw std::runtime_error(std::string(location.file_name()) + ":" +
                                 std::to_string(location.line()) + ": " + std::string(message));
    }
}
