#ifndef KIT2D_CORE_FILES_HPP
#define KIT2D_CORE_FILES_HPP

#include <cstddef>
#include <string>
#include <string_view>

namespace kit2d {

    std::string readFile(const char* path, std::size_t maxBytes);

    // Resolve a path within the application's packaged assets.
    std::string assetPath(std::string_view filename);
    // Return the writable application directory with a trailing separator.
    std::string preferencePath(const char* organization, const char* application);
    bool isRegularFile(const char* path);
    void writeFile(const char* path, std::string_view contents);

}

#endif
