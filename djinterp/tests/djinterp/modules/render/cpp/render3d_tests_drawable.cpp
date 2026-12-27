/*******************************************************************************
* djinterp [render]                                  render3d_tests_drawable.cpp
*
* Unit tests for render3d's drawables: a mesh as flat buffers, and a scene's
* box.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_drawable.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

/*
tests_drawable_buffers
  a drawable has its mesh's vertices, and normals where the mesh has none
  Tests the following:
  - positions and indices as the mesh's, three floats a vertex
  - normals are worked out where the mesh has none
  - a scene's box holds its drawables and leaves outlines out
*/
bool
tests_drawable_buffers()
{
    scene shown = { r3::make_drawable(floor_mesh(2.0)) };

    // a square's four corners and two triangles
    D_TEST_EXPECT(shown[0].vertex_count() == 4u);
    D_TEST_EXPECT(shown[0].triangle_count() == 2u);

    // its third corner
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown[0].m_positions,
                                                 2),
                           vec3(2.0,
                                0.0,
                                2.0)));

    // a normal the mesh did not have
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown[0].m_normals,
                                                 0),
                           vec3(0.0,
                                1.0,
                                0.0)));

    shown.push_back(shown[0]);
    shown[1].m_positions[1] = 9.0f;
    shown[1].m_shell        = 0.1;

    const auto box = r3::bounds_of(shown);

    // the box holds the square
    D_TEST_EXPECT(near(box.m_min[0],
                       -2.0));
    D_TEST_EXPECT(near(box.m_max[2],
                       2.0));

    // an outline is left out
    D_TEST_EXPECT(near(box.m_max[1],
                       0.0));

    // a scene of nothing has no box
    D_TEST_EXPECT(r3::bounds_of(scene()).is_empty());

    return true;
}

}  // namespace testing
}  // namespace djinterp
