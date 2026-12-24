#*******************************************************************************
# djinterp [parse.mdoc]                                           CMakeLists.txt
#
# Test leaf for the mdoc reader and its tree (modules/parse/c/mdoc/).
#   Builds the suite in DTest 2.0's C face: the runner in this directory, the
# section translation units of tests/djinterp/modules/parse/c/mdoc/
# (mdoc_tests_*.c), the reader's units and the parse units they stand on,
# and DTest's C face, in testing mode, once per C level from the C floor
# (C99) up, and runs each as a test. The runner returns 0 only when every
# test passed or was skipped, so a test fails on its exit status. A level the
# compiler cannot select is left out, and the configure step says so.
#   Every file of the suite's data/ is written into a C unit here, as an
# array, when the leaf is configured, so no test opens a file: a test that
# did would need filesys, and the runtime's file calls differ by platform.
# The pages of a directory the cache variable below names are written too,
# each under given/ and its path below that directory, and one test reads
# each through; where none is named, that test is skipped, and says so.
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
#   cache:  DJINTERP_PARSE_MDOC_C_LEVELS  C levels to build the suite at
#           DJINTERP_PARSE_MDOC_STRICT    the ladder's diagnostics, as
#                                         errors, where the compiler has
#                                         them
#           DJINTERP_PARSE_MDOC_PAGES     a directory of mdoc pages, each
#                                         read through by one test
#           DJINTERP_PARSE_MDOC_PAGES_GLOB
#                                         which of its files, below it,
#                                         are pages: "*.in" for a
#                                         reader's test inputs beside
#                                         their outputs
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parse/c/mdoc/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
#                                                            revised: 2026.12.22
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# the module labels and test targets its suites take in the tree's build
include("${CMAKE_CURRENT_LIST_DIR}/../../parse_suite.cmake")

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_parse_mdoc_tests LANGUAGES C)
    enable_testing()
endif()

# a second add_subdirectory() of this leaf would define every target twice
get_property(_seen GLOBAL PROPERTY DJINTERP_PARSE_MDOC_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_PARSE_MDOC_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if(NOT "C" IN_LIST _languages)
    message(FATAL_ERROR
            "the parse mdoc leaf needs C: the enclosing project() must "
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

set(DJINTERP_PARSE_MDOC_C_LEVELS "99;11;17;23" CACHE STRING
    "C levels the mdoc reader's suite is built and run at")
option(DJINTERP_PARSE_MDOC_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)
set(DJINTERP_PARSE_MDOC_PAGES "" CACHE PATH
    "A directory of mdoc pages, each read through by one test")
set(DJINTERP_PARSE_MDOC_PAGES_GLOB "*" CACHE STRING
    "Which files below DJINTERP_PARSE_MDOC_PAGES are pages")

set(_parse "${_root}/src/djinterp/modules/parse/c")
set(_tests "${_root}/tests/djinterp/modules/parse/c/mdoc")
file(GLOB _mdoc CONFIGURE_DEPENDS "${_parse}/mdoc/*.c")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests}/mdoc_tests_*.c")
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

# the data: each file under data/, by its name there, and each page of the
# directory the cache names, under given/
set(_data "${_tests}/data")
file(GLOB_RECURSE _files CONFIGURE_DEPENDS RELATIVE "${_data}" "${_data}/*")
list(SORT _files)
set(_paths "")
foreach(_file IN LISTS _files)
    list(APPEND _paths "${_data}/${_file}")
endforeach()
if(NOT DJINTERP_PARSE_MDOC_PAGES STREQUAL "")
    if(NOT IS_DIRECTORY "${DJINTERP_PARSE_MDOC_PAGES}")
        message(FATAL_ERROR
                "DJINTERP_PARSE_MDOC_PAGES names no directory: "
                "${DJINTERP_PARSE_MDOC_PAGES}")
    endif()
    file(GLOB_RECURSE _given CONFIGURE_DEPENDS
         RELATIVE "${DJINTERP_PARSE_MDOC_PAGES}"
         "${DJINTERP_PARSE_MDOC_PAGES}/${DJINTERP_PARSE_MDOC_PAGES_GLOB}")
    list(SORT _given)
    foreach(_file IN LISTS _given)
        list(APPEND _files "given/${_file}")
        list(APPEND _paths "${DJINTERP_PARSE_MDOC_PAGES}/${_file}")
    endforeach()
else()
    message(STATUS "djinterp parse mdoc: no directory of pages; the test "
                   "that reads them is skipped")
endif()

# each an array of its bytes and a NUL, then the table of them; the unit is
# rewritten only when a file changes
set(_unit    "${CMAKE_CURRENT_BINARY_DIR}/mdoc_tests_data.c")
set(_written "/* written by the parse mdoc test leaf from data/ */\n")
string(APPEND _written "#include \"mdoc_tests.h\"\n")
set(_table "")
set(_index 0)
foreach(_file IN LISTS _files)
    list(GET _paths ${_index} _path)
    file(READ "${_path}" _hex HEX)
    string(LENGTH "${_hex}" _digits)
    math(EXPR _bytes "${_digits} / 2")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _array "${_hex}")
    string(APPEND _written
           "static const unsigned char d_tests_mdoc_bytes_${_index}[] "
           "= {\n${_array} 0x00 };\n")
    string(APPEND _table
           "    { \"${_file}\", d_tests_mdoc_bytes_${_index}, "
           "${_bytes}u },\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_path}")
    math(EXPR _index "${_index} + 1")
endforeach()
string(APPEND _written
       "const struct dj_tests_mdoc_datum d_tests_mdoc_data[] =\n"
       "{\n${_table}    { \"\", NULL, 0u }\n};\n"
       "const size_t d_tests_mdoc_data_count = ${_index}u;\n")
file(WRITE "${_unit}.next" "${_written}")
configure_file("${_unit}.next" "${_unit}" COPYONLY)

set(_sources
    "${CMAKE_CURRENT_LIST_DIR}/mdoc_tests_runner.c"
    ${_sections}
    "${_unit}"
    ${_mdoc}
    "${_parse}/source/source_reader.c"
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c"
    ${_dtest})

foreach(_level IN LISTS DJINTERP_PARSE_MDOC_C_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(C ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS
                "djinterp parse mdoc: C${_level} left out - ${_why}")
        continue()
    endif()

    set(_target djinterp_parse_mdoc_tests_c${_level})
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
    elseif( (DJINTERP_PARSE_MDOC_STRICT) AND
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
