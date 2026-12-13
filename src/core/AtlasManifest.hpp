#ifndef KIT2D_ATLAS_MANIFEST_HPP
#define KIT2D_ATLAS_MANIFEST_HPP

#include "kit2d/core/ImportLimits.hpp"
#include "kit2d/core/Rect.hpp"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace kit2d::detail {
    struct AtlasPage {
        std::filesystem::path path;
        int width, height;
    };
    struct AtlasRegion {
        std::string name;
        std::optional<std::uint32_t> frame;
        std::size_t page;
        Rect bounds;
    };
    struct AtlasManifest {
        std::vector<AtlasPage> pages;
        std::vector<AtlasRegion> regions;
    };

    AtlasManifest readAtlas(const std::filesystem::path& path, const ImportLimits& limits,
        bool trustedPages = false);
}

#endif
