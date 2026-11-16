#ifndef KIT2D_SCENE_APPLICATION_HPP
#define KIT2D_SCENE_APPLICATION_HPP

#include <memory>

#include "../core/Window.hpp"
#include "Stage.hpp"

namespace kit2d {

    class Application {
    public:
        Application(Window& window);
        void setStage(std::unique_ptr<Stage> stage);
        void play();
        void close();
        Input& getInput();
        const Input& getInput() const;
        Rect bounds();

    private:
        Window& window;
        SpriteBatch spriteBatch {};
        std::unique_ptr<Stage> stage { nullptr };
    };

}

#endif
