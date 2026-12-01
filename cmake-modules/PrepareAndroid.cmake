cmake_minimum_required(VERSION 3.24)

if(NOT DEFINED KIT2D_DEPENDENCY_DIR)
    set(KIT2D_DEPENDENCY_DIR "${CMAKE_CURRENT_BINARY_DIR}/.deps")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/Kit2DSdlSources.cmake")
kit2d_prepare_sdl_sources("${KIT2D_DEPENDENCY_DIR}")
kit2d_stage_android_launcher("${KIT2D_DEPENDENCY_DIR}" "${kit2d_sdl_source}")
