cmake_minimum_required(VERSION 3.24)
project(kit2d VERSION 0.7.0)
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
option(KIT2D_BUILD_TEXT "Build the optional SDL3_ttf font rasterizer" OFF)
set(kit2d_host_tools OFF)
if(kit2d_desktop AND NOT CMAKE_CROSSCOMPILING AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT ANDROID)
    set(kit2d_host_tools ON)
endif()
option(KIT2D_BUILD_EXAMPLE "Build the playable Bricks example" ${kit2d_host_tools})
if(CMAKE_CROSSCOMPILING)
    option(BUILD_TESTING "Build tests for the target platform" OFF)
endif()
option(KIT2D_BUILD_ATLAS "Build the atlas host tool" ${kit2d_host_tools})
option(KIT2D_BUILD_COLLISION_EDITOR "Build the SDL3 collision editor" ${kit2d_host_tools})

file(GLOB CORE_SOURCE_FILES "src/core/*.cpp")
file(GLOB SPRITE_SOURCE_FILES "src/sprite/*.cpp")
file(GLOB SCENE_SOURCE_FILES "src/scene/*.cpp")

if(ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "iOS")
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
    # Propagate runtime link locations from the consuming project's SDL packages.
    # SDL's headers and compile definitions remain private to the adapter.
    target_link_libraries(kit2d
        PRIVATE "$<BUILD_INTERFACE:SDL3::SDL3>" "$<BUILD_INTERFACE:SDL3_image::SDL3_image>"
        INTERFACE "$<INSTALL_INTERFACE:$<LINK_ONLY:SDL3::SDL3>>"
            "$<INSTALL_INTERFACE:$<LINK_ONLY:SDL3_image::SDL3_image>>")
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
include(GNUInstallDirs)
if(KIT2D_ASYNC_ASSETS)
    find_package(Threads REQUIRED)
else()
    find_package(Threads QUIET)
endif()
if(Threads_FOUND)
    target_link_libraries(kit2d PRIVATE Threads::Threads)
endif()
target_compile_definitions(kit2d PRIVATE KIT2D_HAS_THREADS=$<BOOL:${Threads_FOUND}>)
target_compile_features(kit2d PUBLIC cxx_std_17)
target_include_directories(kit2d PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_definitions(kit2d PRIVATE KIT2D_SDL_IO=$<BOOL:${kit2d_desktop}>)
target_compile_definitions(kit2d PUBLIC KIT2D_ASYNC_ASSETS=$<BOOL:${KIT2D_ASYNC_ASSETS}>)
target_compile_definitions(kit2d PUBLIC KIT2D_HAS_RGBA_UPLOAD=1)

if(kit2d_desktop)
    add_library(kit2d-sprite ${SPRITE_SOURCE_FILES})
    add_library(kit2d-scene ${SCENE_SOURCE_FILES})
else()
    add_library(kit2d-sprite STATIC ${SPRITE_SOURCE_FILES})
    add_library(kit2d-scene STATIC ${SCENE_SOURCE_FILES})
endif()
target_link_libraries(kit2d-sprite PUBLIC kit2d)
target_link_libraries(kit2d-scene PUBLIC kit2d-sprite)

foreach(pair "kit2d;core" "kit2d-sprite;sprite" "kit2d-scene;scene")
    list(GET pair 0 target)
    list(GET pair 1 name)
    set_target_properties(${target} PROPERTIES EXPORT_NAME ${name} WINDOWS_EXPORT_ALL_SYMBOLS ON)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "$ORIGIN")
    elseif(APPLE)
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "@loader_path")
    endif()
    add_library(Kit2D::${name} ALIAS ${target})
endforeach()

get_target_property(kit2d_library_type kit2d TYPE)
if(WIN32 AND kit2d_library_type STREQUAL "SHARED_LIBRARY")
    target_compile_definitions(kit2d PUBLIC KIT2D_CORE_SHARED=1)
endif()
set(kit2d_sdk_targets kit2d kit2d-sprite kit2d-scene)
if(KIT2D_BUILD_TEXT)
    if(NOT TARGET SDL3_ttf::SDL3_ttf)
        include(cmake-modules/Kit2DText.cmake)
    endif()
    add_library(kit2d-text STATIC src/text/Font.cpp)
    target_compile_features(kit2d-text PUBLIC cxx_std_17)
    target_link_libraries(kit2d-text PUBLIC kit2d
        PRIVATE "$<BUILD_INTERFACE:SDL3_ttf::SDL3_ttf>" "$<BUILD_INTERFACE:SDL3::SDL3>"
        INTERFACE "$<INSTALL_INTERFACE:$<LINK_ONLY:SDL3_ttf::SDL3_ttf>>"
            "$<INSTALL_INTERFACE:$<LINK_ONLY:$<1:SDL3::SDL3>>>")
    set_target_properties(kit2d-text PROPERTIES EXPORT_NAME text)
    add_library(Kit2D::text ALIAS kit2d-text)
    list(APPEND kit2d_sdk_targets kit2d-text)
endif()
if(kit2d_desktop)
    add_library(kit2d-game-runtime INTERFACE)
    target_sources(kit2d-game-runtime INTERFACE
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/platform/sdl/SdlGameMain.cpp>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_DATADIR}/kit2d/SdlGameMain.cpp>")
    set_target_properties(kit2d-game-runtime PROPERTIES EXPORT_NAME game-runtime)
    add_library(Kit2D::game-runtime ALIAS kit2d-game-runtime)
    list(APPEND kit2d_sdk_targets kit2d-game-runtime)
    install(FILES src/platform/sdl/SdlGameMain.cpp DESTINATION "${CMAKE_INSTALL_DATADIR}/kit2d")
    target_link_libraries(kit2d-game-runtime INTERFACE kit2d-scene
        "$<BUILD_INTERFACE:SDL3::SDL3>" "$<INSTALL_INTERFACE:$<1:SDL3::SDL3>>")
endif()
include(cmake-modules/Kit2DGame.cmake)

include(CMakePackageConfigHelpers)
set(kit2d_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/Kit2D")
install(TARGETS ${kit2d_sdk_targets} EXPORT Kit2DTargets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT Kit2DTargets NAMESPACE Kit2D:: DESTINATION "${kit2d_package_dir}")
configure_package_config_file(cmake-modules/Kit2DConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/Kit2DConfig.cmake"
    INSTALL_DESTINATION "${kit2d_package_dir}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/Kit2DConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Kit2DConfig.cmake" "${CMAKE_CURRENT_BINARY_DIR}/Kit2DConfigVersion.cmake"
    cmake-modules/Kit2DGame.cmake cmake-modules/StageAssets.cmake DESTINATION "${kit2d_package_dir}")

if(kit2d_collision_editor_standalone)
    return()
endif()

if(KIT2D_BUILD_EXAMPLE AND kit2d_desktop)
    file(GLOB EXAMPLE_SOURCE_FILES "example/*.cpp")
    kit2d_add_game(bricks ASSETS example/assets SOURCES ${EXAMPLE_SOURCE_FILES})
endif()

include(CTest)
if(KIT2D_BUILD_ATLAS)
    add_subdirectory(tools/atlas)
endif()
if(KIT2D_BUILD_COLLISION_EDITOR)
    add_subdirectory(tools/collision-editor)
endif()

if(BUILD_TESTING)
    add_test(NAME build-helpers COMMAND "${CMAKE_COMMAND}"
        "-Droot=${CMAKE_CURRENT_BINARY_DIR}/helper-fixture" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/BuildHelpersTests.cmake")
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
    set_target_properties(bricks-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/games/bricks-tests")
    kit2d_stage_assets(bricks-tests example/assets)
elseif(BUILD_TESTING)
    add_executable(backend-tests tests/BackendTests.cpp)
    target_link_libraries(backend-tests PRIVATE kit2d-scene)
    target_compile_definitions(backend-tests PRIVATE KIT2D_HAS_THREADS=$<BOOL:${Threads_FOUND}>)
    add_test(NAME backend-contract COMMAND backend-tests)
endif()
