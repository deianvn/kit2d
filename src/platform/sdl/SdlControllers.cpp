#include "SdlControllers.hpp"

#include <algorithm>
#include <optional>

namespace kit2d::platform {
    namespace {
        std::optional<ControllerButton> buttonFor(int button) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_SOUTH:
                return ControllerButton::A;
            case SDL_GAMEPAD_BUTTON_EAST:
                return ControllerButton::B;
            case SDL_GAMEPAD_BUTTON_WEST:
                return ControllerButton::X;
            case SDL_GAMEPAD_BUTTON_NORTH:
                return ControllerButton::Y;
            case SDL_GAMEPAD_BUTTON_BACK:
                return ControllerButton::Back;
            case SDL_GAMEPAD_BUTTON_GUIDE:
                return ControllerButton::Guide;
            case SDL_GAMEPAD_BUTTON_START:
                return ControllerButton::Start;
            case SDL_GAMEPAD_BUTTON_LEFT_STICK:
                return ControllerButton::LeftStick;
            case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
                return ControllerButton::RightStick;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                return ControllerButton::LeftShoulder;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                return ControllerButton::RightShoulder;
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
                return ControllerButton::DPadUp;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                return ControllerButton::DPadDown;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                return ControllerButton::DPadLeft;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                return ControllerButton::DPadRight;
            case SDL_GAMEPAD_BUTTON_MISC1:
                return ControllerButton::Misc1;
            case SDL_GAMEPAD_BUTTON_TOUCHPAD:
                return ControllerButton::Touchpad;
            default:
                return std::nullopt;
            }
        }

        std::optional<ControllerAxis> axisFor(int axis) {
            switch (axis) {
            case SDL_GAMEPAD_AXIS_LEFTX:
                return ControllerAxis::LeftX;
            case SDL_GAMEPAD_AXIS_LEFTY:
                return ControllerAxis::LeftY;
            case SDL_GAMEPAD_AXIS_RIGHTX:
                return ControllerAxis::RightX;
            case SDL_GAMEPAD_AXIS_RIGHTY:
                return ControllerAxis::RightY;
            case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
                return ControllerAxis::LeftTrigger;
            case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
                return ControllerAxis::RightTrigger;
            default:
                return std::nullopt;
            }
        }

        ControllerType typeFor(SDL_Gamepad* pad) {
            switch (SDL_GetGamepadType(pad)) {
            case SDL_GAMEPAD_TYPE_PS3:
                return ControllerType::PlayStation3;
            case SDL_GAMEPAD_TYPE_PS4:
                return ControllerType::PlayStation4;
            case SDL_GAMEPAD_TYPE_PS5:
                return ControllerType::PlayStation5;
            case SDL_GAMEPAD_TYPE_XBOX360:
            case SDL_GAMEPAD_TYPE_XBOXONE:
                return ControllerType::Xbox;
            case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
            case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
                return ControllerType::Switch;
            default:
                return ControllerType::Generic;
            }
        }

        bool hasMapping(SDL_Gamepad* pad, int button) {
            int count = 0;
            const std::unique_ptr<SDL_GamepadBinding*, decltype(&SDL_free)> list {
                SDL_GetGamepadBindings(pad, &count), SDL_free
            };
            for (int i = 0; list && i < count; ++i) {
                const auto& binding = *list.get()[i];
                if (binding.input_type != SDL_GAMEPAD_BINDTYPE_BUTTON ||
                    binding.input.button != button)
                    continue;
                if (binding.output_type == SDL_GAMEPAD_BINDTYPE_BUTTON &&
                    buttonFor(binding.output.button))
                    return true;
                if (binding.output_type == SDL_GAMEPAD_BINDTYPE_AXIS &&
                    axisFor(binding.output.axis.axis))
                    return true;
            }
            return false;
        }

        float normalized(Sint16 value) {
            return std::max(-1.0f, value / 32767.0f);
        }

        std::string text(const char* value) {
            return value ? value : "";
        }
    }

    SdlControllers::SdlControllers(InputWriter& input) {
        if (!SDL_WasInit(SDL_INIT_JOYSTICK))
            return;
        int count = 0;
        const std::unique_ptr<SDL_JoystickID, decltype(&SDL_free)> ids { SDL_GetJoysticks(&count),
            SDL_free };
        for (int i = 0; i < count; ++i)
            open(ids.get()[i], input);
    }

    std::vector<ControllerInfo> SdlControllers::devices() const {
        std::vector<ControllerInfo> result;
        for (const auto& pair : connected)
            result.push_back(pair.second.info);
        return result;
    }

    void SdlControllers::open(SDL_JoystickID id, InputWriter& input) {
        const bool mapped = SDL_IsGamepad(id);
        if (auto it = connected.find(id); it != connected.end()) {
            if (it->second.info.mapped == mapped)
                return;
            close(id, input);
        }
        Device device;
        if (mapped)
            device.pad.reset(SDL_OpenGamepad(id));
        else
            device.joystick.reset(SDL_OpenJoystick(id));
        auto* pad = device.pad.get();
        auto* joystick = pad ? SDL_GetGamepadJoystick(pad) : device.joystick.get();
        if (!joystick) {
            SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Could not open controller: %s", SDL_GetError());
            return;
        }
        auto& info = device.info;
        info.id = id;
        info.mapped = mapped;
        info.name = text(pad ? SDL_GetGamepadName(pad) : SDL_GetJoystickName(joystick));
        info.path = text(SDL_GetJoystickPath(joystick));
        info.serial = text(SDL_GetJoystickSerial(joystick));
        info.vendor = SDL_GetJoystickVendor(joystick);
        info.product = SDL_GetJoystickProduct(joystick);
        if (pad) {
            info.type = typeFor(pad);
            std::array<bool, Input::maxControllers> used {};
            for (const auto& pair : connected)
                if (pair.second.slot < used.size())
                    used[pair.second.slot] = true;
            device.slot =
                static_cast<std::size_t>(std::find(used.begin(), used.end(), false) - used.begin());
            if (device.slot < used.size())
                input.setControllerConnected(device.slot, true);
        }
        if (auto* frame = input.events())
            frame->controls.emplace_back(info);
        connected.emplace(id, std::move(device));
    }

    void SdlControllers::close(SDL_JoystickID id, InputWriter& input) {
        const auto it = connected.find(id);
        if (it == connected.end())
            return;
        if (it->second.slot < Input::maxControllers)
            input.setControllerConnected(it->second.slot, false);
        if (auto* frame = input.events())
            frame->controls.emplace_back(DeviceRemoved { id });
        connected.erase(it);
    }

    void SdlControllers::button(const SDL_GamepadButtonEvent& event, InputWriter& input) {
        const auto it = connected.find(event.which);
        const auto code = buttonFor(event.button);
        if (it == connected.end() || !code)
            return;
        const bool pressed = event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        if (it->second.slot < Input::maxControllers)
            input.setControllerPressed(it->second.slot, *code, pressed);
        if (auto* frame = input.events())
            frame->controls.emplace_back(ButtonEvent { event.which, *code, pressed });
    }

    void SdlControllers::rawButton(const SDL_JoyButtonEvent& event, EventFrame& frame) const {
        const auto it = connected.find(event.which);
        if (it == connected.end())
            return;
        // Keep unbound buttons, but don't emit two events for a mapped button.
        auto* pad = it->second.pad.get();
        if (pad && hasMapping(pad, event.button))
            return;
        frame.controls.emplace_back(
            RawButtonEvent { event.which, event.button,
                event.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN, pad != nullptr }
        );
    }

    bool SdlControllers::isRaw(SDL_JoystickID id) const {
        const auto it = connected.find(id);
        return it != connected.end() && !it->second.info.mapped;
    }

    void SdlControllers::handle(const SDL_Event& event, InputWriter& input) {
        auto* frame = input.events();
        switch (event.type) {
        case SDL_EVENT_GAMEPAD_ADDED:
            open(event.gdevice.which, input);
            break;
        case SDL_EVENT_JOYSTICK_ADDED:
            open(event.jdevice.which, input);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            close(event.gdevice.which, input);
            break;
        case SDL_EVENT_JOYSTICK_REMOVED:
            close(event.jdevice.which, input);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            button(event.gbutton, input);
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (const auto axis = axisFor(event.gaxis.axis); axis && frame)
                frame->controls.emplace_back(
                    AxisEvent { event.gaxis.which, *axis, normalized(event.gaxis.value) }
                );
            break;
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            if (frame)
                rawButton(event.jbutton, *frame);
            break;
        case SDL_EVENT_JOYSTICK_AXIS_MOTION:
            if (frame && isRaw(event.jaxis.which))
                frame->controls.emplace_back(
                    RawAxisEvent {
                        event.jaxis.which, event.jaxis.axis, normalized(event.jaxis.value) }
                );
            break;
        case SDL_EVENT_JOYSTICK_HAT_MOTION:
            if (frame && isRaw(event.jhat.which)) {
                const auto value = event.jhat.value;
                frame->controls.emplace_back(
                    HatEvent { event.jhat.which, (value & SDL_HAT_UP) != 0,
                        (value & SDL_HAT_DOWN) != 0, (value & SDL_HAT_LEFT) != 0,
                        (value & SDL_HAT_RIGHT) != 0 }
                );
            }
            break;
        default:
            break;
        }
    }

    int SdlControllers::verticalNavigation() const {
        const auto* keys = SDL_GetKeyboardState(nullptr);
        bool up = keys[SDL_SCANCODE_UP], down = keys[SDL_SCANCODE_DOWN];
        for (const auto& pair : connected) {
            const auto& device = pair.second;
            auto* pad = device.pad.get();
            if (!pad)
                continue;
            const auto axis = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
            up |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP) || axis < -18000;
            down |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) || axis > 18000;
        }
        return up == down ? 0 : up ? -1 : 1;
    }
}
