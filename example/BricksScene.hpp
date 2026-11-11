#ifndef KIT2D_BRICKS_SCENE_HPP
#define KIT2D_BRICKS_SCENE_HPP

#include "../include/kit2d/scene.hpp"

#include "Board.hpp"

class BricksScene : public kit2d::Scene {
public:
    BricksScene(kit2d::Stage& stage);
    void prepare() override;
    void update(float deltaTime) override;
    void render(kit2d::SpriteBatch& spriteBatch) override;

private:
    bool updateIntro(float deltaTime);

    Board board;
    kit2d::OrthographicCamera camera;
    float introElapsed { 0.0f };
    bool introComplete { false };
    bool mouseControl { false };
};

#endif
