# =============================================================================
# djinterp - build/cmake/djinterp/filesys.cmake
#
#   djinterp_c_filesys: c/filesys, the framework's files, descriptors,
# directories, links, locks and paths, on the platform's own calls (ruled
# 2026.11.22, as the module's library of ruling 9). It links the runtime. A
# leaf or a program that touches a file links it and lists none of its units,
# so a call one unit gains into another links everywhere: three log leaves
# failed to link when ostream_file.c first called file_desc and file_io.
#   Its own suites compile its units themselves, at each level of C they
# test, and so link nothing of it.
#   Its units are listed once, in filesys_sources.cmake, which a project
# outside the tree's build that makes filesys itself includes alone (the
# command-line kit's programs: ruled 2026.12.02).
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/filesys_sources.cmake")

djinterp_add_library(djinterp_c_filesys
    SOURCES
        ${DJINTERP_C_FILESYS_SOURCES}
    LINKS
        djinterp_c_runtime)
