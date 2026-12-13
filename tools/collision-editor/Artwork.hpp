#ifndef KIT2D_COLLISION_EDITOR_ARTWORK_HPP
#define KIT2D_COLLISION_EDITOR_ARTWORK_HPP

#include "Mask.hpp"

#include <SDL3/SDL.h>

namespace collision_editor {

    using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

    struct Frame {
        kit2d::CollisionFrameId id;
        Mask alpha;
        Texture texture { nullptr, SDL_DestroyTexture };
    };

    using Artwork = std::map<std::string, std::vector<Frame>, std::less<>>;

    bool isImage(const fs::path& path);
    Artwork loadArtwork(SDL_Renderer* renderer, const std::vector<fs::path>& paths,
        kit2d::ImportLimits limits = {}, bool trustedPages = false);

}

#endif
