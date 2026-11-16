#ifndef KIT2D_SPRITE_PROJECTION_HPP
#define KIT2D_SPRITE_PROJECTION_HPP

#include <functional>

#include "Vec2.hpp"

namespace kit2d {

    using Projection = std::function<Vec2(const Vec2&)>;

}

#endif
