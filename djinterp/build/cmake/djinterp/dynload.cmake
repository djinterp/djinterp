# =============================================================================
# djinterp - build/cmake/djinterp/dynload.cmake
#
#   djinterp_c_dynload: the dynload module (modules/dynload/c), which loads
# signed modules at run time and unloads them. It verifies with
# djinterp_c_crypto and locks with djinterp_c_sync's mutex. Its export macro
# is D_DYNLOAD_API, so BUILD_SHARED_LIBS makes it shared.
#   A module needs none of this: it includes dynload_module.h and links
# nothing of dynload's. djinterp_add_dynload_module makes one.
#   dkey, the tool that makes keys and signs modules, is built here too
# (DJINTERP_BUILD_DKEY, on by default).
# =============================================================================

set(_djinterp_dynload "${DJINTERP_SRC_ROOT}/djinterp/modules/dynload/c")

djinterp_add_library(djinterp_c_dynload
    API DYNLOAD
    SOURCES
        "${_djinterp_dynload}/dynload.c"
        "${_djinterp_dynload}/dynload_file.c"
        "${_djinterp_dynload}/dynload_sig.c"
    LINKS
        djinterp_c_crypto
        djinterp_c_sync
        ${CMAKE_DL_LIBS})

if (UNIX AND NOT APPLE)
    target_compile_definitions(djinterp_c_dynload PRIVATE _XOPEN_SOURCE=700)
endif()

# -----------------------------------------------------------------------------
# djinterp_add_dynload_module(<target> SOURCES <file>... [DEFINES <d>...])
#   A loadable module: a MODULE library with hidden symbols, so that only
# its D_DYNLOAD_EXPORT entry is exported, named without a "lib" prefix and
# with the platform's suffix, as a loader looks for it (NAME plus
# D_ENV_DYNLOAD_SUFFIX). Set its OUTPUT_NAME to the module's name.
# -----------------------------------------------------------------------------
function(djinterp_add_dynload_module _target)
    cmake_parse_arguments(_arg "" "" "SOURCES;DEFINES" ${ARGN})
    add_library(${_target} MODULE ${_arg_SOURCES})
    target_include_directories(${_target} PRIVATE "${DJINTERP_INC_ROOT}")
    target_link_libraries(${_target} PRIVATE re_std::re_std)
    target_compile_features(${_target} PRIVATE c_std_17)
    set_target_properties(${_target} PROPERTIES
        PREFIX                    ""
        C_VISIBILITY_PRESET       hidden
        CXX_VISIBILITY_PRESET     hidden
        VISIBILITY_INLINES_HIDDEN ON
        FOLDER                    "djinterp/modules")
    if (_arg_DEFINES)
        target_compile_definitions(${_target} PRIVATE ${_arg_DEFINES})
    endif()
endfunction()

# -----------------------------------------------------------------------------
# dkey
# -----------------------------------------------------------------------------
option(DJINTERP_BUILD_DKEY "build dkey, which makes keys and signs modules" ON)

if (DJINTERP_BUILD_DKEY)
    add_executable(dkey
        "${DJINTERP_SRC_ROOT}/djinterp/tools/dkey/dkey.c")
    target_include_directories(dkey PRIVATE "${DJINTERP_INC_ROOT}")
    target_compile_features(dkey PRIVATE c_std_17)
    target_link_libraries(dkey PRIVATE djinterp_c_dynload re_std::re_std)
    set_target_properties(dkey PROPERTIES FOLDER "djinterp/tools")
    if (MSVC)
        target_compile_definitions(dkey PRIVATE _UNICODE UNICODE)
    elseif (UNIX AND NOT APPLE)
        target_compile_definitions(dkey PRIVATE _XOPEN_SOURCE=700)
    endif()
endif()
