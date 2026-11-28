#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

    namespace fs = std::filesystem;
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

    void writeImage(
        const fs::path& path,
        int width,
        int height,
        SDL_Color color
    ) {
        const Surface image {
            SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32),
            SDL_DestroySurface
        };
        if (!image ||
            !SDL_FillSurfaceRect(image.get(), nullptr,
                SDL_MapSurfaceRGBA(image.get(), color.r, color.g, color.b, color.a)) ||
            !IMG_SavePNG(image.get(), path.u8string().c_str()))
            throw std::runtime_error { SDL_GetError() };
    }

    void checkPixel(
        SDL_Surface& image,
        const SDL_Point& point,
        SDL_Color color
    ) {
        if (point.x < 0 || point.y < 0 || point.x >= image.w || point.y >= image.h)
            throw std::runtime_error { "Atlas pixel is out of bounds" };
        const auto* row = static_cast<const Uint8*>(image.pixels) + point.y * image.pitch;
        Uint32 pixel;
        std::memcpy(&pixel, row + point.x * sizeof(pixel), sizeof(pixel));
        if (pixel != SDL_MapSurfaceRGBA(&image, color.r, color.g, color.b, color.a))
            throw std::runtime_error { "Atlas pixel mismatch" };
    }

    void checkImage(
        const fs::path& path,
        const SDL_Point& size,
        const SDL_Rect& region,
        SDL_Color color
    ) {
        auto* input = SDL_IOFromFile(path.u8string().c_str(), "rb");
        const Surface loaded { input ? IMG_Load_IO(input, true) : nullptr, SDL_DestroySurface };
        if (!loaded)
            throw std::runtime_error { SDL_GetError() };
        const Surface image {
            SDL_ConvertSurface(loaded.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface
        };
        if (!image || image->w != size.x || image->h != size.y)
            throw std::runtime_error { "Unexpected atlas page size" };
        checkPixel(*image, { region.x, region.y }, color);
        checkPixel(*image, { region.x + region.w - 1, region.y + region.h - 1 }, color);
    }

}

int main(int argc, char** argv) {
    SDL_SetMainReady();
    try {
        if (argc == 3 && std::string { argv[1] } == "write") {
            const auto directory = fs::u8path(argv[2]);
            writeImage(directory / "sprites/hero_run_2.png", 5, 5, { 190, 70, 30, 128 });
            writeImage(directory / "sprites/hero_run_010.png", 5, 5, { 10, 170, 220, 255 });
            writeImage(directory / "sprites/icons/status light.png", 3, 3, { 50, 10, 90, 255 });
            writeImage(directory / "glow.PNG", 2, 2, { 70, 230, 40, 255 });
        } else if (argc == 13 && std::string { argv[1] } == "check") {
            checkImage(fs::u8path(argv[2]), { std::stoi(argv[3]), std::stoi(argv[4]) },
                { std::stoi(argv[5]), std::stoi(argv[6]), std::stoi(argv[7]), std::stoi(argv[8]) },
                { static_cast<Uint8>(std::stoi(argv[9])), static_cast<Uint8>(std::stoi(argv[10])),
                    static_cast<Uint8>(std::stoi(argv[11])), static_cast<Uint8>(std::stoi(argv[12])) });
        } else {
            throw std::runtime_error { "Invalid atlas test arguments" };
        }
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }
    return 0;
}
