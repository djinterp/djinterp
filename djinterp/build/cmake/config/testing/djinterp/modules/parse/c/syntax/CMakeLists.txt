#*******************************************************************************
# djinterp [parse]                                                CMakeLists.txt
#
# Test leaf for the syntax items (modules/parse/c/syntax/).
#   Builds the suite in DTest 2.0's C face: the runner in this directory, the
# section translation units of tests/djinterp/modules/parse/c/syntax/
# (syntax_tests_*.c), the syntax units, the C and C++ lexers and the units
# they stand on, and DTest's C face, in testing mode, once
# per C level from the C floor (C99) up, and runs each as a test. The runner
# returns 0 only when every test passed or was skipped, so a test fails on
# its exit status. A level the compiler cannot select is left out, and the
# configure step says so.
#   Plain CMake, as the foundation leaf beside parsegen is, so that the leaf
# works both ways as it stands:
#     cmake -S <this directory> -B <out> && cmake --build <out> && \
#         ctest --test-dir <out>
#     add_subdirectory(<this directory> <binary directory>)
#
#   DTest's C face is the framework's library, djinterp_c_test, where the
# enclosing project defines it; standing alone, the leaf compiles its source,
# test_suite.c, at each level itself, with the stream DTest writes its report
# to (ostream.c, ostream_format.c), the memory source that stream's formatter
# falls back on (mem_source.c, mem_common.c), and what its run settings call:
# the runtime's portable forms (dstdlib.c, dtime.c, string_fn.c, dmemory.c),
# the timer (timer.c) and filesys's terminal test and directories
# (filesys_sources.cmake's list).
#
#   cache:  DJINTERP_PARSE_SYNTAX_C_LEVELS  C levels to build the suite at
#           DJINTERP_PARSE_SYNTAX_STRICT    the ladder's diagnostics, as
#                                           errors, where the compiler has
#                                           them
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parse/c/syntax/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
#                                                            revised: 2026.12.22
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# the module labels and test targets its suites take in the tree's build
include("${CMAKE_CURRENT_LIST_DIR}/../../parse_suite.cmake")

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_parse_syntax_tests LANGUAGES C)
    enable_testing()
endif()

# a second add_subdirectory() of this leaf would define every target twice
get_property(_seen GLOBAL PROPERTY DJINTERP_PARSE_SYNTAX_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_PARSE_SYNTAX_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if(NOT "C" IN_LIST _languages)
    message(FATAL_ERROR
            "the parse syntax leaf needs C: the enclosing project() must "
            "enable it")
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

set(DJINTERP_PARSE_SYNTAX_C_LEVELS "99;11;17;23" CACHE STRING
    "C levels the syntax items' suite is built and run at")
option(DJINTERP_PARSE_SYNTAX_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)

set(_parse "${_root}/src/djinterp/modules/parse/c")
set(_tests "${_root}/tests/djinterp/modules/parse/c/syntax")
file(GLOB _lex CONFIGURE_DEPENDS "${_parse}/lex/*.c")
file(GLOB _syntax CONFIGURE_DEPENDS "${_parse}/syntax/*.c")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests}/syntax_tests_*.c")
# DTest's C face: the framework's library, linked below, where the enclosing
# project defines it; standing alone, its source, the stream it writes its
# report to, the memory source that stream's formatter falls back on, and
# what its run settings call: the runtime's portable forms, the timer and
# filesys's terminal test
if(TARGET djinterp_c_test)
    set(_dtest "")
else()
    set(_dtest
        "${_root}/src/djinterp/modules/test/c/test_suite.c"
        "${_root}/src/djinterp/c/util/ostream/ostream.c"
        "${_root}/src/djinterp/c/text/ostream_format.c"
        "${_root}/src/djinterp/c/memory/mem_source.c"
        "${_root}/src/djinterp/c/memory/mem_common.c"
        "${_root}/src/djinterp/c/dstdlib.c"
        "${_root}/src/djinterp/c/dtime.c"
        "${_root}/src/djinterp/c/string_fn.c"
        "${_root}/src/djinterp/c/memory/dmemory.c"
        "${_root}/src/djinterp/c/util/timer/timer.c"
        ${DJINTERP_C_FILESYS_SOURCES}
        # the core units the stream's format, DTest's face and filesys call:
        # float text for the locale's point, dio for a format's measure, and
        # text's codec with the sinks it writes through
        "${_root}/src/djinterp/c/text/float_text.c"
        "${_root}/src/djinterp/c/dio.c"
        "${_root}/src/djinterp/c/text/unicode/utf.c"
        "${_root}/src/djinterp/c/util/sink_common.c")
endif()

set(_sources
    "${CMAKE_CURRENT_LIST_DIR}/syntax_tests_runner.c"
    ${_sections}
    ${_syntax}
    ${_lex}
    "${_parse}/lang/c/lex_c.c"
    "${_parse}/lang/cpp/lex_cpp.c"
    "${_parse}/source/source_reader.c"
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c"
    ${_dtest})

foreach(_level IN LISTS DJINTERP_PARSE_SYNTAX_C_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(C ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "djinterp parse syntax: C${_level} left out - ${_why}")
        continue()
    endif()

    set(_target djinterp_parse_syntax_tests_c${_level})
    add_executable(${_target} ${_sources})
    set_target_properties(${_target} PROPERTIES
        C_STANDARD          ${_level}
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF)
    target_include_directories(${_target} PRIVATE "${_root}/inc" "${_tests}")
    target_compile_definitions(${_target} PRIVATE
        D_TESTING=1
        RE_STD_CFG_TESTING=1)

    # the sources are UTF-8 without a byte-order mark, which cl reads in the
    # system code page unless told; under GCC and Clang, the ladder's flags
    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8)
    elseif( (DJINTERP_PARSE_SYNTAX_STRICT) AND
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
