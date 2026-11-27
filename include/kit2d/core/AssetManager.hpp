#ifndef KIT2D_CORE_ASSET_MANAGER_HPP
#define KIT2D_CORE_ASSET_MANAGER_HPP

#include <map>
#include <queue>
#include <string>
#include <functional>

#ifndef KIT2D_ASYNC_ASSETS
#define KIT2D_ASYNC_ASSETS 1
#endif

#if KIT2D_ASYNC_ASSETS
#include <atomic>
#include <future>
#endif

#include "Window.hpp"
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

    private:
        TextureMap textureMap;
        AtlasMap atlasMap;
        std::map<std::string, Sound> soundMap;
        std::queue<std::function<void()>> processes {};
#if KIT2D_ASYNC_ASSETS
        std::atomic<bool> processing { false };
        std::future<void> asyncFuture;
#else
        bool processing { false };
#endif
    };

}

#endif
