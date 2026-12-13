#pragma once

// MSVC consumers need an explicit import for public data in a DLL.
#if defined(_WIN32) && defined(KIT2D_CORE_SHARED)
#  if defined(kit2d_EXPORTS)
#    define KIT2D_CORE_API __declspec(dllexport)
#  else
#    define KIT2D_CORE_API __declspec(dllimport)
#  endif
#else
#  define KIT2D_CORE_API
#endif
