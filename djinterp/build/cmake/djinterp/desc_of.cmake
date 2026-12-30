# =============================================================================
# djinterp - build/cmake/djinterp/desc_of.cmake
#
#   djinterp_c_desc_of: desc's describers of other modules' types (desc's
# decision 82), above the modules they describe and above desc's core: a
# unit a module, each built where its knob keeps it (cfg_desc_of.h):
# memory's, filesys's, DTest's, db's and its vendors', and net's and its
# protocols' options. A describer reads its types' fields and calls none of
# their module's functions, so the library needs the modules' headers and
# not their units.
#   desc's own units, desc_units.c and its kin, whose d_desc_facts the
# describers call, are in djinterp_c_core, which this library links; it is
# made after the core, so that pkg-config's list, in the reverse of the
# order the libraries are made in, names it first.
# =============================================================================

djinterp_add_library(djinterp_c_desc_of
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/mem_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/filesys_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/test_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/db_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/db_vendor_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/net_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/desc/of/net_options_desc.c"
    LINKS
        djinterp_c_core
        djinterp_c_runtime)
