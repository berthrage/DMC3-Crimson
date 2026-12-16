#pragma once
#include <cstdint>
#include <cstdio>

// Single place to bump the Crimson version, the GUI, logs and crash reports all read it.
namespace CrimsonVersion {
constexpr uint32_t major = 0;
constexpr uint32_t minor = 5;
constexpr char patchLetter = 'b';

inline const char* Text() {
    static char text[16] = {};
    if (!text[0]) {
        if (patchLetter) snprintf(text, sizeof(text), "v%u.%u%c", major, minor, patchLetter);
        else snprintf(text, sizeof(text), "v%u.%u", major, minor);
    }
    return text;
}
}
