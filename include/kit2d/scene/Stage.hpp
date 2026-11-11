#ifndef KIT2D_SCENE_STAGE_HPP
#define KIT2D_SCENE_STAGE_HPP

#include <memory>

#include "../core/Window.hpp"
#include "Scene.hpp"

namespace kit2d {

    class Stage {
    public:
        Stage(Window& window);
        void setScene(std::unique_ptr<Scene> scene);
        void play();
        void close();
        Input& getInput();
        const Input& getInput() const;
        Rect bounds();

    private:
        Window& window;
        SpriteBatch spriteBatch {};
        std::unique_ptr<Scene> scene { nullptr };
    };

}

#endif
