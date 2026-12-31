#pragma once
#include <array>
#include <cstdint>
#include <cstdio>

// Single place to bump the Crimson version, the GUI, logs and crash reports all read it.
namespace CrimsonVersion {
constexpr uint32_t major = 0;
constexpr uint32_t minor = 6;
constexpr char patchLetter = '\0';
constexpr uint32_t previewNumber = 3; // 0 is a release build, preview suffix takes precedence over patchLetter.

inline const char* Text() {
    static const std::array<char, 48> text = [] {
        std::array<char, 48> buffer{};
        if (previewNumber != 0) std::snprintf(buffer.data(), buffer.size(), "v%u.%u-preview%u", major, minor, previewNumber);
        else if (patchLetter) std::snprintf(buffer.data(), buffer.size(), "v%u.%u%c", major, minor, patchLetter);
        else std::snprintf(buffer.data(), buffer.size(), "v%u.%u", major, minor);
        return buffer;
    }();
    return text.data();
}
}
