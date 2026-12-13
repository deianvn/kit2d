#ifndef KIT2D_CORE_ATLAS_HPP
#define KIT2D_CORE_ATLAS_HPP

#include "ImportLimits.hpp"
#include "TextureView.hpp"
#include <map>
#include <optional>
#include <string>

namespace kit2d {
    class Atlas {
    public:
        Atlas(const char* path);
        Atlas(const char* path, const ImportLimits& limits);
        Atlas(const Atlas&) = default;
        Atlas& operator=(const Atlas&) = default;
        Atlas(Atlas&&) noexcept = default;
        Atlas& operator=(Atlas&&) noexcept = default;
        virtual ~Atlas() = default;
        TextureView getRegion(const std::string& name, std::optional<std::uint32_t> frame = {}) const;
    private:
        std::map<std::string, std::map<std::optional<std::uint32_t>, TextureView>> regions;
    };
}
#endif
