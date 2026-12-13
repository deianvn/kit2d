#ifndef KIT2D_COLLISION_GEOMETRY_HPP
#define KIT2D_COLLISION_GEOMETRY_HPP

#include "kit2d/sprite/CollisionMasks.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kit2d::detail {

    struct CollisionPoint {
        double x { 0.0 };
        double y { 0.0 };

        CollisionPoint operator+(CollisionPoint b) const { return { x + b.x, y + b.y }; }
        CollisionPoint operator-(CollisionPoint b) const { return { x - b.x, y - b.y }; }
        CollisionPoint operator-() const { return { -x, -y }; }
        CollisionPoint operator*(double factor) const { return { x * factor, y * factor }; }
    };

    inline CollisionPoint asPoint(Vec2 value) {
        return { value.x, value.y };
    }

    inline double dot(CollisionPoint a, CollisionPoint b) {
        return a.x * b.x + a.y * b.y;
    }

    inline double cross(CollisionPoint a, CollisionPoint b) {
        return a.x * b.y - a.y * b.x;
    }

    inline double length(CollisionPoint p) {
        return std::hypot(p.x, p.y);
    }

    inline CollisionPoint normal(CollisionPoint edge) {
        return { edge.y, -edge.x };
    }

    struct CollisionBounds {
        CollisionPoint low { std::numeric_limits<double>::infinity(),
            std::numeric_limits<double>::infinity() };
        CollisionPoint high { -std::numeric_limits<double>::infinity(),
            -std::numeric_limits<double>::infinity() };

        void add(CollisionPoint point) {
            low.x = std::min(low.x, point.x);
            low.y = std::min(low.y, point.y);
            high.x = std::max(high.x, point.x);
            high.y = std::max(high.y, point.y);
        }

        bool hasArea() const { return low.x < high.x && low.y < high.y; }
    };

    inline bool overlaps(const CollisionBounds& a, const CollisionBounds& b) {
        return a.hasArea() && b.hasArea() && a.low.x < b.high.x && b.low.x < a.high.x &&
            a.low.y < b.high.y && b.low.y < a.high.y;
    }

    inline std::array<CollisionPoint, 4> corners(const CollisionBounds& bounds) {
        return { bounds.low, CollisionPoint { bounds.high.x, bounds.low.y }, bounds.high,
            CollisionPoint { bounds.low.x, bounds.high.y } };
    }

    struct CollisionMesh {
        // Convex strips of the filled area, with a repeated corner at triangular strips.
        std::vector<std::array<CollisionPoint, 4>> pieces;
        CollisionBounds bounds;
    };

    std::shared_ptr<const CollisionMesh> tessellate(const VectorCollisionPaths& paths, std::size_t& work);

}

#endif
