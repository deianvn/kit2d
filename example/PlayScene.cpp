#include "PlayScene.hpp"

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

PlayScene::PlayScene(kit2d::Stage& stage)
    : Scene(stage), board(0, 0, stage.bounds().width, stage.bounds().height),
      camera(static_cast<float>(stage.bounds().width), static_cast<float>(stage.bounds().height)) {

    camera.position = { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.26f };
    camera.zoom = 0.45f;
}

void PlayScene::prepare() {
    board.load("assets/level.txt");
    board.prepare(assetManager);
    SDL_GetMouseState(&lastMouseX, nullptr);
}

bool PlayScene::updateIntro(float deltaTime) {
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

void PlayScene::update(float deltaTime) {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    int mouseX = 0;
    const Uint32 buttons = SDL_GetMouseState(&mouseX, nullptr);
    const bool space = keys[SDL_SCANCODE_SPACE];
    const bool click = buttons & SDL_BUTTON(SDL_BUTTON_LEFT);
    const bool left = keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A];
    const bool right = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];
    const bool pause = keys[SDL_SCANCODE_P];
    const bool restart = keys[SDL_SCANCODE_R];
    const bool quit = keys[SDL_SCANCODE_ESCAPE];
    const bool introJustCompleted = !introComplete && updateIntro(deltaTime);
    Board::Input input;

    if (introJustCompleted) {
        input.launch = true;
    } else if (introComplete) {
        input.movement = static_cast<float>(right) - static_cast<float>(left);
        if (mouseX != lastMouseX)
            mouseControl = true;
        if (left || right)
            mouseControl = false;
        input.usePointer = mouseControl;
        input.pointerX = static_cast<float>(mouseX);
        input.launch = (space && !spaceHeld) || (click && !clickHeld);
        input.pause = pause && !pauseHeld;
        input.restart = restart && !restartHeld;
    }
    board.setInput(input);
    board.act(deltaTime);
    if (quit && !quitHeld) {
        SDL_Event event {};
        event.type = SDL_QUIT;
        if (SDL_PushEvent(&event) < 0)
            throw kit2d::Err {};
    }
    lastMouseX = mouseX;
    spaceHeld = space;
    clickHeld = click;
    pauseHeld = pause;
    restartHeld = restart;
    quitHeld = quit;
}

void PlayScene::render(kit2d::SpriteBatch& spriteBatch) {
    camera.update();
    spriteBatch.setCamera(camera);
    board.draw(spriteBatch);
}
