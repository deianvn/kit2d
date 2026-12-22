#include "kit2d/GameMain.hpp"
#include "kit2d/core/Err.hpp"
#include "kit2d/core/Files.hpp"
#include "kit2d/core/Flags.hpp"
#include "kit2d/core/Image.hpp"
#include "kit2d/core/Log.hpp"
#include "kit2d/core/System.hpp"

#include <SDL3/SDL.h>
#if KIT2D_USE_SDL_IMAGE
#include <SDL3_image/SDL_image.h>
#endif

#include <cstring>
#include <memory>

namespace kit2d {

    DeviceFormFactor deviceFormFactor() noexcept {
#if defined(SDL_PLATFORM_TVOS)
        return DeviceFormFactor::Tv;
#elif defined(SDL_PLATFORM_IOS)
        return DeviceFormFactor::Phone;
#elif defined(SDL_PLATFORM_ANDROID)
        return SDL_IsTV() ? DeviceFormFactor::Tv : DeviceFormFactor::Phone;
#else
        return DeviceFormFactor::Desktop;
#endif
    }

#ifndef SDL_PLATFORM_ANDROID
    bool hasKeyboard() noexcept { return SDL_HasKeyboard(); }
#endif
    std::uint64_t ticks() noexcept { return SDL_GetTicks(); }
    int systemMemoryMB() noexcept { return SDL_GetSystemRAM(); }
    int logicalCpuCount() noexcept { return SDL_GetNumLogicalCPUCores(); }

    bool setClipboardText(const std::string& text) {
        return SDL_SetClipboardText(text.c_str());
    }

    bool openUrl(const std::string& url) {
        return SDL_OpenURL(url.c_str());
    }

    std::string basePath() {
        const auto* base = SDL_GetBasePath();
        if (!base) throw Err { SDL_GetError() };
        return base;
    }

    std::string assetPath(std::string_view filename) {
#ifdef SDL_PLATFORM_ANDROID
        return std::string { filename };
#else
        const char* base = SDL_GetBasePath();
        auto path = std::string { base ? base : "" } + "assets/";
        path += filename;
        return path;
#endif
    }

    std::uint32_t gameWindowFlags() noexcept {
#if defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_IOS)
        return Flags::WINDOW_SHOWN | Flags::WINDOW_FULLSCREEN_DESKTOP;
#else
        return Flags::WINDOW_SHOWN | Flags::WINDOW_RESIZABLE;
#endif
    }

    std::string preferencePath(const char* organization, const char* application) {
        const std::unique_ptr<char, decltype(&SDL_free)> path {
            SDL_GetPrefPath(organization, application), SDL_free
        };
        if (!path)
            throw Err { SDL_GetError() };
        return path.get();
    }

    bool isRegularFile(const char* path) {
        SDL_PathInfo info {};
        return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
    }

    void writeFile(const char* path, std::string_view contents) {
        if (!SDL_SaveFile(path, contents.empty() ? "" : contents.data(), contents.size()))
            throw Err { SDL_GetError() };
    }

    void logInfo(const char* message) {
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
    }

    void logWarning(const char* message) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
    }

    void logError(const char* message) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
    }

    Image Image::load(const char* path) {
        using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
#if KIT2D_USE_SDL_IMAGE
        const Surface source { IMG_Load(path), SDL_DestroySurface };
#else
        const Surface source { SDL_LoadBMP(path), SDL_DestroySurface };
#endif
        if (!source)
            throw Err { "Could not load image " + std::string { path } + ": " + SDL_GetError() };
        const Surface rgba { SDL_ConvertSurface(source.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface };
        if (!rgba)
            throw Err { "Could not convert image " + std::string { path } + ": " + SDL_GetError() };

        static_assert(sizeof(Color) == 4, "Image pixels must have four RGBA bytes");
        Image image;
        image.size = { rgba->w, rgba->h };
        image.pixels.resize(static_cast<std::size_t>(rgba->w) * rgba->h);
        if (!SDL_LockSurface(rgba.get()))
            throw Err { SDL_GetError() };
        const auto* pixels = static_cast<const unsigned char*>(rgba->pixels);
        for (int y = 0; y < rgba->h; ++y) {
            std::memcpy(image.pixels.data() + static_cast<std::size_t>(y) * rgba->w,
                pixels + static_cast<std::size_t>(y) * rgba->pitch, rgba->w * sizeof(Color));
        }
        SDL_UnlockSurface(rgba.get());
        return image;
    }

}
