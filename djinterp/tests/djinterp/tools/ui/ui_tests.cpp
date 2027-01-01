/*******************************************************************************
* djinterp [tools]                                                  ui_tests.cpp
*
* The djinterp::ui suite as a module of DTest's C face: its tests, in the
* order they run, in one block.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/ui/ui_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "ui_tests.hpp"  // corresponding header


namespace
{

// TESTS
//   constant: the suite's tests, in the order they run.
const struct dj_test_case_spec TESTS[] =
{
    { "tests_colormap_stops",
      "colormap: a ramp sampled between, at and beyond its stops",
      djinterp::testing::tests_colormap_stops,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_colormap_presets",
      "colormap: the presets, and the default the module relies on",
      djinterp::testing::tests_colormap_presets,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_visit_source_counts",
      "visit source: visits counted by cell and frame",
      djinterp::testing::tests_visit_source_counts,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_visit_source_paths",
      "visit source: the caller's path at a frame, kept between asks",
      djinterp::testing::tests_visit_source_paths,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_heatmap_on_visits",
      "heatmap: the counts as of a frame, over a visit source",
      djinterp::testing::tests_heatmap_on_visits,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_field_picking",
      "field: points and cells, both ways, row 0 at the bottom",
      djinterp::testing::tests_field_picking,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_field_layout",
      "field: captions, thinned labels, an overlay and hairlines",
      djinterp::testing::tests_field_layout,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_svg_export",
      "svg: draw lists and field panels as documents",
      djinterp::testing::tests_svg_export,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ },
    { "tests_scene_projection",
      "scene: projected through the render3d camera, and picked back",
      djinterp::testing::tests_scene_projection,
      0,
      NULL,
      NULL,
      __FILE__,
      __LINE__ }
};

// BLOCKS
//   constant: the suite's one block.
const struct dj_test_block_spec BLOCKS[] =
{
    { "ui",
      "djinterp::ui without a window: colours, sources, fields, SVG, scenes",
      TESTS,
      sizeof(TESTS) / sizeof(TESTS[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

}  // namespace

// dj_tests_ui_module
//   constant: the suite, as a module of DTest's C face.
const struct dj_test_module_spec dj_tests_ui_module =
{
    "ui",
    "djinterp::ui (inc/djinterp/tools/ui)",
    BLOCKS,
    1u,
    NULL,
    NULL,
    NULL
};
