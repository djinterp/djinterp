/*******************************************************************************
* djinterp [render]                             render3d_tests_triangle_tree.cpp
*
* Unit tests for render3d's triangle tree: what a ray meets.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_triangle_tree.cpp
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

// tried
//   how far a ray goes before it meets a triangle, each triangle tried on its
// own: a tree of one is that triangle's test and nothing more. Infinity where
// it meets none.
double
tried(
    const drawable& _from,
    const vec3&     _start,
    const vec3&     _along
)
{
    double result = std::numeric_limits<double>::infinity();

    for (std::size_t i = 0; i < _from.triangle_count(); ++i)
    {
        const std::vector<re_std::uint32_t> corners =
        {
            _from.m_indices[i * 3u],
            _from.m_indices[i * 3u + 1u],
            _from.m_indices[i * 3u + 2u]
        };
        const r3::DTriangleTree<double> one(_from.m_positions,
                                            corners);
        const double at = one.nearest(_start,
                                      _along).m_distance;

        result = (at < result) ? at : result;
    }

    return result;
}

}  // anonymous namespace

/*
tests_triangle_tree_hits
  a ray meets in the tree what it meets among the triangles
  Tests the following:
  - the distance is the same as with each triangle tried, bit by bit
  - so it is for rays along the axes, which run along boxes' sides
  - no ray from inside slips out through a corner or between two triangles
  - the triangle's side is told; nearer than the least does not count
  - a tree of nothing is met by nothing
*/
bool
tests_triangle_tree_hits()
{
    const auto                      ball = r3::make_drawable(ball_mesh(1.0,
                                                                       8));
    const r3::DTriangleTree<double> tree(ball.m_positions,
                                         ball.m_indices);
    bool                            same = true;

    for (int i = 0; i < 125; ++i)
    {
        const vec3   start(0.25 * (i % 5 - 2),
                           0.25 * (i / 5 % 5 - 2),
                           2.0);
        const double tilt = 0.125 * (i / 25);
        const vec3   along(tilt,
                           -tilt,
                           -1.0);
        const double away = tree.nearest(start,
                                         along).m_distance;

        same = ( (same)                     &&
                 (!(away != tried(ball,
                                  start,
                                  along)))  &&
                 (tree.blocked(start,
                               along) == std::isfinite(away)) );
    }

    // as each triangle tried
    D_TEST_EXPECT(same);

    // through each corner and the middle of each edge, from a place inside
    const vec3 inside(0.125,
                      -0.25,
                      0.0625);
    bool       closed = true;

    for (std::size_t i = 0; i < ball.m_indices.size(); ++i)
    {
        const std::size_t next = i - i % 3u + (i + 1u) % 3u;
        const vec3 a = r3::vertex_of<double>(ball.m_positions,
                                             ball.m_indices[i]);
        const vec3 b = r3::vertex_of<double>(ball.m_positions,
                                             ball.m_indices[next]);

        closed = ( (closed)                    &&
                   (tree.blocked(inside,
                                 a - inside))  &&
                   (tree.blocked(inside,
                                 (a + b) * 0.5 - inside)) );
    }

    D_TEST_EXPECT(closed);

    // from outside its front, from inside its back
    const vec3 down(0.0,
                    0.0,
                    -1.0);
    const auto outer = tree.nearest(vec3(0.1,
                                         0.1,
                                         2.0),
                                    down);
    const auto inner = tree.nearest(vec3(0.1,
                                         0.1,
                                         0.0),
                                    down);
    const auto past  = tree.nearest(vec3(0.1,
                                         0.1,
                                         2.0),
                                    down,
                                    1.5);

    D_TEST_EXPECT(!outer.m_behind);
    D_TEST_EXPECT(inner.m_behind);

    // the near side left out, the far one is met
    D_TEST_EXPECT(near(past.m_distance,
                       inner.m_distance + 2.0,
                       1e-9));

    // nothing
    D_TEST_EXPECT(!r3::DTriangleTree<double>().blocked(vec3(0.0,
                                                            0.0,
                                                            2.0),
                                                       down));
    D_TEST_EXPECT(near(r3::DTriangleTree<double>().size(),
                       0.0));

    return true;
}

}  // namespace testing
}  // namespace djinterp
