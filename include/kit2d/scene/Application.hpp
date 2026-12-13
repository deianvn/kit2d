#ifndef KIT2D_SCENE_APPLICATION_HPP
#define KIT2D_SCENE_APPLICATION_HPP

#include <memory>

#include "../core/Window.hpp"
#include "Stage.hpp"

namespace kit2d {

    class Application {
    public:
        Application(Window& window);
        ~Application();
        void setStage(std::unique_ptr<Stage> stage);
        void play();
        void close();
        Input& getInput();
        const Input& getInput() const;
        Rect bounds();

    private:
        struct DispatchScope;
        void commitStage();
        void update(float deltaTime);
        void render(Graphics& graphics);
        std::unique_ptr<Stage> pendingStage;
        bool transitionRequested { false };
        bool dispatching { false };
        Window& window;
        SpriteBatch spriteBatch {};
        std::unique_ptr<Stage> stage { nullptr };
    };

}

#endif
