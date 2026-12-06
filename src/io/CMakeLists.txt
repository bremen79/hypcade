# Hypcade: Copyright (C) 2026 Francesco Orabona.
# Hypcade modification notice (2026-11-08): Android arcade adaptation.
# See android/MODIFICATIONS.md; original notices are retained.
set( LIB_SOURCES
    cmdline.cpp conout.cpp error.cpp fileparse.cpp homedir.cpp input.cpp
    toolbox.cpp mpo_fileio.cpp parallel.cpp keycodes.cpp serialib.cpp
    network.cpp numstr.cpp rom_reader.cpp sram.cpp zippp.cpp unzip.cpp
    
)

set( LIB_HEADERS
    cmdline.h conout.h configfile.h error.h fileparse.h homedir.h
    input.h limits.h mpo_fileio.h mpo_mem.h my_stdio.h keycodes.h
    serialib.h network.h numstr.h parallel.h rom_reader.h sram.h unzip.h zippp.h sdl_path.h
)

find_package(ZLIB REQUIRED)

if(TARGET libzip::zip)
    # Android builds libzip in the same CMake project. Its generated zipconf.h
    # and source include directory are propagated by the target.
    set(LIBZIP_LIBRARY libzip::zip)
else()
find_path(LIBZIP_INCLUDE_DIR NAMES zip.h)
mark_as_advanced(LIBZIP_INCLUDE_DIR)

find_library(LIBZIP_LIBRARY NAMES zip)
mark_as_advanced(LIBZIP_LIBRARY)

get_filename_component(_libzip_libdir ${LIBZIP_LIBRARY} DIRECTORY)
find_file(_libzip_pkgcfg libzip.pc
    HINTS ${_libzip_libdir} ${LIBZIP_INCLUDE_DIR}/..
    PATH_SUFFIXES pkgconfig lib/pkgconfig libdata/pkgconfig
    NO_DEFAULT_PATH
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(
    LIBZIP
    REQUIRED_VARS
        LIBZIP_LIBRARY
        LIBZIP_INCLUDE_DIR
        _libzip_pkgcfg
)

set(LIBZIP_VERSION "unknown")
if (_libzip_pkgcfg)
    file(READ "${_libzip_pkgcfg}" _libzip_pkgcfg_content)
    string(REGEX MATCH "Version: ([0-9]+\\.[0-9]+\\.[0-9]+)"
        _libzip_version_match "${_libzip_pkgcfg_content}")
    if (_libzip_version_match)
        string(REGEX REPLACE "Version: ([0-9]+\\.[0-9]+\\.[0-9]+)" "\\1"
            LIBZIP_VERSION "${_libzip_version_match}")
    endif()
endif()

if (LIBZIP_FOUND)
    message(STATUS "libzip found: Version ${LIBZIP_VERSION}")

    if (LIBZIP_VERSION VERSION_LESS "1.3.0")
        message(FATAL_ERROR "- Version 1.3.0 or newer is required.")
    endif()

    if (NOT TARGET libzip::zip)
        add_library(libzip::zip UNKNOWN IMPORTED)
        set_target_properties(libzip::zip
            PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES ${LIBZIP_INCLUDE_DIR}
                INTERFACE_LINK_LIBRARIES ZLIB::ZLIB
                IMPORTED_LOCATION ${LIBZIP_LIBRARY}
        )
    endif()
else()
    message(FATAL_ERROR "libzip not found")
endif()
endif()

include_directories( ${ZLIB_INCLUDE_DIRS} )

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set_source_files_properties( serialib.cpp
        PROPERTIES COMPILE_OPTIONS -Wno-unused-private-field
    )
endif()

set_source_files_properties( zippp.cpp PROPERTIES COMPILE_FLAGS -Wno-deprecated-declarations )

add_library( io ${LIB_SOURCES} ${LIB_HEADERS} )
target_link_libraries( io PRIVATE ldp-out game plog ${ZLIB_LIBRARIES} ${LIBZIP_LIBRARY} sdl3_deps )
if(NOT ANDROID)
    target_link_libraries(io PRIVATE manymouse)
endif()
if(ANDROID)
    # Bionic exposes the POSIX name, not serialib's historical BSD alias.
    target_compile_definitions(io PRIVATE FNDELAY=O_NONBLOCK)
endif()
if(APPLE)
    target_link_libraries(io PRIVATE "-framework CoreFoundation" "-framework IOKit")
endif()
if( WIN32 )
    target_link_libraries( io PRIVATE ws2_32 )
endif( WIN32 )
