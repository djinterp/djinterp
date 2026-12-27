/*******************************************************************************
* djinterp [render]                                       render3d_tests_ink.cpp
*
* Unit tests for render3d's outlines and lines.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_ink.cpp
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
tests_ink_lines
  which parts of outlines and lines show
  Tests the following:
  - an outline shows near the edge, not where it faces the viewer or away
  - it has its drawable's shape, its own colour, and no light
  - a line for one side is out on the other and rises smoothly between
  - two layers over each other are as strong as one line
*/
bool
tests_ink_lines()
{
    const auto floor = r3::make_drawable(floor_mesh(1.0));
    const auto line  = r3::make_outline(floor,
                                        0.02,
                                        vec3(0.1,
                                             0.0,
                                             0.0));

    // at the edge, and facing
    D_TEST_EXPECT(r3::is_outline(0.0));
    D_TEST_EXPECT(!r3::is_outline(0.9));
    D_TEST_EXPECT(!r3::is_outline(-0.9));

    D_TEST_EXPECT(line.m_positions == floor.m_positions);
    D_TEST_EXPECT(near(line.m_shell,
                       0.02));
    D_TEST_EXPECT(near(line.m_surface.m_lit,
                       0.0));
    D_TEST_EXPECT(near_vec(line.m_surface.m_color,
                           vec3(0.1,
                                0.0,
                                0.0)));

    // one side, the middle, the other side
    D_TEST_EXPECT(near(r3::facing_opacity(-0.5,
                                          0.0,
                                          0.2),
                       0.0));
    D_TEST_EXPECT(near(r3::facing_opacity(0.1,
                                          0.0,
                                          0.2),
                       0.5));
    D_TEST_EXPECT(near(r3::facing_opacity(0.7,
                                          0.0,
                                          0.2),
                       1.0));

    // from the right as from the left
    D_TEST_EXPECT(near(r3::facing_opacity(-0.1,
                                          0.0,
                                          -0.2),
                       0.5));

    // two layers of 0.55 and 0.45
    const double one   = 1.0 - r3::facing_opacity(0.08,
                                                  0.0,
                                                  0.2,
                                                  0.55);
    const double other = 1.0 - r3::facing_opacity(0.08,
                                                  0.0,
                                                  0.2,
                                                  0.45);

    D_TEST_EXPECT(near(1.0 - one * other,
                       r3::facing_opacity(0.08,
                                          0.0,
                                          0.2)));

    return true;
}

}  // namespace testing
}  // namespace djinterp
