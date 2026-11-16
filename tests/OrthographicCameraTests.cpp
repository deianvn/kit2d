#include "kit2d/scene.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace {

    using test::check;
    using test::checkThrows;

    void testProjection() {
        kit2d::OrthographicCamera camera { 40.0f, 20.0f };
        check(!camera.isUpdated(), "New cameras must require an update");
        checkThrows<std::logic_error>([&] { camera.getProjection(); });
        checkThrows<std::logic_error>([&] { camera.project({ 0.0f, 0.0f }); });

        camera.position = { 20.0f, 10.0f };
        camera.update(100, 50);
        const auto center = camera.project({ 20.0f, 10.0f });
        check(
            center == kit2d::Vec2 { 50.0f, 25.0f },
            "The camera position must project to the screen center"
        );
        const auto projection = camera.getProjection();
        camera.position = {};
        check(
            projection({ 20.0f, 10.0f }) == kit2d::Vec2 { 50.0f, 25.0f },
            "Camera projections must preserve their updated transform"
        );
        camera.position = { 20.0f, 10.0f };
        const auto screen = camera.project({ 28.0f, 14.0f });
        const auto world = camera.unproject(screen);
        check(
            std::abs(world.x - 28.0f) < 0.0001f && std::abs(world.y - 14.0f) < 0.0001f,
            "Projecting and unprojecting must round-trip world coordinates"
        );
        check(
            camera.getVisibleWidth() == 40.0f && camera.getVisibleHeight() == 20.0f,
            "Visible dimensions must initially match the viewport"
        );

        camera.zoom = 2.0f;
        camera.update(100, 50);
        check(
            camera.getVisibleWidth() == 80.0f && camera.getVisibleHeight() == 40.0f,
            "Zoom must expand the visible world dimensions"
        );
        camera.rotation = 90.0f;
        camera.update(100, 50);
        const auto rotated = camera.project({ 30.0f, 10.0f });
        check(
            std::abs(rotated.x - 50.0f) < 0.0001f && std::abs(rotated.y - 37.5f) < 0.0001f,
            "Positive camera rotation must rotate the view clockwise in Kit2D coordinates"
        );

        camera.zoom = 0.0f;
        checkThrows<std::invalid_argument>([&] { camera.update(100, 50); });
        camera.zoom = 1.0f;
        checkThrows<std::invalid_argument>([&] { camera.update(0, 50); });
        checkThrows<std::invalid_argument>([] {
            kit2d::OrthographicCamera invalid { 0.0f, 20.0f };
        });
        checkThrows<std::invalid_argument>([&] {
            camera.translate(std::numeric_limits<float>::infinity(), 0.0f);
        });
    }

    void testSpriteBatchProjection() {
        test::RenderFixture fixture { 100, 50 };
        auto white = kit2d::Texture::createSolid(1, 1, 255, 255, 255);
        kit2d::Sprite sprite { white };
        sprite.setPosition(20.0f, 10.0f);
        kit2d::OrthographicCamera camera { 40.0f, 20.0f };
        camera.position = { 20.0f, 10.0f };
        camera.update();

        kit2d::SpriteBatch batch;
        batch.setProjection(camera.getProjection());
        check(
            batch.hasProjection(),
            "Setting a projection must enable projected sprite-batch drawing"
        );
        fixture.clear();
        batch.begin(fixture.graphics);
        batch.draw(sprite);
        batch.end();
        const auto pixel = fixture.pixel(50, 25);
        check(
            pixel.r == 255 && pixel.g == 255 && pixel.b == 255,
            "Sprite batches must project world geometry through the camera"
        );

        batch.clearProjection();
        check(!batch.hasProjection(), "Clearing a projection must restore screen-space drawing");
        fixture.clear();
        batch.begin(fixture.graphics);
        batch.draw(sprite);
        batch.end();
        const auto screenSpacePixel = fixture.pixel(20, 10);
        check(
            screenSpacePixel.r == 255 && screenSpacePixel.g == 255 && screenSpacePixel.b == 255,
            "Clearing a camera must preserve the existing screen-space graphics behavior"
        );
    }

}

int main() {
    try {
        testProjection();
        testSpriteBatchProjection();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
