#include "Artwork.hpp"
#include "CollisionJson.hpp"

#include <SDL3_image/SDL_image.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace collision_editor {
    namespace {

        using Json = kit2d::detail::CollisionJson;
        using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

        Surface readImage(const fs::path& path) {
            const auto filename = path.u8string();
            auto* input = SDL_IOFromFile(filename.c_str(), "rb");
            Surface original { input ? IMG_Load_IO(input, true) : nullptr, SDL_DestroySurface };
            if (!original)
                throw std::runtime_error { "Cannot load " + filename + ": " + SDL_GetError() };
            Surface surface { SDL_ConvertSurface(original.get(), SDL_PIXELFORMAT_RGBA32),
                SDL_DestroySurface };
            if (!surface)
                throw std::runtime_error { SDL_GetError() };
            return surface;
        }

        Frame imageFrame(SDL_Renderer* renderer, kit2d::CollisionFrameId id, SDL_Surface* image) {
            Frame frame { id, Mask { image->w, image->h } };
            frame.texture.reset(SDL_CreateTextureFromSurface(renderer, image));
            if (!frame.texture)
                throw std::runtime_error { SDL_GetError() };
            SDL_SetTextureBlendMode(frame.texture.get(), SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(frame.texture.get(), SDL_SCALEMODE_NEAREST);

            if (!SDL_LockSurface(image))
                throw std::runtime_error { SDL_GetError() };
            const auto* pixels = static_cast<const std::uint8_t*>(image->pixels);
            for (int y = 0; y < image->h; ++y) {
                for (int x = 0; x < image->w; ++x)
                    frame.alpha.at(x, y) = pixels[y * image->pitch + x * 4 + 3] != 0;
            }
            SDL_UnlockSurface(image);
            return frame;
        }

        void appendImage(
            Artwork& artwork,
            SDL_Renderer* renderer,
            const fs::path& path,
            const fs::path& logicalPath
        ) {
            auto name = (logicalPath.parent_path() / logicalPath.stem()).generic_u8string();
            const auto base = logicalPath.stem().u8string();
            const auto separator = base.find_last_of('_');
            kit2d::CollisionFrameId id;
            if (separator != std::string::npos && separator > 0 && separator + 1 < base.size()) {
                const auto suffix = std::string_view(base).substr(separator + 1);
                if (std::all_of(suffix.begin(), suffix.end(), [](char c) {
                    return c >= '0' && c <= '9';
                })) {
                    int number = 0;
                    const auto parsed = std::from_chars(suffix.data(), suffix.data() + suffix.size(),
                        number);
                    if (parsed.ec != std::errc {})
                        throw std::runtime_error { "Frame number is too large in " + name };
                    id = static_cast<std::uint32_t>(number);
                    name.resize(name.size() - (base.size() - separator));
                }
            }
            auto image = readImage(path);
            artwork[name].push_back(imageFrame(renderer, id, image.get()));
        }

        const Json& field(const Json& json, const char* name) {
            return std::get<Json::Object>(json.value).at(name);
        }

        int integer(const Json& json, int minimum = 0) {
            const auto value = std::get<double>(json.value);
            if (value < minimum || value > std::numeric_limits<int>::max() ||
                std::floor(value) != value)
                throw std::invalid_argument { "Atlas numbers must be integers in range" };
            return static_cast<int>(value);
        }

        void appendAtlas(Artwork& artwork, SDL_Renderer* renderer, const fs::path& path) {
            try {
                const auto text = readText(path);
                const auto manifest = kit2d::detail::CollisionJsonParser(text).parse();
                if (integer(field(manifest, "version")) != 1)
                    throw std::invalid_argument { "Unsupported atlas version" };
                const auto& pages = std::get<Json::Array>(field(manifest, "pages").value);
                const auto& regions = std::get<Json::Array>(field(manifest, "regions").value);
                std::vector<Surface> images;
                for (const auto& page : pages) {
                    const auto& image = std::get<std::string>(field(page, "image").value);
                    images.push_back(readImage(path.parent_path() / fs::u8path(image)));
                    auto* surface = images.back().get();
                    if (surface->w != integer(field(page, "width"), 1) ||
                        surface->h != integer(field(page, "height"), 1))
                        throw std::invalid_argument { "Atlas page dimensions differ from the image" };
                    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_NONE);
                }

                for (const auto& region : regions) {
                    const auto& name = std::get<std::string>(field(region, "name").value);
                    if (name.empty())
                        throw std::invalid_argument { "Atlas regions need a sprite name" };
                    const auto& frame = field(region, "frame");
                    kit2d::CollisionFrameId id;
                    if (!std::holds_alternative<std::monostate>(frame.value))
                        id = static_cast<std::uint32_t>(integer(frame));
                    auto* page = images.at(integer(field(region, "page"))).get();
                    SDL_Rect bounds { integer(field(region, "x")), integer(field(region, "y")),
                        integer(field(region, "width"), 1), integer(field(region, "height"), 1) };
                    if (bounds.w > page->w - bounds.x || bounds.h > page->h - bounds.y)
                        throw std::invalid_argument { "Atlas region is outside its page" };
                    Surface image { SDL_CreateSurface(bounds.w, bounds.h, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface };
                    if (!image || !SDL_BlitSurface(page, &bounds, image.get(), nullptr))
                        throw std::runtime_error { SDL_GetError() };
                    artwork[name].push_back(imageFrame(renderer, id, image.get()));
                }
            } catch (const std::exception& error) {
                throw std::runtime_error { "Cannot import atlas " + path.u8string() + ": " +
                    error.what() };
            }
        }

    }

    bool isImage(const fs::path& path) {
        auto extension = path.extension().u8string();
        for (auto& ch : extension)
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return extension == ".png" || extension == ".jpg" || extension == ".jpeg" ||
            extension == ".bmp";
    }

    Artwork loadArtwork(SDL_Renderer* renderer, const std::vector<fs::path>& paths) {
        Artwork artwork;
        for (const auto& path : paths) {
            if (fs::is_directory(path)) {
                for (const auto& file : fs::recursive_directory_iterator(path)) {
                    if (file.is_regular_file() && isImage(file.path()))
                        appendImage(artwork, renderer, file.path(), fs::relative(file.path(), path));
                }
            } else if (isImage(path)) {
                appendImage(artwork, renderer, path, path.filename());
            } else if (path.extension() == ".json") {
                appendAtlas(artwork, renderer, path);
            } else {
                throw std::runtime_error { "Open a sprite image, image folder, or atlas.json" };
            }
        }
        if (artwork.empty())
            throw std::runtime_error { "No sprite frames found" };
        for (auto& entry : artwork) {
            auto& frames = entry.second;
            std::sort(frames.begin(), frames.end(), [](const Frame& a, const Frame& b) {
                return a.id < b.id;
            });
            if (frames.size() > 1 && !frames.front().id)
                throw std::runtime_error { "Number every frame of " + entry.first + " with _N" };
            if (std::adjacent_find(frames.begin(), frames.end(), [](const Frame& a, const Frame& b) {
                return a.id == b.id;
            }) != frames.end())
                throw std::runtime_error { "Duplicate frame for " + entry.first };
        }
        return artwork;
    }

}
