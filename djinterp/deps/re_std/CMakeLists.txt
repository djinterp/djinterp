# =============================================================================
# re_std  -  CMakeLists.txt
#
#   re_std is headers alone, so this builds nothing but its tests: it says
# where the headers are, and installs them as a package.
#     An installed re_std:
#       find_package(re_std 0.9 REQUIRED)
#       target_link_libraries(program PRIVATE re_std::re_std)
#     Or a copy the build fetches itself:
#       include(FetchContent)
#       FetchContent_Declare(re_std
#           GIT_REPOSITORY https://github.com/snealbli/re_std.git
#           GIT_TAG        v0.9.1)
#       FetchContent_MakeAvailable(re_std)
#       target_link_libraries(program PRIVATE re_std::re_std)
#   Either way a program includes <re_std/cpp/optional/optional>, and in C
# <re_std/c/cstdint/dstdint.h>. Without CMake, -I<re_std>/include is all.
#
#   options:
#     RE_STD_BUILD_TESTS  builds the tests, which run on DTest: a build of
#                         them fetches djinterp (cmake/dtest.cmake). On where
#                         re_std is built by itself, off where it is a part of
#                         another project
#     RE_STD_INSTALL      makes the rules that install it; on and off as above
#
#   To install it:
#     cmake -S . -B out -DRE_STD_BUILD_TESTS=OFF
#     cmake --install out --prefix <where>
# =============================================================================

cmake_minimum_required(VERSION 3.16)

# the version, from include/re_std/version.h, the one place that states it
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/re_std/version.h"
     _re_std_lines
     REGEX "^#define RE_STD_VERSION_(MAJOR|MINOR|PATCH) +[0-9]+")
foreach(_line IN LISTS _re_std_lines)
    if (_line MATCHES "^#define RE_STD_VERSION_([A-Z]+) +([0-9]+)")
        set(_re_std_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    endif()
endforeach()
if ( (NOT DEFINED _re_std_MAJOR) OR
     (NOT DEFINED _re_std_MINOR) OR
     (NOT DEFINED _re_std_PATCH) )
    message(FATAL_ERROR "re_std: include/re_std/version.h states no version")
endif()

# no language: a C program that takes <re_std/c/...> needs no C++ compiler
project(re_std
        VERSION   "${_re_std_MAJOR}.${_re_std_MINOR}.${_re_std_PATCH}"
        LANGUAGES NONE)

if (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(_re_std_itself ON)
else()
    set(_re_std_itself OFF)
endif()
option(RE_STD_BUILD_TESTS "build re_std's tests, which fetch djinterp"
       ${_re_std_itself})
option(RE_STD_INSTALL "make rules to install re_std's headers"
       ${_re_std_itself})


# -----------------------------------------------------------------------------
# 1. the headers
# -----------------------------------------------------------------------------
#   GNUInstallDirs asks for a language, and these two folders depend on none.
if (NOT CMAKE_INSTALL_INCLUDEDIR)
    set(CMAKE_INSTALL_INCLUDEDIR "include")
endif()
if (NOT CMAKE_INSTALL_DATADIR)
    set(CMAKE_INSTALL_DATADIR "share")
endif()

add_library(re_std INTERFACE)
add_library(re_std::re_std ALIAS re_std)
target_include_directories(re_std INTERFACE
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")


# -----------------------------------------------------------------------------
# 2. what is installed
# -----------------------------------------------------------------------------
#     include/re_std               the headers; the umbrellas have no
#                                  extension, as the standard's have none
#     share/cmake/re_std           what find_package(re_std) reads
#     share/pkgconfig/re_std.pc    the same for pkg-config
#     share/licenses/re_std        the licence, and the notices of what others
#                                  wrote in three of the headers, the Unicode
#                                  data and FreeBSD's catrig.c, which go with
#                                  them
if (RE_STD_INSTALL)
    include(CMakePackageConfigHelpers)
    set(_re_std_package "${CMAKE_INSTALL_DATADIR}/cmake/re_std")

    install(DIRECTORY   "${PROJECT_SOURCE_DIR}/include/re_std"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
            COMPONENT   re_std
            PATTERN ".*" EXCLUDE
            PATTERN "*~" EXCLUDE)

    install(FILES       "${PROJECT_SOURCE_DIR}/LICENSE"
                        "${PROJECT_SOURCE_DIR}/docs/freebsd_catrig_license.txt"
                        "${PROJECT_SOURCE_DIR}/docs/unicode_license_v3.txt"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/re_std"
            COMPONENT   re_std)

    install(TARGETS re_std EXPORT re_std_targets)
    install(EXPORT      re_std_targets
            FILE        re_std-targets.cmake
            NAMESPACE   re_std::
            DESTINATION "${_re_std_package}"
            COMPONENT   re_std)

    # below 1.0 a minor version may break what the one before it had
    if (PROJECT_VERSION_MAJOR EQUAL 0)
        set(_re_std_agrees SameMinorVersion)
    else()
        set(_re_std_agrees SameMajorVersion)
    endif()
    write_basic_package_version_file(
        "${PROJECT_BINARY_DIR}/re_std-config-version.cmake"
        VERSION       "${PROJECT_VERSION}"
        COMPATIBILITY ${_re_std_agrees}
        ARCH_INDEPENDENT)
    install(FILES       "${PROJECT_SOURCE_DIR}/cmake/re_std-config.cmake"
                        "${PROJECT_BINARY_DIR}/re_std-config-version.cmake"
            DESTINATION "${_re_std_package}"
            COMPONENT   re_std)

    # the prefix is found from the file, so that an install can be moved
    if (IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
        set(_re_std_pc_include "${CMAKE_INSTALL_INCLUDEDIR}")
    else()
        set(_re_std_pc_include "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
    endif()
    if (IS_ABSOLUTE "${CMAKE_INSTALL_DATADIR}")
        set(_re_std_pc_prefix "${CMAKE_INSTALL_PREFIX}")
    else()
        string(REGEX REPLACE "[^/]+" ".." _re_std_pc_up
               "${CMAKE_INSTALL_DATADIR}/pkgconfig")
        set(_re_std_pc_prefix "\${pcfiledir}/${_re_std_pc_up}")
    endif()
    configure_file("${PROJECT_SOURCE_DIR}/cmake/re_std.pc.in"
                   "${PROJECT_BINARY_DIR}/re_std.pc" @ONLY)
    install(FILES       "${PROJECT_BINARY_DIR}/re_std.pc"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/pkgconfig"
            COMPONENT   re_std)
endif()


# -----------------------------------------------------------------------------
# 3. the tests
# -----------------------------------------------------------------------------
if (RE_STD_BUILD_TESTS)
    enable_language(C)
    enable_language(CXX)
    enable_testing()
    add_subdirectory(tests)
endif()
