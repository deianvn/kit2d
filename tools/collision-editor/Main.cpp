#include "Editor.hpp"

#include <SDL3/SDL_main.h>

#include <iostream>
#include <stdexcept>

namespace {

    constexpr char usage[] =
        "Usage: collision-editor [--trusted-atlas-pages] [--masks COLLISIONS.JSON] [IMAGE | FOLDER | ATLAS.JSON ...]\n"
        "Open sprite frames and edit Kit2D collision masks.\n";

    struct Sdl {
        Sdl() {
            SDL_SetMainReady();
            if (!SDL_Init(SDL_INIT_VIDEO))
                throw std::runtime_error { SDL_GetError() };
        }

        ~Sdl() {
            SDL_Quit();
        }
    };

}

int main(int argc, char** argv) {
    try {
        using namespace collision_editor;
        fs::path masks;
        bool trustedPages = false;
        std::vector<fs::path> artwork;
        for (int i = 1; i < argc; ++i) {
            const std::string_view argument = argv[i];
            if (argument == "--help" || argument == "-h") {
                std::cout << usage;
                return 0;
            }
            if (argument == "--trusted-atlas-pages") {
                trustedPages = true;
            } else if (argument == "--masks" && i + 1 < argc) {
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
        Window window { SDL_CreateWindow("Kit2D Collision Editor", 1260, 820,
            SDL_WINDOW_RESIZABLE), SDL_DestroyWindow };
        if (!window)
            throw std::runtime_error { SDL_GetError() };
        SDL_SetWindowMinimumSize(window.get(), 960, 706);

        Renderer renderer { SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer };
        if (!renderer)
            throw std::runtime_error { SDL_GetError() };
        SDL_SetRenderVSync(renderer.get(), 1);
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);

        Editor editor { window.get(), renderer.get(), trustedPages };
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
