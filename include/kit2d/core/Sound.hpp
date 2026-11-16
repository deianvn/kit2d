#ifndef KIT2D_CORE_SOUND_HPP
#define KIT2D_CORE_SOUND_HPP

#include <memory>
#include <vector>

namespace kit2d {

    class Sound {
    public:
        Sound() = default;
        explicit Sound(const char* path);
        void loadFromFile(const char* path);
        bool isLoaded() const;

    private:
        friend class Audio;
        std::shared_ptr<const std::vector<float>> samples;
    };

}

#endif
