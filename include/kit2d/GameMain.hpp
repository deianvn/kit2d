#ifndef KIT2D_GAME_MAIN_HPP
#define KIT2D_GAME_MAIN_HPP

#include <cstdint>

namespace kit2d {

    // Implement this function when building a game with kit2d_add_game.
    int gameMain(int argc, char** argv);
    // Use a resizable desktop window or a fullscreen mobile display.
    std::uint32_t gameWindowFlags() noexcept;

}

#endif
