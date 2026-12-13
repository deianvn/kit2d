#include "kit2d/sprite/CollisionMasks.hpp"
#include "CollisionGeometry.hpp"
#include "kit2d/core/Files.hpp"
#include "../core/AssetJson.hpp"
#include "CollisionProfileReader.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>

namespace kit2d {
    namespace {

        using Json = detail::AssetJson;
        constexpr std::array<std::string_view, 4> names { "simple", "compound", "vector", "pixel" };
        using Layers = detail::CollisionLayers;

        struct Node {
            const Json& json;
            std::string path;
            std::size_t& work;

            [[noreturn]] void fail(const std::string& message) const {
                throw std::invalid_argument { path + ": " + message };
            }

            template <typename T>
            const T& as(const char* type) const {
                const auto* value = std::get_if<T>(&json.value);
                if (!value)
                    fail(std::string("expected ") + type);
                return *value;
            }

            const Json::Object& object() const {
                return as<Json::Object>("an object");
            }

            const Json::Array& array() const {
                return as<Json::Array>("an array");
            }

            Node member(std::string_view key) const {
                const auto& obj = object();
                const auto field = obj.find(key);
                if (field == obj.end())
                    fail("missing property '" + std::string(key) + "'");
                return child(field->second, key);
            }

            Node child(const Json& value, std::string_view key) const {
                return { value, path + "." + std::string(key), work };
            }

            Node element(std::size_t index) const {
                return { array().at(index), path + "[" + std::to_string(index) + "]", work };
            }

            void keys(std::initializer_list<std::string_view> allowed) const {
                for (const auto& field : object()) {
                    if (std::find(allowed.begin(), allowed.end(), field.first) == allowed.end())
                        child(field.second, field.first).fail("unknown property");
                }
            }

            float number() const {
                const auto value = as<double>("a number");
                if (std::abs(value) > std::numeric_limits<float>::max())
                    fail("number is outside the float range");
                return static_cast<float>(value);
            }

            float positive() const {
                const auto value = number();
                if (value <= 0.0f)
                    fail("expected a positive number");
                return value;
            }

            int integer(int minimum = 0) const {
                const auto value = as<double>("an integer");
                if (std::floor(value) != value || value < minimum ||
                    value > std::numeric_limits<int>::max())
                    fail("integer out of range");
                return static_cast<int>(value);
            }
        };

        Vec2 point(const Node& node) {
            if (node.array().size() != 2)
                node.fail("expected a two-coordinate point");
            return { node.element(0).number(), node.element(1).number() };
        }

        double cross(const Vec2& a, const Vec2& b, const Vec2& c) {
            const double abX = static_cast<double>(b.x) - a.x;
            const double abY = static_cast<double>(b.y) - a.y;
            const double acX = static_cast<double>(c.x) - a.x;
            const double acY = static_cast<double>(c.y) - a.y;
            return abX * acY - abY * acX;
        }

        CollisionShape shape(const Node& node, bool simple) {
            const auto& type = node.member("type").as<std::string>("a shape name");
            if (type == "rect") {
                node.keys({ "type", "x", "y", "width", "height" });
                return CollisionRect { { node.member("x").number(), node.member("y").number() },
                    node.member("width").positive(), node.member("height").positive() };
            }
            if (type == "circle") {
                node.keys({ "type", "x", "y", "radius" });
                return CollisionCircle { { node.member("x").number(), node.member("y").number() },
                    node.member("radius").positive() };
            }
            if (simple)
                node.fail("the simple layer requires a rect or circle");
            if (type == "capsule") {
                node.keys({ "type", "start", "end", "radius" });
                return CollisionCapsule { point(node.member("start")), point(node.member("end")),
                    node.member("radius").positive() };
            }
            if (type == "polygon") {
                node.keys({ "type", "points" });
                const auto pointsNode = node.member("points");
                const auto count = pointsNode.array().size();
                if (count < 3 || count > 256)
                    pointsNode.fail("expected 3 to 256 vertices");
                if (count * count > node.work)
                    node.fail("polygon validation exceeds geometry work budget");
                node.work -= count * count;
                CollisionPolygon polygon;
                for (std::size_t index = 0; index < count; ++index)
                    polygon.points.push_back(point(pointsNode.element(index)));
                const auto& points = polygon.points;
                const bool clockwise = cross(points[0], points[1], points[2]) > 0.0;
                for (std::size_t i = 0; i < count; ++i) {
                    const auto next = (i + 1) % count;
                    for (std::size_t j = 0; j < count; ++j) {
                        if (j == i || j == next)
                            continue;
                        const auto side = cross(points[i], points[next], points[j]);
                        if (side == 0.0 || (side > 0.0) != clockwise)
                            pointsNode.fail("expected a strictly convex polygon in winding order");
                    }
                }
                return polygon;
            }
            node.fail("unknown shape type '" + type + "'");
        }

        VectorCollisionPaths paths(const Node& node) {
            node.keys({ "paths" });
            const auto list = node.member("paths");
            if (list.array().empty())
                list.fail("expected at least one contour");
            VectorCollisionPaths result;
            using Command = CollisionPathCommand;
            using Op = Command::Op;
            for (std::size_t index = 0; index < list.array().size(); ++index) {
                const auto contour = list.element(index);
                const auto count = contour.array().size();
                if (count < 3)
                    contour.fail("expected moveTo, a segment, and close");
                std::vector<Command> commands;
                for (std::size_t i = 0; i < count; ++i) {
                    const auto command = contour.element(i);
                    const auto& op = command.member("op").as<std::string>("a command name");
                    if (i == 0 && op == "moveTo") {
                        command.keys({ "op", "to" });
                        commands.push_back({ Op::MoveTo, point(command.member("to")), {}, {} });
                    } else if (i == count - 1 && op == "close") {
                        command.keys({ "op" });
                        commands.push_back({ Op::Close, {}, {}, {} });
                    } else if (i == 0 || i == count - 1) {
                        command.fail("each contour must start with moveTo and end with close");
                    } else if (op == "lineTo") {
                        command.keys({ "op", "to" });
                        commands.push_back({ Op::LineTo, point(command.member("to")), {}, {} });
                    } else if (op == "quadraticTo" || op == "cubicTo") {
                        const bool cubic = op == "cubicTo";
                        if (cubic)
                            command.keys({ "op", "to", "control", "control2" });
                        else
                            command.keys({ "op", "to", "control" });
                        commands.push_back({ cubic ? Op::CubicTo : Op::QuadraticTo,
                            point(command.member("to")), point(command.member("control")),
                            cubic ? point(command.member("control2")) : Vec2 {} });
                    } else {
                        command.fail("expected lineTo, quadraticTo, or cubicTo");
                    }
                }
                result.paths.push_back(std::move(commands));
            }
            try {
                result.mesh = detail::tessellate(result, node.work);
            } catch (const std::invalid_argument& error) {
                node.fail(error.what());
            }
            return result;
        }

        PixelCollisionMask pixelMask(const Node& node) {
            node.keys({ "width", "height", "rows" });
            PixelCollisionMask result { node.member("width").integer(1),
                node.member("height").integer(1), {} };
            const auto rows = node.member("rows");
            if (rows.array().size() != static_cast<std::size_t>(result.height))
                rows.fail("row count must match mask height");
            for (std::size_t y = 0; y < rows.array().size(); ++y) {
                const auto row = rows.element(y);
                auto& runs = result.rows.emplace_back();
                int end = 0;
                for (std::size_t i = 0; i < row.array().size(); ++i) {
                    const auto run = row.element(i);
                    if (run.array().size() != 2)
                        run.fail("expected [x, length]");
                    const int x = run.element(0).integer();
                    const int length = run.element(1).integer(1);
                    if (x < end || x > result.width || length > result.width - x)
                        run.fail("runs must be ordered, non-overlapping, and inside the row");
                    runs.push_back({ x, length });
                    end = x + length;
                }
            }
            return result;
        }

        Layers layers(const Node& node) {
            Layers result {};
            for (const auto& field : node.object()) {
                const auto entry = node.child(field.second, field.first);
                const auto name = std::find(names.begin(), names.end(), field.first);
                if (name == names.end())
                    entry.fail("unknown collision layer");
                auto& data = result[static_cast<std::size_t>(name - names.begin())];
                if (const auto* value = std::get_if<bool>(&entry.json.value)) {
                    if (*value)
                        entry.fail("use false to disable, or supply layer data");
                    data = std::monostate {};
                    continue;
                }
                switch (static_cast<CollisionLayer>(name - names.begin())) {
                case CollisionLayer::Simple: {
                    const auto simple = shape(entry, true);
                    if (const auto* rect = std::get_if<CollisionRect>(&simple))
                        data = SimpleCollisionShape { *rect };
                    else
                        data = SimpleCollisionShape { std::get<CollisionCircle>(simple) };
                    break;
                }
                case CollisionLayer::Compound: {
                    entry.keys({ "shapes" });
                    const auto shapes = entry.member("shapes");
                    if (shapes.array().empty())
                        shapes.fail("expected at least one shape");
                    CompoundCollisionShapes compound;
                    for (std::size_t i = 0; i < shapes.array().size(); ++i)
                        compound.shapes.push_back(shape(shapes.element(i), false));
                    data = std::move(compound);
                    break;
                }
                case CollisionLayer::Vector:
                    data = paths(entry);
                    break;
                case CollisionLayer::Pixel:
                    data = pixelMask(entry);
                    break;
                case CollisionLayer::Count:
                    break;
                }
            }
            return result;
        }

        std::uint32_t parseFrameId(std::string_view key, const Node& node) {
            std::uint32_t id = 0;
            const auto parsed = std::from_chars(key.data(), key.data() + key.size(), id);
            if (parsed.ec != std::errc {} || parsed.ptr != key.data() + key.size() ||
                (key.size() > 1 && key.front() == '0'))
                node.fail("expected a non-negative frame ID without leading zeros");
            return id;
        }

    }

    const std::string& CollisionProfile::getName() const {
        return name;
    }

    const CollisionLayerData* CollisionProfile::getLayer(
        CollisionLayer layer, CollisionFrameId frame
    ) const {
        const auto index = static_cast<std::size_t>(layer);
        if (index >= layerCount)
            throw std::out_of_range { "Invalid collision layer" };
        const auto* value = &shared[index];
        if (frame) {
            const auto found = frames.find(*frame);
            if (found != frames.end() && found->second[index])
                value = &found->second[index];
        }
        return *value && !std::holds_alternative<std::monostate>(**value) ? &**value : nullptr;
    }

    void detail::readCollisionProfiles(std::string_view json, const CollisionProfileConsumer& consume,
        const ImportLimits& limits) {
        const auto data = detail::AssetJsonParser(json, limits).parse();
        auto work = limits.geometryWork;
        const Node root { data, "collisions", work };
        root.keys({ "version", "sprites" });
        if (root.member("version").integer() != 1)
            root.member("version").fail("unsupported schema version");
        const auto sprites = root.member("sprites");
        if (sprites.object().size() > limits.entries)
            sprites.fail("too many sprites");
        auto remainingFrames = limits.entries - sprites.object().size();
        for (const auto& entry : sprites.object()) {
            const auto sprite = sprites.child(entry.second, entry.first);
            if (entry.first.empty())
                sprite.fail("sprite name must not be empty");
            sprite.keys({ "shared", "frames" });
            ParsedCollisionProfile profile;
            const auto shared = sprite.object().find("shared");
            if (shared != sprite.object().end())
                profile.shared = layers(sprite.child(shared->second, "shared"));
            const auto overrides = sprite.object().find("frames");
            if (overrides != sprite.object().end()) {
                const auto frames = sprite.child(overrides->second, "frames");
                if (frames.object().size() > remainingFrames)
                    frames.fail("too many frame overrides");
                remainingFrames -= frames.object().size();
                for (const auto& frame : frames.object()) {
                    const auto node = frames.child(frame.second, frame.first);
                    profile.frames.emplace(parseFrameId(frame.first, node), layers(node));
                }
            }
            consume(entry.first, std::move(profile));
        }
    }

    CollisionMasks CollisionMasks::fromJson(std::string_view json) {
        return fromJson(json, {});
    }

    CollisionMasks CollisionMasks::fromJson(std::string_view json, const ImportLimits& limits) {
        CollisionMasks result;
        detail::readCollisionProfiles(json, [&](const std::string& name, detail::ParsedCollisionProfile&& parsed) {
            auto profile = std::make_shared<CollisionProfile>();
            profile->name = name;
            profile->shared = std::move(parsed.shared);
            profile->frames = std::move(parsed.frames);
            result.profiles.emplace(name, std::move(profile));
        }, limits);
        return result;
    }

    CollisionMasks CollisionMasks::loadFromFile(const char* path) {
        return loadFromFile(path, {});
    }

    CollisionMasks CollisionMasks::loadFromFile(const char* path, const ImportLimits& limits) {
        const auto json = readFile(path, limits.jsonBytes);
        try {
            return fromJson(json, limits);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument { std::string(path) + ": " + error.what() };
        }
    }

    std::shared_ptr<const CollisionProfile> CollisionMasks::getProfile(std::string_view name) const {
        const auto found = profiles.find(name);
        if (found == profiles.end())
            throw std::out_of_range { "Unknown collision sprite: " + std::string(name) };
        return found->second;
    }

}
