/*******************************************************************************
* djinterp [render]                                       render3d_tests_obj.cpp
*
* Unit tests for render3d's OBJ files.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_obj.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

namespace
{

// triangle
//   helper: a drawable of one triangle a unit wide, facing the viewer.
drawable
triangle()
{
    drawable result;

    result.m_positions = { 0.0f, 0.0f, 0.0f,
                           1.0f, 0.0f, 0.0f,
                           0.0f, 1.0f, 0.0f };
    result.m_normals   = { 0.0f, 0.0f, 2.0f,
                           0.0f, 0.0f, 2.0f,
                           0.0f, 0.0f, 2.0f };
    result.m_indices   = { 0u, 1u, 2u };

    return result;
}

}  // namespace

/*
tests_obj_numbers
  a number written with a set count of digits
  Tests the following:
  - as many digits as asked for, and no point without one
  - a half goes away from 0, below it too
  - the sign stays on a number that rounds to 0
  - no number is 0, and one too large stops short of 2^53 of its last digit
*/
bool
tests_obj_numbers()
{
    D_TEST_EXPECT(r3::fixed_text(1.5,
                                 3u) == "1.500");
    D_TEST_EXPECT(r3::fixed_text(12.0,
                                 0u) == "12");

    // 1 / 256 is 0.00390625, a half at the seventh digit
    D_TEST_EXPECT(r3::fixed_text(1.0 / 256.0,
                                 7u) == "0.0039063");
    D_TEST_EXPECT(r3::fixed_text(-1.0 / 256.0,
                                 7u) == "-0.0039063");

    D_TEST_EXPECT(r3::fixed_text(-0.001,
                                 2u) == "-0.00");

    D_TEST_EXPECT(r3::fixed_text(std::nan(""),
                                 1u) == "0.0");
    D_TEST_EXPECT(r3::fixed_text(1e300,
                                 7u) == "900719925.4740991");

    return true;
}

/*
tests_obj_scene
  a scene's text
  Tests the following:
  - a comment, the material file, and the object come first
  - normals are written one unit long, and v from the bottom
  - drawables in a row with one object's name are one object
  - the numbers go on from one drawable to the next, and a face names no
    texture coordinate that is not there
  - an outline is left out
  - a material's colour is the screen's, and it is written once
*/
bool
tests_obj_scene()
{
    drawable        first  = triangle();
    drawable        second = triangle();
    r3::DObjOptions options;

    options.m_note           = "a note";
    options.m_library        = "two.mtl";
    first.m_uvs              = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.25f };
    first.m_surface.m_color  = vec3(0.5,
                                    0.0,
                                    1.0);
    second.m_surface         = first.m_surface;

    const auto line  = r3::make_outline(first,
                                        0.1);
    const auto files = r3::to_obj(scene{ first, line, second },
                                  { { "both", "paint", "" },
                                    { "ink", "ink", "" },
                                    { "both", "paint", "" } },
                                  options);

    const std::string shape = "v 0.0000000 0.0000000 0.0000000\n"
                              "vn 0.000000 0.000000 1.000000\n"
                              "v 1.0000000 0.0000000 0.0000000\n"
                              "vn 0.000000 0.000000 1.000000\n"
                              "v 0.0000000 1.0000000 0.0000000\n"
                              "vn 0.000000 0.000000 1.000000\n";

    D_TEST_EXPECT(files.m_obj == "# a note\n"
                                 "mtllib two.mtl\n"
                                 "o both\n" + shape +
                                 "vt 0.0000000 1.0000000\n"
                                 "vt 1.0000000 1.0000000\n"
                                 "vt 0.0000000 0.7500000\n"
                                 "usemtl paint\n"
                                 "f 1/1/1 2/2/2 3/3/3\n" + shape +
                                 "usemtl paint\n"
                                 "f 4//4 5//5 6//6\n");
    D_TEST_EXPECT(files.m_mtl == "newmtl paint\n"
                                 "Kd 0.735357 0.000000 1.000000\n"
                                 "illum 1\n"
                                 "\n");
    D_TEST_EXPECT(files.m_maps.empty());

    return true;
}

/*
tests_obj_tints
  tints as materials
  Tests the following:
  - faces of one step of tint share a material, named after the step
  - white keeps the material's own name
  - a tinted texture is a file of its own, and says what it is made from
  - what is not opaque says so
  - a drawable without names is numbered
*/
bool
tests_obj_tints()
{
    const r3::DImage map  = r3::make_image(1,
                                           1);
    drawable         mesh = triangle();

    // the same triangle in white and twice in half red, a byte apart
    mesh.m_indices           = { 0u, 0u, 0u, 1u, 1u, 1u, 2u, 2u, 2u };
    mesh.m_tints             = { 255u, 255u, 255u, 255u,
                                 128u, 0u,   0u,   255u,
                                 127u, 0u,   0u,   255u };
    mesh.m_uvs               = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    mesh.m_surface.m_map     = &map;
    mesh.m_surface.m_opacity = 0.25;

    const auto files = r3::to_obj(scene{ mesh });

    D_TEST_EXPECT(files.m_obj.find("mtllib scene.mtl\n"
                                   "o object_0\n") == 0u);
    D_TEST_EXPECT(files.m_obj.find("usemtl material_0\n"
                                   "f 1/1/1 1/1/1 1/1/1\n"
                                   "usemtl material_0_8_0_0\n"
                                   "f 2/2/2 2/2/2 2/2/2\n"
                                   "f 3/3/3 3/3/3 3/3/3\n") !=
                  std::string::npos);
    D_TEST_EXPECT(files.m_mtl.find("d 0.250000\n"
                                   "map_Kd map_0.png\n") !=
                  std::string::npos);
    D_TEST_EXPECT(files.m_mtl.find("d 0.250000\n"
                                   "map_Kd map_0_8_0_0.png\n") !=
                  std::string::npos);

    // one for each material, from the one texture
    if (files.m_maps.size() != 2u)
    {
        return false;
    }

    D_TEST_EXPECT(near_vec(files.m_maps[0].m_tint,
                           vec3(1.0,
                                1.0,
                                1.0)));
    D_TEST_EXPECT(files.m_maps[1].m_file == "map_0_8_0_0.png");
    D_TEST_EXPECT(files.m_maps[1].m_drawable == 0u);
    D_TEST_EXPECT(near_vec(files.m_maps[1].m_tint,
                           vec3(128.0 / 255.0,
                                0.0,
                                0.0)));

    return true;
}

}  // namespace testing
}  // namespace djinterp
