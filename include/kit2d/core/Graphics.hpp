#ifndef KIT2D_CORE_GRAPHICS_HPP
#define KIT2D_CORE_GRAPHICS_HPP

#include "RenderTypes.hpp"
#include "Rect.hpp"
#include "Texture.hpp"
#include "TextureView.hpp"

namespace kit2d {

    class Graphics {
    public:
        Graphics();
        virtual ~Graphics();
        void setTarget(Texture* texture = nullptr);
        void setClipRect(const Rect* rect = nullptr);
        void setColor(
            uint8_t r,
            uint8_t g,
            uint8_t b,
            uint8_t a
        );
        Point getOutputSize() const;
        Point getPhysicalOutputSize() const;
        Point getLogicalSize() const;
        void setLogicalSize(int width, int height);
        void clear();
        void draw(
            Texture& texture,
            int x,
            int y
        );
        void draw(
            TextureView textureView,
            int x,
            int y
        );
        void draw(const TextureView& texture, const Rect& destination);
        void drawGeometry(
            const TextureView& texture,
            const Vertex* vertices,
            int vertexCount,
            const int* indices,
            int indexCount,
            BlendMode blendMode = BlendMode::Alpha
        );
        void drawPoint(int x, int y);
        void drawLine(
            int x1,
            int y1,
            int x2,
            int y2
        );
        void drawRect(const Rect& rect);
        void fillRect(const Rect& rect);
        void present();
    };

}

#endif
