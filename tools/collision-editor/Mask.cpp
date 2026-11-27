#include "Mask.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace collision_editor {
    namespace {

        using namespace kit2d;

        struct Point {
            int x;
            int y;

            bool operator==(Point other) const {
                return x == other.x && y == other.y;
            }
        };

        constexpr std::array<Point, 4> steps { { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } } };
        constexpr std::array<Point, 4> corners { { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } } };

        Point operator+(Point a, Point b) {
            return { a.x + b.x, a.y + b.y };
        }

        Point operator-(Point a, Point b) {
            return { a.x - b.x, a.y - b.y };
        }

        struct Grid {
            Mask mask;
            int step;
            int width;
            int height;

            Vec2 point(Point p) const {
                return { static_cast<float>(std::min(p.x * step, width)),
                    static_cast<float>(std::min(p.y * step, height)) };
            }
        };

        Grid coarsen(const PixelCollisionMask& mask, int step) {
            Grid grid { Mask { (mask.width - 1) / step + 1, (mask.height - 1) / step + 1 },
                step, mask.width, mask.height };
            for (int y = 0; y < mask.height; ++y) {
                for (const auto& run : mask.rows[y]) {
                    const int right = (run.x + run.length - 1) / step;
                    for (int x = run.x / step; x <= right; ++x)
                        grid.mask.at(x, y / step) = 1;
                }
            }
            return grid;
        }

        CompoundCollisionShapes rectangles(const Grid& grid) {
            CompoundCollisionShapes result;
            using Span = std::pair<int, int>;
            std::map<Span, std::size_t> previous;
            const auto mask = grid.mask.runs();
            for (int y = 0; y < mask.height; ++y) {
                std::map<Span, std::size_t> active;
                for (const auto& run : mask.rows[y]) {
                    const Span span { run.x, run.length };
                    const auto old = previous.find(span);
                    const auto low = grid.point({ run.x, y });
                    const auto high = grid.point({ run.x + run.length, y + 1 });
                    if (old == previous.end()) {
                        active.emplace(span, result.shapes.size());
                        result.shapes.push_back(CollisionRect { low, high.x - low.x, high.y - low.y });
                        if (result.shapes.size() > 128)
                            return result;
                    } else {
                        active.emplace(span, old->second);
                        auto& rect = std::get<CollisionRect>(result.shapes[old->second]);
                        rect.height = high.y - rect.position.y;
                    }
                }
                previous = std::move(active);
            }
            return result;
        }

        struct Edge {
            Point corner;
            int direction;

            bool operator==(const Edge& other) const {
                return corner == other.corner && direction == other.direction;
            }

            Point cell() const {
                return corner - corners[direction];
            }

            std::uint8_t bit() const {
                return static_cast<std::uint8_t>(1 << direction);
            }
        };

        std::vector<Point> follow(Mask& edges, Edge start) {
            auto edge = start;
            std::vector<Point> turns;
            do {
                const auto cell = edge.cell();
                edges.at(cell.x, cell.y) &= ~edge.bit();
                const auto end = edge.corner + steps[edge.direction];
                const int turnOrder[] { 1, 0, 3 };
                bool advanced = false;
                for (int turn : turnOrder) {
                    const Edge next { end, (edge.direction + turn) % 4 };
                    const auto nextCell = next.cell();
                    const bool inside = nextCell.x >= 0 && nextCell.x < edges.width &&
                        nextCell.y >= 0 && nextCell.y < edges.height;
                    if (next == start || (inside && (edges.at(nextCell.x, nextCell.y) & next.bit()))) {
                        if (turn)
                            turns.push_back(end);
                        edge = next;
                        advanced = true;
                        break;
                    }
                }
                if (!advanced)
                    throw std::logic_error { "The selection outline could not be closed" };
            } while (!(edge == start));
            return turns;
        }

        std::vector<CollisionPathCommand> curvedPath(const Grid& grid, const std::vector<Point>& turns) {
            using Op = CollisionPathCommand::Op;
            std::vector<CollisionPathCommand> path;
            for (std::size_t i = 0; i < turns.size(); ++i) {
                const auto point = grid.point(turns[i]);
                const auto previous = grid.point(turns[(i + turns.size() - 1) % turns.size()]);
                const auto next = grid.point(turns[(i + 1) % turns.size()]);
                const auto before = point + (previous - point).normalize() * 0.35f;
                const auto after = point + (next - point).normalize() * 0.35f;
                path.push_back({ i ? Op::LineTo : Op::MoveTo, before, {}, {} });
                path.push_back({ Op::QuadraticTo, after, point, {} });
            }
            path.push_back({ Op::Close, {}, {}, {} });
            return path;
        }

        std::optional<VectorCollisionPaths> trace(const Grid& grid) {
            Mask edges { grid.mask.width, grid.mask.height };
            for (int y = 0; y < edges.height; ++y) {
                for (int x = 0; x < edges.width; ++x) {
                    if (!grid.mask.get(x, y))
                        continue;
                    for (int d = 0; d < 4; ++d) {
                        const auto normal = steps[(d + 3) % 4];
                        if (!grid.mask.get(x + normal.x, y + normal.y))
                            edges.at(x, y) |= static_cast<std::uint8_t>(1 << d);
                    }
                }
            }

            // Right turns keep diagonally touching islands on separate closed contours.
            VectorCollisionPaths result;
            std::size_t vertices = 0;
            for (int y = 0; y < edges.height; ++y) {
                for (int x = 0; x < edges.width; ++x) {
                    for (int d = 0; d < 4; ++d) {
                        const Edge start { Point { x, y } + corners[d], d };
                        if (!(edges.at(x, y) & start.bit()))
                            continue;
                        const auto turns = follow(edges, start);
                        vertices += turns.size();
                        // Bound the runtime tessellation work for noisy painted selections.
                        if (vertices > 224)
                            return std::nullopt;
                        result.paths.push_back(curvedPath(grid, turns));
                    }
                }
            }
            return result;
        }

    }

    Mask::Mask(int width, int height)
        : width(width), height(height) {
        if (width <= 0 || height <= 0 || width > 8192 || height > 8192 ||
            static_cast<std::size_t>(width) * height > 16 * 1024 * 1024)
            throw std::invalid_argument { "The editor supports frames up to 16 million pixels" };
        pixels.resize(static_cast<std::size_t>(width) * height);
    }

    Mask::Mask(const kit2d::PixelCollisionMask& mask) : Mask(mask.width, mask.height) {
        for (int y = 0; y < height; ++y) {
            for (const auto& run : mask.rows[y]) {
                const auto start = pixels.begin() + static_cast<std::size_t>(y) * width + run.x;
                std::fill_n(start, run.length, 1);
            }
        }
    }

    bool Mask::get(int x, int y) const {
        return x >= 0 && x < width && y >= 0 && y < height &&
            pixels[static_cast<std::size_t>(y) * width + x];
    }

    std::uint8_t& Mask::at(int x, int y) {
        return pixels[static_cast<std::size_t>(y) * width + x];
    }

    bool Mask::empty() const {
        return std::none_of(pixels.begin(), pixels.end(), [](auto value) { return value != 0; });
    }

    void Mask::stroke(kit2d::Vec2 from, kit2d::Vec2 to, float radius, bool paint) {
        const int left = std::max(0, static_cast<int>(std::floor(std::min(from.x, to.x) - radius)));
        const int right = std::min(width, static_cast<int>(std::ceil(std::max(from.x, to.x) + radius)));
        const int top = std::max(0, static_cast<int>(std::floor(std::min(from.y, to.y) - radius)));
        const int bottom = std::min(height, static_cast<int>(std::ceil(std::max(from.y, to.y) + radius)));
        const auto delta = to - from;
        const float squared = delta.dot(delta);
        for (int y = top; y < bottom; ++y) {
            for (int x = left; x < right; ++x) {
                const kit2d::Vec2 pixel { x + 0.5f, y + 0.5f };
                const float t = squared > 0 ? std::clamp((pixel - from).dot(delta) / squared, 0.0f, 1.0f)
                                            : 0.0f;
                const auto difference = pixel - (from + delta * t);
                if (difference.dot(difference) <= radius * radius)
                    at(x, y) = paint;
            }
        }
    }

    kit2d::PixelCollisionMask Mask::runs() const {
        kit2d::PixelCollisionMask result { width, height, {} };
        result.rows.resize(height);
        for (int y = 0; y < height; ++y) {
            int start = 0;
            while (start < width) {
                if (!get(start, y)) {
                    ++start;
                    continue;
                }
                int end = start + 1;
                while (get(end, y))
                    ++end;
                result.rows[y].push_back({ start, end - start });
                start = end;
            }
        }
        return result;
    }

    Layers generate(const Mask& selection, const Mask* alpha, bool circle) {
        auto mask = selection;
        if (alpha) {
            if (alpha->width != mask.width || alpha->height != mask.height)
                throw std::invalid_argument { "The selection must match the frame dimensions" };
            for (std::size_t i = 0; i < mask.pixels.size(); ++i)
                mask.pixels[i] &= alpha->pixels[i];
        }
        const auto runs = mask.runs();
        int left = mask.width, right = 0, top = mask.height, bottom = 0;
        for (int y = 0; y < mask.height; ++y) {
            const auto& row = runs.rows[y];
            if (row.empty())
                continue;
            left = std::min(left, row.front().x);
            right = std::max(right, row.back().x + row.back().length);
            top = std::min(top, y);
            bottom = y + 1;
        }
        if (left >= right)
            throw std::invalid_argument { "Paint a selection over opaque pixels first" };

        const Vec2 origin { static_cast<float>(left), static_cast<float>(top) };
        const Vec2 size { static_cast<float>(right - left), static_cast<float>(bottom - top) };
        SimpleCollisionShape simple = CollisionRect { origin, size.x, size.y };
        if (circle) {
            const auto center = origin + size * 0.5f;
            float radiusSquared = 0.0f;
            for (int y = top; y < bottom; ++y) {
                const auto& row = runs.rows[y];
                if (row.empty())
                    continue;
                const float dx = std::max(std::abs(row.front().x - center.x),
                    std::abs(row.back().x + row.back().length - center.x));
                const float dy = std::max(std::abs(y - center.y), std::abs(y + 1 - center.y));
                radiusSquared = std::max(radiusSquared, dx * dx + dy * dy);
            }
            simple = CollisionCircle { center, std::sqrt(radiusSquared) };
        }

        auto grid = coarsen(runs, 1);
        auto compound = rectangles(grid);
        auto outline = trace(grid);
        for (int step = 2; compound.shapes.size() > 128 || !outline; step *= 2) {
            grid = coarsen(runs, step);
            if (compound.shapes.size() > 128)
                compound = rectangles(grid);
            if (!outline)
                outline = trace(grid);
        }
        return { simple, std::move(compound), std::move(*outline), runs };
    }

}
