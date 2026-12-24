# =============================================================================
# djinterp - build/cmake/djinterp/core.cmake
#
#   djinterp_c_core: the rest of the C side of the core, everything under c/
# and env/ that no smaller library holds: the containers, text and its
# numerals, functional, events, options, the log, colour, sorting, and env's
# printer. One library, since the areas call one another both ways (text's
# line-up writes a container's buffer, the containers' log goes through
# text); a program that uses one area links that area's objects alone, as
# from any static library.
#   Its sources are the folders' own, so a new file is in it from the start,
# less those another library claimed first: this file is included after
# theirs. Left out are desc, which reads with parse and parsegen
# (desc.cmake), but for its machines, units and options, which the log is
# made of; and the tests' programs.
#
#   djinterp_cpp: the C++ side's few sources, over djinterp_c_core. The rest
# of C++'s core is its headers. Built as C++17, which is the lowest its
# headers have everything at; their types are the same at every level above.
# =============================================================================

file(GLOB_RECURSE _djinterp_core CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/c/*.c"
    "${DJINTERP_SRC_ROOT}/djinterp/env/*.c")
list(FILTER _djinterp_core EXCLUDE REGEX "/test/[^/]*$")
list(FILTER _djinterp_core EXCLUDE REGEX "/djinterp/c/desc/")
list(FILTER _djinterp_core EXCLUDE REGEX "/min_stack_desc\\.c$")
list(APPEND _djinterp_core
    "${DJINTERP_SRC_ROOT}/djinterp/c/desc/desc_machines.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/desc/desc_options.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/desc/desc_units.c")
djinterp_unclaimed_sources(_djinterp_core ${_djinterp_core})

djinterp_add_library(djinterp_c_core
    SOURCES
        ${_djinterp_core}
    LINKS
        djinterp_c_filesys
        djinterp_c_sync
        djinterp_c_runtime)

djinterp_add_library(djinterp_cpp
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/git.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/archive/archive.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/compress/compress.cpp"
    LINKS
        djinterp_c_core)
target_compile_features(djinterp_cpp PRIVATE cxx_std_17)
