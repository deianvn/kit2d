#pragma once
#include <cstddef>
#include <string>

namespace kit2d::detail {
    std::string readPrefix(const char* path, std::size_t bytes);
}
