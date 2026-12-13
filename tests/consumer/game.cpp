#include <kit2d/GameMain.hpp>
#include <kit2d/core/Files.hpp>
#include <kit2d/core/Flags.hpp>
#include <kit2d/core/Image.hpp>
#include <kit2d/core/Log.hpp>
#include <kit2d/sprite/CollisionMasks.hpp>

int kit2d::gameMain(int, char**) {
    if (!Flags::INIT_VIDEO)
        return 1;
    auto masks = CollisionMasks::loadFromFile(assetPath("mask.json").c_str());
    auto image = Image::load(assetPath("sample.png").c_str());
    const auto profile = masks.getProfile("sample");
    if (!profile || !profile->getLayer(CollisionLayer::Simple, {}) || image.getSize().x != 1)
        return 1;
    logWarning("Kit2D packaged mask and image loaded");
    return 0;
}
