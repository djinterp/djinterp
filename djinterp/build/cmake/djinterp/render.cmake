# =============================================================================
# djinterp - build/cmake/djinterp/render.cmake
#
#   djinterp_c_render: the render module's 2D side (modules/render/c), which
# draws paths, letters and pictures to pixels and writes them as PNG files.
# Needs libm, and the core for numbers as text, UTF-8 and sinks. The module's
# 3D side is C++ headers, in no library.
# =============================================================================

file(GLOB _djinterp_render CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/render/c/*.c")

djinterp_add_library(djinterp_c_render
    SOURCES
        ${_djinterp_render}
    LINKS
        djinterp_c_core)
