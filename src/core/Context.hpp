#ifndef KIT2D_CORE_CONTEXT_HPP
#define KIT2D_CORE_CONTEXT_HPP

namespace kit2d {

    namespace platform {
        class RenderDevice;
    }

    class Context {
    public:
        static platform::RenderDevice& renderer();
        static platform::RenderDevice* handle;
    };

}

#endif
