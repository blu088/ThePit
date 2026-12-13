#pragma once

#include <iostream>
#include <string>
#include <string_view>

inline std::string debugMessage(std::string_view message) {
    std::string result;
    bool space = false;
    for (char c : message) {
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        if (c < 'a' || c > 'z') {
            space = !result.empty();
            continue;
        }
        if (space)
            result += ' ';
        result += c;
        space = false;
    }
    return result.empty() ? "unknown error" : result;
}

inline void debug(std::string_view message) {
    std::cerr << debugMessage(message) << '\n';
}
