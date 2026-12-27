#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the render module's 2D side
# (inc/djinterp/modules/render/c/): transforms and paths, pens, surfaces,
# masks and paints, letters and PNG files. The runner in this directory, the
# sections found in the tests tree, and the sources under test, which need
# three of the tree's own besides: numbers as text, UTF-8, and sinks. DTest's
# C face comes from djinterp_c_test.
#
#
# path:      /build/cmake/config/testing/djinterp/modules/render/c/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/render/c")
set(_render_dir "${DJINTERP_SRC_ROOT}/djinterp/modules/render/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/render2d_tests*.c")

djinterp_add_test_executable(c_render2d_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/render2d_tests_runner.c"
        ${_sections}
        "${_render_dir}/font2d.c"
        "${_render_dir}/font2d_builtin.c"
        "${_render_dir}/path2d.c"
        "${_render_dir}/path2d_outline.c"
        "${_render_dir}/path2d_svg.c"
        "${_render_dir}/png.c"
        "${_render_dir}/png_deflate.c"
        "${_render_dir}/raster2d.c"
        "${_render_dir}/raster2d_brush.c"
        "${_render_dir}/surface2d.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/unicode/utf.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
