#include "kit2d/core/Err.hpp"
#include "kit2d/core/Graphics.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

namespace kit2d {

    Graphics::Graphics() = default;

    Graphics::~Graphics() = default;

    void Graphics::setTarget(Texture* texture) {
        Context::renderer().setTarget(texture ? texture->getResource() : nullptr);
    }

    void Graphics::setClipRect(const Rect* rect) {
        Context::renderer().setClipRect(rect);
    }

    void Graphics::setColor(
        uint8_t r,
        uint8_t g,
        uint8_t b,
        uint8_t a
    ) {
        Context::renderer().setColor({ r, g, b, a });
    }

    Point Graphics::getOutputSize() const {
        return Context::renderer().getOutputSize();
    }

    Point Graphics::getPhysicalOutputSize() const {
        return Context::renderer().getPhysicalOutputSize();
    }

    Point Graphics::getLogicalSize() const {
        return Context::renderer().getLogicalSize();
    }

    void Graphics::setLogicalSize(int width, int height) {
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("Logical presentation requires positive dimensions");
        Context::renderer().setLogicalSize({width, height});
    }

    void Graphics::clear() {
        Context::renderer().clear();
    }

    void Graphics::draw(
        Texture& texture,
        int x,
        int y
    ) {
        draw(TextureView { texture }, x, y);
    }

    void Graphics::draw(
        TextureView textureView,
        int x,
        int y
    ) {
        const auto& rect = textureView.rect;
        draw(textureView, { x, y, rect.width, rect.height });
    }

    void Graphics::draw(const TextureView& texture, const Rect& destination) {
        if (texture.resource)
            Context::renderer().drawTexture(*texture.resource, texture.rect, destination);
    }

    void Graphics::drawGeometry(
        const TextureView& texture,
        const Vertex* vertices,
        int vertexCount,
        const int* indices,
        int indexCount,
        BlendMode blendMode
    ) {
        if (!texture.resource)
            throw Err { "Geometry requires a texture" };
        Context::renderer().drawGeometry(
            *texture.resource, vertices, vertexCount, indices, indexCount, blendMode
        );
    }

    void Graphics::drawPoint(int x, int y) {
        Context::renderer().drawPoint(x, y);
    }

    void Graphics::drawLine(
        int x1,
        int y1,
        int x2,
        int y2
    ) {
        Context::renderer().drawLine(x1, y1, x2, y2);
    }

    void Graphics::drawRect(const Rect& rect) {
        Context::renderer().drawRect(rect);
    }

    void Graphics::fillRect(const Rect& rect) {
        Context::renderer().fillRect(rect);
    }

    void Graphics::present() {
        Context::renderer().present();
    }

}
