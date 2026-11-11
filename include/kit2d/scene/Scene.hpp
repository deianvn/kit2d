#ifndef KIT2D_SCENE_SCENE_HPP
#define KIT2D_SCENE_SCENE_HPP

#include "../core/AssetManager.hpp"
#include "../core/Input.hpp"
#include "../sprite/SpriteBatch.hpp"

namespace kit2d {

    class Stage;

    class Scene {
    public:
        Scene();
        Scene(Stage& stage);
        virtual ~Scene();
        void setStage(Stage& stage);
        Stage& getStage();
        const Stage& getStage() const;
        Input& getInput();
        const Input& getInput() const;
        virtual void prepare();
        virtual void update(float deltaTime);
        virtual void render(SpriteBatch& spriteBatch);

    protected:
        Stage* stage;
        AssetManager assetManager;
    };

}

#endif
