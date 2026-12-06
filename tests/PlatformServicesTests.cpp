#include "kit2d/GameMain.hpp"
#include "kit2d/core.hpp"

#include <filesystem>
#include <stdexcept>

namespace {

    constexpr unsigned char imageFile[] {
        0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
        0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02,
        0x08, 0x06, 0x00, 0x00, 0x00, 0x72, 0xb6, 0x0d, 0x24, 0x00, 0x00, 0x00,
        0x1a, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63, 0xe0, 0x51, 0xb2, 0xf8,
        0x9f, 0x92, 0x9a, 0xc6, 0xc0, 0xa0, 0xa5, 0xad, 0x73, 0xf4, 0xc4, 0xc9,
        0x53, 0x01, 0x00, 0x31, 0x27, 0x06, 0x86, 0x42, 0xc8, 0x60, 0xee, 0x00,
        0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
    };

    void check(bool valid, const char* message) {
        if (!valid)
            throw std::runtime_error(message);
    }

}

int kit2d::gameMain(int argc, char** argv) {
    check(argc == 2, "Expected an image output path");
    std::filesystem::current_path(std::filesystem::temp_directory_path());
    check(!playHapticFeedback(HapticEffect::Tap), "Desktop haptics should be a no-op");
    const auto asset = assetPath("collisions.json");
    check(isRegularFile(asset.c_str()), "Assets must resolve from outside the game directory");
    check((gameWindowFlags() & Flags::WINDOW_RESIZABLE) != 0, "Desktop game windows should be resizable");

    writeFile(argv[1], { reinterpret_cast<const char*>(imageFile), sizeof(imageFile) });
    check(isRegularFile(argv[1]), "Expected a regular file after writing");
    const auto image = Image::load(argv[1]);
    const auto size = image.getSize();
    const auto* pixels = image.getPixels();
    check(size.x == 2 && size.y == 2, "Incorrect decoded image size");
    check(pixels[0].r == 12 && pixels[0].g == 34 && pixels[0].b == 56 && pixels[0].a == 255,
        "Expected four ordered RGBA channels");
    check(pixels[1].a == 0 && pixels[2].a == 197 && pixels[3].a == 80, "Incorrect alpha or row order");
    std::filesystem::remove(argv[1]);
    check(!isRegularFile(argv[1]), "Expected the removed file to be absent");
    return 0;
}
