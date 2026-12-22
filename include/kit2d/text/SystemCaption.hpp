#pragma once

#include "Font.hpp"

namespace kit2d {
    // Apple system-font captions with an outline and translucent background.
    TextBitmap renderSystemCaption(std::string_view text, int maxWidth, float pixelSize);
}
