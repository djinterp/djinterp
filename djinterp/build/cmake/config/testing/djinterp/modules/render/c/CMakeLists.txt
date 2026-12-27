#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the render module's C side (inc/djinterp/modules/render/c/):
# four programs, each a runner in this directory over sections found in the
# tests tree, with DTest's C face from djinterp_c_test.
#   render2d: transforms and paths, pens, surfaces, masks and paints, letters
# and PNG files. It lists the sources under test, which need three of the
# tree's own besides: numbers as text, UTF-8, and sinks.
#   scene2d: scenes, drawn as pixels, as SVG and in a terminal's cells, what a
# picture is made from, and diagrams; charts2d: charts of every kind, and what
# is tied to what; render3d: solids, the stage that shows them, landscapes, dots
# and their axes. All three are over the module's library.
#
#
# path:      /build/cmake/config/testing/djinterp/modules/render/c/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.25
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

foreach(_suite scene2d charts2d render3d)
    file(GLOB _${_suite}_sections CONFIGURE_DEPENDS
         "${_tests_dir}/${_suite}_tests*.c")

    djinterp_add_test_executable(c_${_suite}_tests
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/${_suite}_tests_runner.c"
            ${_${_suite}_sections}
        LIBRARIES
            djinterp_c_render
            djinterp_c_test
        INCLUDES
            "${_tests_dir}")
endforeach()
