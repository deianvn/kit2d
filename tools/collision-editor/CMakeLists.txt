cmake_minimum_required(VERSION 3.10)

get_filename_component(kit2d_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(kit2d-collision-editor LANGUAGES CXX)
    include(CTest)
    set(kit2d_collision_editor_standalone ON)
    add_subdirectory("${kit2d_source_dir}" kit2d EXCLUDE_FROM_ALL)
endif()

if(NOT TARGET SDL3::SDL3)
    find_package(SDL3 3.2.12 REQUIRED CONFIG)
endif()
if(NOT TARGET SDL3_image::SDL3_image)
    find_package(SDL3_image REQUIRED CONFIG)
endif()

add_library(collision-editor-model STATIC Document.cpp Mask.cpp)
target_compile_features(collision-editor-model PUBLIC cxx_std_17)
target_include_directories(collision-editor-model PRIVATE "${kit2d_source_dir}/src/sprite")
target_link_libraries(collision-editor-model PUBLIC kit2d-sprite)

add_library(collision-editor-ui STATIC Artwork.cpp CanvasGeometry.cpp Editor.cpp EditorDraw.cpp Ui.cpp)
target_include_directories(collision-editor-ui PRIVATE "${kit2d_source_dir}/src/sprite")
target_link_libraries(collision-editor-ui PUBLIC collision-editor-model SDL3::SDL3 SDL3_image::SDL3_image)

add_executable(collision-editor Main.cpp)
target_compile_definitions(collision-editor PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(collision-editor PRIVATE collision-editor-ui)
set_target_properties(collision-editor PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING AND (kit2d_desktop OR kit2d_collision_editor_standalone))
    add_executable(collision-editor-tests EditorTests.cpp)
    target_compile_definitions(collision-editor-tests PRIVATE SDL_MAIN_HANDLED)
    target_link_libraries(collision-editor-tests PRIVATE collision-editor-ui)
    add_test(NAME collision-editor COMMAND collision-editor-tests
        "${kit2d_source_dir}/tests/assets/collisions.json")
    set_tests_properties(collision-editor PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy" TIMEOUT 20)
endif()
