#include "../../include/kit2d/scene/Stage.hpp"
#include "../../include/kit2d/scene/Scene.hpp"

#include <utility>

namespace kit2d {

    Stage::Stage(Window& window) : window(window) {
        window.onUpdate([this](float deltaTime) {
            if (this->scene)
                this->scene->update(deltaTime);
        });

        window.onRender([this](Renderer& renderer) {
            if (this->scene) {
                renderer.setColor(0, 0, 0, 255);
                renderer.clear();
                spriteBatch.begin(renderer);
                this->scene->render(spriteBatch);
                spriteBatch.end();
                renderer.present();
            }
        });
    }

    void Stage::setScene(std::unique_ptr<Scene> scene) {
        this->scene = std::move(scene);
        this->scene->prepare();
    }

    void Stage::play() {
        window.loop();
    }

    void Stage::close() {
        window.close();
    }

    Input& Stage::getInput() {
        return window.getInput();
    }

    const Input& Stage::getInput() const {
        return window.getInput();
    }

    Rect Stage::bounds() {
        return window.getBounds();
    }

}
