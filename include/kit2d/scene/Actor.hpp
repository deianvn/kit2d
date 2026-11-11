#ifndef KIT2D_SCENE_ACTOR_HPP
#define KIT2D_SCENE_ACTOR_HPP

#include "../core/AssetManager.hpp"
#include "../sprite/SpriteBatch.hpp"

namespace kit2d {

    class Actor {
    public:
        Actor() = default;
        virtual ~Actor() = default;
        void dress(const Sprite& sprite);
        void setPosition(float x, float y);
        const Vec2& getPosition() const;
        virtual void prepare(AssetManager& assetManager);
        virtual void act(float deltaTime);
        virtual void draw(SpriteBatch& spriteBatch);

    private:
        Sprite costume;
    };

}

#endif
