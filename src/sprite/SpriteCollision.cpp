#include "kit2d/sprite/Sprite.hpp"
#include "CollisionGeometry.hpp"

#include <functional>
#include <stdexcept>

namespace kit2d {
    namespace {

        using P = detail::CollisionPoint;
        using Bounds = detail::CollisionBounds;
        using detail::asPoint;
        using detail::corners;
        using detail::cross;
        using detail::dot;
        using detail::length;
        using detail::normal;

        struct Transform {
            P origin;
            P x { 1.0, 0.0 };
            P y { 0.0, 1.0 };

            P vector(P point) const { return x * point.x + y * point.y; }
            P apply(P point) const { return origin + vector(point); }

            P inverse(P point) const {
                const auto relative = point - origin;
                return { dot(relative, x) / dot(x, x), dot(relative, y) / dot(y, y) };
            }

            Bounds enclose(const Bounds& local) const {
                Bounds world;
                if (local.hasArea()) {
                    for (const auto p : corners(local))
                        world.add(apply(p));
                }
                return world;
            }

            Bounds inverseBounds(const Bounds& world) const {
                Bounds local;
                for (const auto p : corners(world))
                    local.add(inverse(p));
                return local;
            }
        };

        struct Piece {
            std::array<P, 4> points {};
            const CollisionPolygon* polygon { nullptr };
            std::size_t count { 0 };
            double radius { 0.0 };
            bool isRectangle { false };

            std::size_t size() const { return polygon ? polygon->points.size() : count; }
            P at(std::size_t i) const { return polygon ? asPoint(polygon->points[i]) : points[i]; }

            P support(P direction) const {
                auto vertex = at(0);
                double best = dot(vertex, direction);
                for (std::size_t i = 1; i < size(); ++i) {
                    const auto current = at(i);
                    const auto distance = dot(current, direction);
                    if (distance > best) {
                        best = distance;
                        vertex = current;
                    }
                }
                if (radius > 0.0)
                    vertex = vertex + direction * (radius / length(direction));
                return vertex;
            }

            P support(const Transform& transform, P direction) const {
                return transform.vector(support({ dot(transform.x, direction),
                    dot(transform.y, direction) }));
            }

            Bounds bounds(const Transform& transform) const {
                return {
                    { transform.origin.x + support(transform, { -1.0, 0.0 }).x,
                        transform.origin.y + support(transform, { 0.0, -1.0 }).y },
                    { transform.origin.x + support(transform, { 1.0, 0.0 }).x,
                        transform.origin.y + support(transform, { 0.0, 1.0 }).y }
                };
            }
        };

        Piece rectangle(const Bounds& bounds) {
            return { corners(bounds), nullptr, 4, 0.0, true };
        }

        Piece makePiece(const CollisionRect& rect) {
            const auto point = asPoint(rect.position);
            return rectangle({ point, point + P { rect.width, rect.height } });
        }

        Piece makePiece(const CollisionCircle& circle) {
            return { { asPoint(circle.center) }, nullptr, 1, circle.radius };
        }

        Piece makePiece(const CollisionCapsule& capsule) {
            return { { asPoint(capsule.start), asPoint(capsule.end) }, nullptr, 2, capsule.radius };
        }

        Piece makePiece(const CollisionPolygon& polygon) {
            return { {}, &polygon, 0, 0.0 };
        }

        template <typename Shape>
        Piece toPiece(const Shape& shape) {
            return std::visit([](const auto& value) { return makePiece(value); }, shape);
        }

        double precision(const Bounds& a, const Bounds& b) {
            return 32.0 * std::numeric_limits<double>::epsilon() *
                std::max({ a.high.x - a.low.x, a.high.y - a.low.y,
                    b.high.x - b.low.x, b.high.y - b.low.y });
        }

        bool separatedOnEdges(
            const Piece& a,
            const Transform& aTransform,
            const Piece& b,
            const Transform& bTransform,
            double epsilon
        ) {
            const auto translation = aTransform.origin - bTransform.origin;
            for (std::size_t i = 0; i < a.size(); ++i) {
                const auto edge = aTransform.vector(a.at((i + 1) % a.size()) - a.at(i));
                const auto magnitude = length(edge);
                if (magnitude == 0.0)
                    continue;
                const auto axis = normal(edge) * (1.0 / magnitude);
                const auto relative = dot(translation, axis);
                if (relative + dot(a.support(aTransform, axis) -
                    b.support(bTransform, -axis), axis) <= epsilon ||
                    -relative + dot(b.support(bTransform, axis) -
                    a.support(aTransform, -axis), axis) <= epsilon)
                    return true;
            }
            return false;
        }

        P closestOnSegment(P a, P b) {
            const auto edge = b - a;
            const auto squared = dot(edge, edge);
            if (squared == 0.0)
                return a;
            return a + edge * std::clamp(-dot(a, edge) / squared, 0.0, 1.0);
        }

        // A GJK simplex stays inside the Minkowski difference. Require the origin
        // to be in its interior, with support beyond any edge through the origin.
        template <typename Support>
        bool roundedOverlap(
            Support support,
            double epsilon,
            bool conservative
        ) {
            const auto allowsOverlap = [&](double projection) {
                return conservative ? projection >= -epsilon : projection > epsilon;
            };
            P a = support({ 1.0, 0.0 });
            if (!allowsOverlap(a.x))
                return false;
            const double magnitude = length(a);
            if (magnitude <= epsilon)
                return conservative;
            auto direction = -a * (1.0 / magnitude);
            P b = support(direction);
            if (!allowsOverlap(dot(b, direction)))
                return false;

            for (int iteration = 0; iteration < 96; ++iteration) {
                const auto closest = closestOnSegment(a, b);
                const auto distance = length(closest);
                if (distance <= epsilon) {
                    const auto axis = normal(b - a);
                    const auto magnitude = length(axis);
                    if (magnitude == 0.0)
                        return conservative;
                    const auto unit = axis * (1.0 / magnitude);
                    return allowsOverlap(dot(support(unit), unit)) &&
                        allowsOverlap(dot(support(-unit), -unit));
                }

                direction = -closest * (1.0 / distance);
                const auto c = support(direction);
                if (!allowsOverlap(dot(c, direction)))
                    return false;
                const auto winding = cross(b - a, c - a);
                if (winding == 0.0) {
                    // A new collinear point can extend the segment across the origin.
                    const auto ac = length(closestOnSegment(a, c));
                    const auto bc = length(closestOnSegment(b, c));
                    if (std::min(ac, bc) >= distance)
                        return conservative;
                    if (ac <= bc)
                        b = c;
                    else
                        a = c;
                    continue;
                }
                const std::array<P, 3> triangle { a, b, c };
                double best = std::numeric_limits<double>::infinity();
                bool outside = false;
                bool touching = false;
                P boundaryNormal {};
                P nextA {}, nextB {};
                for (std::size_t i = 0; i < triangle.size(); ++i) {
                    const auto start = triangle[i];
                    const auto end = triangle[(i + 1) % triangle.size()];
                    const auto edge = end - start;
                    const auto axis = normal(edge) * ((winding > 0.0 ? 1.0 : -1.0) / length(edge));
                    const auto side = dot(-start, axis);
                    if (side > 0.0) {
                        outside = true;
                        const auto closestEdge = closestOnSegment(start, end);
                        const auto squared = dot(closestEdge, closestEdge);
                        if (squared < best) {
                            best = squared;
                            nextA = start;
                            nextB = end;
                        }
                    } else if (side >= -epsilon) {
                        touching = true;
                        boundaryNormal = axis;
                    }
                }
                if (!outside) {
                    return !touching ||
                        allowsOverlap(dot(support(boundaryNormal), boundaryNormal));
                }
                a = nextA;
                b = nextB;
            }
            return conservative;
        }

        bool piecesOverlap(
            const Piece& a,
            const Transform& aTransform,
            const Bounds& aBounds,
            const Piece& b,
            const Transform& bTransform,
            const Bounds& bBounds,
            bool conservative
        ) {
            if (!overlaps(aBounds, bBounds))
                return false;
            if (a.isRectangle && b.isRectangle && aTransform.x.y == 0.0 &&
                aTransform.y.x == 0.0 && bTransform.x.y == 0.0 && bTransform.y.x == 0.0)
                return true;
            const double epsilon = precision(aBounds, bBounds);
            if (a.radius == 0.0 && b.radius == 0.0) {
                const double threshold = conservative ? -epsilon : epsilon;
                return !separatedOnEdges(a, aTransform, b, bTransform, threshold) &&
                    !separatedOnEdges(b, bTransform, a, aTransform, threshold);
            }
            const auto translation = aTransform.origin - bTransform.origin;
            return roundedOverlap([&](P direction) {
                return translation + a.support(aTransform, direction) -
                    b.support(bTransform, -direction);
            }, epsilon, conservative);
        }

        Bounds localBounds(const CollisionLayerData& data) {
            if (const auto* simple = std::get_if<SimpleCollisionShape>(&data))
                return toPiece(*simple).bounds({});
            if (const auto* vector = std::get_if<VectorCollisionPaths>(&data))
                return vector->mesh ? vector->mesh->bounds : Bounds {};
            if (const auto* mask = std::get_if<PixelCollisionMask>(&data)) {
                return { {}, { static_cast<double>(mask->width), static_cast<double>(mask->height) } };
            }
            Bounds bounds;
            if (const auto* compound = std::get_if<CompoundCollisionShapes>(&data)) {
                for (const auto& shape : compound->shapes) {
                    const auto box = toPiece(shape).bounds({});
                    bounds.add(box.low);
                    bounds.add(box.high);
                }
            }
            return bounds;
        }

        bool encloses(const CollisionLayerData& earlier, const Bounds& finest) {
            const auto* simple = std::get_if<SimpleCollisionShape>(&earlier);
            if (!simple)
                return false;
            for (const auto point : corners(finest)) {
                if (const auto* circle = std::get_if<CollisionCircle>(simple)) {
                    if (length(point - asPoint(circle->center)) > circle->radius)
                        return false;
                } else {
                    const auto& rect = std::get<CollisionRect>(*simple);
                    const auto low = asPoint(rect.position);
                    const auto high = low + P { rect.width, rect.height };
                    if (point.x < low.x || point.x > high.x || point.y < low.y || point.y > high.y)
                        return false;
                }
            }
            return true;
        }

        template <typename Match>
        bool visitPieces(
            const CollisionLayerData* data,
            const Transform& transform,
            const Bounds& bounds,
            const Bounds& candidate,
            const Match& match
        ) {
            if (!data)
                return match(rectangle(bounds), Transform {}, bounds);
            const auto test = [&](const Piece& piece) {
                const auto box = piece.bounds(transform);
                return overlaps(box, candidate) && match(piece, transform, box);
            };
            if (const auto* simple = std::get_if<SimpleCollisionShape>(data))
                return test(toPiece(*simple));
            if (const auto* compound = std::get_if<CompoundCollisionShapes>(data)) {
                for (const auto& shape : compound->shapes) {
                    if (test(toPiece(shape)))
                        return true;
                }
            } else if (const auto* vector = std::get_if<VectorCollisionPaths>(data)) {
                if (vector->mesh) {
                    for (const auto& strip : vector->mesh->pieces) {
                        if (test(Piece { strip, nullptr, 4, 0.0 }))
                            return true;
                    }
                }
            } else if (const auto* mask = std::get_if<PixelCollisionMask>(data)) {
                const auto local = transform.inverseBounds(candidate);
                const auto height = static_cast<double>(mask->height);
                const int first = static_cast<int>(std::floor(std::clamp(local.low.y, 0.0, height)));
                const int last = static_cast<int>(std::ceil(std::clamp(local.high.y, 0.0, height)));
                for (int y = first; y < last; ++y) {
                    const auto& row = mask->rows[static_cast<std::size_t>(y)];
                    const auto run = std::lower_bound(row.begin(), row.end(), local.low.x,
                        [](const PixelCollisionRun& segment, double x) {
                            return segment.x + segment.length < x;
                        });
                    for (auto it = run; it != row.end() && it->x <= local.high.x; ++it) {
                        if (test(rectangle({
                                { static_cast<double>(it->x), static_cast<double>(y) },
                                { static_cast<double>(it->x + it->length), y + 1.0 }
                            })))
                            return true;
                    }
                }
            }
            return false;
        }

        struct Layer {
            const CollisionLayerData* data;
            Transform transform;
            Bounds bounds;
        };

        bool layerOverlap(
            const Layer& a,
            const Layer& b,
            bool conservative = false
        ) {
            if (!overlaps(a.bounds, b.bounds))
                return false;
            if (a.data && std::holds_alternative<PixelCollisionMask>(*a.data) &&
                (!b.data || !std::holds_alternative<PixelCollisionMask>(*b.data)))
                return layerOverlap(b, a, conservative);
            return visitPieces(a.data, a.transform, a.bounds, b.bounds,
                [&](const Piece& first, const Transform& firstTransform, const Bounds& firstBox) {
                    return visitPieces(b.data, b.transform, b.bounds, firstBox,
                        [&](const Piece& second, const Transform& secondTransform,
                            const Bounds& secondBox) {
                            return piecesOverlap(
                                first, firstTransform, firstBox, second, secondTransform, secondBox,
                                conservative
                            );
                        });
                });
        }

        constexpr auto layerCount = static_cast<std::size_t>(CollisionLayer::Count);
        using Layers = std::array<const CollisionLayerData*, layerCount>;

        int finalIndex(const Layers& layers) {
            for (int i = static_cast<int>(layers.size()) - 1; i >= 0; --i) {
                if (layers[static_cast<std::size_t>(i)])
                    return i;
            }
            return -1;
        }

    }

    bool Sprite::collidesWith(const Sprite& other) const {
        // Choose a stable traversal order so floating-point tie breaking is symmetric.
        if (std::less<const Sprite*>{}(&other, this))
            return other.collidesWith(*this);

        Layers first {}, second {};
        for (std::size_t i = 0; i < first.size(); ++i) {
            first[i] = getCollisionLayer(static_cast<CollisionLayer>(i));
            second[i] = other.getCollisionLayer(static_cast<CollisionLayer>(i));
        }
        const auto lastFirst = finalIndex(first);
        const auto lastSecond = finalIndex(second);
        if (lastFirst < 0 || lastSecond < 0)
            return false;

        const auto matrix = [](const Sprite& sprite) -> std::optional<Transform> {
            const auto& rect = sprite.textureViews[sprite.frameIndex].getTextureRect();
            const auto width = sprite.getWidth();
            const auto height = sprite.getHeight();
            if (rect.width <= 0 || rect.height <= 0 || width == 0.0f || height == 0.0f ||
                sprite.scale.x == 0.0f || sprite.scale.y == 0.0f)
                return std::nullopt;
            if (!std::isfinite(sprite.position.x) || !std::isfinite(sprite.position.y))
                throw std::invalid_argument { "Sprite collision position must be finite" };
            const auto angle = std::fmod(static_cast<double>(sprite.rotation), 360.0) *
                0.017453292519943295;
            const P x { std::cos(angle), std::sin(angle) };
            const P y { -x.y, x.x };
            const auto pivot = asPoint(sprite.origin);
            const auto offset = asPoint(sprite.position) + pivot -
                x * (pivot.x * sprite.scale.x) - y * (pivot.y * sprite.scale.y);
            return Transform { offset, x * (static_cast<double>(width) / rect.width * sprite.scale.x),
                y * (static_cast<double>(height) / rect.height * sprite.scale.y) };
        };

        const auto a = matrix(*this);
        const auto b = matrix(other);
        if (!a || !b)
            return false;
        const auto* finalA = first[static_cast<std::size_t>(lastFirst)];
        const auto* finalB = second[static_cast<std::size_t>(lastSecond)];
        const auto localA = localBounds(*finalA);
        const auto localB = localBounds(*finalB);
        const auto boundsA = a->enclose(localA);
        const auto boundsB = b->enclose(localB);
        if (!overlaps(boundsA, boundsB))
            return false;

        const auto proxy = [](const CollisionLayerData* selected, const CollisionLayerData* finest,
            const Transform& transform, const Bounds& local, const Bounds& world) {
            if (selected == finest || encloses(*selected, local))
                return Layer { selected, transform, transform.enclose(localBounds(*selected)) };
            return Layer { nullptr, {}, world };
        };

        const CollisionLayerData* selectedA = nullptr;
        const CollisionLayerData* selectedB = nullptr;
        const auto last = static_cast<std::size_t>(std::max(lastFirst, lastSecond));
        for (std::size_t i = 0; i < last; ++i) {
            if (!first[i] && !second[i])
                continue;
            if (first[i])
                selectedA = first[i];
            if (second[i])
                selectedB = second[i];
            if (!selectedA || !selectedB)
                continue;
            const auto coarseA = proxy(selectedA, finalA, *a, localA, boundsA);
            const auto coarseB = proxy(selectedB, finalB, *b, localB, boundsB);
            // The broad-phase bounds have already overlapped.
            if ((coarseA.data || coarseB.data) && !layerOverlap(coarseA, coarseB, true))
                return false;
        }

        return layerOverlap({ finalA, *a, boundsA }, { finalB, *b, boundsB });
    }

}
