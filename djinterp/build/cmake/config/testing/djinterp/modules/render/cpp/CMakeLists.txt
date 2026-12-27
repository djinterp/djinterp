#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for render3d, the 3D renderer of the render module
# (inc/djinterp/modules/render/cpp/): its cameras, box projection, light,
# shadow maps, poses, rays, bake, ink and the pictures it draws. Its own leaf,
# and nothing of it is installed.
#   render3d is header-only, so the suite is its tests, the module that lists
# them (tests/djinterp/modules/render/cpp/) and the runner, built at each C++
# level from C++17, below which its headers are empty for now, each run held
# to the suite's 34 tests, every one passed. It stands alone, or below another
# project that enables C and C++.
#   The suite runs on DTest's C face, compiled once, as C at the C floor,
# into a core with the stream it writes its report through and the timer,
# from the lists DTest keeps beside its library (test_sources.cmake). The
# runtime's portable forms and filesys, which the face calls too, are the
# tree's djinterp_c_runtime and djinterp_c_filesys where the tree's build
# has made both, as the command-line kit links them; otherwise their units,
# from the lists their own files keep, compiled into the core too. With
# DJINTERP_RENDER3D_TESTS_OWN_LIBRARIES on, the units in the tree's build as
# well.
#   Run it with
#     cmake -S . -B out && cmake --build out && ctest --test-dir out
#
#
# path:      /build/cmake/config/testing/djinterp/modules/render/cpp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.25
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(djinterp_render3d_tests LANGUAGES C CXX)
    enable_testing()
endif()

get_property(_seen GLOBAL PROPERTY DJINTERP_RENDER3D_TESTS_LEAF)
if(_seen)
    return()
endif()
set_property(GLOBAL PROPERTY DJINTERP_RENDER3D_TESTS_LEAF ON)

get_property(_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if( (NOT "C" IN_LIST _languages) OR (NOT "CXX" IN_LIST _languages) )
    message(FATAL_ERROR
            "render3d's test leaf needs C and C++: the enclosing "
            "project() must enable both")
endif()

get_filename_component(_root
                       "${CMAKE_CURRENT_LIST_DIR}/../../../../../../../.."
                       ABSOLUTE)

# whether the compiler builds a level as itself, asked of every level
# below; the enclosing project has it already
include("${_root}/build/cmake/djinterp/standards.cmake")

set(DJINTERP_RENDER3D_TESTS_CXX_LEVELS "17;20;23" CACHE STRING
    "C++ levels render3d's suite is built and run at")
option(DJINTERP_RENDER3D_TESTS_STRICT
       "Build with the ladder's diagnostics as errors, where there are any"
       ON)
option(DJINTERP_RENDER3D_TESTS_OWN_LIBRARIES
       "Compile the runtime's portable forms and filesys into the suite's \
core from their lists, even where the tree's build has made its own \
libraries of them"
       OFF)

set(_tests "${_root}/tests/djinterp/modules/render/cpp")
include("${_root}/build/cmake/djinterp/test_sources.cmake")

set(_gnu OFF)
if( (CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$") AND
    (NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC") )
    set(_gnu ON)
endif()

# DTest's C face, once, as C at the C floor
add_library(djinterp_render3d_tests_core STATIC
    ${DJINTERP_C_TEST_SOURCES}
    ${DJINTERP_C_TEST_REACHED_SOURCES})
set_target_properties(djinterp_render3d_tests_core PROPERTIES
    C_STANDARD          99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF)
target_include_directories(djinterp_render3d_tests_core PUBLIC
                           "${_root}/inc")
target_compile_definitions(djinterp_render3d_tests_core PUBLIC
    D_TESTING=1
    RE_STD_CFG_TESTING=1)

if(MSVC)
    target_compile_options(djinterp_render3d_tests_core PRIVATE /utf-8)
elseif(_gnu)
    target_compile_options(djinterp_render3d_tests_core PRIVATE
                           -Wall -Wextra -pedantic -Werror=undef)
    if(UNIX AND NOT APPLE)
        target_compile_definitions(djinterp_render3d_tests_core PUBLIC
                                   _XOPEN_SOURCE=700)
    endif()
endif()

# what DTest's C face calls beyond its lists: the runtime's portable forms
# (djinterp_c_runtime carries them) and filesys - the tree's libraries
# where its build has made them, or else their units here
if( (TARGET djinterp_c_runtime)         AND
    (TARGET djinterp_c_filesys)         AND
    (NOT DJINTERP_RENDER3D_TESTS_OWN_LIBRARIES) )
    target_link_libraries(djinterp_render3d_tests_core PUBLIC
                          djinterp_c_runtime
                          djinterp_c_filesys)
else()
    include("${_root}/build/cmake/djinterp/runtime_forms_sources.cmake")
    include("${_root}/build/cmake/djinterp/filesys_sources.cmake")
    target_sources(djinterp_render3d_tests_core PRIVATE
        ${DJINTERP_C_RUNTIME_FORMS_SOURCES}
        ${DJINTERP_C_FILESYS_SOURCES})
endif()

if(UNIX)
    target_link_libraries(djinterp_render3d_tests_core PUBLIC m)
endif()

foreach(_level IN LISTS DJINTERP_RENDER3D_TESTS_CXX_LEVELS)
    # a level the compiler cannot build as itself is left out
    djinterp_standard_selectable(CXX ${_level} _selectable _why)
    if(NOT _selectable)
        message(STATUS "render3d's tests: C++${_level} left out - "
                       "${_why}")
        continue()
    endif()

    set(_target djinterp_render3d_tests_cxx${_level})
    add_executable(${_target}
        "${CMAKE_CURRENT_LIST_DIR}/render3d_tests_runner.cpp"
        "${_tests}/render3d_tests.cpp"
        "${_tests}/render3d_tests_bake.cpp"
        "${_tests}/render3d_tests_box.cpp"
        "${_tests}/render3d_tests_camera.cpp"
        "${_tests}/render3d_tests_draw.cpp"
        "${_tests}/render3d_tests_drawable.cpp"
        "${_tests}/render3d_tests_image.cpp"
        "${_tests}/render3d_tests_ink.cpp"
        "${_tests}/render3d_tests_light.cpp"
        "${_tests}/render3d_tests_obj.cpp"
        "${_tests}/render3d_tests_ortho_camera.cpp"
        "${_tests}/render3d_tests_pose.cpp"
        "${_tests}/render3d_tests_quaternion.cpp"
        "${_tests}/render3d_tests_raster.cpp"
        "${_tests}/render3d_tests_shadow.cpp"
        "${_tests}/render3d_tests_triangle_tree.cpp")
    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
    target_link_libraries(${_target} PRIVATE djinterp_render3d_tests_core)

    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8 /W4)
    elseif( (DJINTERP_RENDER3D_TESTS_STRICT) AND (_gnu) )
        target_compile_options(${_target} PRIVATE
                               -Wall -Wextra -pedantic-errors -Werror=undef)
    endif()

    # every test passed, and as many as the suite has: a test that stopped
    # being compiled fails the run, not shrinks it
    add_test(NAME ${_target} COMMAND ${_target})
    set_tests_properties(${_target} PROPERTIES
        PASS_REGULAR_EXPRESSION "tests: +34 \\(34 passed, 0 failed, 0 skipped\\)")

    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGETS ${_target})
    set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_TARGET_DIRS
                 "${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()

# -----------------------------------------------------------------------------
# render2d, scene2d and stage3d: the faces of the module's C side, in the
# tree's own build alone, whose libraries they link; at the module's floor and
# at C++20. The stage's is over the 3D renderer as its painter too, which is
# C++17 in a library of its own.
# -----------------------------------------------------------------------------
if(COMMAND djinterp_add_test_executable)
    foreach(_suite render2d scene2d stage3d)
        foreach(_level 11 20)
            set(_target cpp_${_suite}_tests_cxx${_level})

            djinterp_add_test_executable(${_target}
                SOURCES
                    "${CMAKE_CURRENT_LIST_DIR}/${_suite}_tests_runner.cpp"
                    "${_tests}/${_suite}_tests.cpp"
                LIBRARIES
                    $<$<STREQUAL:${_suite},stage3d>:djinterp_cpp_render>
                    djinterp_c_render
                    djinterp_c_test
                INCLUDES
                    "${_tests}")

            # the level asked, not the C++20 every target is given
            set_target_properties(${_target} PROPERTIES
                CXX_STANDARD          ${_level}
                CXX_STANDARD_REQUIRED ON
                CXX_EXTENSIONS        OFF)
        endforeach()
    endforeach()
endif()
