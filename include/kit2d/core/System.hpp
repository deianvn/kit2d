#pragma once

#include <cstdint>
#include <string>

namespace kit2d {
    enum class DeviceFormFactor { Desktop, Tv, Phone };

    DeviceFormFactor deviceFormFactor() noexcept;
    bool hasKeyboard() noexcept;
    bool setClipboardText(const std::string& text);
    bool openUrl(const std::string& url);
    std::string basePath();
    std::uint64_t ticks() noexcept;
    void delay(int milliseconds);
    int systemMemoryMB() noexcept;
    int logicalCpuCount() noexcept;
}
