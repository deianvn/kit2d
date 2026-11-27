#include "../../include/kit2d/core/Kit.hpp"
#include "kit2d/platform/Backend.hpp"

#include <stdexcept>

namespace kit2d {

    Kit* Kit::DEFAULT = nullptr;

    Kit::Kit(uint32_t flags) {
        if (Kit::DEFAULT != nullptr) {
            throw std::runtime_error { "Single instance is allowed" };
        }
        platform::initialize(flags);
        Kit::DEFAULT = this;
    }

    Kit::~Kit() {
        quit();
    }

    void Kit::run(KitRunnable kitRunnable) {
        kitRunnable(*this);
    }

    void Kit::quit() {
        Kit::DEFAULT = nullptr;
        platform::shutdown();
    }

    void Kit::delay(int milliseconds) {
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
