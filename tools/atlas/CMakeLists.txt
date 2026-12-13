cmake_minimum_required(VERSION 3.10)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(kit2d-atlas LANGUAGES CXX)
    include(CTest)
endif()

if(NOT TARGET SDL3::SDL3)
    find_package(SDL3 3.2.12 REQUIRED CONFIG)
endif()
if(NOT TARGET SDL3_image::SDL3_image)
    find_package(SDL3_image REQUIRED CONFIG)
endif()

add_executable(atlas Atlas.cpp)
target_compile_features(atlas PRIVATE cxx_std_17)
target_compile_definitions(atlas PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(atlas PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)
set_target_properties(atlas PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING AND NOT CMAKE_VERSION VERSION_LESS 3.19)
    add_executable(atlas-test-images tests/AtlasTestImages.cpp)
    target_compile_features(atlas-test-images PRIVATE cxx_std_17)
    target_compile_definitions(atlas-test-images PRIVATE SDL_MAIN_HANDLED)
    target_link_libraries(atlas-test-images PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)
    if(TARGET kit2d)
        add_executable(atlas-runtime-tests "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/AtlasRuntimeTests.cpp")
        target_compile_definitions(atlas-runtime-tests PRIVATE SDL_MAIN_HANDLED)
        target_link_libraries(atlas-runtime-tests PRIVATE kit2d-scene SDL3::SDL3)
        set(runtime_test "-DRUNTIME=$<TARGET_FILE:atlas-runtime-tests>")
    endif()
    add_test(NAME atlas-packing COMMAND ${CMAKE_COMMAND}
        ${runtime_test}
        "-DATLAS=$<TARGET_FILE:atlas>"
        "-DHELPER=$<TARGET_FILE:atlas-test-images>"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/AtlasTests.cmake"
    )
endif()
