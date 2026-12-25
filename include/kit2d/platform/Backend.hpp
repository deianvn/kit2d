#ifndef KIT2D_PLATFORM_BACKEND_HPP
#define KIT2D_PLATFORM_BACKEND_HPP

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "../core/Events.hpp"
#include "../core/Rect.hpp"
#include "../core/RenderTypes.hpp"

namespace kit2d::platform {

    // Backends update the same input snapshot used by portable game code.
    class InputWriter {
    public:
        explicit InputWriter(Input& input, EventFrame* frame = nullptr, MouseMode mouse = MouseMode::Pointer)
            : input(input), eventFrame(frame), mode(mouse) {
        }

        EventFrame* events() const noexcept { return eventFrame; }
        MouseMode mouseMode() const noexcept { return mode; }

        void reset() {
            input.reset();
        }

        void setKeyPressed(
            Key key,
            bool pressed,
            bool repeated = false
        ) {
            input.setKeyPressed(key, pressed, repeated);
        }

        void moveMouse(
            int x,
            int y,
            int deltaX,
            int deltaY
        ) {
            input.moveMouse(x, y, deltaX, deltaY);
        }

        void setMousePressed(MouseButton button, bool pressed) {
            input.setMousePressed(button, pressed);
        }

        void scrollMouse(int x, int y) {
            input.scrollMouse(x, y);
        }

        void touchDown(
            std::int64_t id,
            int x,
            int y
        ) {
            input.touchDown(id, x, y);
        }

        void touchMove(
            std::int64_t id,
            int x,
            int y,
            int deltaX,
            int deltaY
        ) {
            input.touchMove(id, x, y, deltaX, deltaY);
        }

        void touchUp(
            std::int64_t id,
            int x,
            int y,
            int deltaX,
            int deltaY
        ) {
            input.touchUp(id, x, y, deltaX, deltaY, false);
        }

        void touchCancel(std::int64_t id, int x, int y, int dx, int dy) {
            input.touchUp(id, x, y, dx, dy, true);
        }

        void setControllerConnected(std::size_t index, bool connected) {
            input.setControllerConnected(index, connected);
        }

        void setControllerPressed(
            std::size_t index,
            ControllerButton button,
            bool pressed
        ) {
            input.setControllerPressed(index, button, pressed);
        }

    private:
        Input& input;
        EventFrame* eventFrame;
        MouseMode mode;
    };

    class TextureResource {
    public:
        explicit TextureResource(Point size) : size(size) {
        }

        virtual ~TextureResource() = default;

        const Point size;
    };

    class RenderDevice {
    public:
        virtual ~RenderDevice() = default;

        virtual std::unique_ptr<TextureResource> loadTexture(const char* path) = 0;
        virtual std::unique_ptr<TextureResource> createSolidTexture(Point size, Color color) = 0;
        // Optional upload for font rasterizers and other generated RGBA images.
        virtual std::unique_ptr<TextureResource> createRgbaTexture(Point, const std::uint8_t*, std::size_t) { return {}; }
        virtual std::unique_ptr<TextureResource> createStreamingTexture(Point, TextureFilter, BlendMode) {
            throw std::logic_error("Backend does not support streaming textures");
        }
        virtual void updateRgba(const TextureResource&, const std::uint8_t*, std::size_t) {
            throw std::logic_error("Backend does not support texture updates");
        }
        virtual void updateRgbaRegion(const TextureResource&, const Rect&, const std::uint8_t*, std::size_t) {
            throw std::logic_error("Backend does not support partial texture updates");
        }
        virtual void setTextureFilter(const TextureResource&, TextureFilter) {
            throw std::logic_error("Backend does not support texture filtering");
        }
        virtual void setLogicalSize(Point) {
            throw std::logic_error("Backend does not support logical presentation");
        }
        virtual Point getPhysicalOutputSize() const { return getOutputSize(); }
        virtual Point getLogicalSize() const { return getOutputSize(); }
        // A null texture selects the default framebuffer.
        virtual void setTarget(const TextureResource* texture) = 0;
        virtual void setClipRect(const Rect* rect) = 0;
        virtual void setColor(Color color) = 0;
        virtual Point getOutputSize() const = 0;
        virtual void clear() = 0;
        virtual void drawTexture(
            const TextureResource& texture,
            const Rect& source,
            const Rect& destination
        ) = 0;
        // Consume the supplied vertices and indices before returning.
        virtual void drawGeometry(
            const TextureResource& texture,
            const Vertex* vertices,
            int vertexCount,
            const int* indices,
            int indexCount,
            BlendMode blendMode
        ) = 0;
        virtual void drawPoint(int x, int y) = 0;
        virtual void drawLine(
            int x1,
            int y1,
            int x2,
            int y2
        ) = 0;
        virtual void drawRect(const Rect& rect) = 0;
        virtual void fillRect(const Rect& rect) = 0;
        virtual void present() = 0;
    };

    enum class DisplayActivity { Active, Suspended, Resumed };

    class Display {
    public:
        virtual ~Display() = default;

        virtual Rect getBounds() const = 0;
        virtual RenderDevice& getRenderer() = 0;
        // Return false when the platform requests that the game exit.
        virtual bool pollInput(InputWriter& input) = 0;
        virtual std::vector<ControllerInfo> controllers() const { return {}; }
        virtual void setFullscreen(bool) { throw std::logic_error("Backend does not support fullscreen"); }
        // Report Resumed once if a suspension ended between two polls.
        virtual DisplayActivity takeActivity() { return DisplayActivity::Active; }
    };

    // One implementation of these functions is linked into a game.
    void initialize(std::uint32_t flags);
    void shutdown() noexcept;
    void delay(int milliseconds);
    double timeSeconds();
    int countDisplays();
    Rect getDisplayBounds(int displayIndex);
    std::unique_ptr<Display> openDisplay(
        const char* title,
        const Rect& bounds,
        std::uint32_t flags,
        InputWriter& input
    );

    // The desktop audio API currently expects interleaved 48 kHz stereo samples.
    std::shared_ptr<const std::vector<float>> loadSoundSamples(const char* path);

}

#endif
