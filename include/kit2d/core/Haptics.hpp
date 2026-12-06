#ifndef KIT2D_CORE_HAPTICS_HPP
#define KIT2D_CORE_HAPTICS_HPP

namespace kit2d {

    enum class HapticEffect {
        Tap = 0,
        Impact = 1,
        Success = 2
    };

    // Requests native tactile feedback on the mobile UI thread.
    // True means the request was queued. Desktop and external backends return false.
    bool playHapticFeedback(HapticEffect effect) noexcept;

}

#endif
