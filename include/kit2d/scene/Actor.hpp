#ifndef KIT2D_SCENE_ACTOR_HPP
#define KIT2D_SCENE_ACTOR_HPP

#include <optional>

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
        void setScale(float x, float y);
        void setRotation(float degrees);
        virtual void prepare(AssetManager& assetManager);
        virtual void act(float deltaTime);
        virtual void draw(SpriteBatch& spriteBatch);

    protected:
        const Sprite& getCostume() const;

    private:
        Sprite costume;
        std::optional<Vec2> scale;
        std::optional<float> rotation;
    };

}

#endif
