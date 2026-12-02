#ifndef KIT2D_GAME_EVENTS_HPP
#define KIT2D_GAME_EVENTS_HPP

#include <string>
#include <string_view>
#include <unordered_map>

namespace kit2d {

    using GameEventParams = std::unordered_map<std::string, std::string>;

    // Queue a named event for the mobile UI thread. The name, keys, and values use UTF-8.
    // Returns whether the event was queued. Desktop and external backends return false.
    bool sendGameEvent(std::string_view name, const GameEventParams& params = {});

}

#endif
