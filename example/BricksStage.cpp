#include "kit2d/core/Files.hpp"
#include "BricksStage.hpp"

#include <algorithm>

namespace {

    constexpr float introPanDuration = 2.5f;
    constexpr float introDuration = 5.0f;

    float ease(float value) {
        value = std::clamp(value, 0.0f, 1.0f);
        return value * value * (3.0f - 2.0f * value);
    }

    kit2d::Vec2 interpolate(
        const kit2d::Vec2& from,
        const kit2d::Vec2& to,
        float progress
    ) {
        return { from.x + (to.x - from.x) * progress, from.y + (to.y - from.y) * progress };
    }

}

BricksStage::BricksStage(kit2d::Application& application)
    : Stage(application, kit2d::Viewport { 480.0f, 800.0f, kit2d::Viewport::Fit }),
      board(0, 0, 480, 800), camera(getViewport().getCamera()) {

    camera.position = { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.26f };
    camera.zoom = 0.45f;
}

void BricksStage::prepare() {
    board.load(kit2d::assetPath("level.txt").c_str());
    board.prepare(assetManager);
}

bool BricksStage::updateIntro(float deltaTime) {
    introElapsed = std::min(introElapsed + deltaTime, introDuration);
    const kit2d::Vec2 upper { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.26f };
    const kit2d::Vec2 lower { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.72f };
    const kit2d::Vec2 center { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.5f };

    if (introElapsed < introPanDuration) {
        camera.position = interpolate(upper, lower, ease(introElapsed / introPanDuration));
        camera.zoom = 0.45f;
        return false;
    }

    const float zoomOutProgress = ease(
        (introElapsed - introPanDuration) / (introDuration - introPanDuration)
    );
    camera.position = interpolate(lower, center, zoomOutProgress);
    camera.zoom = 0.45f + 0.55f * zoomOutProgress;
    if (introElapsed < introDuration)
        return false;

    camera.position = center;
    camera.zoom = 1.0f;
    introComplete = true;
    return true;
}

void BricksStage::update(float deltaTime) {
    const auto& input = getInput();
    if (input.keys.isJustPressed(kit2d::Key::F1))
        board.setCollisionLayer(kit2d::CollisionLayer::Simple);
    else if (input.keys.isJustPressed(kit2d::Key::F2))
        board.setCollisionLayer(kit2d::CollisionLayer::Compound);
    else if (input.keys.isJustPressed(kit2d::Key::F3))
        board.setCollisionLayer(kit2d::CollisionLayer::Vector);
    else if (input.keys.isJustPressed(kit2d::Key::F4))
        board.setCollisionLayer(kit2d::CollisionLayer::Pixel);

    const auto& controller = input.controller(0);
    const bool left = input.keys.isPressed(kit2d::Key::Left) ||
        input.keys.isPressed(kit2d::Key::A) ||
        controller.isPressed(kit2d::ControllerButton::DPadLeft);
    const bool right = input.keys.isPressed(kit2d::Key::Right) ||
        input.keys.isPressed(kit2d::Key::D) ||
        controller.isPressed(kit2d::ControllerButton::DPadRight);
    const bool introJustCompleted = !introComplete && updateIntro(deltaTime);
    Board::Input boardInput;

    if (introJustCompleted) {
        boardInput.launch = true;
    } else if (introComplete) {
        boardInput.movement = static_cast<float>(right) - static_cast<float>(left);
        if (input.mouse.delta.x != 0)
            mouseControl = true;
        if (left || right)
            mouseControl = false;
        boardInput.usePointer = mouseControl;
        boardInput.pointerX = getViewport().unproject({
            static_cast<float>(input.mouse.position.x),
            static_cast<float>(input.mouse.position.y) }).x;
        boardInput.launch = input.keys.isJustPressed(kit2d::Key::Space) ||
            input.mouse.isJustPressed(kit2d::MouseButton::Primary) ||
            controller.isJustPressed(kit2d::ControllerButton::A);
        boardInput.pause = input.keys.isJustPressed(kit2d::Key::P) ||
            controller.isJustPressed(kit2d::ControllerButton::Start);
        boardInput.restart = input.keys.isJustPressed(kit2d::Key::R);
    }
    board.setInput(boardInput);
    board.act(deltaTime);
    if (input.keys.isJustPressed(kit2d::Key::Escape) ||
        controller.isJustPressed(kit2d::ControllerButton::Back)) {
        getApplication().close();
    }
}

void BricksStage::render(kit2d::SpriteBatch& spriteBatch) {
    board.draw(spriteBatch);
}
