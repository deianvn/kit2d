#ifndef KIT2D_COLLISION_PROFILE_READER_HPP
#define KIT2D_COLLISION_PROFILE_READER_HPP

#include "kit2d/sprite/CollisionMasks.hpp"

#include <functional>

namespace kit2d::detail {

    using CollisionLayers = std::array<std::optional<CollisionLayerData>,
        static_cast<std::size_t>(CollisionLayer::Count)>;

    // An absent layer inherits. A present monostate explicitly disables the layer.
    struct ParsedCollisionProfile {
        CollisionLayers shared {};
        std::map<std::uint32_t, CollisionLayers> frames;
    };

    using CollisionProfileConsumer =
        std::function<void(const std::string&, ParsedCollisionProfile&&)>;

    void readCollisionProfiles(std::string_view json, const CollisionProfileConsumer& consume,
        const ImportLimits& limits = {});

}

#endif
