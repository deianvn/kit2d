#include "kit2d/core/Files.hpp"
#include "FileIO.hpp"
#include <algorithm>
#include <filesystem>
#include <array>
#include <fstream>
#include <memory>
#include <stdexcept>
#if KIT2D_SDL_IO
#include <SDL3/SDL_iostream.h>
#endif

namespace kit2d {
    static std::string readBytes(const char* path, std::size_t maxBytes, bool prefix) {
        if (!path || !*path)
            throw std::invalid_argument { "A file path is required" };
#if KIT2D_SDL_IO
        std::unique_ptr<SDL_IOStream, decltype(&SDL_CloseIO)> file(SDL_IOFromFile(path, "rb"), SDL_CloseIO);
#else
        std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
#endif
        if (!file)
            throw std::runtime_error { std::string("Cannot open file: ") + path };
        std::array<char, 8192> buffer;
        std::string result;
        for (;;) {
            const auto chunk = prefix ? std::min(buffer.size(), maxBytes - result.size()) : buffer.size();
            if (!chunk)
                return result;
#if KIT2D_SDL_IO
            const auto count = SDL_ReadIO(file.get(), buffer.data(), chunk);
            if (!count) {
                if (SDL_GetIOStatus(file.get()) == SDL_IO_STATUS_EOF)
                    return result;
                throw std::runtime_error { std::string("Cannot read file: ") + path };
            }
#else
            file.read(buffer.data(), chunk);
            const auto count = static_cast<std::size_t>(file.gcount());
            if (file.bad() || (!file && !file.eof()))
                throw std::runtime_error { std::string("Cannot read file: ") + path };
            if (!count)
                return result;
#endif
            if (count > maxBytes - result.size())
                throw std::invalid_argument { std::string("File exceeds byte budget: ") + path };
            result.append(buffer.data(), count);
        }
    }
    std::string readFile(const char* path, std::size_t maxBytes) {
        return readBytes(path, maxBytes, false);
    }

    std::string detail::readPrefix(const char* path, std::size_t bytes) {
        return readBytes(path, bytes, true);
    }
}
