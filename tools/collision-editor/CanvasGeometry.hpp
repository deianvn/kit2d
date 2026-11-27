#ifndef KIT2D_COLLISION_EDITOR_CANVAS_GEOMETRY_HPP
#define KIT2D_COLLISION_EDITOR_CANVAS_GEOMETRY_HPP

#include "Document.hpp"

namespace collision_editor {

    using kit2d::Vec2;
    using Path = std::vector<kit2d::CollisionPathCommand>;

    struct Bounds {
        Vec2 low;
        Vec2 high;
    };

    std::vector<kit2d::CollisionShape> shapes(const Layer& layer);
    Bounds bounds(const kit2d::CollisionShape& shape);
    Bounds bounds(const Path& path);
    std::array<Vec2, 4> corners(Bounds bounds, float padding = 0);
    std::vector<Vec2> outline(const kit2d::CollisionShape& shape);
    std::vector<Vec2> outline(const Path& path);
    std::vector<Vec2> handles(const kit2d::CollisionShape& shape);
    std::vector<Vec2> handles(const Path& path);
    void move(kit2d::CollisionShape& shape, Vec2 delta);
    void move(Path& path, Vec2 delta);
    void resize(Path& path, std::size_t corner, Vec2 delta);
    void drag(kit2d::CollisionShape& shape, std::size_t handle, Vec2 point);
    void drag(Path& path, std::size_t handle, Vec2 point);

}

#endif
