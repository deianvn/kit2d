#include "kit2d/core/TextureView.hpp"
#include "kit2d/platform/Backend.hpp"

namespace kit2d {

    TextureView::TextureView(const Texture& texture) {
        setTexture(texture);
    }

    TextureView::TextureView(const Texture& texture, Rect textureRect) {
        setTexture(texture, textureRect);
    }

    void TextureView::setTexture(const Texture& texture) {
        const auto& size = texture.getSize();
        setTexture(texture, { 0, 0, size.x, size.y });
    }

    void TextureView::setTexture(const Texture& texture, Rect textureRect) {
        resource = texture.getResource();
        rect = textureRect;
    }

    void TextureView::setTextureRect(const Rect& textureRect) {
        rect = textureRect;
    }

    const Rect& TextureView::getTextureRect() const {
        return rect;
    }

    Point TextureView::getTextureSize() const {
        return resource ? resource->size : Point {};
    }

    bool TextureView::hasTexture() const {
        return resource != nullptr;
    }

}
