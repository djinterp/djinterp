/*******************************************************************************
* djinterp [render]                                    render3d_tests_shadow.cpp
*
* Unit tests for render3d's shadow maps.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_shadow.cpp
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
tests_shadow_plate
  a plate over a floor, and what it leaves of a lamp overhead
  Tests the following:
  - under it the floor is dark, beside it lit
  - it does not shade itself, nor does the floor
  - at its edge the shadow is soft
  - an outline and an overlay throw no shadow
  - without a map everything is open
*/
bool
tests_shadow_plate()
{
    scene      shown = { r3::make_drawable(floor_mesh(2.0)),
                         r3::make_drawable(floor_mesh(0.5)) };
    const vec3 up(0.0,
                  1.0,
                  0.0);
    const vec3 under(0.0,
                     0.0,
                     0.0);

    // the plate, one over the floor
    for (std::size_t i = 0; i < 4; ++i)
    {
        shown[1].m_positions[i * 3u + 1u] = 1.0f;
    }

    const auto map = r3::make_shadow_map(shown,
                                         up);

    // under it, and beside it
    D_TEST_EXPECT(near(map.open(under),
                       0.0));
    D_TEST_EXPECT(near(map.open(vec3(1.5,
                                     0.0,
                                     0.0)),
                       1.0));

    // on top
    D_TEST_EXPECT(near(map.open(vec3(0.0,
                                     1.0,
                                     0.0)),
                       1.0));

    // at the edge
    const double edge = map.open(vec3(0.5,
                                      0.0,
                                      0.0));

    D_TEST_EXPECT(edge > 0.0);
    D_TEST_EXPECT(edge < 1.0);

    // no map, one, and two
    std::vector<r3::DShadowMap<double> > maps;

    D_TEST_EXPECT(near(r3::lamp_open(maps,
                                     under),
                       1.0));

    maps.push_back(map);
    D_TEST_EXPECT(near(r3::lamp_open(maps,
                                     under),
                       0.0));

    // the second sees no shadow at all
    maps.push_back(r3::make_shadow_map(scene(),
                                       up));
    D_TEST_EXPECT(near(r3::lamp_open(maps,
                                     under),
                       0.5));

    // as an outline
    shown[1].m_shell = 0.01;

    D_TEST_EXPECT(near(r3::make_shadow_map(shown,
                                           up).open(under),
                       1.0));

    // as an overlay
    shown[1].m_shell             = 0.0;
    shown[1].m_surface.m_overlay = true;

    D_TEST_EXPECT(near(r3::make_shadow_map(shown,
                                           up).open(under),
                       1.0));

    return true;
}

}  // namespace testing
}  // namespace djinterp
