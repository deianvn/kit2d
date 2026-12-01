cmake_policy(PUSH)
if(POLICY CMP0112)
    cmake_policy(SET CMP0112 NEW)
endif()

function(kit2d_add_game target)
    if(CMAKE_VERSION VERSION_LESS 3.24)
        message(FATAL_ERROR "kit2d_add_game requires CMake 3.24 or newer")
    endif()
    cmake_parse_arguments(GAME "" "ASSETS" "SOURCES" ${ARGN})
    if(NOT KIT2D_BACKEND STREQUAL "sdl")
        message(FATAL_ERROR "kit2d_add_game requires the SDL backend")
    endif()

    if(ANDROID)
        add_library(${target} SHARED)
        set_target_properties(${target} PROPERTIES OUTPUT_NAME main)
    else()
        add_executable(${target})
        if(GAME_ASSETS)
            get_filename_component(assets "${GAME_ASSETS}" ABSOLUTE
                BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
            add_custom_target(${target}-assets
                COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${assets}" "$<TARGET_FILE_DIR:${target}>/assets"
                VERBATIM)
            add_dependencies(${target} ${target}-assets)
        endif()
    endif()

    target_sources(${target} PRIVATE ${GAME_SOURCES})
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_link_libraries(${target} PRIVATE kit2d-game-runtime)
endfunction()

cmake_policy(POP)
