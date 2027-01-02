#*******************************************************************************
# vparse [ui]                                                        Uxoxo.cmake
#
# uxoxo, and the Dear ImGui it carries, for the window.
#   uxoxo builds itself: its build/cmake/config/CMakeLists.txt defines
# uxoxo::uxoxo, uxoxo::imgui, uxoxo::imgui_platform and the backends it can
# build here, and takes djinterp from the djinterp::headers target djinterp's
# vparse build defines, which this build adds first. Only its ImGui module is
# asked for, with neither its programs nor, unless
# VPARSE_UI_BUILD_UXOXO_TESTS, its tests. A uxoxo without that file predates
# its layout of 2026.12.06, which the window includes it by, and is refused
# by name; so is one that lacks a header the window includes - the value an
# attribute holds is uxoxo's own since 2026.12.23 - or the Dear ImGui under
# third-party/imgui (or UXOXO_IMGUI_ROOT).
#   uxoxo's compiled libraries are given the reading djinterp's headers need
# (vparse_apply_reading, from djinterp's vparse build). UiRoots.cmake has
# found and checked UXOXO_ROOT; this file is included after djinterp's
# vparse build.
#
# path:      /build/cmake/config/ui/vparse/cmake/Uxoxo.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
#                                                            revised: 2027.01.01
#*******************************************************************************
include_guard(GLOBAL)

if(NOT TARGET djinterp::headers)
    message(FATAL_ERROR
        "Uxoxo.cmake is included after djinterp's vparse build, whose "
        "djinterp::headers uxoxo builds with")
endif()

vparse_require_root(UXOXO_ROOT "${UXOXO_ROOT}"
                    "inc/uxoxo/cpp/templates/element.hpp"
                    "uxoxo's project root")

if(NOT EXISTS "${UXOXO_ROOT}/build/cmake/config/CMakeLists.txt")
    message(FATAL_ERROR
        "uxoxo at ${UXOXO_ROOT} has no build/cmake/config/CMakeLists.txt.\n"
        "The workbench needs uxoxo of 2026.12.23 or later, laid out as it "
        "has been since 2026.12.06. Extract a current uxoxo over UXOXO_ROOT; "
        "vparse's command line and its suites build without it, from "
        "build/cmake/djinterp/tools/vparse.")
endif()

# what the workbench includes of uxoxo
set(_vparse_uxoxo_templates "inc/uxoxo/cpp/templates")
set(_vparse_uxoxo_needs
    "${_vparse_uxoxo_templates}/closing.hpp"
    "${_vparse_uxoxo_templates}/element.hpp"
    "${_vparse_uxoxo_templates}/elements/button.hpp"
    "${_vparse_uxoxo_templates}/elements/column.hpp"
    "${_vparse_uxoxo_templates}/elements/label.hpp"
    "${_vparse_uxoxo_templates}/elements/panel.hpp"
    "${_vparse_uxoxo_templates}/elements/row.hpp"
    "${_vparse_uxoxo_templates}/elements/selectable.hpp"
    "${_vparse_uxoxo_templates}/elements/separator.hpp"
    "${_vparse_uxoxo_templates}/elements/tabs.hpp"
    "${_vparse_uxoxo_templates}/elements/text_field.hpp"
    "${_vparse_uxoxo_templates}/elements/toggle.hpp"
    "${_vparse_uxoxo_templates}/realize.hpp"
    "${_vparse_uxoxo_templates}/value.hpp"
    "inc/uxoxo/modules/imgui/cpp/imgui_platform.hpp")
set(_vparse_uxoxo_missing "")

foreach(_file IN LISTS _vparse_uxoxo_needs)
    if(NOT EXISTS "${UXOXO_ROOT}/${_file}")
        list(APPEND _vparse_uxoxo_missing "${_file}")
    endif()
endforeach()

if(_vparse_uxoxo_missing)
    string(REPLACE ";" "\n    " _vparse_uxoxo_missing
           "${_vparse_uxoxo_missing}")

    message(FATAL_ERROR
        "uxoxo at ${UXOXO_ROOT} lacks what the workbench uses:\n"
        "    ${_vparse_uxoxo_missing}\n"
        "Extract a current uxoxo over UXOXO_ROOT.")
endif()

# uxoxo carries its Dear ImGui under third-party/imgui, where its build looks
# for it unless UXOXO_IMGUI_ROOT says otherwise
if(NOT UXOXO_IMGUI_ROOT)
    set(UXOXO_IMGUI_ROOT "${UXOXO_ROOT}/third-party/imgui")
endif()

if(NOT EXISTS "${UXOXO_IMGUI_ROOT}/imgui.cpp")
    message(FATAL_ERROR
        "No Dear ImGui at ${UXOXO_IMGUI_ROOT}, where uxoxo carries it and its "
        "build looks for it. Put Dear ImGui 1.92 or later there, laid out as "
        "its repository is (imgui.cpp, backends/, misc/cpp/), or set "
        "UXOXO_IMGUI_ROOT to one.")
endif()

set(UXOXO_IMGUI_ROOT "${UXOXO_IMGUI_ROOT}" CACHE PATH
    "Dear ImGui's repository: imgui.cpp, backends/, misc/cpp/" FORCE)
set(UXOXO_MODULES "imgui" CACHE STRING
    "uxoxo's modules the window builds: its ImGui module alone" FORCE)
set(UXOXO_BUILD_TOOLS OFF CACHE BOOL "Build uxoxo's programs" FORCE)
set(UXOXO_BUILD_TESTS ${VPARSE_UI_BUILD_UXOXO_TESTS} CACHE BOOL
    "Build uxoxo's own tests" FORCE)

add_subdirectory("${UXOXO_ROOT}/build/cmake/config"
                 "${CMAKE_BINARY_DIR}/_deps/uxoxo")

# the targets the window links
foreach(_target uxoxo::uxoxo uxoxo::imgui uxoxo::imgui_platform)
    if(NOT TARGET ${_target})
        message(FATAL_ERROR "uxoxo's build did not define ${_target}")
    endif()
endforeach()

# one way of reading djinterp: uxoxo's units that include its headers too
foreach(_target uxoxo_imgui_platform uxoxo_settings uxoxo_data_sqlite)
    # an interface library compiles nothing of its own
    if(TARGET ${_target})
        get_target_property(_vparse_uxoxo_type ${_target} TYPE)

        if(NOT _vparse_uxoxo_type STREQUAL "INTERFACE_LIBRARY")
            vparse_apply_reading(${_target} PRIVATE)
        endif()
    endif()
endforeach()

# where Dear ImGui is, for the suite that needs its null backend
set(VPARSE_IMGUI_ROOT "${UXOXO_IMGUI_ROOT}")

message(STATUS "uxoxo: from ${UXOXO_ROOT}, through its own build")
