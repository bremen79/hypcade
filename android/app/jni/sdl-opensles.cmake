# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later

# Give CMake an SDL source view with an Android build file that selects OpenSL ES.
# Shared source files are referenced in place so the pinned SDL tree stays intact.
function(add_sdl_opensles source)
    set(staged "${CMAKE_CURRENT_BINARY_DIR}/sdl-opensles")
    file(MAKE_DIRECTORY "${staged}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}/CMakeLists.txt")
    file(READ "${source}/CMakeLists.txt" original)
    set(aaudio [=[    set(SDL_AUDIO_DRIVER_AAUDIO 1)
    sdl_glob_sources(
      "${SDL3_SOURCE_DIR}/src/audio/aaudio/*.c"
      "${SDL3_SOURCE_DIR}/src/audio/aaudio/*.h"
    )
]=])
    string(REPLACE "${aaudio}" "" patched "${original}")
    if(patched STREQUAL original)
        message(FATAL_ERROR "The pinned SDL Android audio block has changed")
    endif()

    file(GLOB entries RELATIVE "${source}" "${source}/*")
    foreach(entry IN LISTS entries)
        if(NOT entry STREQUAL "CMakeLists.txt" AND NOT entry MATCHES "^\\." AND
            NOT IS_SYMLINK "${staged}/${entry}")
            file(CREATE_LINK "${source}/${entry}" "${staged}/${entry}" SYMBOLIC)
        endif()
    endforeach()
    if(EXISTS "${staged}/CMakeLists.txt")
        file(READ "${staged}/CMakeLists.txt" previous)
    endif()
    if(NOT patched STREQUAL previous)
        file(WRITE "${staged}/CMakeLists.txt" "${patched}")
    endif()

    add_subdirectory("${staged}" SDL EXCLUDE_FROM_ALL)
endfunction()
