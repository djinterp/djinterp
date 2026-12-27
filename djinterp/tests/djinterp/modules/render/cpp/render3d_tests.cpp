/*******************************************************************************
* djinterp [render]                                           render3d_tests.cpp
*
* The render3d suite as a module of DTest's C face: its tests, in the order they
* run, in one block.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace
{

// TESTS
//   constant: the suite's tests, in the order they run.
const struct dj_test_case_spec TESTS[] =
{
    { "tests_quaternion_rotation",
      "quaternion: turns a vector, and undoes the turn",
      djinterp::testing::tests_quaternion_rotation,
      0u },
    { "tests_quaternion_slerp",
      "quaternion: between two turns, the short way",
      djinterp::testing::tests_quaternion_slerp,
      0u },
    { "tests_camera_frame",
      "camera: a framed box is in view, snugly",
      djinterp::testing::tests_camera_frame,
      0u },
    { "tests_camera_frame_degenerate",
      "camera: empty, flat and narrow framings",
      djinterp::testing::tests_camera_frame_degenerate,
      0u },
    { "tests_box_topology",
      "box: the tables' corners, edges and faces",
      djinterp::testing::tests_box_topology,
      0u },
    { "tests_box_projection",
      "box: projected, its nearest and farthest corners",
      djinterp::testing::tests_box_projection,
      0u }
};

// BLOCKS
//   constant: the suite's one block.
const struct dj_test_block_spec BLOCKS[] =
{
    { "render3d",
      "djinterp::render3d: cameras, boxes and the quaternion",
      TESTS,
      sizeof(TESTS) / sizeof(TESTS[0]),
      NULL,
      NULL,
      NULL,
      NULL }
};

}  // namespace

// d_tests_render3d_module
//   constant: the suite, as a module of DTest's C face.
const struct dj_test_module_spec d_tests_render3d_module =
{
    "render3d",
    "djinterp::render3d (inc/djinterp/modules/render/cpp)",
    BLOCKS,
    1u,
    NULL,
    NULL
};
