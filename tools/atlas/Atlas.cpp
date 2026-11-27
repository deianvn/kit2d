#include <SDL.h>
#include <SDL_image.h>

#include <algorithm>
#include <charconv>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace {

    namespace fs = std::filesystem;
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;

    constexpr std::string_view usage =
        "Usage: atlas size=WIDTH:HEIGHT [output=DIRECTORY] [--] INPUT...\n"
        "Pack PNG, JPEG, and BMP files or folders into PNG pages and atlas.json.\n"
        "Folders are scanned recursively. The default output directory is atlas-output.\n";

    struct Options {
        int width { 0 };
        int height { 0 };
        fs::path output { "atlas-output" };
        std::vector<fs::path> inputs;
        bool help { false };
    };

    struct Sprite {
        fs::path file;
        std::string name;
        std::optional<int> frame;
        Surface image { nullptr, SDL_FreeSurface };
        std::size_t page { 0 };
        SDL_Rect rect {};
    };

    struct Page {
        std::vector<SDL_Rect> free;
        std::vector<std::size_t> sprites;
    };

    std::runtime_error error(std::string_view operation, const fs::path& path) {
        return std::runtime_error {
            std::string(operation) + " " + path.u8string() + ": " + SDL_GetError()
        };
    }

    int parseNumber(std::string_view text, std::string_view description) {
        int value = 0;
        if (text.empty())
            throw std::runtime_error { "Invalid " + std::string(description) };
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        if (result.ec != std::errc {} || result.ptr != text.data() + text.size() || value < 0)
            throw std::runtime_error { "Invalid " + std::string(description) };
        return value;
    }

    Options parseOptions(int argc, char** argv) {
        Options options;
        bool literalPaths = false;
        for (int index = 1; index < argc; ++index) {
            std::string_view arg { argv[index] };
            if (arg.empty())
                throw std::runtime_error { "Empty argument" };
            if (!literalPaths && arg == "--") {
                literalPaths = true;
                continue;
            }
            if (!literalPaths && (arg == "--help" || arg == "-h")) {
                options.help = true;
                return options;
            }
            auto option = arg;
            if (option.substr(0, 2) == "--")
                option.remove_prefix(2);
            if (!literalPaths && option.substr(0, 5) == "size=") {
                const auto size = option.substr(5);
                const auto colon = size.find(':');
                if (colon == std::string_view::npos)
                    throw std::runtime_error { "Expected size=WIDTH:HEIGHT" };
                options.width = parseNumber(size.substr(0, colon), "atlas width");
                options.height = parseNumber(size.substr(colon + 1), "atlas height");
                if (!options.width || !options.height)
                    throw std::runtime_error { "Atlas dimensions must be positive" };
                if (options.width > std::numeric_limits<int>::max() / 4 / options.height)
                    throw std::runtime_error { "Atlas dimensions are too large for an RGBA page" };
            } else if (!literalPaths && option.substr(0, 7) == "output=") {
                const auto directory = option.substr(7);
                if (directory.empty())
                    throw std::runtime_error { "Output directory must not be empty" };
                options.output = fs::u8path(directory);
                if (options.output.filename().empty() && options.output.has_relative_path())
                    options.output = options.output.parent_path();
            } else {
                if (!literalPaths && arg.front() == '-')
                    throw std::runtime_error { "Unknown option: " + std::string(arg) };
                options.inputs.push_back(fs::u8path(arg));
            }
        }
        if (!options.width || options.inputs.empty())
            throw std::runtime_error { "Specify a size and at least one input file or folder" };
        return options;
    }

    bool isImage(const fs::path& path) {
        auto extension = path.extension().u8string();
        for (auto& letter : extension)
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        return extension == ".png" || extension == ".jpg" || extension == ".jpeg" ||
            extension == ".bmp";
    }

    Sprite describeSprite(const fs::path& file, const fs::path& logicalPath) {
        auto name = logicalPath.stem().u8string();
        const auto separator = name.find_last_of('_');
        std::optional<int> frame;
        if (separator != std::string::npos && separator > 0 && separator + 1 < name.size()) {
            const std::string_view suffix { name.data() + separator + 1,
                name.size() - separator - 1 };
            if (std::all_of(suffix.begin(), suffix.end(), [](char ch) {
                    return ch >= '0' && ch <= '9';
                })) {
                frame = parseNumber(suffix, "frame number in " + file.u8string());
                name.resize(separator);
            }
        }
        return { file, (logicalPath.parent_path() / fs::u8path(name)).generic_u8string(), frame };
    }

    std::vector<Sprite> collectSprites(const std::vector<fs::path>& inputs) {
        std::vector<Sprite> sprites;
        for (const auto& input : inputs) {
            if (fs::is_directory(input)) {
                for (const auto& entry : fs::recursive_directory_iterator(input)) {
                    if (entry.is_regular_file() && isImage(entry.path())) {
                        sprites.push_back(describeSprite(
                            entry.path(), entry.path().lexically_relative(input)
                        ));
                    }
                }
            } else {
                if (!fs::is_regular_file(input))
                    throw std::runtime_error { "Input is not a file or folder: " + input.u8string() };
                if (!isImage(input))
                    throw std::runtime_error { "Unsupported image extension: " + input.u8string() };
                sprites.push_back(describeSprite(input, input.filename()));
            }
        }
        if (sprites.empty())
            throw std::runtime_error { "No supported images found" };
        std::sort(sprites.begin(), sprites.end(), [](const Sprite& left, const Sprite& right) {
            return std::tie(left.name, left.frame, left.file) <
                std::tie(right.name, right.frame, right.file);
        });
        for (std::size_t index = 1; index < sprites.size(); ++index) {
            const auto& first = sprites[index - 1];
            const auto& second = sprites[index];
            if (first.name == second.name && (first.frame == second.frame || !first.frame)) {
                throw std::runtime_error { "Conflicting sprite names or frames: " +
                    first.file.u8string() + " and " + second.file.u8string() };
            }
        }
        return sprites;
    }

    void loadImage(
        Sprite& sprite,
        int pageWidth,
        int pageHeight
    ) {
        const Surface source { IMG_Load(sprite.file.u8string().c_str()), SDL_FreeSurface };
        if (!source)
            throw error("Cannot load", sprite.file);
        if (source->w <= 0 || source->h <= 0 || source->w > pageWidth || source->h > pageHeight) {
            throw std::runtime_error { "Image does not fit a page: " + sprite.file.u8string() +
                " (" + std::to_string(source->w) + "x" + std::to_string(source->h) + ")" };
        }
        sprite.image.reset(SDL_ConvertSurfaceFormat(source.get(), SDL_PIXELFORMAT_RGBA32, 0));
        if (!sprite.image || SDL_SetSurfaceBlendMode(sprite.image.get(), SDL_BLENDMODE_NONE) < 0)
            throw error("Cannot convert", sprite.file);
    }

    bool contains(const SDL_Rect& outer, const SDL_Rect& inner) {
        return outer.x <= inner.x && outer.y <= inner.y &&
            outer.x + outer.w >= inner.x + inner.w && outer.y + outer.h >= inner.y + inner.h;
    }

    void carve(Page& page, const SDL_Rect& used) {
        std::vector<SDL_Rect> remaining;
        for (const auto& space : page.free) {
            if (!SDL_HasIntersection(&space, &used)) {
                remaining.push_back(space);
                continue;
            }
            const int right = space.x + space.w;
            const int bottom = space.y + space.h;
            const int usedRight = used.x + used.w;
            const int usedBottom = used.y + used.h;
            if (used.x > space.x)
                remaining.push_back({ space.x, space.y, used.x - space.x, space.h });
            if (usedRight < right)
                remaining.push_back({ usedRight, space.y, right - usedRight, space.h });
            if (used.y > space.y)
                remaining.push_back({ space.x, space.y, space.w, used.y - space.y });
            if (usedBottom < bottom)
                remaining.push_back({ space.x, usedBottom, space.w, bottom - usedBottom });
        }

        // Free rectangles may overlap. A rectangle covered by another adds no placements.
        for (auto it = remaining.begin(); it != remaining.end();) {
            const auto& space = *it;
            const bool redundant = std::any_of(
                remaining.begin(), remaining.end(),
                [&](const SDL_Rect& other) { return &space != &other && contains(other, space); }
            );
            if (redundant)
                it = remaining.erase(it);
            else
                ++it;
        }
        page.free = std::move(remaining);
    }

    std::optional<SDL_Rect> place(
        Page& page,
        int width,
        int height
    ) {
        std::optional<SDL_Rect> best;
        std::tuple<int, int, int, int> bestScore;
        for (const auto& space : page.free) {
            if (width > space.w || height > space.h)
                continue;
            const int spareX = space.w - width;
            const int spareY = space.h - height;
            const auto score = std::make_tuple(
                std::min(spareX, spareY), std::max(spareX, spareY), space.y, space.x
            );
            if (!best || score < bestScore) {
                best = SDL_Rect { space.x, space.y, width, height };
                bestScore = score;
            }
        }
        if (best)
            carve(page, *best);
        return best;
    }

    std::vector<Page> pack(std::vector<Sprite>& sprites, const Options& options) {
        std::vector<std::size_t> order(sprites.size());
        std::iota(order.begin(), order.end(), std::size_t { 0 });
        const auto priority = [&](std::size_t index) {
            const auto& image = sprites[index].image;
            return std::make_pair(std::max(image->w, image->h), image->w * image->h);
        };
        std::stable_sort(order.begin(), order.end(), [&](std::size_t left, std::size_t right) {
            return priority(left) > priority(right);
        });

        std::vector<Page> pages;
        for (const auto index : order) {
            auto& sprite = sprites[index];
            std::optional<SDL_Rect> rect;
            std::size_t page = 0;
            while (page < pages.size()) {
                rect = place(pages[page], sprite.image->w, sprite.image->h);
                if (rect)
                    break;
                ++page;
            }
            if (!rect) {
                pages.push_back({ { { 0, 0, options.width, options.height } }, {} });
                rect = place(pages.back(), sprite.image->w, sprite.image->h);
            }
            sprite.page = page;
            sprite.rect = rect.value();
            pages[page].sprites.push_back(index);
        }
        return pages;
    }

    class OutputDirectory {
    public:
        explicit OutputDirectory(const fs::path& path) : path(path) {
            if (path.has_parent_path())
                fs::create_directories(path.parent_path());
            if (!fs::create_directory(path))
                throw std::runtime_error { "Output directory already exists: " + path.u8string() };
        }

        ~OutputDirectory() {
            if (complete)
                return;
            std::error_code ignored;
            for (const auto& file : files)
                fs::remove(file, ignored);
            fs::remove(path, ignored);
        }

        fs::path file(const std::string& name) {
            files.push_back(path / name);
            return files.back();
        }

        void finish() {
            complete = true;
        }

    private:
        fs::path path;
        std::vector<fs::path> files;
        bool complete { false };
    };

    std::string pageName(std::size_t index) {
        return "atlas-" + std::to_string(index) + ".png";
    }

    void writePage(
        const fs::path& file,
        const Page& page,
        const std::vector<Sprite>& sprites,
        const Options& options
    ) {
        const Surface surface {
            SDL_CreateRGBSurfaceWithFormat(
                0, options.width, options.height, 32, SDL_PIXELFORMAT_RGBA32
            ),
            SDL_FreeSurface
        };
        if (!surface || SDL_FillRect(surface.get(), nullptr, 0) < 0)
            throw error("Cannot create page", file);
        for (const auto index : page.sprites) {
            const auto& sprite = sprites[index];
            auto destination = sprite.rect;
            if (SDL_BlitSurface(sprite.image.get(), nullptr, surface.get(), &destination) < 0)
                throw error("Cannot copy", sprite.file);
        }
        if (IMG_SavePNG(surface.get(), file.u8string().c_str()) != 0)
            throw error("Cannot save", file);
    }

    void writeString(std::ostream& out, std::string_view value) {
        constexpr std::string_view hex = "0123456789abcdef";
        out << '"';
        for (const unsigned char byte : value) {
            if (byte == '"' || byte == '\\')
                out << '\\' << static_cast<char>(byte);
            else if (byte < 0x20)
                out << "\\u00" << hex[byte >> 4] << hex[byte & 0xf];
            else
                out << static_cast<char>(byte);
        }
        out << '"';
    }

    void writeManifest(
        const fs::path& file,
        std::size_t pageCount,
        const std::vector<Sprite>& sprites,
        const Options& options
    ) {
        std::ofstream out { file, std::ios::binary };
        if (!out)
            throw std::runtime_error { "Cannot open " + file.u8string() };
        out << "{\n  \"version\": 1,\n  \"pages\": [\n";
        for (std::size_t index = 0; index < pageCount; ++index) {
            if (index)
                out << ",\n";
            out << "    {\"image\": \"" << pageName(index) << "\", \"width\": " << options.width
                << ", \"height\": " << options.height << "}";
        }
        out << "\n  ],\n  \"regions\": [\n";
        for (std::size_t index = 0; index < sprites.size(); ++index) {
            if (index)
                out << ",\n";
            const auto& sprite = sprites[index];
            out << "    {\"name\": ";
            writeString(out, sprite.name);
            out << ", \"frame\": ";
            if (sprite.frame)
                out << *sprite.frame;
            else
                out << "null";
            out << ", \"page\": " << sprite.page << ", \"x\": " << sprite.rect.x
                << ", \"y\": " << sprite.rect.y << ", \"width\": " << sprite.rect.w
                << ", \"height\": " << sprite.rect.h << "}";
        }
        out << "\n  ]\n}\n";
        out.close();
        if (!out)
            throw std::runtime_error { "Cannot write " + file.u8string() };
    }

    struct ImageRuntime {
        ~ImageRuntime() {
            IMG_Quit();
            SDL_Quit();
        }
    };

    void buildAtlas(const Options& options) {
        const ImageRuntime runtime;
        auto sprites = collectSprites(options.inputs);
        SDL_SetMainReady();
        if (SDL_Init(0) < 0)
            throw std::runtime_error { SDL_GetError() };
        if ((IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & IMG_INIT_PNG) == 0)
            throw std::runtime_error {
                "Cannot initialize PNG support: " + std::string(IMG_GetError())
            };

        for (auto& sprite : sprites)
            loadImage(sprite, options.width, options.height);
        const auto pages = pack(sprites, options);
        OutputDirectory output { options.output };
        for (std::size_t index = 0; index < pages.size(); ++index)
            writePage(output.file(pageName(index)), pages[index], sprites, options);
        writeManifest(output.file("atlas.json"), pages.size(), sprites, options);
        output.finish();
        std::cout << "Packed " << sprites.size() << " image(s) into " << pages.size()
                  << " PNG page(s) in " << options.output.u8string() << '\n';
    }

}

int main(int argc, char** argv) {
    try {
        const auto options = parseOptions(argc, argv);
        if (options.help)
            std::cout << usage;
        else
            buildAtlas(options);
    } catch (const std::exception& exception) {
        std::cerr << "atlas: " << exception.what() << '\n';
        if (argc < 2)
            std::cerr << usage;
        return 1;
    }
    return 0;
}
