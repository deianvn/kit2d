#include "Artwork.hpp"
#include "AtlasManifest.hpp"

#include <SDL3_image/SDL_image.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace collision_editor {
    namespace {

        using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

        Surface readImage(const fs::path& path, std::size_t& pixels) {
            const auto filename = path.u8string();
            auto* input = SDL_IOFromFile(filename.c_str(), "rb");
            Surface original { input ? IMG_Load_IO(input, true) : nullptr, SDL_DestroySurface };
            if (!original)
                throw std::runtime_error { "Cannot load " + filename + ": " + SDL_GetError() };
            if (original->w <= 0 || original->h <= 0 ||
                    static_cast<std::size_t>(original->w) > pixels / original->h)
                throw std::invalid_argument { "Artwork exceeds decoded pixel budget" };
            pixels -= static_cast<std::size_t>(original->w) * original->h;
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
            const fs::path& logicalPath,
            kit2d::ImportLimits& budget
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
            if (!budget.entries)
                throw std::invalid_argument { "Too many artwork frames" };
            --budget.entries;
            auto image = readImage(path, budget.pixels);
            artwork[name].push_back(imageFrame(renderer, id, image.get()));
        }

        void appendAtlas(Artwork& artwork, SDL_Renderer* renderer, const fs::path& path,
            kit2d::ImportLimits& budget, bool trustedPages) {
            const auto manifest = kit2d::detail::readAtlas(path, budget, trustedPages);
            budget.entries -= manifest.pages.size() + manifest.regions.size();
            std::vector<Surface> images;
            for (const auto& page : manifest.pages) {
                auto image = readImage(page.path, budget.pixels);
                if (image->w != page.width || image->h != page.height)
                    throw std::invalid_argument { "Decoded image differs from atlas dimensions" };
                SDL_SetSurfaceBlendMode(image.get(), SDL_BLENDMODE_NONE);
                images.push_back(std::move(image));
            }
            for (const auto& region : manifest.regions) {
                const auto& b = region.bounds;
                budget.pixels -= static_cast<std::size_t>(b.width) * b.height;
                SDL_Rect bounds { b.x, b.y, b.width, b.height };
                Surface image { SDL_CreateSurface(bounds.w, bounds.h, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface };
                if (!image || !SDL_BlitSurface(images[region.page].get(), &bounds, image.get(), nullptr))
                    throw std::runtime_error { SDL_GetError() };
                artwork[region.name].push_back(imageFrame(renderer, region.frame, image.get()));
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

    Artwork loadArtwork(SDL_Renderer* renderer, const std::vector<fs::path>& paths,
        kit2d::ImportLimits budget, bool trustedPages) {
        Artwork artwork;
        for (const auto& path : paths) {
            if (fs::is_directory(path)) {
                for (const auto& file : fs::recursive_directory_iterator(path)) {
                    if (file.is_regular_file() && isImage(file.path()))
                        appendImage(artwork, renderer, file.path(), fs::relative(file.path(), path), budget);
                }
            } else if (isImage(path)) {
                appendImage(artwork, renderer, path, path.filename(), budget);
            } else if (path.extension() == ".json") {
                appendAtlas(artwork, renderer, path, budget, trustedPages);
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
