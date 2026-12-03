# =============================================================================
# djinterp - build/cmake/djinterp/filesys_sources.cmake
#
#   DJINTERP_C_FILESYS_SOURCES: c/filesys's units, the one list of them.
# filesys.cmake makes djinterp_c_filesys from it, and a project outside the
# tree's build that makes filesys itself, as the command-line kit's
# programs do, includes this file alone, so a unit filesys gains reaches
# every build. It sets the list and nothing else, each time it is included.
#   DJINTERP_SRC_ROOT, the tree's src/, is the tree's build's; standing alone
# the list is read from the src/ of the tree this file is in.
# =============================================================================

if(DJINTERP_SRC_ROOT)
    set(_djinterp_filesys_src "${DJINTERP_SRC_ROOT}")
else()
    get_filename_component(_djinterp_filesys_src
                           "${CMAKE_CURRENT_LIST_DIR}/../../../src"
                           ABSOLUTE)
endif()

set(DJINTERP_C_FILESYS_SOURCES
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_common.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_desc.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_dir.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_io.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_link.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_lock.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_open.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_ops.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_path.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_pipe.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_seek.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_space.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_stat.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_sync.c"
    "${_djinterp_filesys_src}/djinterp/c/filesys/file_temp.c")
