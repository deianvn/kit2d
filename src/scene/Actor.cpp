#include "../../include/kit2d/scene/Actor.hpp"

namespace kit2d {

    void Actor::dress(const Sprite& sprite) {
        const Vec2 position = costume.position;
        costume = sprite;
        costume.setPosition(position.x, position.y);
        costume.restart();
    }

    void Actor::setPosition(float x, float y) {
        costume.setPosition(x, y);
    }

    const Vec2& Actor::getPosition() const {
        return costume.position;
    }

    void Actor::prepare(AssetManager&) {
    }

    void Actor::act(float deltaTime) {
        costume.update(deltaTime);
    }

    void Actor::draw(SpriteBatch& spriteBatch) {
        spriteBatch.draw(costume);
    }

}
