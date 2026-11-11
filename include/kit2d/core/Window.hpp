#ifndef KIT2D_CORE_WINDOW_HPP
#define KIT2D_CORE_WINDOW_HPP

#include <array>
#include <cstdint>
#include <functional>

#include "SDL2.hpp"
#include "types.hpp"
#include "Input.hpp"
#include "Renderer.hpp"
#include "Texture.hpp"
#include "Flags.hpp"
#include "Rect.hpp"

namespace kit2d {

    class Window {
    public:
        Window(
            const char* title,
            int x,
            int y,
            int width,
            int height,
            uint32_t flags
        );

        ~Window();
        void loop();
        void close();
        void onRender(OnRenderCallback onRenderCallback);
        void onUpdate(OnUpdateCallback OnUpdateCallback);
        Input& getInput();
        const Input& getInput() const;
        Rect getBounds() const;

    private:
        void openController(int deviceIndex);
        void closeController(int instanceId);
        std::size_t controllerIndex(int instanceId) const;

        SDL_Window* sdlWindow;
        SDL_Renderer* sdlRenderer;
        std::array<SDL_GameController*, Input::maxControllers> controllers {};
        OnRenderCallback onRenderCallback;
        OnUpdateCallback onUpdateCallback;
        Input input;
        bool running { false };
    };

}

#endif
