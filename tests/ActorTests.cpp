#include "kit2d/scene.hpp"
#include "TestSupport.hpp"

#include <iostream>
#include <limits>
#include <vector>

namespace {

    using test::check;
    using test::checkThrows;

    class MovingActor : public kit2d::Actor {
    public:
        void act(float deltaTime) override {
            Actor::act(deltaTime);
            ++updates;
            setPosition(getPosition().x + 8.0f * deltaTime, getPosition().y);
        }

        int updates { 0 };
    };

    void testCostumesAndUpdates() {
        test::RenderFixture fixture { 4, 2 };
        auto red = kit2d::Texture::createSolid(1, 1, 255, 0, 0);
        auto green = kit2d::Texture::createSolid(1, 1, 0, 255, 0);
        auto blue = kit2d::Texture::createSolid(1, 1, 0, 0, 255);
        kit2d::Sprite walkRight {
            std::vector<kit2d::TextureView> { red, green, blue }, 8.0f
        };
        walkRight.loop = false;
        walkRight.update(0.1875f);

        kit2d::Actor actor;
        actor.setPosition(2.0f, 1.0f);
        actor.dress(walkRight);
        check(
            actor.getPosition() == kit2d::Vec2 { 2.0f, 1.0f },
            "Dressing an actor must preserve its position"
        );
        check(
            walkRight.getFrameIndex() == 1,
            "Dressing an actor must not mutate its costume template"
        );

        kit2d::SpriteBatch batch;
        const auto drawActor = [&] {
            fixture.clear();
            batch.begin(fixture.renderer);
            actor.draw(batch);
            batch.end();
            return fixture.pixel(2, 1);
        };
        check(drawActor().r == 255, "Dressing must restart the selected costume at its first frame");
        actor.act(0.125f);
        check(drawActor().g == 255, "Actor updates must advance the dressed costume in seconds");
        actor.act(10.0f);
        check(drawActor().b == 255, "Actors must honor non-looping costume animations");

        kit2d::Sprite walkLeft {
            std::vector<kit2d::TextureView> { blue, red }, 4.0f
        };
        walkLeft.setPosition(99.0f, 99.0f);
        walkLeft.update(0.375f);
        actor.dress(walkLeft);
        check(
            actor.getPosition() == kit2d::Vec2 { 2.0f, 1.0f },
            "Changing costumes must not teleport an actor"
        );
        check(drawActor().b == 255, "Changing costumes must render the replacement's first frame");
        actor.act(0.25f);
        check(drawActor().r == 255, "Replacement costumes must animate at their own frame rate");
        check(
            walkLeft.getFrameIndex() == 1,
            "Actors must keep an independent copy of each supplied costume"
        );

        for (float invalidDelta : { -1.0f, std::numeric_limits<float>::infinity(),
                 std::numeric_limits<float>::quiet_NaN() }) {
            checkThrows<std::invalid_argument>([&] { actor.act(invalidDelta); });
        }
        checkThrows<std::invalid_argument>([&] {
            actor.setPosition(std::numeric_limits<float>::infinity(), 0.0f);
        });
        check(
            actor.getPosition() == kit2d::Vec2 { 2.0f, 1.0f },
            "Invalid positions must leave actors unchanged"
        );

        MovingActor moving;
        moving.dress(walkRight);
        kit2d::Actor& base = moving;
        base.act(0.125f);
        check(
            moving.updates == 1 && moving.getPosition().x == 1.0f,
            "Actor updates must dispatch to overridden act implementations"
        );
    }

    void testDrawingEmptyActor() {
        test::RenderFixture fixture { 1, 1 };
        kit2d::Actor empty;
        kit2d::SpriteBatch batch;
        checkThrows<std::logic_error>([&] { empty.draw(batch); });
        batch.begin(fixture.renderer);
        empty.draw(batch);
        batch.end();
        check(batch.renderCalls == 0, "Actors without a costume must submit no geometry");
    }

}

int main() {
    try {
        testCostumesAndUpdates();
        testDrawingEmptyActor();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
