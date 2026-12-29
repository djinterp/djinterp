#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the interpreter's skeleton: language.hpp and evaluate.hpp,
# on expression core v2's C API; djins.hpp, which runs a djin's commands;
# and awk's djin (interp/c/awk_djin.h), run through it. Its own leaf, and
# nothing of it is installed: the skeleton is a preview (the interpreter's
# design, decision 1).
#   The core's C sources, with parse's diagnostics and storage, the
# regular expressions `=~` matches with (c/util/dregex.c) and the tagged
# value a value holds (c/util/dvalue.c), are compiled once as C at the C
# floor; so is the djin set (djin.c), for the djins' suite, with the kit's
# argument parser and the option core beneath it where the leaf stands
# alone, and the kit's test leaf's libraries of them in the tree. The
# skeleton's sources, each suite and its runner are built at each C++
# level from its floor, C++11: the skeleton's suite, each run held to its
# 15 tests, the djins' suite, to its 6, and awk's, to its 5, every one
# passed. awk's suite, with awk's djin and dawk's interpreter, is built
# only where the C library declares popen, which the interpreter opens
# pipes with. It stands alone, or below another project that enables C and
# C++.
#   The suite runs on DTest's C face, compiled into the core with the stream
# it writes its report through and the timer, from the lists DTest keeps
# beside its library (test_sources.cmake). The runtime's portable forms and
# filesys, which the face calls too, are the tree's djinterp_c_runtime and
# djinterp_c_filesys where the tree's build has made both, as the
# command-line kit links them; otherwise their units, from the lists their
# own files keep, compiled into the core too. With
# DJINTERP_INTERP_SKELETON_OWN_LIBRARIES on, the units in the tree's build
# as well.
#   Run it with
#     cmake -S . -B out && cmake --build out && ctest --test-dir out
#
#
# path:      /build/cmake/config/testing/djinterp/modules/interp/cpp/skeleton/CMakeLists.txt
# link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
#                                                            revised: 2026.12.22
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_interp_skeleton_tests LANGUAGES C CXX)
    enable_testing()
endif()

get_property(_seen GLOBAL PROPERTY DJINTERP_INTERP_SKELETON_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_INTERP_SKELETON_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if( (NOT "C" IN_LIST _languages) OR (NOT "CXX" IN_LIST _languages) )
    message(FATAL_ERROR
            "the interpreter's skeleton leaf needs C and C++: the enclosing "
            "project() must enable both")
endif()

get_filename_component(_root
                       "${CMAKE_CURRENT_LIST_DIR}/../../../../../../../../.."
                       ABSOLUTE)

# whether the compiler builds a level as itself, asked of every level
# below; the enclosing project has it already
include("${_root}/build/cmake/djinterp/standards.cmake")
include("${_root}/build/cmake/djinterp/re_std.cmake")

set(DJINTERP_INTERP_SKELETON_CXX_LEVELS "11;14;17;20;23" CACHE STRING
    "C++ levels the interpreter's skeleton is built and run at")
option(DJINTERP_INTERP_SKELETON_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)
option(DJINTERP_INTERP_SKELETON_OWN_LIBRARIES
       "Compile the runtime's portable forms and filesys into the skeleton's \
core from their lists, even where the tree's build has made its own \
libraries of them"
       OFF)

set(_parse "${_root}/src/djinterp/modules/parse/c")
set(_interp "${_root}/src/djinterp/modules/interp/cpp")
set(_tests "${_root}/tests/djinterp/modules/interp/cpp")
file(GLOB _core CONFIGURE_DEPENDS "${_parse}/expr/*.c")
include("${_root}/build/cmake/djinterp/test_sources.cmake")

set(_gnu OFF)
if( (CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
    (NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
    set(_gnu ON)
endif()

# the core, once, as C at the C floor
add_library(djinterp_interp_skeleton_core STATIC
    ${_core}
    "${_parse}/diagnostic.c"
    "${_parse}/storage.c"
    "${_root}/src/djinterp/c/util/dregex.c"
    "${_root}/src/djinterp/c/util/dvalue.c"
    ${DJINTERP_C_TEST_SOURCES}
    ${DJINTERP_C_TEST_REACHED_SOURCES})
set_target_properties(djinterp_interp_skeleton_core PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_include_directories(djinterp_interp_skeleton_core PUBLIC
                           "${_root}/inc"
                           "${DJINTERP_RE_STD_INCLUDE}")
target_compile_definitions(djinterp_interp_skeleton_core PUBLIC
    D_TESTING=1
    RE_STD_CFG_TESTING=1)

if(MSVC)
    target_compile_options(djinterp_interp_skeleton_core PRIVATE /utf-8)
elseif(_gnu)
    target_compile_options(djinterp_interp_skeleton_core PRIVATE
                           -Wall -Wextra -pedantic -Werror=undef)
    if(UNIX AND NOT APPLE)
        target_compile_definitions(djinterp_interp_skeleton_core PUBLIC
                                   _XOPEN_SOURCE=700)
    endif()
endif()

# what DTest's C face calls beyond its lists: the runtime's portable forms
# (djinterp_c_runtime carries them) and filesys - the tree's libraries
# where its build has made them, or else their units here
if( (TARGET djinterp_c_runtime)                 AND
    (TARGET djinterp_c_filesys)                 AND
    (NOT DJINTERP_INTERP_SKELETON_OWN_LIBRARIES) )
    target_link_libraries(djinterp_interp_skeleton_core PUBLIC
                          djinterp_c_runtime
                          djinterp_c_filesys)
else()
    include("${_root}/build/cmake/djinterp/runtime_forms_sources.cmake")
    include("${_root}/build/cmake/djinterp/filesys_sources.cmake")
    target_sources(djinterp_interp_skeleton_core PRIVATE
        ${DJINTERP_C_RUNTIME_FORMS_SOURCES}
        ${DJINTERP_C_FILESYS_SOURCES})
endif()

if(UNIX)
    target_link_libraries(djinterp_interp_skeleton_core PUBLIC m)
endif()

# the djins' suite's own: the djin set (djin.c), over the kit's parser,
# which reads a djin's command's words, and the option core the set's
# registry is kept in. Standing alone, the leaf compiles those two as C at
# the C floor, from the lists the kit's module keeps
# (DjinterpCliSources.cmake). In the tree it links the kit's test leaf's
# libraries, djinterp::cli and the parser beneath it, made from the same
# lists in the same testing mode: a build includes the lists' file once,
# and in the tree the kit's leaf is the one that includes it
add_library(djinterp_interp_skeleton_kit STATIC
    "${_root}/src/djinterp/modules/interp/c/djin.c")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(_kit "${_root}/build/cmake/config/djinterp/tools/cli")
    include("${_kit}/DjinterpCliSources.cmake")

    set(_option_core ${DJINTERP_CLI_SOURCES})
    list(FILTER _option_core INCLUDE REGEX "/c/option/[a-z_]+\\.c$")

    target_sources(djinterp_interp_skeleton_kit PRIVATE
        ${DJINTERP_ARG_PARSER_SOURCES}
        ${_option_core})
else()
    target_link_libraries(djinterp_interp_skeleton_kit PUBLIC djinterp::cli)
endif()

set_target_properties(djinterp_interp_skeleton_kit PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_link_libraries(djinterp_interp_skeleton_kit PUBLIC
                      djinterp_interp_skeleton_core)

if(MSVC)
    target_compile_options(djinterp_interp_skeleton_kit PRIVATE /utf-8)
elseif(_gnu)
    target_compile_options(djinterp_interp_skeleton_kit PRIVATE
                           -Wall -Wextra -pedantic -Werror=undef)
endif()

# awk's suite's own: awk's djin (modules/interp/c/awk_djin.c), and dawk's
# interpreter under it, its units by path as dawk's host leaf builds them
# (testing/djinterp/tools/dawk_host). The interpreter opens pipes with
# POSIX's popen, so the two are built where the C library declares it in a
# strict ISO mode with _XOPEN_SOURCE=700, as dawk's units are compiled, and
# left out elsewhere, with the suite: under MSVC, and MinGW's strict mode,
# which name it _popen
include(CheckSymbolExists)
set(CMAKE_REQUIRED_DEFINITIONS -D_XOPEN_SOURCE=700)
check_symbol_exists(popen "stdio.h" DJINTERP_INTERP_SKELETON_HAS_POPEN)
unset(CMAKE_REQUIRED_DEFINITIONS)

if(DJINTERP_INTERP_SKELETON_HAS_POPEN)
    set(_dawk "${_root}/src/djinterp/tools/dawk")

    add_library(djinterp_interp_skeleton_dawk STATIC
        "${_dawk}/dframe.c"
        "${_dawk}/dframe_apply.c"
        "${_dawk}/dscan.c"
        "${_dawk}/dinterp.c"
        "${_dawk}/dparse.c"
        "${_dawk}/dlex.c"
        "${_dawk}/dvalue.c")
    add_library(djinterp_interp_skeleton_awk STATIC
        "${_root}/src/djinterp/modules/interp/c/awk_djin.c")

    foreach(_part IN ITEMS djinterp_interp_skeleton_dawk
                           djinterp_interp_skeleton_awk)
        set_target_properties(${_part} PROPERTIES
            C_STANDARD          99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS        OFF)
        target_compile_definitions(${_part} PRIVATE _XOPEN_SOURCE=700)
        target_link_libraries(${_part} PUBLIC djinterp_interp_skeleton_kit)
    endforeach()

    target_link_libraries(djinterp_interp_skeleton_awk PUBLIC
                          djinterp_interp_skeleton_dawk)

    # dawk's units use the C library's mathematics, its own library where
    # it has one
    if(UNIX)
        target_link_libraries(djinterp_interp_skeleton_dawk PUBLIC m)
    endif()

    if(MSVC)
        target_compile_options(djinterp_interp_skeleton_awk PRIVATE /utf-8)
    elseif(_gnu)
        target_compile_options(djinterp_interp_skeleton_awk PRIVATE
                               -Wall -Wextra -pedantic -Werror=undef)
    endif()
else()
    message(STATUS "djinterp interpreter skeleton: awk's suite left out - "
                   "the C library declares no popen, which dawk's "
                   "interpreter opens pipes with")
endif()

# djinterp_interp_skeleton_suite
#   function: makes <target> at C++ <level> from <runner> and <suite> with
# the interpreter's units and <units>, linking <library>; a test of it
# that passes only where the run says <count> tests, every one passed.
function(djinterp_interp_skeleton_suite _target _level _runner _suite _count
                                        _library)
    add_executable(${_target}
        "${CMAKE_CURRENT_LIST_DIR}/${_runner}"
        "${_tests}/${_suite}"
        "${_interp}/language.cpp"
        "${_interp}/evaluate.cpp"
        ${ARGN})
    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
    target_link_libraries(${_target} PRIVATE ${_library})

    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8 /W4)
    elseif( (DJINTERP_INTERP_SKELETON_STRICT) AND (_gnu) )
        target_compile_options(${_target} PRIVATE
                               -Wall -Wextra -pedantic-errors -Werror=undef)
    endif()

    # every test passed, and as many as the suite has: a section that
    # stopped being compiled fails the run, not shrinks it
    add_test(NAME ${_target} COMMAND ${_target})
    set_tests_properties(${_target} PROPERTIES
        PASS_REGULAR_EXPRESSION
        "tests: +${_count} \\(${_count} passed, 0 failed, 0 skipped\\)")

    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGETS ${_target})
    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGET_DIRS
                 "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()

foreach(_level IN LISTS DJINTERP_INTERP_SKELETON_CXX_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(CXX ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "djinterp interpreter skeleton: C++${_level} left out - "
                       "${_why}")
        continue()
    endif()

    djinterp_interp_skeleton_suite(
        djinterp_interp_skeleton_tests_cxx${_level}
        ${_level}
        skeleton_tests_runner.cpp
        skeleton_tests.cpp
        17
        djinterp_interp_skeleton_core)
    djinterp_interp_skeleton_suite(
        djinterp_interp_djins_tests_cxx${_level}
        ${_level}
        djins_tests_runner.cpp
        djins_tests.cpp
        6
        djinterp_interp_skeleton_kit
        "${_interp}/djins.cpp")

    # awk's suite, where dawk's interpreter is built
    if(DJINTERP_INTERP_SKELETON_HAS_POPEN)
        djinterp_interp_skeleton_suite(
            djinterp_interp_awk_tests_cxx${_level}
            ${_level}
            awk_tests_runner.cpp
            awk_tests.cpp
            5
            djinterp_interp_skeleton_awk
            "${_interp}/djins.cpp")
    endif()
endforeach()
