#include "Editor.hpp"

#include <SDL_image.h>

#include <iostream>
#include <stdexcept>

namespace {

    constexpr char usage[] =
        "Usage: collision-editor [--masks COLLISIONS.JSON] [IMAGE | FOLDER | ATLAS.JSON ...]\n"
        "Open sprite frames and edit Kit2D collision masks.\n";

    struct Sdl {
        Sdl() {
            SDL_SetMainReady();
            if (SDL_Init(SDL_INIT_VIDEO) != 0)
                throw std::runtime_error { SDL_GetError() };
            IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
        }

        ~Sdl() {
            IMG_Quit();
            SDL_Quit();
        }
    };

}

int main(int argc, char** argv) {
    try {
        using namespace collision_editor;
        fs::path masks;
        std::vector<fs::path> artwork;
        for (int i = 1; i < argc; ++i) {
            const std::string_view argument = argv[i];
            if (argument == "--help" || argument == "-h") {
                std::cout << usage;
                return 0;
            }
            if (argument == "--masks" && i + 1 < argc) {
                masks = fs::u8path(argv[++i]);
            } else if (!argument.empty() && argument.front() != '-') {
                artwork.push_back(fs::u8path(argument));
            } else {
                throw std::invalid_argument { usage };
            }
        }

        const Sdl sdl;
        using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
        using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
        Window window { SDL_CreateWindow("Kit2D Collision Editor", SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED, 1260, 820, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow };
        if (!window)
            throw std::runtime_error { SDL_GetError() };
        SDL_SetWindowMinimumSize(window.get(), 960, 706);

        Renderer renderer { SDL_CreateRenderer(window.get(), -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC), SDL_DestroyRenderer };
        if (!renderer)
            renderer.reset(SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE));
        if (!renderer)
            throw std::runtime_error { SDL_GetError() };
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);

        Editor editor { window.get(), renderer.get() };
        if (!artwork.empty())
            editor.openArtwork(artwork);
        if (!masks.empty())
            editor.openMasks(masks);
        editor.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
