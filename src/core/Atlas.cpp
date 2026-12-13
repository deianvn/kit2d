#include "kit2d/core/Atlas.hpp"
#include "AtlasManifest.hpp"
#include <stdexcept>

namespace kit2d {
    Atlas::Atlas(const char* path) : Atlas(path, {}) {}

    Atlas::Atlas(const char* path, const ImportLimits& limits) {
        if (!path || !*path)
            throw std::invalid_argument { "An atlas path is required" };
        const auto manifest = detail::readAtlas(std::filesystem::u8path(path), limits);
        std::vector<Texture> pages(manifest.pages.size());
        for (std::size_t i = 0; i < pages.size(); ++i) {
            const auto& page = manifest.pages[i];
            pages[i].loadFromFile(page.path.u8string().c_str());
            const auto size = pages[i].getSize();
            if (size.x != page.width || size.y != page.height)
                throw std::runtime_error { "Atlas page dimensions differ from texture" };
        }
        for (const auto& region : manifest.regions)
            regions[region.name].emplace(region.frame, TextureView { pages[region.page], region.bounds });
    }

    TextureView Atlas::getRegion(const std::string& name, std::optional<std::uint32_t> frame) const {
        return regions.at(name).at(frame);
    }
}
