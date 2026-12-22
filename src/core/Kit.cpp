#include "../../include/kit2d/core/Kit.hpp"
#include "kit2d/core/System.hpp"
#include "kit2d/platform/Backend.hpp"

#include <stdexcept>

namespace kit2d {

    namespace {
        Kit* activeKit = nullptr;
    }

    Kit* const& Kit::DEFAULT = activeKit;

    Kit* Kit::current() noexcept {
        return activeKit;
    }

    Kit::Kit(uint32_t flags) {
        if (activeKit != nullptr) {
            throw std::runtime_error { "Single instance is allowed" };
        }
        platform::initialize(flags);
        activeKit = this;
    }

    Kit::~Kit() {
        quit();
    }

    void Kit::run(KitRunnable kitRunnable) {
        kitRunnable(*this);
    }

    void Kit::quit() {
        activeKit = nullptr;
        platform::shutdown();
    }

    void Kit::delay(int milliseconds) {
        kit2d::delay(milliseconds);
    }

    void delay(int milliseconds) {
        if (milliseconds > 0)
            platform::delay(milliseconds);
    }

    int Kit::countDisplays() {
        return platform::countDisplays();
    }

    void Kit::useDisplay(int index) {
        displayIndex = index;
    }

    const Point Kit::getDisplaySize(int index) {
        const auto bounds = platform::getDisplayBounds(index);
        return Point { bounds.width, bounds.height };
    }

    const Rect Kit::getDisplayBounds(int displayIndex) {
        return platform::getDisplayBounds(displayIndex);
    }

}
