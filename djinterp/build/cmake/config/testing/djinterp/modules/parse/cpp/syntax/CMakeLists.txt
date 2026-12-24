#*******************************************************************************
# djinterp [parse]                                                CMakeLists.txt
#
# Test leaf for the syntax items' C interface (modules/parse/c/syntax/) as C++
# calls it.
#   Builds the suite in DTest 2.0's C face: the runner in this directory and
# the section translation units of tests/djinterp/modules/parse/cpp/syntax/
# (syntax_cpp_tests_*.cpp), as C++, once per C++ level from C++98 up, over
# one C99 build of what they call: the syntax units, the C and C++ lexers
# and the units they stand on, and DTest's one source, test_suite.c, in
# testing mode. The C units are C and the tests C++, so a header the tests
# call without C linkage does not link. Each level runs as a test. The
# runner returns 0 only when every test passed or was skipped, so a test
# fails on its exit status. A level the compiler cannot select is left out,
# and the configure step says so.
#   C++98 is built twice, as the ladder builds it (decision 4.5): `98`, where
# the framework may use variadic macros, which GCC and Clang take in C++98
# as an extension, and `98s`, ISO strict (D_CFG_ENV_ISO_STRICT and
# RE_STD_CFG_ISO_STRICT 1), held to the standard alone.
#   Plain CMake, as the foundation leaf beside parsegen is, so that the leaf
# works both ways as it stands:
#     cmake -S <this directory> -B <out> && cmake --build <out> && \
#         ctest --test-dir <out>
#     add_subdirectory(<this directory> <binary directory>)
#
#   cache:  DJINTERP_PARSE_SYNTAX_CPP_CXX_LEVELS  C++ levels to build the
#                                                 suite at
#           DJINTERP_PARSE_SYNTAX_CPP_STRICT      the ladder's diagnostics,
#                                                 as errors, where the
#                                                 compiler has them
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/syntax/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

# the module labels and test targets its suites take in the tree's build
include("${CMAKE_CURRENT_LIST_DIR}/../../parse_suite.cmake")

# standing alone, this leaf is the project; added from another, it is not
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_parse_syntax_cpp_tests LANGUAGES C CXX)
    enable_testing()
endif()

# a second add_subdirectory() of this leaf would define every target twice
get_property(_seen GLOBAL PROPERTY DJINTERP_PARSE_SYNTAX_CPP_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_PARSE_SYNTAX_CPP_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if( (NOT "C" IN_LIST _languages) OR (NOT "CXX" IN_LIST _languages) )
    message(FATAL_ERROR
            "the parse syntax C++ leaf needs C and C++: the enclosing "
            "project() must enable both")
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

set(DJINTERP_PARSE_SYNTAX_CPP_CXX_LEVELS "98s;98;11;14;17;20;23;26" CACHE
    STRING "C++ levels the syntax C++ suite is built and run at")
option(DJINTERP_PARSE_SYNTAX_CPP_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)

set(_parse "${_root}/src/djinterp/modules/parse/c")
set(_tests "${_root}/tests/djinterp/modules/parse/cpp/syntax")
file(GLOB _lex CONFIGURE_DEPENDS "${_parse}/lex/*.c")
file(GLOB _syntax CONFIGURE_DEPENDS "${_parse}/syntax/*.c")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests}/syntax_cpp_tests_*.cpp")

# GCC or Clang with their own driver: the ladder's flags apply
set(_gnu OFF)
if( (CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
    (NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
    set(_gnu ON)
endif()

# what the suite calls, in C, built once
set(_c_target djinterp_parse_syntax_cpp_core)
add_library(${_c_target} OBJECT
    ${_syntax}
    ${_lex}
    "${_parse}/lang/c/lex_c.c"
    "${_parse}/lang/cpp/lex_cpp.c"
    "${_parse}/source/source_reader.c"
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c"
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
    "${_root}/src/djinterp/modules/test/c/test_suite.c"
    # the core units the stream's format, DTest's face and filesys call:
    # float text for the locale's point, dio for a format's measure, and
    # text's codec with the sinks it writes through
    "${_root}/src/djinterp/c/text/float_text.c"
    "${_root}/src/djinterp/c/dio.c"
    "${_root}/src/djinterp/c/text/unicode/utf.c"
    "${_root}/src/djinterp/c/util/sink_common.c")
set_target_properties(${_c_target} PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_include_directories(${_c_target} PRIVATE "${_root}/inc")
target_compile_definitions(${_c_target} PRIVATE
    D_TESTING=1
    RE_STD_CFG_TESTING=1)

if(MSVC)
    target_compile_options(${_c_target} PRIVATE /utf-8)
elseif( (DJINTERP_PARSE_SYNTAX_CPP_STRICT) AND
        (CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
        (NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
    target_compile_options(${_c_target} PRIVATE
        -Wall -Wextra -pedantic-errors -Werror=undef)
    if(UNIX AND NOT APPLE)
        target_compile_definitions(${_c_target} PRIVATE _XOPEN_SOURCE=700)
    endif()
endif()

foreach(_rung IN LISTS DJINTERP_PARSE_SYNTAX_CPP_CXX_LEVELS)
    # `98s` is C++98, ISO strict
    string(REGEX REPLACE "s$" "" _level "${_rung}")

    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(CXX ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "djinterp parse syntax C++: C++${_rung} left out - "
                       "${_why}")
        continue()
    endif()

    set(_target djinterp_parse_syntax_cpp_tests_cxx${_rung})
    add_executable(${_target}
        "${CMAKE_CURRENT_LIST_DIR}/syntax_cpp_tests_runner.cpp"
        ${_sections}
        $<TARGET_OBJECTS:${_c_target}>)
    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
    target_include_directories(${_target} PRIVATE "${_root}/inc" "${_tests}")
    target_compile_definitions(${_target} PRIVATE
        D_TESTING=1
        RE_STD_CFG_TESTING=1)

    if("${_rung}" STREQUAL "98s")
        target_compile_definitions(${_target} PRIVATE
            D_CFG_ENV_ISO_STRICT=1
            RE_STD_CFG_ISO_STRICT=1)
    endif()

    # the sources are UTF-8 without a byte-order mark, which cl reads in the
    # system code page unless told; under GCC and Clang, the ladder's flags
    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8 /EHsc)
    elseif( (DJINTERP_PARSE_SYNTAX_CPP_STRICT) AND (_gnu) )
        target_compile_options(${_target} PRIVATE
            -Wall -Wextra -pedantic-errors -Werror=undef)
        if("${_rung}" STREQUAL "98")
            target_compile_options(${_target} PRIVATE -Wno-variadic-macros)
        endif()
        # a strict ISO mode hides the POSIX names the framework uses on
        # POSIX systems; the ladder defines this for the same reason
        if(UNIX AND NOT APPLE)
            target_compile_definitions(${_target} PRIVATE _XOPEN_SOURCE=700)
        endif()
    endif()

    if(UNIX)
        target_link_libraries(${_target} PRIVATE m)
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
