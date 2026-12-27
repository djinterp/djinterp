# =============================================================================
# djinterp - build/cmake/djinterp/chart.cmake
#
#   djinterp_c_chart: the chart module (modules/chart/c): tables and what is
# done to them, scales, spaces, marks, and the charts that are made of these,
# drawn in the render module's scenes. Needs the render module, and by it the
# core.
#   Its C++ faces (modules/chart/cpp) are headers over it.
# =============================================================================

file(GLOB _djinterp_chart CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/chart/c/*.c")

djinterp_add_library(djinterp_c_chart
    SOURCES
        ${_djinterp_chart}
    LINKS
        djinterp_c_render)
