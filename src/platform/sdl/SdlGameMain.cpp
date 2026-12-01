#include "kit2d/GameMain.hpp"
#include "kit2d/core/Log.hpp"

#include <SDL3/SDL_main.h>

#include <exception>

int main(int argc, char** argv) {
    try {
        return kit2d::gameMain(argc, argv);
    } catch (const std::exception& error) {
        kit2d::logError(error.what());
        return 1;
    }
}
