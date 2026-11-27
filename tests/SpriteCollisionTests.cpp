#include "kit2d/sprite/Sprite.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

    using namespace kit2d;

    const auto profiles = CollisionMasks::fromJson(R"({
      "version":1,
      "sprites":{
        "probe":{"shared":{"simple":{"type":"rect","x":0,"y":0,"width":0.15,"height":0.5}}},
        "rectangle":{"shared":{"simple":{"type":"rect","x":0,"y":0,"width":4,"height":4}}},
        "circle":{"shared":{"simple":{"type":"circle","x":0,"y":0,"radius":2.5}}},
        "animation":{
          "shared":{"simple":{"type":"rect","x":2,"y":0,"width":1,"height":2}},
          "frames":{
            "2":{"pixel":{"width":4,"height":2,"rows":[[[0,1]],[]]}},
            "10":{"pixel":{"width":4,"height":2,"rows":[[[2,1]],[]]}},
            "22":{"pixel":{"width":4,"height":2,"rows":[[],[]]}}
          }
        },
        "compound":{"shared":{"compound":{"shapes":[
          {"type":"capsule","start":[0,0],"end":[2,0],"radius":0.5},
          {"type":"polygon","points":[[4,0],[6,0],[5,2]]}
        ]}}},
        "outline":{"shared":{"vector":{"paths":[
          [{"op":"moveTo","to":[0,0]},{"op":"lineTo","to":[8,0]},
           {"op":"lineTo","to":[8,8]},{"op":"lineTo","to":[0,8]},{"op":"close"}],
          [{"op":"moveTo","to":[2,2]},{"op":"lineTo","to":[6,2]},
           {"op":"lineTo","to":[6,6]},{"op":"lineTo","to":[2,6]},{"op":"close"}]
        ]}}},
        "curve":{"shared":{"vector":{"paths":[
          [{"op":"moveTo","to":[0,0]},
           {"op":"quadraticTo","to":[4,0],"control":[2,8]},
           {"op":"cubicTo","to":[0,0],"control":[3,-4],"control2":[1,-4]},
           {"op":"close"}]
        ]}}},
        "mask":{"shared":{"pixel":{"width":4,"height":2,"rows":[[[0,1]],[]]}}}
      }
    })");

    TextureView region(int width = 4, int height = 2) {
        TextureView view;
        view.setTextureRect({ 30, 50, width, height });
        return view;
    }

    Sprite collider(std::string_view name) {
        Sprite sprite { region() };
        sprite.setCollisionProfile(profiles.getProfile(name));
        return sprite;
    }

    void expect(
        const Sprite& a,
        const Sprite& b,
        bool expected,
        const char* message
    ) {
        if (a.collidesWith(b) != expected || b.collidesWith(a) != expected)
            throw std::runtime_error { message };
    }

    void testSimpleAndCompound() {
        auto rect = collider("rectangle");
        auto moved = rect;
        moved.setPosition(4.0f, 0.0f);
        expect(rect, moved, false, "Touching rectangular edges must not collide");
        moved.setPosition(3.95f, 0.0f);
        expect(rect, moved, true, "Overlapping rectangles must collide");
        moved.setScale(0.0f, 1.0f);
        expect(rect, moved, false, "A collapsed collider cannot overlap with positive area");
        expect(rect, Sprite {}, false, "Sprites without collision layers cannot collide");

        auto circle = collider("circle");
        auto other = circle;
        other.setPosition(3.0f, 4.0f);
        expect(circle, other, false, "Diagonally tangent circles must not collide");
        other.setPosition(3.0f, 3.95f);
        expect(circle, other, true, "Overlapping circles must collide");
        expect(circle, circle, true, "Coincident circles have overlapping interiors");

        // Matching ellipse transforms reduce to the circle distance test in local space.
        circle.setScale(2.0f, 0.5f);
        other.setScale(2.0f, 0.5f);
        for (int x = -20; x <= 20; ++x) {
            for (int y = -10; y <= 10; ++y) {
                other.setPosition(x * 0.5f, y * 0.25f);
                const double localX = x * 0.25;
                const double localY = y * 0.5;
                expect(circle, other, localX * localX + localY * localY < 25.0,
                    "Matching ellipses must agree with their local-space circle test");
            }
        }

        auto probe = collider("probe");
        circle.setScale(2.0f, 1.0f);
        probe.setPosition(4.0f, 0.1f);
        expect(circle, probe, true, "Nonuniform scale must turn a circle into an ellipse");
        probe.setPosition(4.0f, 2.0f);
        expect(circle, probe, false, "An ellipse must reject a point inside its bounds only");

        auto compound = collider("compound");
        probe.setPosition(1.0f, 0.4f);
        expect(compound, probe, true, "A capsule in a compound layer must collide");
        probe.setPosition(3.0f, 0.0f);
        expect(compound, probe, false, "The gap between compound shapes must remain empty");
        probe.setPosition(4.8f, 0.5f);
        expect(compound, probe, true, "A convex polygon in a compound layer must collide");
    }

    void testOutline() {
        auto outline = collider("outline");
        auto probe = collider("probe");
        probe.setPosition(3.0f, 3.0f);
        expect(outline, probe, false, "The inside of an even–odd hole must remain empty");
        probe.setPosition(1.9f, 3.0f);
        expect(outline, probe, true, "A probe straddling a hole must hit its filled edge");
        probe.setPosition(0.5f, 1.0f);
        expect(outline, probe, true, "The outer contour must contain the probe");

        auto curve = collider("curve");
        probe.setPosition(1.9f, 2.0f);
        expect(curve, probe, true, "The quadratic bulge must remain after flattening");
        probe.setPosition(1.9f, -2.0f);
        expect(curve, probe, true, "The cubic bulge must remain after flattening");
        probe.setPosition(1.9f, 4.2f);
        expect(curve, probe, false, "The exterior of the curve must remain empty");
    }

    void testPixelsAndFrames() {
        Sprite animation { std::vector<TextureView> { region(), region(), region() }, 8.0f };
        animation.setCollisionProfile(profiles.getProfile("animation"), { 2, 10, 22 });
        auto brick = collider("probe");
        brick.setPosition(0.8f, 0.2f);
        expect(brick, animation, true,
            "A thin overlap must hit the opaque pixel even outside the coarse shape");
        brick.setPosition(1.0f, 0.2f);
        expect(brick, animation, false, "Touching an opaque cell edge must not collide");
        brick.setPosition(0.8f, 0.2f);
        animation.update(0.125f);
        expect(brick, animation, false, "A later frame must use its own pixel mask");
        brick.setPosition(2.6f, 0.2f);
        expect(brick, animation, true, "The second source frame must hit at its new offset");
        animation.update(0.125f);
        expect(brick, animation, false, "An explicitly empty pixel mask must not collide");
        animation.setCollisionLayerEnabled(CollisionLayer::Pixel, false);
        expect(brick, animation, true, "Disabling the pixel layer must fall back to the simple shape");

        auto mask = collider("mask");
        auto rotated = mask;
        rotated.setRotation(90.0f);
        rotated.setPosition(1.0f, 0.0f);
        expect(mask, rotated, true, "Rotated pixel cells must overlap by area");
        rotated.setPosition(2.0f, 0.0f);
        expect(mask, rotated, false, "Rotated mask edges alone must not collide");

        mask.setSize(8.0f, 2.0f);
        mask.setOrigin(4.0f, 0.0f);
        mask.setScale(-1.0f, 1.0f);
        brick.setPosition(7.5f, 0.2f);
        expect(brick, mask, true, "Resize and mirror must use the sprite's drawing pivot");
        brick.setPosition(0.25f, 0.2f);
        expect(brick, mask, false, "A mirrored mask must leave its original side empty");
    }

}

int main() {
    try {
        testSimpleAndCompound();
        testOutline();
        testPixelsAndFrames();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
