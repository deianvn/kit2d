#ifndef KIT2D_CORE_KIT_HPP
#define KIT2D_CORE_KIT_HPP

#include "Export.hpp"
#include <cstdint>
#include <functional>
#include "Point.hpp"
#include "Rect.hpp"

namespace kit2d {

    class KIT2D_CORE_API Kit {
    public:
        using KitRunnable = std::function<void(Kit&)>;

        Kit(uint32_t flags);
        ~Kit();
        Kit(const Kit&) = delete;
        Kit& operator=(const Kit&) = delete;
        Kit(Kit&&) = delete;
        Kit& operator=(Kit&&) = delete;
        static Kit* current() noexcept;

        void run(KitRunnable kitRunnable);
        void delay(int milliseconds);
        int countDisplays();
        void useDisplay(int displayIndex);
        const Point getDisplaySize(int displayIndex);

        const Point getDisplaySize() {
            return getDisplaySize(displayIndex);
        }

        const Rect getDisplayBounds(int displayIndex);

        const Rect getDisplayBounds() {
            return getDisplayBounds(displayIndex);
        }

        [[deprecated("Use Kit::current()")]] static Kit* const& DEFAULT;

    private:
        void quit();
        int displayIndex { 0 };
    };

}

#endif
