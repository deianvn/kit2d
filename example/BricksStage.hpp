#ifndef KIT2D_BRICKS_STAGE_HPP
#define KIT2D_BRICKS_STAGE_HPP

#include "../include/kit2d/scene.hpp"

#include "Board.hpp"

class BricksStage : public kit2d::Stage {
public:
    BricksStage(kit2d::Application& application);
    void prepare() override;
    void update(float deltaTime) override;
    void render(kit2d::SpriteBatch& spriteBatch) override;

private:
    bool updateIntro(float deltaTime);

    Board board;
    kit2d::OrthographicCamera& camera;
    float introElapsed { 0.0f };
    bool introComplete { false };
    bool mouseControl { false };
};

#endif
