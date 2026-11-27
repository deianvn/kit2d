cmake_minimum_required(VERSION 3.10)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(kit2d-atlas LANGUAGES CXX)
    include(CTest)
endif()

if(NOT TARGET SDL2::SDL2)
    find_package(SDL2 2.0.18 REQUIRED CONFIG)
endif()
if(NOT TARGET SDL2_image::SDL2_image)
    find_package(SDL2_image REQUIRED CONFIG)
endif()

add_executable(atlas Atlas.cpp)
target_compile_features(atlas PRIVATE cxx_std_17)
target_compile_definitions(atlas PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(atlas PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)
set_target_properties(atlas PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING AND NOT CMAKE_VERSION VERSION_LESS 3.19)
    add_executable(atlas-test-images tests/AtlasTestImages.cpp)
    target_compile_features(atlas-test-images PRIVATE cxx_std_17)
    target_compile_definitions(atlas-test-images PRIVATE SDL_MAIN_HANDLED)
    target_link_libraries(atlas-test-images PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)
    add_test(NAME atlas-packing COMMAND ${CMAKE_COMMAND}
        "-DATLAS=$<TARGET_FILE:atlas>"
        "-DHELPER=$<TARGET_FILE:atlas-test-images>"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/AtlasTests.cmake"
    )
endif()
