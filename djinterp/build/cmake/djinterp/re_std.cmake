# =============================================================================
# djinterp - build/cmake/djinterp/re_std.cmake
#
#   re_std, which djinterp takes as a package: every C header's fixed-width
# integers, and the standard library's vocabulary for the C++ ones, from
# https://github.com/djinterp/re_std. A header includes <re_std/...>, and a
# target gets the folder that is under by linking re_std::re_std.
#   Which re_std a build uses, the first of these that there is:
#     the target re_std::re_std, where the project that djinterp is a part of
#       has made it
#     a checkout, at RE_STD_ROOT: a setting of the build's, or a variable of
#       the environment
#     an installed one, which find_package finds
#     a copy that CMake fetches, of the tag or commit below
#   Up to 1.0.0 re_std has djinterp's version, number and label, and one that
# has another is used with a warning.
#
#   It gives a leaf that lists folders rather than targets the folder itself,
# DJINTERP_RE_STD_INCLUDE, and an install the number it asks for,
# DJINTERP_RE_STD_VERSION. scripts/ci/re_std_root.py finds re_std for the
# checks that compile without CMake, and reads the tag or commit here.
# =============================================================================

if (DEFINED DJINTERP_RE_STD_INCLUDE)
    return()
endif()

# what is fetched: a release's own tag, and between releases the commit of
# re_std's main that this tree was tested with
set(DJINTERP_RE_STD_REF "v0.9.1")

# djinterp's own version, since a program's leaf has a project of its own
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../../inc/djinterp/c/dversion.h"
     _djinterp_re_std_wants REGEX "^#define D_VERSION_STRING ")
string(REGEX REPLACE ".*\"([^\"]*)\".*" "\\1"
       _djinterp_re_std_wants "${_djinterp_re_std_wants}")
string(REGEX MATCH "^[0-9.]+" _djinterp_re_std_number
       "${_djinterp_re_std_wants}")

set(RE_STD_ROOT "$ENV{RE_STD_ROOT}" CACHE PATH
    "a checkout of re_std to build with; empty to find or fetch one")

if (NOT TARGET re_std::re_std)
    # an install of djinterp takes the re_std it was built with along; a
    # program's leaf, which has no DJINTERP_LIBRARY_ROOT, installs none
    if (DJINTERP_LIBRARY_ROOT AND
        (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR))
        set(RE_STD_INSTALL ON CACHE BOOL
            "make rules to install re_std's headers")
    endif()

    if (RE_STD_ROOT)
        if (NOT EXISTS "${RE_STD_ROOT}/include/re_std/version.h")
            message(FATAL_ERROR
                "djinterp: RE_STD_ROOT is ${RE_STD_ROOT}, and that is no "
                "checkout of re_std")
        endif()
        add_subdirectory("${RE_STD_ROOT}" "${CMAKE_BINARY_DIR}/_deps/re_std")
    else()
        find_package(re_std "${_djinterp_re_std_number}" CONFIG QUIET)
        if (NOT re_std_FOUND)
            message(STATUS "djinterp: fetching re_std ${DJINTERP_RE_STD_REF}")
            include(FetchContent)
            FetchContent_Declare(re_std
                GIT_REPOSITORY https://github.com/djinterp/re_std.git
                GIT_TAG        "${DJINTERP_RE_STD_REF}")
            FetchContent_MakeAvailable(re_std)
        endif()
    endif()
endif()

# the folder: an installed target names it, and one of this build's own names
# it for a build and for an install apart
get_target_property(_djinterp_re_std_folders re_std::re_std
                    INTERFACE_INCLUDE_DIRECTORIES)
if (_djinterp_re_std_folders MATCHES "\\$<BUILD_INTERFACE:([^>]+)>")
    set(DJINTERP_RE_STD_INCLUDE "${CMAKE_MATCH_1}")
else()
    set(DJINTERP_RE_STD_INCLUDE "${_djinterp_re_std_folders}")
endif()

file(STRINGS "${DJINTERP_RE_STD_INCLUDE}/re_std/version.h"
     _djinterp_re_std_has REGEX "^#define RE_STD_VERSION_STRING ")
string(REGEX REPLACE ".*\"([^\"]*)\".*" "\\1"
       _djinterp_re_std_has "${_djinterp_re_std_has}")
message(STATUS "djinterp: re_std ${_djinterp_re_std_has}, "
               "${DJINTERP_RE_STD_INCLUDE}")
# re_std's own tests run on the DTest of a release, whatever re_std is
if ( (NOT _djinterp_re_std_has STREQUAL _djinterp_re_std_wants) AND
     (NOT CMAKE_PROJECT_NAME STREQUAL "re_std") )
    message(WARNING
        "djinterp is ${_djinterp_re_std_wants} and this re_std "
        "${_djinterp_re_std_has}: the two are released together")
endif()

# what an installed djinterp asks for, a number alone
string(REGEX MATCH "^[0-9.]+" DJINTERP_RE_STD_VERSION
       "${_djinterp_re_std_has}")
