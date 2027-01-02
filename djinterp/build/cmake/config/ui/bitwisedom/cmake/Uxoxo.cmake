#*******************************************************************************
# bitwisedom [ui]                                                    Uxoxo.cmake
#
# uxoxo, and the docking Dear ImGui under it, for the window.
#   uxoxo builds itself: its framework's build/cmake/config/CMakeLists.txt
# defines uxoxo::uxoxo, its ImGui module - uxoxo::imgui and
# uxoxo::imgui_platform - and the backends it can build here, and takes
# djinterp from the djinterp::headers target djinterp's bitwisedom build
# defines, which this build adds first. A uxoxo laid out before 2026.12.06,
# whose parts are not under inc/uxoxo/cpp/, is refused by name, as is one
# without the tree node, the popup and the window elements the window is made
# of, or without a value of its own, which an attribute holds since
# 2026.12.23 where it held djinterp's.
#   Dear ImGui is the one in UXOXO_IMGUI_ROOT, by -D or the environment, or
# else uxoxo's own third-party/imgui. It must be the docking branch, which
# the window's dock spaces and dockable windows are made of (2026.10.18), and
# uxoxo's own never was: name a docking checkout in UXOXO_IMGUI_ROOT.
#   uxoxo's headers are added again as SYSTEM headers for the window's
# targets: they are a dependency's, and the style guide's whole baseline is
# bitwisedom's to meet, not theirs. Under cl its compiled libraries are given
# /Zc:preprocessor, which its own build does not give them: they read
# djinterp's headers, which this build reads with no other preprocessor.
#   UiRoots.cmake has found and checked UXOXO_ROOT, uxoxo's framework; this
# file is included after djinterp's bitwisedom build, whose level it gives
# uxoxo.
#
# path:      /build/cmake/config/ui/bitwisedom/cmake/Uxoxo.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
#                                                            revised: 2027.01.01
#*******************************************************************************
include_guard(GLOBAL)

if(NOT TARGET djinterp::headers)
    message(FATAL_ERROR
        "Uxoxo.cmake is included after djinterp's bitwisedom build, whose "
        "djinterp::headers uxoxo builds with")
endif()

if(NOT EXISTS "${UXOXO_ROOT}/build/cmake/config/CMakeLists.txt")
    message(FATAL_ERROR
        "uxoxo at ${UXOXO_ROOT} has no build/cmake/config/CMakeLists.txt.\n"
        "bitwisedom needs uxoxo laid out as djinterp is (2026.12.23 or "
        "later): set UXOXO_ROOT to its framework, uxoxo-initiative.")
endif()

foreach(_bitwisedom_part "cpp/templates/elements/tree_node.hpp"
                         "cpp/templates/elements/popup.hpp"
                         "cpp/templates/elements/window.hpp"
                         "cpp/templates/value.hpp"
                         "modules/imgui/cpp/imgui_platform.hpp")
    if(NOT EXISTS "${UXOXO_ROOT}/inc/uxoxo/${_bitwisedom_part}")
        message(FATAL_ERROR
            "uxoxo at ${UXOXO_ROOT} has no inc/uxoxo/${_bitwisedom_part}, "
            "which the window is made of. Use uxoxo of 2026.12.23 or later.")
    endif()
endforeach()

# Dear ImGui: as given, by the cache or the environment; else uxoxo's own
if( (NOT UXOXO_IMGUI_ROOT) AND
    (DEFINED ENV{UXOXO_IMGUI_ROOT}) AND
    (NOT "$ENV{UXOXO_IMGUI_ROOT}" STREQUAL "") )
    set(UXOXO_IMGUI_ROOT "$ENV{UXOXO_IMGUI_ROOT}")
endif()

if(NOT UXOXO_IMGUI_ROOT)
    set(UXOXO_IMGUI_ROOT "${UXOXO_ROOT}/third-party/imgui")
endif()

file(TO_CMAKE_PATH "${UXOXO_IMGUI_ROOT}" _bitwisedom_imgui_root)
set(UXOXO_IMGUI_ROOT "${_bitwisedom_imgui_root}" CACHE PATH
    "Dear ImGui's docking branch: imgui.cpp, backends/, misc/cpp/" FORCE)

if(NOT EXISTS "${UXOXO_IMGUI_ROOT}/imgui.cpp")
    message(FATAL_ERROR
        "no Dear ImGui at ${UXOXO_IMGUI_ROOT} (no imgui.cpp there). Set "
        "-DUXOXO_IMGUI_ROOT=<path>, or UXOXO_IMGUI_ROOT in the environment, "
        "to a checkout of Dear ImGui's docking branch.")
endif()

# the docking branch of Dear ImGui: its imgui.h says so
set(_bitwisedom_docking "")
file(STRINGS "${UXOXO_IMGUI_ROOT}/imgui.h" _bitwisedom_docking
     REGEX "^#define[ \t]+IMGUI_HAS_DOCK")

if(NOT _bitwisedom_docking)
    message(FATAL_ERROR
        "the Dear ImGui at ${UXOXO_IMGUI_ROOT} has no docking (imgui.h does "
        "not define IMGUI_HAS_DOCK). bitwisedom's windows dock, as Visual "
        "Studio's do: set UXOXO_IMGUI_ROOT to a checkout of Dear ImGui's "
        "docking branch.")
endif()

# the tab rows over one of a sheet's columns: a Dear ImGui with
# IMGUI_DOCK_TAB_BAR_INSET 1, which ruling cli e takes for 0.9, lets a dock
# node's tab bar begin inset, so a sheet's tabs begin over a column and run
# on to the right edge; the overlay of 2026.10.20 (2) lets it end inset too,
# and keep its tabs at its right. Without either, a sheet's tabs run across
# the whole width from the left, as ImGui's own do - the default anyway
set(_bitwisedom_inset "")

if(EXISTS "${UXOXO_IMGUI_ROOT}/imgui_internal.h")
    file(STRINGS "${UXOXO_IMGUI_ROOT}/imgui_internal.h" _bitwisedom_inset
         REGEX "^#define[ \t]+IMGUI_DOCK_TAB_BAR_INSET")
endif()

if(NOT _bitwisedom_inset MATCHES
       "IMGUI_DOCK_TAB_BAR_INSET[ \t]+([1-9]|[1-9][0-9]+)")
    message(WARNING
        "the Dear ImGui at ${UXOXO_IMGUI_ROOT} cannot inset a dock's tab bar "
        "(imgui_internal.h does not define IMGUI_DOCK_TAB_BAR_INSET): a "
        "sheet's tabs will run across the whole width, whatever the Options "
        "say. Name a Dear ImGui with the inset of 2026.10.25 in "
        "UXOXO_IMGUI_ROOT for tabs over a column.")
elseif(NOT _bitwisedom_inset MATCHES
           "IMGUI_DOCK_TAB_BAR_INSET[ \t]+([2-9]|[1-9][0-9]+)")
    message(STATUS
        "bitwisedom: a sheet's tabs may begin over a column, and keep to "
        "its left; ending over it and keeping to the right need "
        "IMGUI_DOCK_TAB_BAR_INSET 2, which this Dear ImGui does not have")
endif()

set(UXOXO_CXX_STANDARD ${BITWISEDOM_CXX_STANDARD} CACHE STRING
    "C++ level for uxoxo, bitwisedom's by default: 17, 20 or 23")
set(UXOXO_BUILD_TESTS ${BITWISEDOM_BUILD_UXOXO_TESTS} CACHE BOOL
    "Build uxoxo's own tests" FORCE)
set(UXOXO_BUILD_TOOLS OFF CACHE BOOL
    "Build uxoxo's programs" FORCE)

# the window's Help shows Dear ImGui's demo window, which uxoxo compiles into
# uxoxo::imgui only when asked
set(UXOXO_IMGUI_DEMO ON CACHE BOOL
    "Compile imgui_demo.cpp into uxoxo::imgui" FORCE)

add_subdirectory("${UXOXO_ROOT}/build/cmake/config"
                 "${CMAKE_BINARY_DIR}/_deps/uxoxo")

foreach(_bitwisedom_target uxoxo::uxoxo uxoxo::imgui uxoxo::imgui_platform)
    if(NOT TARGET ${_bitwisedom_target})
        message(FATAL_ERROR
            "uxoxo's build did not define ${_bitwisedom_target}")
    endif()
endforeach()

# uxoxo's compiled libraries read djinterp's headers, as the window's units
# do, and under cl take the conforming preprocessor with them: uxoxo's own
# build gives its units /utf-8 alone
if( (MSVC) AND (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang") )
    foreach(_bitwisedom_target uxoxo::uxoxo uxoxo::imgui_platform)
        get_target_property(_bitwisedom_library ${_bitwisedom_target}
                            ALIASED_TARGET)
        get_target_property(_bitwisedom_kind ${_bitwisedom_library} TYPE)

        if(NOT _bitwisedom_kind STREQUAL "INTERFACE_LIBRARY")
            target_compile_options(${_bitwisedom_library} PRIVATE
                /Zc:preprocessor)
        endif()
    endforeach()
endif()

set(BITWISEDOM_UXOXO_INCLUDES
    "${UXOXO_ROOT}/inc"
    "${UXOXO_IMGUI_ROOT}"
    "${UXOXO_IMGUI_ROOT}/backends")
