#ifndef KIT2D_CORE_IMPORT_LIMITS_HPP
#define KIT2D_CORE_IMPORT_LIMITS_HPP

#include <cstddef>

namespace kit2d {
    struct ImportLimits {
        std::size_t jsonBytes { 16 * 1024 * 1024 };
        std::size_t jsonValues { 512 * 1024 };
        std::size_t entries { 65536 };
        std::size_t geometryWork { 16 * 1024 * 1024 };
        std::size_t pixels { 32 * 1024 * 1024 };
    };
}

#endif
