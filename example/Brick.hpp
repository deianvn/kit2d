#ifndef KIT2D_EXAMPLE_BRICK_HPP
#define KIT2D_EXAMPLE_BRICK_HPP

#include "../include/kit2d/scene.hpp"

#include <string_view>

class Brick : public kit2d::Actor {
public:
    static constexpr std::string_view types { "SORGCV" };

    Brick(
        float x,
        float y,
        float width,
        float height,
        char type
    );
    void prepare(kit2d::AssetManager& assetManager) override;
    void reset();
    int hit();
    bool isDestroyed() const {
        return hits == 0;
    }
    int getHitsRemaining() const {
        return hits;
    }
    float getWidth() const {
        return width;
    }
    float getHeight() const {
        return height;
    }

private:
    char type;
    int hits;
    float width;
    float height;
    std::vector<kit2d::TextureView> frames;
    std::vector<kit2d::TextureView> damagedFrames;
    kit2d::Sprite healthyCostume;
    kit2d::Sprite damagedCostume;
};

#endif
