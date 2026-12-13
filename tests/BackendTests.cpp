#include "kit2d/core/Haptics.hpp"
#include "kit2d/scene.hpp"
#include "kit2d/platform/Backend.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

    using namespace kit2d;
    using namespace kit2d::platform;

    struct TestState {
        double time { 0.0 };
        int draws { 0 };
        int presents { 0 };
        int updates { 0 };
        bool exercisePacing { false };
        int idleWaits { 0 };
    } state;

    void check(bool condition, const char* message) {
        if (!condition)
            throw std::runtime_error { message };
    }

    class TestRenderer final : public RenderDevice {
    public:
        std::unique_ptr<TextureResource> loadTexture(const char* path) override {
            check(
                std::string_view { path } == "tile.png", "Texture path did not reach the backend"
            );
            return std::make_unique<TextureResource>(Point { 8, 8 });
        }

        std::unique_ptr<TextureResource> createSolidTexture(Point size, Color) override {
            return std::make_unique<TextureResource>(size);
        }

        void setTarget(const TextureResource*) override {
        }

        void setClipRect(const Rect*) override {
        }

        void setColor(Color) override {
        }

        Point getOutputSize() const override {
            return { 320, 160 };
        }

        void clear() override {
        }

        void drawTexture(const TextureResource&, const Rect&, const Rect&) override {
        }

        void drawGeometry(
            const TextureResource& texture,
            const Vertex* vertices,
            int vertexCount,
            const int* indices,
            int indexCount,
            BlendMode blendMode
        ) override {
            check(vertexCount == 4 && indexCount == 6 && indices[5] == 0,
                "SpriteBatch must submit a quad");
            check(texture.size.x == 8 && vertices[2].u == 1.0f && vertices[2].v == 1.0f,
                "Texture size and UV coordinates must be shared");
            check(vertices[0].x == 20.0f && vertices[0].y == 12.0f,
                "Stage projection must map world positions to output pixels");
            check(vertices[0].color.r == 128 && blendMode == BlendMode::Alpha,
                "Per-sprite tint and blend mode must reach the backend");
            ++state.draws;
        }

        void drawPoint(int, int) override {
        }

        void drawLine(
            int,
            int,
            int,
            int
        ) override {
        }

        void drawRect(const Rect&) override {
        }

        void fillRect(const Rect&) override {
        }

        void present() override {
            ++state.presents;
        }
    };

    class TestDisplay final : public Display {
    public:
        Rect getBounds() const override {
            return { 0, 0, 160, 80 };
        }

        RenderDevice& getRenderer() override {
            return renderer;
        }

        bool pollInput(InputWriter& input) override {
            ++frame;
            if (state.exercisePacing) {
                if (frame == 3 || frame == 6)
                    state.time += 2.0;
                check(frame <= 6, "Paced loop failed to stop");
                return true;
            }
            state.time += 1.0 / 60.0;
            if (frame == 1)
                input.setControllerPressed(0, ControllerButton::A, true);
            if (frame == 3)
                input.setControllerPressed(0, ControllerButton::A, false);
            return frame < 4;
        }

        DisplayActivity takeActivity() override {
            if (state.exercisePacing) {
                if (frame == 2 || frame == 3)
                    return DisplayActivity::Suspended;
                if (frame == 4 || frame == 6)
                    return DisplayActivity::Resumed;
            }
            return DisplayActivity::Active;
        }

    private:
        TestRenderer renderer;
        int frame { 0 };
    };

    class TestStage final : public Stage {
    public:
        explicit TestStage(Application& application)
            : Stage(application, Viewport { 80.0f, 40.0f }) {
        }

        void prepare() override {
            assetManager.loadTexture("tile.png");
            assetManager.process();
            sprite.setTextureView(assetManager.getTexture("tile.png"));
            sprite.setPosition(5.0f, 3.0f);
            sprite.setColor(0.5f, 1.0f, 1.0f);
        }

        void update(float deltaTime) override {
            check(std::abs(deltaTime - 1.0f / 60.0f) < 0.0001f, "Unexpected backend frame timing");
            const auto& controller = getInput().controller(0);
            check(controller.isConnected(), "Controller must remain connected");
            ++state.updates;
            const auto button = ControllerButton::A;
            check(controller.isJustPressed(button) == (state.updates == 1),
                "Pressed edge must last one frame");
            check(controller.isPressed(button) == (state.updates < 3),
                "Held state must survive an input poll without events");
            check(controller.isJustReleased(button) == (state.updates == 3),
                "Release must reach the stage");
            if (state.updates == 3)
                getApplication().close();
        }

        void render(SpriteBatch& batch) override {
            batch.draw(sprite);
        }

    private:
        Sprite sprite;
    };

}

namespace kit2d::platform {

    void initialize(std::uint32_t flags) {
        check((flags & Flags::INIT_GAMECONTROLLER) != 0, "Flags did not reach the backend");
    }

    void shutdown() noexcept {
    }

    void delay(int milliseconds) {
        state.time += milliseconds / 1000.0;
        if (milliseconds == 50)
            ++state.idleWaits;
    }

    double timeSeconds() {
        return state.time;
    }

    int countDisplays() {
        return 1;
    }

    Rect getDisplayBounds(int) {
        return { 0, 0, 160, 80 };
    }

    std::unique_ptr<Display> openDisplay(
        const char*,
        const Rect& bounds,
        std::uint32_t,
        InputWriter& input
    ) {
        check(bounds.width == 160 && bounds.height == 80, "Display creation bounds are incorrect");
        input.setControllerConnected(0, true);
        return std::make_unique<TestDisplay>();
    }

    std::shared_ptr<const std::vector<float>> loadSoundSamples(const char*) {
        throw Err { "This test backend does not play audio" };
    }

}

int main() {
    try {
        check(!kit2d::playHapticFeedback(kit2d::HapticEffect::Success), "External haptics should be a no-op");
        Kit kit { Flags::INIT_VIDEO | Flags::INIT_GAMECONTROLLER };
        const auto bounds = kit.getDisplayBounds();
        Window window { "test", 0, 0, bounds.width, bounds.height, Flags::WINDOW_HIDDEN };
        window.setFrameRateLimit(0);
        Application application { window };
        application.setStage(std::make_unique<TestStage>(application));
        application.play();
        check(state.updates == 3 && state.draws == 2 && state.presents == 2,
            "Closing the application must stop frame submission");

        state.exercisePacing = true;
        Window paced { "paced", 0, 0, bounds.width, bounds.height, 0 };
        paced.setFrameRateLimit(50);
        std::vector<float> deltas;
        int renders = 0;
        paced.onUpdate([&](float delta) {
            deltas.push_back(delta);
            if (deltas.size() == 4)
                paced.close();
        });
        paced.onRender([&](Graphics&) { ++renders; });
        paced.loop();
        check(renders == 3 && state.idleWaits == 2, "Suspended frames should sleep and skip rendering");
        check(deltas.size() == 4 && deltas[1] == 0.0f && deltas[3] == 0.0f,
            "Resume should discard elapsed time even between consecutive polls");
        check(std::abs(deltas[2] - 0.02f) < 0.0011f, "Frame limit must sleep for the remaining frame time");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
