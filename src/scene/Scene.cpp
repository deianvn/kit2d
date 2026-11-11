#include "../../include/kit2d/scene/Scene.hpp"
#include "../../include/kit2d/scene/Stage.hpp"

namespace kit2d {

    Scene::Scene() : stage(nullptr) {
    }

    Scene::Scene(Stage& stage) : stage(&stage) {
    }

    Scene::~Scene() {
    }

    void Scene::setStage(Stage& stage) {
        this->stage = &stage;
    }

    Stage& Scene::getStage() {
        return *stage;
    }

    const Stage& Scene::getStage() const {
        return *stage;
    }

    Input& Scene::getInput() {
        return stage->getInput();
    }

    const Input& Scene::getInput() const {
        return stage->getInput();
    }

    void Scene::prepare() {
    }

    void Scene::update(float deltaTime) {
    }

    void Scene::render(SpriteBatch& spriteBatch) {
    }

}
