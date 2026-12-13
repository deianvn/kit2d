#ifndef KIT2D_CORE_WINDOW_HPP
#define KIT2D_CORE_WINDOW_HPP

#include <cstdint>
#include <memory>

#include "types.hpp"
#include "Input.hpp"
#include "Rect.hpp"

namespace kit2d {

    namespace platform {
        class Display;
    }

    class Application;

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
        // Zero disables foreground frame pacing.
        void setFrameRateLimit(int framesPerSecond);
        void loop();
        void close();
        void onRender(OnRenderCallback onRenderCallback);
        void onUpdate(OnUpdateCallback OnUpdateCallback);
        Input& getInput();
        const Input& getInput() const;
        Rect getBounds() const;

    private:
        friend class Application;
        void bind(const Application* owner, OnUpdateCallback update, OnRenderCallback render);
        void unbind(const Application* owner) noexcept;
        const Application* updateOwner { nullptr };
        const Application* renderOwner { nullptr };
        Input input;
        std::unique_ptr<platform::Display> display;
        OnRenderCallback onRenderCallback;
        OnUpdateCallback onUpdateCallback;
        int frameRateLimit { 60 };
        bool inLoop { false };
        bool running { false };
    };

}

#endif
