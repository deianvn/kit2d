#include "Context.hpp"

#include <stdexcept>

namespace kit2d {

    thread_local platform::RenderDevice* Context::handle { nullptr };

    platform::RenderDevice& Context::renderer() {
        if (!handle)
            throw std::logic_error { "An active graphics context is required" };
        return *handle;
    }

}
