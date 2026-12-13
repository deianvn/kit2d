#ifndef KIT2D_SPRITE_COLLISION_MASKS_HPP
#define KIT2D_SPRITE_COLLISION_MASKS_HPP

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Vec2.hpp"
#include "../core/ImportLimits.hpp"

namespace kit2d {

    struct CollisionRect {
        Vec2 position;
        float width;
        float height;
    };

    struct CollisionCircle {
        Vec2 center;
        float radius;
    };

    struct CollisionCapsule {
        Vec2 start;
        Vec2 end;
        float radius;
    };

    struct CollisionPolygon {
        std::vector<Vec2> points;
    };

    using SimpleCollisionShape = std::variant<CollisionRect, CollisionCircle>;
    using CollisionShape =
        std::variant<CollisionRect, CollisionCircle, CollisionCapsule, CollisionPolygon>;

    struct CompoundCollisionShapes {
        std::vector<CollisionShape> shapes;
    };

    struct CollisionPathCommand {
        enum class Op { MoveTo, LineTo, QuadraticTo, CubicTo, Close };
        Op op;
        Vec2 to;
        Vec2 control;
        Vec2 control2;
    };

    namespace detail {
        struct CollisionMesh;
    }

    struct VectorCollisionPaths {
        std::vector<std::vector<CollisionPathCommand>> paths;
        std::shared_ptr<const detail::CollisionMesh> mesh;
    };

    struct PixelCollisionRun {
        int x;
        int length;
    };

    struct PixelCollisionMask {
        int width;
        int height;
        std::vector<std::vector<PixelCollisionRun>> rows;
    };

    enum class CollisionLayer { Simple, Compound, Vector, Pixel, Count };
    using CollisionLayerData = std::variant<std::monostate, SimpleCollisionShape,
        CompoundCollisionShapes, VectorCollisionPaths, PixelCollisionMask>;
    using CollisionFrameId = std::optional<std::uint32_t>;

    class CollisionProfile {
    public:
        const std::string& getName() const;
        const CollisionLayerData* getLayer(CollisionLayer layer, CollisionFrameId frame) const;

    private:
        friend class CollisionMasks;
        friend class Sprite;

        static constexpr auto layerCount = static_cast<std::size_t>(CollisionLayer::Count);
        using LayerOverrides = std::array<std::optional<CollisionLayerData>, layerCount>;

        std::string name;
        LayerOverrides shared;
        std::map<std::uint32_t, LayerOverrides> frames;
    };

    class CollisionMasks {
    public:
        static CollisionMasks loadFromFile(const char* path);
        static CollisionMasks fromJson(std::string_view json);
        static CollisionMasks loadFromFile(const char* path, const ImportLimits& limits);
        static CollisionMasks fromJson(std::string_view json, const ImportLimits& limits);
        std::shared_ptr<const CollisionProfile> getProfile(std::string_view name) const;

    private:
        std::map<std::string, std::shared_ptr<const CollisionProfile>, std::less<>> profiles;
    };

}

#endif
