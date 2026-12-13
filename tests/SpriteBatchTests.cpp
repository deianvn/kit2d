#include "kit2d/sprite.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <iostream>

namespace {

    using test::check;
    using test::checkThrows;

    void checkColor(
        SDL_Color actual,
        SDL_Color expected,
        const char* message,
        int tolerance = 0
    ) {
        check(
            std::abs(actual.r - expected.r) <= tolerance &&
                std::abs(actual.g - expected.g) <= tolerance &&
                std::abs(actual.b - expected.b) <= tolerance &&
                std::abs(actual.a - expected.a) <= tolerance,
            message
        );
    }

    kit2d::Sprite makeSprite(
        const kit2d::Texture& texture,
        float x,
        float y
    ) {
        kit2d::Sprite sprite { kit2d::TextureView { texture } };
        sprite.setPosition(x, y);
        return sprite;
    }

    void testLifecycle(test::RenderFixture& fixture) {
        checkThrows<std::invalid_argument>([] { kit2d::SpriteBatch invalid { 0 }; });
        checkThrows<std::invalid_argument>([] { kit2d::SpriteBatch invalid { 8192 }; });
        kit2d::SpriteBatch largest { 8191 };
        kit2d::SpriteBatch batch;
        auto white = kit2d::Texture::createSolid(1, 1, 255, 255, 255);
        auto sprite = makeSprite(white, 0.0f, 0.0f);
        kit2d::Sprite empty;
        checkThrows<std::logic_error>([&] { batch.draw(sprite); });
        checkThrows<std::logic_error>([&] { batch.draw(empty); });
        checkThrows<std::logic_error>([&] { batch.end(); });
        checkThrows<std::logic_error>([&] { batch.flush(); });
        check(!batch.isDrawing(), "New batches must not be drawing");

        batch.begin(fixture.graphics);
        check(batch.isDrawing(), "begin must start drawing");
        checkThrows<std::logic_error>([&] { batch.begin(); });
        checkThrows<std::logic_error>([&] { batch.begin(fixture.graphics); });
        batch.end();
        check(
            !batch.isDrawing() && batch.renderCalls == 0, "Empty batches must submit no geometry"
        );

        fixture.clear();
        batch.begin();
        batch.draw(sprite);
        batch.end();
        checkColor(
            fixture.pixel(0, 0), { 255, 255, 255, 255 },
            "Parameterless begin must use the active graphics context"
        );

        sprite.setPosition(40.0f, 0.0f);
        batch.begin(fixture.graphics);
        for (int i = 0; i < 1001; ++i)
            batch.draw(sprite);
        batch.end();
        check(
            batch.renderCalls == 2 && batch.maxSpritesInBatch == 1000,
            "The default buffer must hold exactly 1000 sprites"
        );
        largest.begin(fixture.graphics);
        for (int i = 0; i < 8192; ++i)
            largest.draw(sprite);
        largest.end();
        check(
            largest.renderCalls == 2 && largest.maxSpritesInBatch == 8191,
            "The maximum supported capacity must submit 8191 sprites safely"
        );
    }

    void testBatching(test::RenderFixture& fixture) {
        fixture.clear();
        auto red = kit2d::Texture::createSolid(1, 1, 255, 0, 0);
        auto green = kit2d::Texture::createSolid(1, 1, 0, 255, 0);
        auto red0 = makeSprite(red, 0.0f, 0.0f);
        auto red1 = makeSprite(red, 1.0f, 0.0f);
        auto red2 = makeSprite(red, 2.0f, 0.0f);
        auto red4 = makeSprite(red, 4.0f, 0.0f);
        auto green3 = makeSprite(green, 3.0f, 0.0f);
        kit2d::SpriteBatch batch { 2 };
        batch.begin(fixture.graphics);
        batch.draw(red0);
        batch.draw(red1);
        check(batch.renderCalls == 0, "Drawing must buffer sprites until a flush is needed");
        checkColor(
            fixture.pixel(0, 0), { 0, 0, 0, 255 }, "Buffered sprites must not draw immediately"
        );
        batch.draw(red2);
        check(
            batch.renderCalls == 1 && batch.maxSpritesInBatch == 2,
            "A full buffer must flush at its configured capacity"
        );
        batch.draw(green3);
        check(batch.renderCalls == 2, "Changing textures must flush buffered sprites");
        batch.draw(red4);
        batch.end();
        check(
            batch.renderCalls == 4 && batch.maxSpritesInBatch == 2,
            "Statistics must count actual geometry submissions"
        );
        checkColor(fixture.pixel(3, 0), { 0, 255, 0, 255 }, "Sprites must use the correct texture");

        batch.begin(fixture.graphics);
        check(
            batch.renderCalls == 0 && batch.maxSpritesInBatch == 2,
            "begin must reset renderCalls but preserve lifetime peak capacity"
        );
        batch.draw(red0);
        auto green0 = makeSprite(green, 0.0f, 0.0f);
        batch.draw(green0);
        batch.draw(red0);
        batch.end();
        check(batch.renderCalls == 3, "Non-consecutive textures must not be globally reordered");
        checkColor(fixture.pixel(0, 0), { 255, 0, 0, 255 }, "Batching must preserve painter order");

        batch.maxSpritesInBatch = 0;
        batch.begin(fixture.graphics);
        batch.draw(red0);
        batch.flush();
        batch.flush();
        check(
            batch.isDrawing() && batch.renderCalls == 1 && batch.maxSpritesInBatch == 1,
            "Explicit flush must keep drawing active and ignore empty buffers"
        );
        batch.end();
    }

    void testTextureViewsAndTransforms(test::RenderFixture& fixture) {
        fixture.clear();
        auto atlas = kit2d::Texture::createSolid(2, 2, 255, 255, 255);
        fixture.graphics.setTarget(&atlas);
        fixture.graphics.setColor(255, 0, 0, 255);
        fixture.graphics.fillRect({ 0, 0, 1, 1 });
        fixture.graphics.setColor(0, 255, 0, 255);
        fixture.graphics.fillRect({ 1, 0, 1, 1 });
        fixture.graphics.setColor(0, 0, 255, 255);
        fixture.graphics.fillRect({ 0, 1, 1, 1 });
        fixture.graphics.setTarget();

        kit2d::Sprite full { kit2d::TextureView { atlas } };
        full.setPosition(0.0f, 0.0f);
        kit2d::Sprite region { kit2d::TextureView { atlas, { 1, 0, 1, 1 } } };
        region.setPosition(4.0f, 0.0f);
        kit2d::Sprite stretched = region;
        stretched.setPosition(6.0f, 0.0f);
        stretched.setSize(2.0f, 2.0f);
        kit2d::Sprite horizontalFlip { kit2d::TextureView { atlas } };
        horizontalFlip.setPosition(10.0f, 0.0f);
        horizontalFlip.setSize(2.0f, 2.0f);
        horizontalFlip.setOrigin(1.0f, 0.0f);
        horizontalFlip.setScale(-1.0f, 1.0f);
        kit2d::Sprite verticalFlip { kit2d::TextureView { atlas } };
        verticalFlip.setPosition(14.0f, 0.0f);
        verticalFlip.setSize(2.0f, 2.0f);
        verticalFlip.setOrigin(0.0f, 1.0f);
        verticalFlip.setScale(1.0f, -1.0f);
        kit2d::Sprite bothAxes { kit2d::TextureView { atlas } };
        bothAxes.setPosition(20.0f, 4.0f);
        bothAxes.setScale(-1.0f, -1.0f);

        kit2d::SpriteBatch batch;
        batch.begin(fixture.graphics);
        batch.draw(full);
        batch.draw(region);
        batch.draw(stretched);
        batch.draw(horizontalFlip);
        batch.draw(verticalFlip);
        batch.draw(bothAxes);
        batch.end();
        check(
            batch.renderCalls == 1 && batch.maxSpritesInBatch == 6,
            "Sprites using one atlas must share a geometry submission"
        );
        checkColor(fixture.pixel(0, 0), { 255, 0, 0, 255 }, "Sprites must retain full texture UVs");
        checkColor(
            fixture.pixel(4, 0), { 0, 255, 0, 255 },
            "Sprite texture views must select their source pixels"
        );
        checkColor(
            fixture.pixel(7, 1), { 0, 255, 0, 255 },
            "Sprite sizes must stretch texture views"
        );
        checkColor(
            fixture.pixel(10, 0), { 0, 255, 0, 255 },
            "Negative X scale must mirror a sprite"
        );
        checkColor(
            fixture.pixel(14, 0), { 0, 0, 255, 255 },
            "Negative Y scale must mirror a sprite"
        );

        checkColor(fixture.pixel(18, 2), { 255, 255, 255, 255 },
            "A two-axis mirror must place the last texel around the requested origin");
        checkColor(fixture.pixel(19, 3), { 255, 0, 0, 255 },
            "A two-axis mirror must preserve the opposite texel");

        kit2d::Sprite invalid { kit2d::TextureView { atlas, { 1, 1, 2, 2 } } };
        batch.begin(fixture.graphics);
        checkThrows<std::invalid_argument>([&] { batch.draw(invalid); });
        batch.end();
    }

    void testRetainedViews(test::RenderFixture& fixture) {
        fixture.clear();
        kit2d::SpriteBatch batch;
        batch.begin(fixture.graphics);
        {
            auto owner = kit2d::Texture::createSolid(1, 1, 255, 0, 0);
            kit2d::Sprite sprite { owner };
            batch.draw(sprite);
            owner = kit2d::Texture::createSolid(1, 1, 0, 255, 0);
        }
        batch.end();
        checkColor(fixture.pixel(0, 0), { 255, 0, 0, 255 }, "Pending draw lost its retained texture");

        auto texture = kit2d::Texture::createSolid(1, 1, 255, 0, 0);
        kit2d::Sprite sprite { texture };
        int vertices = 0;
        batch.setProjection([&](const kit2d::Vec2& point) {
            if (++vertices == 3)
                throw std::runtime_error { "controlled projection failure" };
            return point;
        });
        batch.begin(fixture.graphics);
        checkThrows<std::runtime_error>([&] { batch.draw(sprite); });
        batch.end();
        check(batch.renderCalls == 0, "A failed projection must not submit a partial quad");
    }

    void testSpriteTransforms(test::RenderFixture& fixture) {
        fixture.clear();
        auto white = kit2d::Texture::createSolid(1, 1, 255, 255, 255);
        auto rotated = makeSprite(white, 8.0f, 4.0f);
        rotated.setSize(4.0f, 2.0f);
        rotated.setOrigin(2.0f, 1.0f);
        rotated.setRotation(90.0f);
        auto scaled = makeSprite(white, 1.0f, 9.0f);
        scaled.setSize(2.0f, 1.0f);
        scaled.setScale(2.0f, 3.0f);
        auto mirrored = makeSprite(white, 18.0f, 4.0f);
        mirrored.setSize(2.0f, 2.0f);
        mirrored.setScale(-1.0f, 1.0f);
        kit2d::SpriteBatch batch;
        batch.begin(fixture.graphics);
        batch.draw(rotated);
        batch.draw(scaled);
        batch.draw(mirrored);
        batch.end();
        checkColor(
            fixture.pixel(10, 4), { 255, 255, 255, 255 },
            "Sprite rotation must transform geometry around its local origin"
        );
        checkColor(
            fixture.pixel(8, 4), { 0, 0, 0, 255 },
            "Rotated sprites must not retain their original bounds"
        );
        checkColor(
            fixture.pixel(4, 11), { 255, 255, 255, 255 },
            "Sprite scale must apply independently on each axis"
        );
        checkColor(
            fixture.pixel(5, 11), { 0, 0, 0, 255 }, "Scaled sprites must use their bounds"
        );
        checkColor(
            fixture.pixel(16, 4), { 255, 255, 255, 255 }, "Negative scale must mirror sprites"
        );
        checkColor(
            fixture.pixel(18, 4), { 0, 0, 0, 255 }, "Mirrored sprites must move from their origin"
        );
    }

    void testTintAndBlending(test::RenderFixture& fixture) {
        fixture.clear(0, 0, 255);
        auto white = kit2d::Texture::createSolid(1, 1, 255, 255, 255);
        auto* nativeTexture = fixture.device->nativeTexture(*white.getResource());
        if (!SDL_SetTextureBlendMode(nativeTexture, SDL_BLENDMODE_ADD))
            throw kit2d::Err { SDL_GetError() };
        if (!SDL_SetTextureColorMod(nativeTexture, 1, 1, 1))
            throw kit2d::Err { SDL_GetError() };
        if (!SDL_SetTextureAlphaMod(nativeTexture, 1))
            throw kit2d::Err { SDL_GetError() };

        auto transparentRed = makeSprite(white, 0.0f, 0.0f);
        transparentRed.setColor(1.0f, 0.0f, 0.0f, 0.5f);
        auto red = makeSprite(white, 1.0f, 0.0f);
        red.setColor(1.0f, 0.0f, 0.0f);
        auto green = makeSprite(white, 2.0f, 0.0f);
        green.setColor(0.0f, 1.0f, 0.0f);
        auto blue = makeSprite(white, 3.0f, 0.0f);
        blue.setColor(0.0f, 0.0f, 1.0f);

        kit2d::SpriteBatch batch;
        check(batch.isBlendingEnabled(), "Blending must be enabled by default");
        batch.begin(fixture.graphics);
        batch.draw(transparentRed);
        batch.disableBlending();
        check(batch.renderCalls == 1, "Blend-state changes must flush pending sprites first");
        batch.draw(red);
        batch.enableBlending();
        batch.draw(green);
        batch.draw(blue);
        batch.end();
        check(batch.renderCalls == 3, "Blend changes must split geometry submissions");
        checkColor(
            fixture.pixel(0, 0), { 128, 0, 127, 255 },
            "Sprite alpha must composite while blending is enabled", 1
        );
        checkColor(
            fixture.pixel(1, 0), { 255, 0, 0, 255 },
            "Disabled blending must replace the destination pixel"
        );
        checkColor(
            fixture.pixel(2, 0), { 0, 255, 0, 255 }, "Sprite tint must be stored per sprite");
        checkColor(
            fixture.pixel(3, 0), { 0, 0, 255, 255 }, "Sprites must retain their own tint");
        SDL_BlendMode mode;
        if (!SDL_GetTextureBlendMode(nativeTexture, &mode))
            throw kit2d::Err { SDL_GetError() };
        check(
            mode == SDL_BLENDMODE_ADD, "Geometry submissions must restore the texture blend mode"
        );
        checkThrows<kit2d::Err>([&] {
            const kit2d::Vertex vertices[3] {
                { 0.0f, 0.0f, { 255, 255, 255, 255 }, 0.0f, 0.0f },
                { 1.0f, 0.0f, { 255, 255, 255, 255 }, 1.0f, 0.0f },
                { 0.0f, 1.0f, { 255, 255, 255, 255 }, 0.0f, 1.0f }
            };
            const int indices[] { 0, 1, 3 };
            fixture.graphics.drawGeometry(white, vertices, 3, indices, 3);
        });
        if (!SDL_GetTextureBlendMode(nativeTexture, &mode))
            throw kit2d::Err { SDL_GetError() };
        check(
            mode == SDL_BLENDMODE_ADD, "Failed geometry draws must also restore texture blend state"
        );
    }

}

int main(int argc, char** argv) {
    const std::string_view group = argc > 1 ? argv[1] : "all";
    int failures = 0;
    const auto run = [&](std::string_view name, auto testGroup) {
        if (group != "all" && group != name)
            return;
        try {
            test::RenderFixture fixture { 32, 16 };
            testGroup(fixture);
        } catch (const std::exception& error) {
            std::cerr << name << ": " << error.what() << '\n';
            ++failures;
        }
    };
    run("lifecycle", testLifecycle);
    run("batching", testBatching);
    run("views", testTextureViewsAndTransforms);
    run("retained", testRetainedViews);
    run("transforms", testSpriteTransforms);
    run("blending", testTintAndBlending);
    return failures ? 1 : 0;
}
