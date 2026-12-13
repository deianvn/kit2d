#ifndef KIT2D_CORE_ASSET_MANAGER_HPP
#define KIT2D_CORE_ASSET_MANAGER_HPP

#include <map>
#include <memory>
#include <string>

#include "Texture.hpp"
#include "TextureView.hpp"
#include "Atlas.hpp"
#include "Sound.hpp"

namespace kit2d {

    class AssetManager {
    public:
        using TextureMap = std::map<std::string, Texture>;
        using AtlasMap = std::map<std::string, Atlas>;

        AssetManager();
        virtual ~AssetManager();

        AssetManager(const AssetManager&) = delete;
        AssetManager& operator=(const AssetManager&) = delete;

        void process();
        void processAsync();
        bool ready();

        void loadTexture(const char* path);
        void addTexture(const char* id, Texture&& texture);
        TextureView getTexture(const char* id);

        void loadSound(const char* path);
        const Sound& getSound(const char* id) const;

        void addAtlas(const char* id, Atlas atlas);
        void loadAtlas(const char* path);
        const Atlas& getAtlas(const char* id) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };

}

#endif
