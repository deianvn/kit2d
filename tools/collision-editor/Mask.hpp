#ifndef KIT2D_COLLISION_EDITOR_MASK_HPP
#define KIT2D_COLLISION_EDITOR_MASK_HPP

#include "Document.hpp"

namespace collision_editor {

    struct Mask {
        int width { 0 };
        int height { 0 };
        std::vector<std::uint8_t> pixels;

        Mask() = default;
        Mask(int width, int height);
        explicit Mask(const kit2d::PixelCollisionMask& mask);
        bool get(int x, int y) const;
        std::uint8_t& at(int x, int y);
        bool empty() const;
        void stroke(kit2d::Vec2 from, kit2d::Vec2 to, float radius, bool paint);
        kit2d::PixelCollisionMask runs() const;
    };

    Layers generate(const Mask& selection, const Mask* alpha, bool circle);

}

#endif
