#*******************************************************************************
# djinterp [parsegen]                                             CMakeLists.txt
#
# Test leaf for parsegen's settings group (modules/parsegen/c/settings.h).
#   Builds the suite in DTest 2.0's C face: the runner in this directory and
# the section translation units of tests/djinterp/modules/parsegen/c/settings/
# (parsegen_settings_tests_*.c), over an archive of parsegen - settings.c
# and the GLR parse it installs into, with the ABNF frontend the fixtures
# make their tables with - the parse units and memory it stands on, and the
# option environment it registers in; then DTest's C face, in testing mode,
# once per C level from the C floor (C99) up, and runs each as a test. The
# runner returns 0 only when every test passed or was skipped, so a test
# fails on its exit status. A level the compiler cannot select is left out,
# and the configure step says so.
#   Plain CMake, as the foundation leaf beside it is, so that the leaf works
# both ways as it stands:
#     cmake -S <this directory> -B <out> && cmake --build <out> && \
#         ctest --test-dir <out>
#     add_subdirectory(<this directory> <binary directory>)
#
#   The archive is compiled once, at the C floor, as the foundation's is; an
# archive gives the suite only the units it calls, so parse's units the
# fixtures never reach cost nothing. DTest's C face is the framework's
# library, djinterp_c_test, where the enclosing project defines it; standing
# alone, the leaf compiles its source with what it calls, as parse's
# settings leaf does.
#
#   cache:  DJINTERP_PARSEGEN_SETTINGS_C_LEVELS  C levels to build the suite
#                                                at
#           DJINTERP_PARSEGEN_SETTINGS_STRICT    the ladder's diagnostics, as
#                                                errors, where the compiler
#                                                has them
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parsegen/c/settings/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2026.12.28
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# the module labels and test targets its suites take in the tree's build
include("${CMAKE_CURRENT_LIST_DIR}/../../../parse/parse_suite.cmake")

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_parsegen_settings_tests LANGUAGES C)
    enable_testing()
endif()

# a second add_subdirectory() of this leaf would define every target twice
get_property(_seen GLOBAL PROPERTY DJINTERP_PARSEGEN_SETTINGS_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_PARSEGEN_SETTINGS_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if(NOT "C" IN_LIST _languages)
    message(FATAL_ERROR
            "the parsegen settings leaf needs C: the enclosing project() "
            "must enable it")
endif()

# the repository root, nine levels above this leaf
get_filename_component(_root
                       "${CMAKE_CURRENT_LIST_DIR}/../../../../../../../../.."
                       ABSOLUTE)

# whether the compiler builds a level as itself, asked of every level
# below; the enclosing project has it already
include("${_root}/build/cmake/djinterp/standards.cmake")
# filesys's units, the one list of them: DTest's face calls its directories
include("${_root}/build/cmake/djinterp/filesys_sources.cmake")

set(DJINTERP_PARSEGEN_SETTINGS_C_LEVELS "99;11;17;23" CACHE STRING
    "C levels the parsegen settings suite is built and run at")
option(DJINTERP_PARSEGEN_SETTINGS_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)

set(_src      "${_root}/src/djinterp")
set(_parse    "${_src}/modules/parse/c")
set(_parsegen "${_src}/modules/parsegen/c")
set(_option   "${_src}/c/option")
set(_tests    "${_root}/tests/djinterp/modules/parsegen/c/settings")
file(GLOB _sections CONFIGURE_DEPENDS
     "${_tests}/parsegen_settings_tests_*.c")

# the ladder's diagnostics, as errors, on a target of this leaf; cl reads
# the sources as UTF-8
function(djinterp_parsegen_settings_flags _target)
    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8)
    elseif( (DJINTERP_PARSEGEN_SETTINGS_STRICT) AND
            (CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
            (NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
        target_compile_options(${_target} PRIVATE
            -Wall -Wextra -pedantic-errors -Werror=undef)
        # a strict ISO mode hides the POSIX names the framework uses on
        # POSIX systems; the ladder defines this for the same reason
        if(UNIX AND NOT APPLE)
            target_compile_definitions(${_target} PRIVATE _XOPEN_SOURCE=700)
        endif()
    endif()
endfunction()

# the archive: parsegen, the parse units and memory under it, and the option
# environment, at the C floor
add_library(djinterp_parsegen_settings_testing STATIC
    "${_parse}/charset.c"
    "${_parse}/diagnostic.c"
    "${_parse}/machine.c"
    "${_parse}/pool.c"
    "${_parse}/program.c"
    "${_parse}/storage.c"
    "${_parse}/source/source_reader.c"
    "${_parsegen}/abnf.c"
    "${_parsegen}/abnf_check.c"
    "${_parsegen}/abnf_reader.c"
    "${_parsegen}/abnf_utf8.c"
    "${_parsegen}/analysis.c"
    "${_parsegen}/compose.c"
    "${_parsegen}/feature.c"
    "${_parsegen}/forest.c"
    "${_parsegen}/glr.c"
    "${_parsegen}/grammar.c"
    "${_parsegen}/identity.c"
    "${_parsegen}/kbest.c"
    "${_parsegen}/lower.c"
    "${_parsegen}/lr_automaton.c"
    "${_parsegen}/lr_example.c"
    "${_parsegen}/lr_grammar.c"
    "${_parsegen}/lr_ielr.c"
    "${_parsegen}/lr_io.c"
    "${_parsegen}/lr_tables.c"
    "${_parsegen}/registry.c"
    "${_parsegen}/rulesets.c"
    "${_parsegen}/settings.c"
    "${_parsegen}/stage.c"
    "${_parsegen}/termset.c"
    "${_option}/option_env.c"
    "${_option}/option_env_registry.c"
    "${_option}/option_common.c"
    "${_option}/option_set.c"
    "${_option}/option_set_common.c"
    "${_src}/c/memory/arena.c"
    "${_src}/c/memory/mem_common.c"
    "${_src}/c/memory/mem_source.c"
    "${_src}/c/text/unicode/utf.c"
    "${_src}/c/util/sink_common.c"
    "${_root}/src/re_std/c/cstdint/dstdint.c")
set_target_properties(djinterp_parsegen_settings_testing PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_include_directories(djinterp_parsegen_settings_testing
    PUBLIC "${_root}/inc")
target_compile_definitions(djinterp_parsegen_settings_testing
    PUBLIC D_TESTING=1
           RE_STD_CFG_TESTING=1)
djinterp_parsegen_settings_flags(djinterp_parsegen_settings_testing)

# DTest's C face: the framework's library, linked below, where the enclosing
# project defines it; standing alone, its source, the stream it writes its
# report to, and what its run settings and the option reader call
if(TARGET djinterp_c_test)
    set(_dtest "")
else()
    set(_dtest
        "${_src}/modules/test/c/test_suite.c"
        "${_src}/c/util/ostream/ostream.c"
        "${_src}/c/text/ostream_format.c"
        "${_src}/c/dtime.c"
        "${_src}/c/string_fn.c"
        "${_src}/c/memory/dmemory.c"
        "${_src}/c/util/timer/timer.c"
        ${DJINTERP_C_FILESYS_SOURCES}
        # float text for reals and the locale's point, dio for a format's
        # measure, and text_distance for the nearest name
        "${_src}/c/text/float_text.c"
        "${_src}/c/dio.c"
        "${_src}/c/text/text_distance.c")
endif()
# the runtime's portable environment, dstdlib.c, which option_env.c reads
# through (d_getenv_copy): the framework's runtime where the enclosing
# project defines it; standing alone, its source
if(TARGET djinterp_c_runtime)
    set(_runtime "")
else()
    set(_runtime "${_src}/c/dstdlib.c")
endif()

foreach(_level IN LISTS DJINTERP_PARSEGEN_SETTINGS_C_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(C ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS
                "djinterp parsegen settings: C${_level} left out - ${_why}")
        continue()
    endif()

    set(_target djinterp_parsegen_settings_tests_c${_level})
    add_executable(${_target}
        "${CMAKE_CURRENT_LIST_DIR}/parsegen_settings_tests_runner.c"
        ${_sections}
        ${_runtime}
        ${_dtest})
    set_target_properties(${_target} PROPERTIES
        C_STANDARD          ${_level}
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF)
    target_include_directories(${_target} PRIVATE "${_root}/inc" "${_tests}")
    target_compile_definitions(${_target} PRIVATE
        D_TESTING=1
        RE_STD_CFG_TESTING=1)
    djinterp_parsegen_settings_flags(${_target})
    target_link_libraries(${_target} PRIVATE
        djinterp_parsegen_settings_testing)

    # float text calls floor
    if(UNIX)
        target_link_libraries(${_target} PRIVATE m)
    endif()

    # DTest's C face, from the framework's library where there is one
    if(TARGET djinterp_c_test)
        target_link_libraries(${_target} PRIVATE djinterp_c_test)
    endif()

    add_test(NAME ${_target} COMMAND ${_target})
    djinterp_parse_suite(${_target} ${_target})

    # join the framework's aggregates (djinterp_add_test_subtree), which build
    # the test targets registered below them; standing alone, nothing reads
    # the registry
    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGETS ${_target})
    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGET_DIRS
                 "${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
