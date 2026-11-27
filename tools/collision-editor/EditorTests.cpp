#include "Editor.hpp"
#include "kit2d/sprite/Sprite.hpp"

#include <SDL_image.h>

#include <iostream>
#include <random>
#include <stdexcept>

namespace {

    using namespace collision_editor;
    using namespace kit2d;

    void check(bool condition, const char* message) {
        if (!condition)
            throw std::runtime_error { message };
    }

    struct TemporaryDirectory {
        fs::path path;

        TemporaryDirectory() {
            std::random_device random;
            do {
                path = fs::temp_directory_path() / ("kit2d-collision-test-" + std::to_string(random()));
            } while (!fs::create_directory(path));
        }

        ~TemporaryDirectory() {
            std::error_code error;
            fs::remove_all(path, error);
        }
    };

    Sprite collider(const std::shared_ptr<const CollisionProfile>& profile, int size) {
        TextureView view;
        view.setTextureRect({ 0, 0, size, size });
        Sprite sprite { view };
        sprite.setCollisionProfile(profile);
        return sprite;
    }

    void testGeneration() {
        Mask selection { 16, 16 };
        Mask alpha { 16, 16 };
        for (int y = 1; y < 9; ++y) {
            for (int x = 1; x < 9; ++x) {
                alpha.at(x, y) = x <= 2 || x >= 7 || y <= 2 || y >= 7;
                selection.at(x, y) = 1;
            }
        }
        alpha.at(9, 9) = selection.at(9, 9) = 1;

        Document model;
        auto& layers = model.profiles["mask"].shared;
        layers = generate(selection, &alpha, false);
        model.profiles["probe"].shared[0] = SimpleCollisionShape {
            CollisionRect { { 0, 0 }, 0.5f, 0.5f }
        };
        const auto& vector = std::get<VectorCollisionPaths>(*layers[2]);
        check(vector.paths.size() == 3, "Trace must preserve the hole and diagonally touching island");
        const auto& mask = std::get<PixelCollisionMask>(*layers[3]);
        check(Mask { mask }.pixels == alpha.pixels, "Pixel layer must match the alpha-clipped region");
        const auto& simple = std::get<SimpleCollisionShape>(*layers[0]);
        const auto& rect = std::get<CollisionRect>(simple);
        check(rect.position == Vec2 { 1, 1 } && rect.width == 9 && rect.height == 9,
            "Simple rectangle must fit the selected pixels");
        const auto circles = generate(selection, &alpha, true);
        check(std::holds_alternative<CollisionCircle>(std::get<SimpleCollisionShape>(*circles[0])),
            "Circle fitting must produce a circle");

        const auto profiles = CollisionMasks::fromJson(model.toJson());
        auto source = collider(profiles.getProfile("mask"), 16);
        auto probe = collider(profiles.getProfile("probe"), 1);
        for (auto layer : { CollisionLayer::Compound, CollisionLayer::Vector, CollisionLayer::Pixel }) {
            for (std::size_t i = 0; i < layerKeys.size(); ++i) {
                const auto current = static_cast<CollisionLayer>(i);
                source.setCollisionLayerEnabled(current, current == layer);
            }
            probe.setPosition(1.25f, 1.25f);
            check(source.collidesWith(probe), "The outline must cover the selected ring");
            probe.setPosition(4.25f, 4.25f);
            check(!source.collidesWith(probe), "The hole must stay open in detailed layers");
            probe.setPosition(9.25f, 9.25f);
            check(source.collidesWith(probe), "The imported outline must retain a separate island");
        }

        Mask noisy { 64, 64 };
        for (int y = 0; y < noisy.height; ++y) {
            for (int x = 0; x < noisy.width; ++x)
                noisy.at(x, y) = (x + y) % 2;
        }
        layers = generate(noisy, nullptr, false);
        check(std::get<CompoundCollisionShapes>(*layers[1]).shapes.size() <= 128,
            "Complex selections must have a bounded compound layer");
        CollisionMasks::fromJson(model.toJson());

        Mask painted { 16, 16 };
        painted.stroke({ 1.5f, 2.5f }, { 11.5f, 2.5f }, 0.5f, true);
        painted.stroke({ 5.5f, 2.5f }, { 5.5f, 2.5f }, 0.5f, false);
        check(painted.get(1, 2) && painted.get(11, 2) && !painted.get(5, 2) &&
            painted.runs().rows[2].size() == 2, "Painting and erasing must preserve contiguous runs");
    }

    void testRoundTrip(const fs::path& fixture, const fs::path& path) {
        auto document = Document::open(fixture);
        const auto& profile = document.profile("player/slash");
        check(!profile.own(2, 0) && profile.effective(2, 0), "Inherited simple layer was lost");
        check(profile.own(10, 3) && std::holds_alternative<std::monostate>(*profile.own(10, 3)),
            "Explicitly disabled frame layer was lost");
        document.save(path);
        const auto saved = readText(path);
        check(Document::open(path).toJson() == saved, "Opening saved JSON must preserve the document");
        document.profiles["brick"].shared[0] = SimpleCollisionShape {
            CollisionCircle { { 0, 0 }, -1 }
        };
        bool rejected = false;
        try {
            document.save(path);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        check(rejected && readText(path) == saved, "Invalid edits must leave the previous file intact");
    }

    void image(const fs::path& path) {
        auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> {
            SDL_CreateRGBSurfaceWithFormat(0, 16, 16, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface
        };
        check(surface != nullptr, "Cannot create the test frame");
        SDL_FillRect(surface.get(), nullptr, SDL_MapRGBA(surface->format, 135, 150, 210, 255));
        check(IMG_SavePNG(surface.get(), path.u8string().c_str()) == 0, "Cannot write the test frame");
    }

    void push(SDL_Event event) {
        check(SDL_PushEvent(&event) == 1, "Could not queue an editor input event");
    }

    void key(SDL_Keycode code, SDL_Keymod modifier = KMOD_NONE) {
        SDL_Event event {};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = code;
        event.key.keysym.mod = modifier;
        push(event);
    }

    void button(int x, int y, std::uint32_t type) {
        SDL_Event event {};
        event.type = type;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = x;
        event.button.y = y;
        push(event);
    }

    void click(int x, int y) {
        button(x, y, SDL_MOUSEBUTTONDOWN);
        button(x, y, SDL_MOUSEBUTTONUP);
    }

    void dragMouse(int x, int y, int endX, int endY) {
        button(x, y, SDL_MOUSEBUTTONDOWN);
        SDL_Event event {};
        event.type = SDL_MOUSEMOTION;
        event.motion.x = endX;
        event.motion.y = endY;
        push(event);
        button(endX, endY, SDL_MOUSEBUTTONUP);
    }

    void testEditor(const fs::path& temporary, const fs::path& fixture) {
        const auto path = temporary / "edit.json";
        auto document = Document::open(fixture);
        document.profiles["probe"];
        document.save(path);
        const auto first = temporary / "probe_2.png";
        const auto second = temporary / "probe_10.png";
        image(first);
        image(second);

        using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
        using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
        Window window { SDL_CreateWindow("Collision editor test", 0, 0, 960, 706,
            SDL_WINDOW_HIDDEN), SDL_DestroyWindow };
        check(window != nullptr, "Cannot create the editor window");
        Renderer renderer { SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE),
            SDL_DestroyRenderer };
        check(renderer != nullptr, "Cannot create the editor renderer");
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
        Editor editor { window.get(), renderer.get() };
        editor.openArtwork({ second, first });
        editor.openMasks(path);
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

        // The 16px source is fitted at 24x at (255, 117) in this test window.
        key(SDLK_b);
        dragMouse(411, 273, 459, 273);
        click(780, 490);  // Generate all four shared layers.
        click(423, 261);  // Select the generated rectangle.
        dragMouse(519, 333, 543, 357);  // Resize its bottom-right handle.

        click(134, 612);  // Jump to source frame 10.
        click(863, 106);  // Edit only that frame.
        key(SDLK_4);
        click(122, 313);  // Change brush target to the actual pixel mask.
        for (int i = 0; i < 4; ++i)
            key(SDLK_LEFTBRACKET);
        click(603, 465);

        key(SDLK_3);
        click(120, 179); // Pen
        click(279, 141);
        dragMouse(351, 141, 367, 145);
        click(279, 213);
        key(SDLK_RETURN);

        key(SDLK_s, KMOD_CTRL);
        SDL_Event quit {};
        quit.type = SDL_QUIT;
        push(quit);
        key(SDLK_RETURN); // Leave the unsaved-edit prompt if save failed.
        editor.run();

        const auto reopened = Document::open(path);
        const auto& edited = reopened.profile("probe");
        for (const auto& layer : edited.shared)
            check(layer.has_value(), "Painting and generating must populate all four shared layers");
        const auto& rect = std::get<CollisionRect>(std::get<SimpleCollisionShape>(*edited.shared[0]));
        check(rect.width == 8 && rect.height == 6, "Mouse handles must resize the generated rectangle");
        check(!edited.own(10, 0), "Editing frame 10 must leave its other layers inherited");
        const auto& shared = std::get<PixelCollisionMask>(*edited.shared[3]);
        const auto& override = edited.own(10, 3);
        check(override && !Mask { shared }.get(14, 14) &&
            Mask { std::get<PixelCollisionMask>(*override) }.get(14, 14),
            "The pixel brush must create a frame override without changing the shared mask");
        const auto& paths = std::get<VectorCollisionPaths>(*edited.effective(10, 2)).paths;
        check(paths.size() == 2 && paths[1][1].op == CollisionPathCommand::Op::CubicTo,
            "A dragged Pen anchor must create a cubic curve in the selected frame");
        check(reopened.profile("brick").shared[0].has_value(),
            "Saving edits must keep other sprite profiles intact");
    }

}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Pass the collision fixture path");
        testGeneration();
        const TemporaryDirectory temporary;
        testRoundTrip(argv[1], temporary.path / "round-trip.json");
        SDL_SetMainReady();
        check(SDL_Init(SDL_INIT_VIDEO) == 0, SDL_GetError());
        struct Quit {
            ~Quit() {
                IMG_Quit();
                SDL_Quit();
            }
        } quit;
        IMG_Init(IMG_INIT_PNG);
        testEditor(temporary.path, argv[1]);
        std::cout << "Collision editor tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
