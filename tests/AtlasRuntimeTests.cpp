#include "TestSupport.hpp"
#include "kit2d/core/AssetManager.hpp"
#include "kit2d/core/Files.hpp"
#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
    try {
        test::check(argc == 2, "Expected the packed atlas manifest");
        test::RenderFixture fixture { 32, 16 };
        const auto path = std::filesystem::u8path(argv[1]);
        kit2d::TextureView frame;
        {
            kit2d::AssetManager assets;
            assets.loadAtlas(argv[1]);
            assets.process();
            const auto& atlas = assets.getAtlas(argv[1]);
            frame = atlas.getRegion("hero_run", 10);
            test::check(atlas.getRegion("glow").getTextureRect().width == 2, "Static atlas region lost");
            test::checkThrows<std::out_of_range>([&] { atlas.getRegion("hero_run", 3); });
        }
        fixture.graphics.draw(frame, 0, 0);
        const auto pixel = fixture.pixel(0, 0);
        test::check(pixel.g == 170 && pixel.b == 220, "Packed frame selected the wrong page or rectangle");
        kit2d::ImportLimits small;
        small.pixels = 1;
        test::checkThrows<std::runtime_error>([&] { kit2d::Atlas invalid(argv[1], small); });
        const auto invalid = (path.parent_path() / "invalid.json").u8string();
        kit2d::writeFile(invalid.c_str(), R"({"version":1,"pages":[{"image":"../file.png","width":1,"height":1}],"regions":[{}]})");
        test::checkThrows<std::runtime_error>([&] { kit2d::Atlas refused(invalid.c_str()); });
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
