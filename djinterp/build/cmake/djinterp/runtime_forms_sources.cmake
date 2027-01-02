# =============================================================================
# djinterp - build/cmake/djinterp/runtime_forms_sources.cmake
#
#   DJINTERP_C_RUNTIME_FORMS_SOURCES: the runtime's portable forms of the C
# runtime's calls, the one list of them: dtime (d_localtime and its kin),
# string_fn (d_strerror_r and its kin) with the memory functions it calls,
# dstdlib, the environment read and set the same on every platform, and dio
# (d_snprintf, d_sscanf and their kin), whose fault hook every operation of
# filesys asks. They need libc alone, and nothing else of the runtime. runtime.cmake puts
# them in djinterp_c_runtime; a project outside the tree's build that makes
# them itself, as the command-line kit's programs do, includes this file
# alone. It sets the list and nothing else, each time it is included.
#   DJINTERP_SRC_ROOT, the tree's src/, is the tree's build's; standing alone
# the list is read from the src/ of the tree this file is in.
# =============================================================================

if(DJINTERP_SRC_ROOT)
    set(_djinterp_forms_src "${DJINTERP_SRC_ROOT}")
else()
    get_filename_component(_djinterp_forms_src
                           "${CMAKE_CURRENT_LIST_DIR}/../../../src"
                           ABSOLUTE)
endif()

set(DJINTERP_C_RUNTIME_FORMS_SOURCES
    "${_djinterp_forms_src}/djinterp/c/dtime.c"
    "${_djinterp_forms_src}/djinterp/c/string_fn.c"
    "${_djinterp_forms_src}/djinterp/c/memory/dmemory.c"
    "${_djinterp_forms_src}/djinterp/c/dstdlib.c"
    "${_djinterp_forms_src}/djinterp/c/dio.c")
