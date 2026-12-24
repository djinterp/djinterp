# =============================================================================
# djinterp - build/cmake/djinterp/jit.cmake
#
#   djinterp_c_jit: the jit module (modules/jit/c), which writes a function's
# machine code for ten processors. Needs libc only.
# =============================================================================

file(GLOB _djinterp_jit CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/jit/c/*.c")

djinterp_add_library(djinterp_c_jit
    SOURCES
        ${_djinterp_jit})
