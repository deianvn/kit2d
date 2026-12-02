function(kit2d_fetch_sdl_release root repository version name hash)
    if(EXISTS "${root}/${name}/CMakeLists.txt")
        return()
    endif()

    set(archive "${root}/${name}.tar.gz")
    file(DOWNLOAD
        "https://github.com/libsdl-org/${repository}/releases/download/release-${version}/${name}.tar.gz"
        "${archive}"
        EXPECTED_HASH "SHA256=${hash}"
        TLS_VERIFY ON
        TIMEOUT 120)
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${root}")
    file(REMOVE "${archive}")
endfunction()

function(kit2d_prepare_sdl_sources root)
    file(MAKE_DIRECTORY "${root}")
    file(LOCK "${root}/prepare.lock" GUARD FUNCTION TIMEOUT 120)
    kit2d_fetch_sdl_release("${root}" SDL 3.2.12 SDL3-3.2.12
        9734f308e130c64a2b4df6bca5884c5aca577ee6c7c77ab3379474ea85e51f96)
    kit2d_fetch_sdl_release("${root}" SDL_image 3.2.4 SDL3_image-3.2.4
        a725bd6d04261fdda0dd8d950659e1dc15a8065d025275ef460d32ae7dcfc182)
    set(kit2d_sdl_source "${root}/SDL3-3.2.12" PARENT_SCOPE)
    set(kit2d_sdl_image_source "${root}/SDL3_image-3.2.4" PARENT_SCOPE)
endfunction()

function(kit2d_stage_android_launcher root sdl_source)
    file(LOCK "${root}/prepare.lock" GUARD FUNCTION TIMEOUT 120)
    set(java_dir "${root}/kit2d-android/java")
    file(COPY "${sdl_source}/android-project/app/src/main/java/"
        DESTINATION "${java_dir}")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/android/Kit2DActivity.java"
        "${java_dir}/org/kit2d/Kit2DActivity.java" COPYONLY)
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/android/kit2d-events.pro"
        "${root}/kit2d-android/kit2d-events.pro" COPYONLY)
endfunction()
