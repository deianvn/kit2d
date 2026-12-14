#include "CollisionGeometry.hpp"

#include <stdexcept>
#include <utility>

namespace kit2d::detail {
    namespace {

        constexpr double tolerance = 0.125;
        constexpr std::size_t maxEdges = 2048;
        constexpr std::size_t maxPieces = 65536;

        struct Edge {
            CollisionPoint low;
            CollisionPoint high;

            double xAt(double y) const {
                const double t = (y - low.y) / (high.y - low.y);
                return low.x + (high.x - low.x) * t;
            }
        };

        void addEdge(std::vector<Edge>& edges, CollisionPoint a, CollisionPoint b) {
            if (a.y == b.y)
                return;
            if (edges.size() == maxEdges)
                throw std::invalid_argument { "Vector outline exceeds the tessellation edge limit" };
            // MSVC 19.52 with /O2 can duplicate an endpoint when swapping these points.
            if (a.y < b.y)
                edges.push_back({ a, b });
            else
                edges.push_back({ b, a });
        }

        double distanceToSegment(CollisionPoint p, CollisionPoint a, CollisionPoint b) {
            const auto edge = b - a;
            const auto squared = dot(edge, edge);
            const auto t = squared > 0.0 ? std::clamp(dot(p - a, edge) / squared, 0.0, 1.0) : 0.0;
            return length(p - (a + edge * t));
        }

        void flatten(
            std::vector<Edge>& edges,
            CollisionPoint a,
            CollisionPoint b,
            CollisionPoint c,
            CollisionPoint d,
            std::size_t& work, int depth = 0
        ) {
            if (!work)
                throw std::invalid_argument { "Curve exceeds geometry work budget" };
            --work;
            if (distanceToSegment(b, a, d) <= tolerance &&
                distanceToSegment(c, a, d) <= tolerance) {
                addEdge(edges, a, d);
                return;
            }
            if (depth == 16)
                throw std::invalid_argument { "Vector curve exceeds the subdivision limit" };
            const auto ab = (a + b) * 0.5;
            const auto bc = (b + c) * 0.5;
            const auto cd = (c + d) * 0.5;
            const auto left = (ab + bc) * 0.5;
            const auto right = (bc + cd) * 0.5;
            const auto middle = (left + right) * 0.5;
            flatten(edges, a, ab, left, middle, work, depth + 1);
            flatten(edges, middle, right, cd, d, work, depth + 1);
        }

        std::vector<Edge> flattenPaths(const VectorCollisionPaths& paths, std::size_t& work) {
            std::vector<Edge> edges;
            using Op = CollisionPathCommand::Op;
            for (const auto& path : paths.paths) {
                const auto start = asPoint(path.front().to);
                auto previous = start;
                for (const auto& command : path) {
                    const auto end = asPoint(command.to);
                    const auto control = asPoint(command.control);
                    switch (command.op) {
                    case Op::MoveTo:
                        break;
                    case Op::LineTo:
                        addEdge(edges, previous, end);
                        break;
                    case Op::QuadraticTo:
                        flatten(edges, previous, previous + (control - previous) * (2.0 / 3.0),
                            end + (control - end) * (2.0 / 3.0), end, work);
                        break;
                    case Op::CubicTo:
                        flatten(edges, previous, control, asPoint(command.control2), end, work);
                        break;
                    case Op::Close:
                        addEdge(edges, previous, start);
                        break;
                    }
                    previous = end;
                }
            }
            return edges;
        }

        std::vector<double> stripBoundaries(const std::vector<Edge>& edges) {
            std::vector<double> boundaries;
            for (std::size_t i = 0; i < edges.size(); ++i) {
                const auto& a = edges[i];
                boundaries.push_back(a.low.y);
                boundaries.push_back(a.high.y);
                for (std::size_t j = 0; j < i; ++j) {
                    const auto& b = edges[j];
                    const double low = std::max(a.low.y, b.low.y);
                    const double high = std::min(a.high.y, b.high.y);
                    if (low >= high)
                        continue;
                    const double atLow = a.xAt(low) - b.xAt(low);
                    const double atHigh = a.xAt(high) - b.xAt(high);
                    if ((atLow < 0 && atHigh > 0) || (atLow > 0 && atHigh < 0)) {
                        // Splitting at crossings keeps the edge order fixed inside a strip.
                        boundaries.push_back(low + (high - low) * atLow / (atLow - atHigh));
                        if (boundaries.size() > maxPieces)
                            throw std::invalid_argument { "Vector outline has too many crossings" };
                    }
                }
            }
            std::sort(boundaries.begin(), boundaries.end());
            boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());
            return boundaries;
        }

    }

    std::shared_ptr<const CollisionMesh> tessellate(const VectorCollisionPaths& paths, std::size_t& work) {
        auto mesh = std::make_shared<CollisionMesh>();
        const auto edges = flattenPaths(paths, work);
        const auto charge = [&](std::size_t operations) {
            if (operations > work)
                throw std::invalid_argument { "Vector tessellation exceeds geometry work budget" };
            work -= operations;
        };
        charge(edges.size() * edges.size());
        const auto boundaries = stripBoundaries(edges);
        std::vector<std::pair<double, const Edge*>> active;
        for (std::size_t i = 1; i < boundaries.size(); ++i) {
            charge(edges.size());
            const double low = boundaries[i - 1];
            const double high = boundaries[i];
            const double middle = low + (high - low) * 0.5;
            active.clear();
            for (const auto& edge : edges) {
                if (edge.low.y <= low && edge.high.y >= high)
                    active.emplace_back(edge.xAt(middle), &edge);
            }
            std::stable_sort(active.begin(), active.end(), [](const auto& a, const auto& b) {
                return a.first < b.first;
            });
            for (std::size_t j = 1; j < active.size(); j += 2) {
                if (active[j - 1].first >= active[j].first)
                    continue;
                const auto& left = *active[j - 1].second;
                const auto& right = *active[j].second;
                const auto leftLow = left.xAt(low);
                const auto leftHigh = left.xAt(high);
                std::array<CollisionPoint, 4> strip { CollisionPoint { leftLow, low },
                    CollisionPoint { std::max(leftLow, right.xAt(low)), low },
                    CollisionPoint { std::max(leftHigh, right.xAt(high)), high },
                    CollisionPoint { leftHigh, high } };
                if (mesh->pieces.size() == maxPieces)
                    throw std::invalid_argument { "Vector outline exceeds the filled piece limit" };
                for (const auto point : strip)
                    mesh->bounds.add(point);
                mesh->pieces.push_back(strip);
            }
        }
        return mesh;
    }

}
