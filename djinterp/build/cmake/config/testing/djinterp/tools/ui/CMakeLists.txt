#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for djinterp::ui, the visualization layer under bitwisedom's and
# vparse's windows (inc/djinterp/tools/ui/): the parts that need no window -
# colormaps, the visit-counting source and the heatmap lens over it, field
# picking and layout, SVG export, and scene projection and picking. Its own
# leaf, and nothing of it is installed.
#   djinterp::ui is header-only, so the suite is its tests, the module that
# lists them (tests/djinterp/tools/ui/) and the runner, built at each C++
# level from djinterp::ui's floor, C++17, each run held to the suite's 9
# tests, every one passed. It stands alone, or below another project that
# enables C and C++.
#   The suite runs on DTest's C face, compiled once, as C at the C floor,
# into a core with the stream it writes its report through and the timer,
# from the lists DTest keeps beside its library (test_sources.cmake). The
# runtime's portable forms and filesys, which the face calls too, are the
# tree's djinterp_c_runtime and djinterp_c_filesys where the tree's build
# has made both, as the command-line kit links them; otherwise their units,
# from the lists their own files keep, compiled into the core too. With
# DJINTERP_UI_TESTS_OWN_LIBRARIES on, the units in the tree's build as well.
#   Run it with
#     cmake -S . -B out && cmake --build out && ctest --test-dir out
#
#
# path:      /build/cmake/config/testing/djinterp/tools/ui/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
#                                                            revised: 2026.12.07
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_ui_tests LANGUAGES C CXX)
    enable_testing()
endif()

get_property(_seen GLOBAL PROPERTY DJINTERP_UI_TESTS_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_UI_TESTS_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if( (NOT "C" IN_LIST _languages) OR (NOT "CXX" IN_LIST _languages) )
    message(FATAL_ERROR
            "djinterp::ui's test leaf needs C and C++: the enclosing "
            "project() must enable both")
endif()

get_filename_component(_root
                       "${CMAKE_CURRENT_LIST_DIR}/../../../../../../.."
                       ABSOLUTE)

# whether the compiler builds a level as itself, asked of every level
# below; the enclosing project has it already
include("${_root}/build/cmake/djinterp/standards.cmake")
include("${_root}/build/cmake/djinterp/re_std.cmake")

set(DJINTERP_UI_TESTS_CXX_LEVELS "17;20;23" CACHE STRING
    "C++ levels djinterp::ui's suite is built and run at")
option(DJINTERP_UI_TESTS_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)
option(DJINTERP_UI_TESTS_OWN_LIBRARIES
       "Compile the runtime's portable forms and filesys into the suite's \
core from their lists, even where the tree's build has made its own \
libraries of them"
       OFF)

set(_tests "${_root}/tests/djinterp/tools/ui")
include("${_root}/build/cmake/djinterp/test_sources.cmake")

set(_gnu OFF)
if( (CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
    (NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
    set(_gnu ON)
endif()

# DTest's C face, once, as C at the C floor
add_library(djinterp_ui_tests_core STATIC
    ${DJINTERP_C_TEST_SOURCES}
    ${DJINTERP_C_TEST_REACHED_SOURCES})
set_target_properties(djinterp_ui_tests_core PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_include_directories(djinterp_ui_tests_core PUBLIC
                           "${_root}/inc"
                           "${DJINTERP_RE_STD_INCLUDE}")
target_compile_definitions(djinterp_ui_tests_core PUBLIC
    D_TESTING=1
    RE_STD_CFG_TESTING=1)

if(MSVC)
    target_compile_options(djinterp_ui_tests_core PRIVATE /utf-8)
elseif(_gnu)
    target_compile_options(djinterp_ui_tests_core PRIVATE
                           -Wall -Wextra -pedantic -Werror=undef)
    if(UNIX AND NOT APPLE)
        target_compile_definitions(djinterp_ui_tests_core PUBLIC
                                   _XOPEN_SOURCE=700)
    endif()
endif()

# what DTest's C face calls beyond its lists: the runtime's portable forms
# (djinterp_c_runtime carries them) and filesys - the tree's libraries
# where its build has made them, or else their units here
if( (TARGET djinterp_c_runtime)         AND
    (TARGET djinterp_c_filesys)         AND
    (NOT DJINTERP_UI_TESTS_OWN_LIBRARIES) )
    target_link_libraries(djinterp_ui_tests_core PUBLIC
                          djinterp_c_runtime
                          djinterp_c_filesys)
else()
    include("${_root}/build/cmake/djinterp/runtime_forms_sources.cmake")
    include("${_root}/build/cmake/djinterp/filesys_sources.cmake")
    target_sources(djinterp_ui_tests_core PRIVATE
        ${DJINTERP_C_RUNTIME_FORMS_SOURCES}
        ${DJINTERP_C_FILESYS_SOURCES})
endif()

if(UNIX)
    target_link_libraries(djinterp_ui_tests_core PUBLIC m)
endif()

foreach(_level IN LISTS DJINTERP_UI_TESTS_CXX_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(CXX ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "djinterp::ui's tests: C++${_level} left out - "
                       "${_why}")
        continue()
    endif()

    set(_target djinterp_ui_tests_cxx${_level})
    add_executable(${_target}
        "${CMAKE_CURRENT_LIST_DIR}/ui_tests_runner.cpp"
        "${_tests}/ui_tests.cpp"
        "${_tests}/ui_tests_colormap.cpp"
        "${_tests}/ui_tests_export.cpp"
        "${_tests}/ui_tests_field.cpp"
        "${_tests}/ui_tests_scene.cpp"
        "${_tests}/ui_tests_visit_source.cpp")
    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
    target_link_libraries(${_target} PRIVATE djinterp_ui_tests_core)

    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8 /W4)
    elseif( (DJINTERP_UI_TESTS_STRICT) AND (_gnu) )
        target_compile_options(${_target} PRIVATE
                               -Wall -Wextra -pedantic-errors -Werror=undef)
    endif()

    # every test passed, and as many as the suite has: a test that stopped
    # being compiled fails the run, not shrinks it
    add_test(NAME ${_target} COMMAND ${_target})
    set_tests_properties(${_target} PROPERTIES
        PASS_REGULAR_EXPRESSION "tests: +9 \\(9 passed, 0 failed, 0 skipped\\)")

    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGETS ${_target})
    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGET_DIRS
                 "${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
