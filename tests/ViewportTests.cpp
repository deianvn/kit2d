#include "kit2d/scene.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <iostream>

namespace {

    void checkNear(const kit2d::Vec2& actual, const kit2d::Vec2& expected) {
        test::check(std::abs(actual.x - expected.x) < 0.001f &&
            std::abs(actual.y - expected.y) < 0.001f, "Viewport coordinate mismatch");
    }

    void testPolicies() {
        kit2d::Viewport fit { 100.0f, 50.0f, kit2d::Viewport::Fit };
        fit.update(200, 200);
        const auto bounds = fit.getScreenBounds();
        test::check(bounds.x == 0 && bounds.y == 50 && bounds.width == 200 &&
            bounds.height == 100, "Fit must center the complete world with bars");
        checkNear(fit.project({ 0.0f, 0.0f }), { 0.0f, 50.0f });
        checkNear(fit.unproject({ 200.0f, 150.0f }), { 100.0f, 50.0f });

        kit2d::Viewport fill { 100.0f, 50.0f, kit2d::Viewport::Fill };
        fill.update(200, 200);
        checkNear(fill.project({ 0.0f, 0.0f }), { -100.0f, 0.0f });
        checkNear(fill.unproject({ 0.0f, 100.0f }), { 25.0f, 25.0f });

        kit2d::Viewport stretch { 100.0f, 50.0f, kit2d::Viewport::Stretch };
        stretch.update(200, 200);
        checkNear(stretch.project({ 100.0f, 50.0f }), { 200.0f, 200.0f });
        checkNear(stretch.unproject({ 100.0f, 100.0f }), { 50.0f, 25.0f });
    }

    void testStageOwnership() {
        kit2d::Stage game { kit2d::Viewport { 480.0f, 800.0f } };
        kit2d::Stage menu { kit2d::Viewport { 100.0f, 100.0f } };
        game.getViewport().getCamera().zoom = 0.45f;
        game.getViewport().update(800, 600);
        menu.getViewport().update(800, 600);
        test::check(menu.getViewport().getCamera().zoom == 1.0f,
            "Stages must own independent cameras");
        menu.setViewport(kit2d::Viewport { 200.0f, 100.0f, kit2d::Viewport::Stretch });
        menu.getViewport().update(800, 600);
        test::check(game.getViewport().getCamera().zoom == 0.45f &&
            game.getViewport().getCamera().viewportWidth == 480.0f,
            "Changing one stage's viewport must preserve another stage's state");
        checkNear(menu.getViewport().unproject({ 400.0f, 300.0f }), { 100.0f, 50.0f });
    }

    void testResizeAndCamera() {
        kit2d::Viewport viewport { 480.0f, 800.0f };
        auto& camera = viewport.getCamera();
        camera.position = { 100.0f, 200.0f };
        camera.zoom = 0.45f;
        camera.rotation = 23.0f;
        viewport.update(800, 600);
        const auto snapshot = viewport.getProjection();
        const kit2d::Vec2 point { 32, 47 };
        const auto beforeResize = viewport.project(point);
        checkNear(beforeResize, snapshot(point));
        checkNear(viewport.unproject(viewport.project({ 32.0f, 47.0f })),
            { 32.0f, 47.0f });
        viewport.update(600, 900);
        checkNear(snapshot(point), beforeResize);
        checkNear(viewport.getProjection()(point), viewport.project(point));
        test::check(camera.zoom == 0.45f && camera.rotation == 23.0f,
            "Resize must preserve camera animation state");
        checkNear(viewport.project(camera.position), { 300.0f, 450.0f });
        test::checkThrows<std::invalid_argument>([&] { viewport.update(0, 900); });
        test::checkThrows<std::invalid_argument>([] { kit2d::Viewport invalid { -1, 20 }; });
    }

}

int main() {
    try {
        testPolicies();
        testResizeAndCamera();
        testStageOwnership();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
