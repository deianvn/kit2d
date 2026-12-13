#include "../include/kit2d/scene.hpp"
#include "BricksStage.hpp"
#include "kit2d/GameMain.hpp"

#include <memory>

using namespace kit2d;


void loop(Kit& kit);

int kit2d::gameMain(int, char**) {
    Kit { Flags::INIT_VIDEO | Flags::INIT_GAMECONTROLLER }.run(loop);
    return 0;
}

void loop(Kit& kit) {
    Rect bounds = kit.getDisplayBounds();
    Window window { "Neon Break - kit2d", bounds.x + (bounds.width - 480) / 2,
        bounds.y + (bounds.height - 800) / 2, 480, 800, Flags::WINDOW_SHOWN | Flags::WINDOW_RESIZABLE };
    kit2d::Application application { window };
    application.setStage(std::make_unique<BricksStage>(application));
    application.play();
}
