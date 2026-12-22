#pragma once

#include <kit2d/core/Events.hpp>
#include <memory>

namespace kit2d::testing {
    void pushKey(Key key, bool pressed = true, bool repeat = false);
    void click(MouseButton button, float x, float y);
    void loseFocus();
    void resizeWindow(int width, int height);
    void saveFrame(const char* path);

    class VirtualController {
    public:
        VirtualController(const char* name, int buttons, int axes, int hats, const std::string& mapping = {});
        ~VirtualController();
        DeviceId id() const;
        void button(int index, bool pressed);
        void axis(int index, std::int16_t value);
        void touchpadContact();
        void disconnect();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
