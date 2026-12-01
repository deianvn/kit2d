#ifndef KIT2D_CORE_IMAGE_HPP
#define KIT2D_CORE_IMAGE_HPP

#include "Point.hpp"
#include "RenderTypes.hpp"

#include <vector>

namespace kit2d {

    // CPU-side image data in tightly packed, row-major RGBA order.
    class Image {
    public:
        static Image load(const char* path);
        Point getSize() const { return size; }
        const Color* getPixels() const { return pixels.data(); }

    private:
        Point size {};
        std::vector<Color> pixels;
    };

}

#endif
