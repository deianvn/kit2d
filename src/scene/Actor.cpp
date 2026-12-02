#include "../../include/kit2d/scene/Actor.hpp"

namespace kit2d {

    void Actor::dress(const Sprite& sprite) {
        const Vec2 position = costume.position;
        costume = sprite;
        costume.setPosition(position.x, position.y);
        if (scale)
            costume.setScale(scale->x, scale->y);
        if (rotation)
            costume.setRotation(*rotation);
        costume.restart();
    }

    void Actor::setPosition(float x, float y) {
        costume.setPosition(x, y);
    }

    const Vec2& Actor::getPosition() const {
        return costume.position;
    }

    void Actor::setScale(float x, float y) {
        costume.setScale(x, y);
        scale = Vec2 { x, y };
    }

    void Actor::setRotation(float degrees) {
        costume.setRotation(degrees);
        rotation = degrees;
    }

    const Sprite& Actor::getCostume() const {
        return costume;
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
