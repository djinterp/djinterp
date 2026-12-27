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
      0u },
    { "tests_ortho_camera_frame",
      "ortho camera: a framed box fills the view",
      djinterp::testing::tests_ortho_camera_frame,
      0u },
    { "tests_ortho_camera_projection",
      "ortho camera: project, the matrices and pick_ray agree",
      djinterp::testing::tests_ortho_camera_projection,
      0u },
    { "tests_ortho_camera_gestures",
      "ortho camera: what a hand holds stays under it",
      djinterp::testing::tests_ortho_camera_gestures,
      0u },
    { "tests_ortho_camera_limits",
      "ortho camera: pitch, zoom and hold stop",
      djinterp::testing::tests_ortho_camera_limits,
      0u },
    { "tests_image_codes",
      "image: each byte comes back through light",
      djinterp::testing::tests_image_codes,
      0u },
    { "tests_image_shrunk",
      "image: a block of pixels becomes its average",
      djinterp::testing::tests_image_shrunk,
      0u },
    { "tests_image_texel",
      "image: a texture repeats",
      djinterp::testing::tests_image_texel,
      0u },
    { "tests_image_tinted",
      "image: a colour multiplies light, not bytes",
      djinterp::testing::tests_image_tinted,
      0u },
    { "tests_raster_triangle",
      "raster: two triangles cover a square",
      djinterp::testing::tests_raster_triangle,
      0u },
    { "tests_raster_coverage",
      "raster: the nearest is kept",
      djinterp::testing::tests_raster_coverage,
      0u },
    { "tests_drawable_buffers",
      "drawable: a mesh as buffers, and its bounds",
      djinterp::testing::tests_drawable_buffers,
      0u },
    { "tests_light_lamp",
      "light: a disc lamp's rise and set",
      djinterp::testing::tests_light_lamp,
      0u },
    { "tests_light_room",
      "light: a room of one brightness",
      djinterp::testing::tests_light_room,
      0u },
    { "tests_light_rig",
      "light: a rig's points, and its balance",
      djinterp::testing::tests_light_rig,
      0u },
    { "tests_light_gloss",
      "light: matte, smooth and metal surfaces",
      djinterp::testing::tests_light_gloss,
      0u },
    { "tests_shadow_plate",
      "shadow: under a plate, beside it and on it",
      djinterp::testing::tests_shadow_plate,
      0u },
    { "tests_pose_joints",
      "pose: joints in any order",
      djinterp::testing::tests_pose_joints,
      0u },
    { "tests_pose_skin",
      "pose: vertices carried, shape keys first",
      djinterp::testing::tests_pose_skin,
      0u },
    { "tests_triangle_tree_hits",
      "triangle tree: hits as each triangle tried",
      djinterp::testing::tests_triangle_tree_hits,
      0u },
    { "tests_bake_places",
      "bake: open ground, a box, and a crease",
      djinterp::testing::tests_bake_places,
      0u },
    { "tests_ink_lines",
      "ink: an outline's edge, and a line's one side",
      djinterp::testing::tests_ink_lines,
      0u },
    { "tests_draw_surface",
      "draw: colour, texture, and nothing around",
      djinterp::testing::tests_draw_surface,
      0u },
    { "tests_draw_order",
      "draw: the nearer over the farther, by both cameras",
      djinterp::testing::tests_draw_order,
      0u },
    { "tests_draw_light",
      "draw: light, shine and shadow",
      djinterp::testing::tests_draw_light,
      0u },
    { "tests_draw_ink",
      "draw: overlays by their opacity, and outlines",
      djinterp::testing::tests_draw_ink,
      0u },
    { "tests_obj_numbers",
      "obj: numbers digit by digit",
      djinterp::testing::tests_obj_numbers,
      0u },
    { "tests_obj_scene",
      "obj: two drawables, one object, no outline",
      djinterp::testing::tests_obj_scene,
      0u },
    { "tests_obj_tints",
      "obj: a material for each step of tint",
      djinterp::testing::tests_obj_tints,
      0u }
};

// BLOCKS
//   constant: the suite's one block.
const struct dj_test_block_spec BLOCKS[] =
{
    { "render3d",
      "djinterp::render3d: cameras, light, rays, poses and pictures",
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
