#include "CanvasGeometry.hpp"

#include <algorithm>
#include <cmath>
#include <type_traits>

namespace collision_editor {
    namespace {

        using namespace kit2d;
        using Op = CollisionPathCommand::Op;
        constexpr float tau = 6.28318530718f;

        Vec2 direction(float angle) {
            return { std::cos(angle), std::sin(angle) };
        }

        void arc(std::vector<Vec2>& points, Vec2 center, float radius, float start, float sweep,
            int steps) {
            for (int i = 0; i <= steps; ++i)
                points.push_back(center + direction(start + sweep * i / steps) * radius);
        }

        template <typename PathType, typename Function>
        void eachHandle(PathType& path, Function function) {
            for (auto& command : path) {
                if (command.op == Op::Close)
                    continue;
                function(command.to);
                if (command.op == Op::QuadraticTo || command.op == Op::CubicTo)
                    function(command.control);
                if (command.op == Op::CubicTo)
                    function(command.control2);
            }
        }

        Bounds enclosure(const std::vector<Vec2>& points) {
            Bounds box { points.front(), points.front() };
            for (const auto point : points) {
                box.low = { std::min(box.low.x, point.x), std::min(box.low.y, point.y) };
                box.high = { std::max(box.high.x, point.x), std::max(box.high.y, point.y) };
            }
            return box;
        }

    }

    std::vector<kit2d::CollisionShape> shapes(const Layer& layer) {
        if (!layer)
            return {};
        if (const auto* simple = std::get_if<SimpleCollisionShape>(&*layer)) {
            return { std::visit([](const auto& value) -> CollisionShape { return value; }, *simple) };
        }
        if (const auto* compound = std::get_if<CompoundCollisionShapes>(&*layer))
            return compound->shapes;
        return {};
    }

    Bounds bounds(const kit2d::CollisionShape& shape) {
        return enclosure(outline(shape));
    }

    Bounds bounds(const Path& path) {
        return enclosure(handles(path));
    }

    std::array<Vec2, 4> corners(Bounds box, float padding) {
        box.low -= Vec2 { padding, padding };
        box.high += Vec2 { padding, padding };
        return { box.low, { box.high.x, box.low.y }, box.high, { box.low.x, box.high.y } };
    }

    std::vector<Vec2> outline(const kit2d::CollisionShape& shape) {
        return std::visit([](const auto& value) -> std::vector<Vec2> {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, CollisionRect>) {
                const auto p = value.position;
                return { p, { p.x + value.width, p.y }, { p.x + value.width, p.y + value.height },
                    { p.x, p.y + value.height }, p };
            } else if constexpr (std::is_same_v<T, CollisionCircle>) {
                std::vector<Vec2> points;
                arc(points, value.center, value.radius, 0, tau, 48);
                return points;
            } else if constexpr (std::is_same_v<T, CollisionCapsule>) {
                const auto delta = value.end - value.start;
                const float angle = std::atan2(delta.y, delta.x);
                std::vector<Vec2> points;
                arc(points, value.end, value.radius, angle - tau / 4, tau / 2, 24);
                arc(points, value.start, value.radius, angle + tau / 4, tau / 2, 24);
                points.push_back(points.front());
                return points;
            } else {
                auto points = value.points;
                points.push_back(points.front());
                return points;
            }
        }, shape);
    }

    std::vector<Vec2> outline(const Path& path) {
        std::vector<Vec2> points;
        Vec2 from {};
        for (const auto& command : path) {
            if (command.op == Op::Close) {
                points.push_back(points.front());
            } else if (command.op == Op::MoveTo || command.op == Op::LineTo) {
                points.push_back(command.to);
            } else {
                const int steps = 16;
                for (int j = 1; j <= steps; ++j) {
                    const float t = static_cast<float>(j) / steps, s = 1.0f - t;
                    if (command.op == Op::QuadraticTo) {
                        points.push_back(from * (s * s) + command.control * (2 * s * t) +
                            command.to * (t * t));
                    } else {
                        points.push_back(from * (s * s * s) + command.control * (3 * s * s * t) +
                            command.control2 * (3 * s * t * t) + command.to * (t * t * t));
                    }
                }
            }
            from = command.to;
        }
        return points;
    }

    std::vector<Vec2> handles(const kit2d::CollisionShape& shape) {
        return std::visit([](const auto& value) -> std::vector<Vec2> {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, CollisionRect>) {
                const auto p = value.position;
                return { p, { p.x + value.width, p.y }, { p.x + value.width, p.y + value.height },
                    { p.x, p.y + value.height } };
            } else if constexpr (std::is_same_v<T, CollisionCircle>) {
                return { value.center + Vec2 { value.radius, 0 } };
            } else if constexpr (std::is_same_v<T, CollisionCapsule>) {
                return { value.start, value.end, value.start + Vec2 { 0, -value.radius } };
            } else {
                return value.points;
            }
        }, shape);
    }

    std::vector<Vec2> handles(const Path& path) {
        std::vector<Vec2> points;
        eachHandle(path, [&](Vec2 point) { points.push_back(point); });
        return points;
    }

    void move(kit2d::CollisionShape& shape, Vec2 delta) {
        std::visit([&](auto& value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, CollisionRect>) {
                value.position += delta;
            } else if constexpr (std::is_same_v<T, CollisionCircle>) {
                value.center += delta;
            } else if constexpr (std::is_same_v<T, CollisionCapsule>) {
                value.start += delta;
                value.end += delta;
            } else {
                for (auto& point : value.points)
                    point += delta;
            }
        }, shape);
    }

    void move(Path& path, Vec2 delta) {
        eachHandle(path, [&](Vec2& point) { point += delta; });
    }

    void resize(Path& path, std::size_t corner, Vec2 delta) {
        const auto points = corners(bounds(path));
        const auto anchor = points[(corner + 2) % 4];
        const auto span = points[corner] - anchor;
        const auto factor = [](float span, float delta) {
            return span == 0 ? 1.0f : std::max(0.05f, 1.0f + delta / span);
        };
        const Vec2 scale { factor(span.x, delta.x), factor(span.y, delta.y) };
        eachHandle(path, [&](Vec2& point) {
            point = { anchor.x + (point.x - anchor.x) * scale.x,
                anchor.y + (point.y - anchor.y) * scale.y };
        });
    }

    void drag(kit2d::CollisionShape& shape, std::size_t handle, Vec2 point) {
        std::visit([&](auto& value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, CollisionRect>) {
                const auto opposite = handles(CollisionShape { value })[(handle + 2) % 4];
                value.position = { std::min(point.x, opposite.x), std::min(point.y, opposite.y) };
                value.width = std::max(0.25f, std::abs(point.x - opposite.x));
                value.height = std::max(0.25f, std::abs(point.y - opposite.y));
            } else if constexpr (std::is_same_v<T, CollisionCircle>) {
                value.radius = std::max(0.25f, (point - value.center).length());
            } else if constexpr (std::is_same_v<T, CollisionCapsule>) {
                if (handle == 0)
                    value.start = point;
                else if (handle == 1)
                    value.end = point;
                else
                    value.radius = std::max(0.25f, (point - value.start).length());
            } else {
                value.points.at(handle) = point;
            }
        }, shape);
    }

    void drag(Path& path, std::size_t handle, Vec2 point) {
        std::size_t index = 0;
        eachHandle(path, [&](Vec2& value) {
            if (index++ == handle)
                value = point;
        });
    }

}
