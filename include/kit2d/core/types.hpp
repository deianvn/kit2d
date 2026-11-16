#ifndef KIT2D_CORE_TYPES_HPP
#define KIT2D_CORE_TYPES_HPP

#include <functional>

#include "Graphics.hpp"

namespace kit2d {

    using OnRenderCallback = std::function<void(Graphics& graphics)>;
    using OnUpdateCallback = std::function<void(float deltaTime)>;

}

#endif
