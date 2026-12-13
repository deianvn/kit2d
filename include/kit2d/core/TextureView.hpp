#ifndef KIT2D_CORE_TEXTURE_VIEW_HPP
#define KIT2D_CORE_TEXTURE_VIEW_HPP

#include "Rect.hpp"
#include "Texture.hpp"

namespace kit2d {

    class TextureView {
    public:
        TextureView() = default;
        TextureView(const Texture& texture);
        TextureView(const Texture& texture, Rect textureRect);
        void setTexture(const Texture& texture);
        void setTexture(const Texture& texture, Rect textureRect);
        void setTextureRect(const Rect& textureRect);
        const Rect& getTextureRect() const;
        Point getTextureSize() const;
        bool hasTexture() const;

    private:
        friend class Graphics;
        friend class SpriteBatch;

        std::shared_ptr<const platform::TextureResource> resource;
        Rect rect;
    };

}

#endif
