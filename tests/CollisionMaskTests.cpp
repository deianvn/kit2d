#include "kit2d/sprite/Sprite.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

    using namespace kit2d;

    void check(bool condition, const char* message) {
        if (!condition)
            throw std::runtime_error { message };
    }

    template <typename Call>
    void rejects(Call call, std::string_view diagnostic) {
        try {
            call();
        } catch (const std::invalid_argument& error) {
            check(std::string_view(error.what()).find(diagnostic) != std::string_view::npos,
                "Expected a diagnostic naming the invalid sprite, layer, or field");
            return;
        }
        throw std::runtime_error { "Expected invalid collision data to be rejected" };
    }

    void testSpriteBinding(const char* path) {
        const auto profile = CollisionMasks::loadFromFile(path).getProfile("player/slash");
        TextureView first, second;
        first.setTextureRect({ 20, 10, 4, 2 });
        second.setTextureRect({ 30, 10, 4, 2 });
        Sprite sprite { std::vector<TextureView> { first, second }, 8.0f };

        rejects([&] { sprite.setCollisionProfile(profile, { 2, 9 }); }, "unknown source frame 10");
        rejects([&] { sprite.setCollisionProfile(profile, { 2 }); }, "one source ID");
        sprite.setCollisionProfile(profile, { 2, 10 });

        const auto* simple = sprite.getCollisionLayer(CollisionLayer::Simple);
        check(simple && std::holds_alternative<CollisionRect>(
            std::get<SimpleCollisionShape>(*simple)), "The frame must inherit its simple layer");
        const auto* mask = std::get_if<PixelCollisionMask>(
            sprite.getCollisionLayer(CollisionLayer::Pixel)
        );
        check(mask && mask->rows[0].empty() && mask->rows[1].empty(),
            "An empty mask override must resolve to explicit empty geometry");
        const auto* compound = std::get_if<CompoundCollisionShapes>(
            sprite.getCollisionLayer(CollisionLayer::Compound)
        );
        check(compound && compound->shapes.size() == 1,
            "Playback index zero must resolve source frame 2");

        sprite.update(0.125f);
        check(sprite.getCollisionLayer(CollisionLayer::Pixel) == nullptr,
            "Source frame 10 must disable the pixel layer");
        check(sprite.getCollisionLayer(CollisionLayer::Simple) == simple,
            "Advancing the animation must reuse the shared layer");
        const auto* vector = std::get_if<VectorCollisionPaths>(
            sprite.getCollisionLayer(CollisionLayer::Vector)
        );
        check(vector && vector->paths[0][1].control == Vec2 { 2.0f, 2.0f },
            "The loader must preserve authored curve control points");
        sprite.setCollisionLayerEnabled(CollisionLayer::Compound, false);
        check(sprite.getCollisionLayer(CollisionLayer::Compound) == nullptr,
            "A sprite toggle must gate the frame's layer");
        sprite.restart();
        check(sprite.getCollisionLayer(CollisionLayer::Compound) == nullptr,
            "The sprite toggle must also gate frame overrides");
        sprite.setCollisionLayerEnabled(CollisionLayer::Compound, true);

        Sprite copy = sprite;
        sprite.setTextureView(first);
        check(sprite.getCollisionLayer(CollisionLayer::Simple) == nullptr &&
            copy.getCollisionLayer(CollisionLayer::Simple) == simple,
            "Replacing a sequence must invalidate its binding without changing sprite copies");

        second.setTextureRect({ 30, 10, 6, 2 });
        Sprite wrongSize { std::vector<TextureView> { second, first }, 8.0f };
        rejects([&] { wrongSize.setCollisionProfile(profile, { 2, 10 }); }, "pixel mask dimensions");

        Sprite brick { first };
        brick.setCollisionProfile(CollisionMasks::loadFromFile(path).getProfile("brick"));
        check(brick.getCollisionLayer(CollisionLayer::Simple) &&
            brick.getCollisionLayer(CollisionLayer::Pixel) == nullptr,
            "A static sprite must be able to bind just a simple shape");
    }

    void testValidation() {
        rejects([] { CollisionMasks::fromJson(R"({"version":2,"sprites":{}})"); }, "version");
        rejects([] { CollisionMasks::fromJson(R"({"version":1,"version":1,"sprites":{}})"); },
            "duplicate object property");
        rejects([] { CollisionMasks::fromJson(R"({"version":1,"sprites":{"hero":{"shared":{
            "simple":{"type":"rect","x":0,"y":0,"width":0,"height":8}
        }}}})"); }, "hero.shared.simple.width");
        rejects([] { CollisionMasks::fromJson(R"({"version":1,"sprites":{"hero":{"shared":{
            "pixel":{"width":4,"height":1,"rows":[[[0,3],[2,1]]]}
        }}}})"); }, "hero.shared.pixel.rows[0][1]");
        rejects([] { CollisionMasks::fromJson(R"({"version":1,"sprites":{"hero":{"shared":{
            "vector":{"paths":[[{"op":"moveTo","to":[0,0]},{"op":"lineTo","to":[1,0]},
                {"op":"lineTo","to":[1,1]}]]}
        }}}})"); }, "end with close");

        static constexpr char single[] = R"({"version":1,"sprites":{"hero":{}}})";
        ImportLimits limits;
        limits.entries = 0;
        rejects([&] { CollisionMasks::fromJson(single, limits); }, "too many sprites");
        limits = {};
        limits.jsonBytes = 2;
        rejects([&] { CollisionMasks::fromJson(single, limits); }, "byte budget");
        limits = {};
        limits.jsonValues = 2;
        rejects([&] { CollisionMasks::fromJson(single, limits); }, "value budget");
        limits = {};
        limits.geometryWork = 1;
        rejects([&] { CollisionMasks::fromJson(R"({"version":1,"sprites":{"x":{"shared":{
            "compound":{"shapes":[{"type":"polygon","points":[[0,0],[1,0],[0,1]]}]}}}}})", limits); },
            "geometry work budget");
        const auto unicode = CollisionMasks::fromJson(R"({"version":1,"sprites":{"\u96ea":{}}})");
        check(unicode.getProfile(u8"\u96ea")->getName() == u8"\u96ea", "JSON names must decode as UTF-8");
    }

}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Expected collision fixture path");
        testSpriteBinding(argv[1]);
        testValidation();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
