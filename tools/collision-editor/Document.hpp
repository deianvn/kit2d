#ifndef KIT2D_COLLISION_EDITOR_DOCUMENT_HPP
#define KIT2D_COLLISION_EDITOR_DOCUMENT_HPP

#include "kit2d/sprite/CollisionMasks.hpp"

#include <filesystem>

namespace collision_editor {

    namespace fs = std::filesystem;
    constexpr std::array<const char*, 4> layerKeys { "simple", "compound", "vector", "pixel" };
    using Layer = std::optional<kit2d::CollisionLayerData>;
    using Layers = std::array<Layer, layerKeys.size()>;

    struct Profile {
        Layers shared;
        std::map<std::uint32_t, Layers> frames;

        Layers& edit(kit2d::CollisionFrameId frame);
        const Layer& own(kit2d::CollisionFrameId frame, std::size_t index) const;
        const Layer& effective(kit2d::CollisionFrameId frame, std::size_t index) const;
    };

    struct Document {
        std::map<std::string, Profile, std::less<>> profiles;

        static Document open(const fs::path& path);
        std::string toJson() const;
        void save(const fs::path& path) const;
        const Profile& profile(std::string_view name) const;
    };

    std::string readText(const fs::path& path);

}

#endif
