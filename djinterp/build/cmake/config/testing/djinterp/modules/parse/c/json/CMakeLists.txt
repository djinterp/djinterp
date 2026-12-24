#*******************************************************************************
# djinterp [parse]                                                CMakeLists.txt
#
# Test leaf for the JSON reader and its tree (modules/parse/c/json/).
#   Builds the suite in DTest 2.0's C face: the runner in this directory, the
# section translation units of tests/djinterp/modules/parse/c/json/
# (json_tests_*.c), the reader's units and the three parse units they stand
# on, and DTest's C face, in testing mode, once per C level from the C floor
# (C99) up, and runs each as a test. The runner returns 0 only when every
# test passed or was skipped, so a test fails on its exit status. A level the
# compiler cannot select is left out, and the configure step says so.
#   The two descriptions in the suite's data/ are written into a C unit here,
# as arrays, when the leaf is configured, so no test opens a file: a test
# that did would need filesys, and the runtime's file calls differ by
# platform.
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
#   cache:  DJINTERP_PARSE_JSON_C_LEVELS  C levels to build the suite at
#           DJINTERP_PARSE_JSON_STRICT    the ladder's diagnostics, as
#                                         errors, where the compiler has
#                                         them
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parse/c/json/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
#                                                            revised: 2026.12.22
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# the module labels and test targets its suites take in the tree's build
include("${CMAKE_CURRENT_LIST_DIR}/../../parse_suite.cmake")

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_parse_json_tests LANGUAGES C)
    enable_testing()
endif()

# a second add_subdirectory() of this leaf would define every target twice
get_property(_seen GLOBAL PROPERTY DJINTERP_PARSE_JSON_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_PARSE_JSON_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if(NOT "C" IN_LIST _languages)
    message(FATAL_ERROR
            "the parse JSON leaf needs C: the enclosing project() must "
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

set(DJINTERP_PARSE_JSON_C_LEVELS "99;11;17;23" CACHE STRING
    "C levels the JSON reader's suite is built and run at")
option(DJINTERP_PARSE_JSON_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)

set(_parse "${_root}/src/djinterp/modules/parse/c")
set(_tests "${_root}/tests/djinterp/modules/parse/c/json")
file(GLOB _json CONFIGURE_DEPENDS "${_parse}/json/*.c")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests}/json_tests_*.c")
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

# the samples, each an array of its bytes and a NUL, and its size; the unit
# is rewritten only when a sample changes
set(_data    "${_tests}/data")
set(_samples "${CMAKE_CURRENT_BINARY_DIR}/json_tests_samples_data.c")
set(_written "/* written by the parse JSON test leaf from data/ */\n")
string(APPEND _written "#include <stddef.h>\n")
foreach(_sample "djinterp.help" "djinterp-set.help")
    file(READ "${_data}/${_sample}.json" _hex HEX)
    string(LENGTH "${_hex}" _digits)
    math(EXPR _bytes "${_digits} / 2")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _array "${_hex}")
    string(MAKE_C_IDENTIFIER "${_sample}" _id)
    string(APPEND _written
           "const unsigned char d_tests_json_sample_${_id}[] = {\n"
           "${_array} 0x00 };\n"
           "const size_t d_tests_json_sample_${_id}_size = ${_bytes};\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                 "${_data}/${_sample}.json")
endforeach()
file(WRITE "${_samples}.next" "${_written}")
configure_file("${_samples}.next" "${_samples}" COPYONLY)

set(_sources
    "${CMAKE_CURRENT_LIST_DIR}/json_tests_runner.c"
    ${_sections}
    "${_samples}"
    ${_json}
    "${_parse}/source/source_reader.c"
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c"
    ${_dtest})

foreach(_level IN LISTS DJINTERP_PARSE_JSON_C_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(C ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "djinterp parse json: C${_level} left out - ${_why}")
        continue()
    endif()

    set(_target djinterp_parse_json_tests_c${_level})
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
    elseif( (DJINTERP_PARSE_JSON_STRICT) AND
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
