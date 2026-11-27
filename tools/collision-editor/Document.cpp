#include "Document.hpp"
#include "CollisionJson.hpp"

#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>
#include <type_traits>

namespace collision_editor {
    namespace {

        using namespace kit2d;
        using Json = kit2d::detail::CollisionJson;

        void writeString(std::ostream& out, std::string_view value) {
            out << '"';
            for (unsigned char ch : value) {
                if (ch == '"' || ch == '\\')
                    out << '\\' << ch;
                else if (ch < 0x20) {
                    constexpr char hex[] = "0123456789abcdef";
                    out << "\\u00" << hex[ch >> 4] << hex[ch & 15];
                } else
                    out << ch;
            }
            out << '"';
        }

        void writePoint(std::ostream& out, Vec2 point) {
            out << '[' << point.x << ", " << point.y << ']';
        }

        void writeShape(std::ostream& out, const CollisionShape& shape) {
            std::visit([&](const auto& value) {
                using T = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T, CollisionRect>) {
                    out << "{\"type\": \"rect\", \"x\": " << value.position.x << ", \"y\": "
                        << value.position.y << ", \"width\": " << value.width << ", \"height\": "
                        << value.height << '}';
                } else if constexpr (std::is_same_v<T, CollisionCircle>) {
                    out << "{\"type\": \"circle\", \"x\": " << value.center.x << ", \"y\": "
                        << value.center.y << ", \"radius\": " << value.radius << '}';
                } else if constexpr (std::is_same_v<T, CollisionCapsule>) {
                    out << "{\"type\": \"capsule\", \"start\": ";
                    writePoint(out, value.start);
                    out << ", \"end\": ";
                    writePoint(out, value.end);
                    out << ", \"radius\": " << value.radius << '}';
                } else {
                    out << "{\"type\": \"polygon\", \"points\": [";
                    const char* separator = "";
                    for (auto point : value.points) {
                        out << separator;
                        writePoint(out, point);
                        separator = ", ";
                    }
                    out << "]}";
                }
            }, shape);
        }

        void writePath(std::ostream& out, const std::vector<CollisionPathCommand>& path) {
            using Op = CollisionPathCommand::Op;
            constexpr std::array names { "moveTo", "lineTo", "quadraticTo", "cubicTo", "close" };
            const char* separator = "";
            out << '[';
            for (const auto& command : path) {
                out << separator << "{\"op\": \"" << names.at(static_cast<std::size_t>(command.op))
                    << '"';
                if (command.op != Op::Close) {
                    out << ", \"to\": ";
                    writePoint(out, command.to);
                }
                if (command.op == Op::QuadraticTo || command.op == Op::CubicTo) {
                    out << ", \"control\": ";
                    writePoint(out, command.control);
                }
                if (command.op == Op::CubicTo) {
                    out << ", \"control2\": ";
                    writePoint(out, command.control2);
                }
                out << '}';
                separator = ", ";
            }
            out << ']';
        }

        void writeLayer(std::ostream& out, const CollisionLayerData& data, const std::string& indent) {
            if (const auto* simple = std::get_if<SimpleCollisionShape>(&data)) {
                std::visit([&](const auto& shape) { writeShape(out, shape); }, *simple);
            } else if (const auto* compound = std::get_if<CompoundCollisionShapes>(&data)) {
                out << "{\"shapes\": [";
                const char* separator = "";
                for (const auto& shape : compound->shapes) {
                    out << separator << '\n' << indent << "  ";
                    writeShape(out, shape);
                    separator = ",";
                }
                out << '\n' << indent << "]}";
            } else if (const auto* paths = std::get_if<VectorCollisionPaths>(&data)) {
                out << "{\"paths\": [";
                const char* separator = "";
                for (const auto& path : paths->paths) {
                    out << separator << '\n' << indent << "  ";
                    writePath(out, path);
                    separator = ",";
                }
                out << '\n' << indent << "]}";
            } else if (const auto* mask = std::get_if<PixelCollisionMask>(&data)) {
                out << "{\"width\": " << mask->width << ", \"height\": " << mask->height
                    << ", \"rows\": [";
                const char* rowSeparator = "";
                for (const auto& row : mask->rows) {
                    out << rowSeparator << '\n' << indent << "  [";
                    const char* runSeparator = "";
                    for (const auto run : row) {
                        out << runSeparator << '[' << run.x << ", " << run.length << ']';
                        runSeparator = ", ";
                    }
                    out << ']';
                    rowSeparator = ",";
                }
                out << '\n' << indent << "]}";
            } else {
                out << "false";
            }
        }

        void writeLayers(std::ostream& out, const Layers& layers, const std::string& indent) {
            out << '{';
            const char* separator = "";
            for (std::size_t i = 0; i < layers.size(); ++i) {
                if (!layers[i])
                    continue;
                out << separator << '\n' << indent << "  ";
                writeString(out, layerKeys[i]);
                out << ": ";
                writeLayer(out, *layers[i], indent + "  ");
                separator = ",";
            }
            if (*separator)
                out << '\n' << indent;
            out << '}';
        }

        void readLayers(const Json& json, const CollisionProfile& profile, CollisionFrameId id,
            Layers& layers) {
            const auto& object = std::get<Json::Object>(json.value);
            for (std::size_t i = 0; i < layerKeys.size(); ++i) {
                if (object.find(layerKeys[i]) == object.end())
                    continue;
                const auto* data = profile.getLayer(static_cast<CollisionLayer>(i), id);
                layers[i] = data ? *data : CollisionLayerData {};
            }
        }

    }

    Layers& Profile::edit(kit2d::CollisionFrameId frame) {
        return frame ? frames[*frame] : shared;
    }

    const Layer& Profile::own(kit2d::CollisionFrameId frame, std::size_t index) const {
        static const Layer missing;
        if (!frame)
            return shared[index];
        const auto found = frames.find(*frame);
        return found == frames.end() ? missing : found->second[index];
    }

    const Layer& Profile::effective(kit2d::CollisionFrameId frame, std::size_t index) const {
        const auto& value = own(frame, index);
        return value ? value : shared[index];
    }

    const Profile& Document::profile(std::string_view name) const {
        static const Profile missing;
        const auto found = profiles.find(name);
        return found == profiles.end() ? missing : found->second;
    }

    std::string readText(const fs::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error { "Cannot open " + path.u8string() };
        std::string contents { std::istreambuf_iterator<char>(file), {} };
        if (file.bad())
            throw std::runtime_error { "Cannot read " + path.u8string() };
        return contents;
    }

    Document Document::open(const fs::path& path) {
        const auto text = readText(path);
        const auto validated = kit2d::CollisionMasks::fromJson(text);
        // The runtime provides resolved layers. Read the explicit JSON keys to preserve inheritance.
        const auto json = kit2d::detail::CollisionJsonParser(text).parse();
        const auto& root = std::get<Json::Object>(json.value);
        const auto& sprites = std::get<Json::Object>(root.at("sprites").value);
        Document document;
        for (const auto& entry : sprites) {
            const auto source = validated.getProfile(entry.first);
            auto& profile = document.profiles[entry.first];
            const auto& fields = std::get<Json::Object>(entry.second.value);
            const auto shared = fields.find("shared");
            if (shared != fields.end())
                readLayers(shared->second, *source, {}, profile.shared);
            const auto frames = fields.find("frames");
            if (frames == fields.end())
                continue;
            for (const auto& frame : std::get<Json::Object>(frames->second.value)) {
                const auto id = static_cast<std::uint32_t>(std::stoull(frame.first));
                readLayers(frame.second, *source, id, profile.frames[id]);
            }
        }
        return document;
    }

    std::string Document::toJson() const {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(std::numeric_limits<float>::max_digits10);
        out << "{\n  \"version\": 1,\n  \"sprites\": {";
        const char* separator = "";
        for (const auto& entry : profiles) {
            out << separator << "\n    ";
            writeString(out, entry.first);
            out << ": {\n      \"shared\": ";
            writeLayers(out, entry.second.shared, "      ");
            if (!entry.second.frames.empty()) {
                out << ",\n      \"frames\": {";
                const char* frameSeparator = "";
                for (const auto& frame : entry.second.frames) {
                    out << frameSeparator << "\n        \"" << frame.first << "\": ";
                    writeLayers(out, frame.second, "        ");
                    frameSeparator = ",";
                }
                out << "\n      }";
            }
            out << "\n    }";
            separator = ",";
        }
        out << "\n  }\n}\n";
        return out.str();
    }

    void Document::save(const fs::path& path) const {
        const auto text = toJson();
        kit2d::CollisionMasks::fromJson(text);

        // Stage the validated file beside the destination for a same-filesystem replacement.
        std::random_device random;
        fs::path temporary;
        do {
            temporary = path.parent_path() / (".kit2d-masks-" + std::to_string(random()));
        } while (!fs::create_directory(temporary));
        const auto staged = temporary / "collisions.json";
        try {
            std::ofstream file(staged, std::ios::binary);
            file.write(text.data(), static_cast<std::streamsize>(text.size()));
            file.close();
            if (!file)
                throw std::runtime_error { "Cannot write " + path.u8string() };
            fs::rename(staged, path);
        } catch (...) {
            std::error_code error;
            fs::remove(staged, error);
            fs::remove(temporary, error);
            throw;
        }
        std::error_code error;
        fs::remove(temporary, error);
    }

}
