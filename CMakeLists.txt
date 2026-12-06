cmake_minimum_required(VERSION 3.10)
project(kit2d VERSION 0.3.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

set(KIT2D_BACKEND "sdl" CACHE STRING "Game runtime backend: sdl or external")
set_property(CACHE KIT2D_BACKEND PROPERTY STRINGS sdl external)
if(KIT2D_BACKEND STREQUAL "sdl")
    set(kit2d_desktop ON)
elseif(KIT2D_BACKEND STREQUAL "external")
    set(kit2d_desktop OFF)
else()
    message(FATAL_ERROR "Unknown KIT2D_BACKEND: ${KIT2D_BACKEND}")
endif()
option(KIT2D_ASYNC_ASSETS "Enable threaded asset loading" ${kit2d_desktop})
set(kit2d_host_tools OFF)
if(kit2d_desktop AND NOT ANDROID)
    set(kit2d_host_tools ON)
endif()
option(KIT2D_BUILD_ATLAS "Build the atlas host tool" ${kit2d_host_tools})
option(KIT2D_BUILD_COLLISION_EDITOR "Build the SDL3 collision editor" ${kit2d_host_tools})

file(GLOB CORE_SOURCE_FILES "src/core/*.cpp")
file(GLOB SPRITE_SOURCE_FILES "src/sprite/*.cpp")
file(GLOB SCENE_SOURCE_FILES "src/scene/*.cpp")

if(ANDROID)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(BUILD_SHARED_LIBS OFF)
endif()

if(kit2d_desktop AND CMAKE_SYSTEM_NAME STREQUAL "iOS")
    enable_language(OBJCXX)
endif()

if(kit2d_desktop)
    include(cmake-modules/Kit2DSdl.cmake)
    kit2d_configure_sdl()
    add_library(kit2d ${CORE_SOURCE_FILES})
    target_sources(kit2d PRIVATE
        src/platform/sdl/SdlAudio.cpp
        src/platform/sdl/SdlGameServices.cpp
        src/platform/sdl/SdlPlatform.cpp
        src/platform/sdl/SdlRenderDevice.cpp
        src/platform/sdl/SdlSound.cpp
    )
    target_link_libraries(kit2d PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)
    target_compile_definitions(kit2d PRIVATE SDL_MAIN_HANDLED)
else()
    # The game or test executable supplies the backend when it links these archives.
    add_library(kit2d STATIC ${CORE_SOURCE_FILES})
endif()
if(kit2d_desktop AND ANDROID)
    target_sources(kit2d PRIVATE src/platform/android/AndroidActivity.cpp)
elseif(kit2d_desktop AND CMAKE_SYSTEM_NAME STREQUAL "iOS")
    target_sources(kit2d PRIVATE
        src/platform/ios/IosGameEvents.mm
        src/platform/ios/IosHaptics.mm)
    set_target_properties(kit2d PROPERTIES OBJCXX_STANDARD 17 OBJCXX_STANDARD_REQUIRED ON)
    set_source_files_properties(src/platform/ios/IosGameEvents.mm src/platform/ios/IosHaptics.mm
        PROPERTIES COMPILE_FLAGS "-fobjc-arc")
    find_library(kit2d_foundation Foundation REQUIRED)
    find_library(kit2d_uikit UIKit REQUIRED)
    target_link_libraries(kit2d PRIVATE "${kit2d_foundation}" "${kit2d_uikit}")
else()
    target_sources(kit2d PRIVATE src/platform/GameEvents.cpp src/platform/Haptics.cpp)
endif()
target_include_directories(kit2d PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(kit2d PUBLIC KIT2D_ASYNC_ASSETS=$<BOOL:${KIT2D_ASYNC_ASSETS}>)

if(kit2d_desktop)
    add_library(kit2d-sprite ${SPRITE_SOURCE_FILES})
    add_library(kit2d-scene ${SCENE_SOURCE_FILES})
else()
    add_library(kit2d-sprite STATIC ${SPRITE_SOURCE_FILES})
    add_library(kit2d-scene STATIC ${SCENE_SOURCE_FILES})
endif()
target_link_libraries(kit2d-sprite PUBLIC kit2d)
target_link_libraries(kit2d-scene PUBLIC kit2d-sprite)

if(kit2d_desktop)
    add_library(kit2d-game-runtime INTERFACE)
    target_sources(kit2d-game-runtime INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/sdl/SdlGameMain.cpp")
    target_link_libraries(kit2d-game-runtime INTERFACE kit2d-scene SDL3::SDL3)
endif()
include(cmake-modules/Kit2DGame.cmake)

if(kit2d_collision_editor_standalone)
    return()
endif()

if(kit2d_desktop AND NOT ANDROID)
    file(GLOB EXAMPLE_SOURCE_FILES "example/*.cpp")
    add_executable(bricks ${EXAMPLE_SOURCE_FILES})
    target_link_libraries(bricks PRIVATE kit2d-scene)
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/example/assets" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
endif()

include(CTest)
if(KIT2D_BUILD_ATLAS)
    add_subdirectory(tools/atlas)
endif()
if(KIT2D_BUILD_COLLISION_EDITOR)
    add_subdirectory(tools/collision-editor)
endif()

if(BUILD_TESTING)
    add_executable(collision-mask-tests tests/CollisionMaskTests.cpp)
    target_link_libraries(collision-mask-tests PRIVATE kit2d-sprite)
    add_test(NAME collision-masks COMMAND collision-mask-tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/assets/collisions.json")
    add_executable(sprite-collision-tests tests/SpriteCollisionTests.cpp)
    target_link_libraries(sprite-collision-tests PRIVATE kit2d-sprite)
    add_test(NAME sprite-collision COMMAND sprite-collision-tests)
endif()

if(BUILD_TESTING AND kit2d_desktop)
    function(add_desktop_test target name)
        add_executable(${target} ${ARGN})
        target_link_libraries(${target} PRIVATE kit2d-scene SDL3::SDL3)
        target_compile_definitions(${target} PRIVATE SDL_MAIN_HANDLED)
        add_test(NAME ${name} COMMAND ${target})
    endfunction()

    if(NOT ANDROID AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
        kit2d_add_game(platform-services-tests ASSETS tests/assets SOURCES tests/PlatformServicesTests.cpp)
        set_target_properties(platform-services-tests PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/platform-service-tests")
        add_test(NAME platform-services COMMAND platform-services-tests
            "${CMAKE_CURRENT_BINARY_DIR}/platform-services.png")
    endif()

    add_desktop_test(audio-tests audio-playback tests/AudioTests.cpp)
    add_desktop_test(sdl-window-tests sdl-window-input tests/SdlWindowTests.cpp)
    add_desktop_test(sprite-tests sprite-animation tests/SpriteTests.cpp)
    add_desktop_test(sprite-batch-tests sprite-batching tests/SpriteBatchTests.cpp)
    add_desktop_test(orthographic-camera-tests orthographic-camera tests/OrthographicCameraTests.cpp)
    add_desktop_test(viewport-tests viewport tests/ViewportTests.cpp)
    add_desktop_test(actor-tests actor-behavior tests/ActorTests.cpp)
    add_desktop_test(bricks-tests bricks-gameplay tests/BricksTests.cpp example/Board.cpp example/Brick.cpp)
elseif(BUILD_TESTING)
    add_executable(backend-tests tests/BackendTests.cpp)
    target_link_libraries(backend-tests PRIVATE kit2d-scene)
    add_test(NAME backend-contract COMMAND backend-tests)
endif()
