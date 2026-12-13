#include "AtlasManifest.hpp"
#include "AssetJson.hpp"
#include "FileIO.hpp"
#include "kit2d/core/Files.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>

namespace kit2d::detail {
    namespace fs = std::filesystem;
    namespace {
        const AssetJson& member(const AssetJson& value, const char* key) {
            return std::get<AssetJson::Object>(value.value).at(key);
        }

        unsigned number(const AssetJson& value, unsigned minimum, unsigned maximum) {
            const double n = std::get<double>(value.value);
            if (n < minimum || n > maximum || std::floor(n) != n)
                throw std::invalid_argument { "Atlas integer outside allowed range" };
            return static_cast<unsigned>(n);
        }

        int dimension(const AssetJson& value, const char* key, int minimum = 0) {
            return static_cast<int>(number(member(value, key), minimum, std::numeric_limits<int>::max()));
        }

        void chargePixels(int w, int h, std::size_t& remaining) {
            if (static_cast<std::size_t>(w) > remaining / h)
                throw std::invalid_argument { "Atlas exceeds decoded pixel budget" };
            remaining -= static_cast<std::size_t>(w) * h;
        }

        fs::path pagePath(const fs::path& directory, const std::string& image, bool trusted) {
            if (image.empty() || image.find('\0') != std::string::npos)
                throw std::invalid_argument { "Invalid atlas image name" };
            const auto relative = fs::u8path(image);
            if (trusted)
                return directory / relative;
            if (relative.has_root_path() || image.find_first_of("\\:") != std::string::npos ||
                    std::find(relative.begin(), relative.end(), "..") != relative.end())
                throw std::invalid_argument { "Atlas image must be inside the manifest directory" };
            const auto page = directory / relative;
            // Packaged Android assets may have no corresponding filesystem entry.
            if (fs::exists(page)) {
                const auto base = fs::canonical(directory.empty() ? fs::path(".") : directory);
                const auto inside = fs::canonical(page).lexically_relative(base);
                if (inside.empty() || *inside.begin() == "..")
                    throw std::invalid_argument { "Atlas image resolves outside the manifest directory" };
            }
            return page;
        }

        void verifyPng(const AtlasPage& page) {
            const auto bytes = readPrefix(page.path.u8string().c_str(), 24);
            constexpr unsigned char header[] = {137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
            if (bytes.size() != 24 || std::memcmp(bytes.data(), header, sizeof header))
                throw std::invalid_argument { "Atlas pages must have a PNG image header" };
            const auto word = [&](int start) {
                std::uint32_t value = 0;
                for (int i = start; i < start + 4; ++i)
                    value = (value << 8) | static_cast<unsigned char>(bytes[i]);
                return value;
            };
            if (word(16) != static_cast<unsigned>(page.width) || word(20) != static_cast<unsigned>(page.height))
                throw std::invalid_argument { "Atlas page dimensions differ from image header" };
        }
    }

    AtlasManifest readAtlas(const fs::path& path, const ImportLimits& limits, bool trustedPages) {
        try {
            const auto text = readFile(path.u8string().c_str(), limits.jsonBytes);
            const auto manifest = AssetJsonParser(text, limits).parse();
            number(member(manifest, "version"), 1, 1);
            const auto& pages = std::get<AssetJson::Array>(member(manifest, "pages").value);
            const auto& regions = std::get<AssetJson::Array>(member(manifest, "regions").value);
            if (pages.empty() || regions.empty() || pages.size() > limits.entries ||
                    regions.size() > limits.entries - pages.size())
                throw std::invalid_argument { "Empty atlas or too many pages and regions" };
            AtlasManifest result;
            auto remaining = limits.pixels;
            for (const auto& page : pages) {
                const auto& image = std::get<std::string>(member(page, "image").value);
                AtlasPage p { pagePath(path.parent_path(), image, trustedPages),
                    dimension(page, "width", 1), dimension(page, "height", 1) };
                chargePixels(p.width, p.height, remaining);
                if (!trustedPages)
                    verifyPng(p);
                result.pages.push_back(std::move(p));
            }
            std::map<std::string, std::set<std::optional<std::uint32_t>>> names;
            for (const auto& region : regions) {
                AtlasRegion r;
                r.name = std::get<std::string>(member(region, "name").value);
                const auto& frame = member(region, "frame");
                if (!std::holds_alternative<std::monostate>(frame.value))
                    r.frame = number(frame, 0, std::numeric_limits<std::uint32_t>::max());
                auto& ids = names[r.name];
                if (r.name.empty() || !ids.insert(r.frame).second || (ids.size() > 1 && !*ids.begin()))
                    throw std::invalid_argument { "Duplicate, mixed, or unnamed atlas region" };
                r.page = dimension(region, "page");
                const auto& p = result.pages.at(r.page);
                r.bounds = {dimension(region, "x"), dimension(region, "y"),
                    dimension(region, "width", 1), dimension(region, "height", 1)};
                if (r.bounds.width > p.width - r.bounds.x || r.bounds.height > p.height - r.bounds.y)
                    throw std::invalid_argument { "Atlas region outside its page" };
                chargePixels(r.bounds.width, r.bounds.height, remaining);
                result.regions.push_back(std::move(r));
            }
            return result;
        } catch (const std::exception& e) {
            throw std::runtime_error { path.u8string() + ": " + e.what() };
        }
    }
}
