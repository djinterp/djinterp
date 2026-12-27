/*******************************************************************************
* djinterp [render]                                      render3d_tests_bake.cpp
*
* Unit tests for render3d's bake: what a place sees of the light.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_bake.cpp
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

// turned_over
//   a drawable with its other side out.
drawable
turned_over(
    const drawable& _from
)
{
    drawable result = _from;

    for (std::size_t i = 0; i < result.triangle_count(); ++i)
    {
        std::swap(result.m_indices[i * 3u + 1u],
                  result.m_indices[i * 3u + 2u]);
    }

    for (float& each : result.m_normals)
    {
        each = -each;
    }

    return result;
}

}  // anonymous namespace

/*
tests_bake_places
  what places see of a studio's light
  Tests the following:
  - open ground sees all of it
  - in a closed box a place sees nothing, or what the walls give back
  - under a ceiling a place sees less of the room than away from it
  - buried, under the back of a surface, it sees what its neighbours do
  - a crease darkens what lies in it
  - as bytes: 0, 255 and the nearest between
*/
bool
tests_bake_places()
{
    const auto rig   = studio();
    const auto floor = r3::make_drawable(floor_mesh(2.0));
    const auto links = r3::make_mesh_links(floor);

    // four corners, five edges
    D_TEST_EXPECT(links.m_same.size() == 4u);
    D_TEST_EXPECT(links.m_edges.size() == 5u);

    // open ground
    const auto open = r3::bake_seen(floor,
                                    r3::make_triangle_tree<double>({ floor }),
                                    {},
                                    rig);

    for (const double each : open)
    {
        D_TEST_EXPECT(near(each,
                           1.0));
    }

    // a small floor in the middle of a box, whose sides face in
    const auto walls = turned_over(r3::make_drawable(cube_mesh(1.0)));
    const auto box   = r3::make_triangle_tree<double>({ walls });
    const auto small = r3::make_drawable(floor_mesh(0.25));
    const auto shut  = r3::bake_seen(small,
                                     box,
                                     {},
                                     rig);

    // no way out
    D_TEST_EXPECT(near(shut[1],
                       0.0));
    D_TEST_EXPECT(near(shut[3],
                       0.0));

    // walls that give back more light than the room has
    const std::vector<float> glow(walls.triangle_count(),
                                  10.0f);

    D_TEST_EXPECT(near(r3::bake_seen(small,
                                     box,
                                     glow,
                                     rig)[3],
                       1.0));

    // a crease as wide as the box, half as dark
    r3::DBakeOptions<double> options;

    options.m_crease       = 0.5;
    options.m_crease_reach = 10.0;

    D_TEST_EXPECT(near(r3::bake_seen(small,
                                     box,
                                     {},
                                     rig,
                                     options)[0],
                       0.5));

    // a plate over the floor's first corner, its back down
    drawable plate = r3::make_drawable(floor_mesh(1.0));

    for (std::size_t i = 0; i < 4; ++i)
    {
        plate.m_positions[i * 3u]      -= 2.0f;
        plate.m_positions[i * 3u + 1u] += 0.5f;
        plate.m_positions[i * 3u + 2u] -= 2.0f;
    }

    options          = r3::DBakeOptions<double>();
    options.m_smooth = 0;

    const auto over   = r3::make_triangle_tree<double>({ floor, plate });
    const auto buried = r3::bake_seen(floor,
                                      over,
                                      {},
                                      rig,
                                      options);

    // the same plate as a ceiling
    plate = turned_over(plate);

    const auto under = r3::make_triangle_tree<double>({ floor, plate });
    const auto part  = r3::bake_seen(floor,
                                     under,
                                     {},
                                     rig,
                                     options);

    D_TEST_EXPECT(part[3] < 0.5);
    D_TEST_EXPECT(part[2u * 4u + 3u] > 0.9);
    D_TEST_EXPECT(buried[3] > 0.8);

    // as bytes
    const std::vector<double>          shares = { 0.0, 1.0, 0.5, -3.0, 2.0 };
    const std::vector<re_std::uint8_t> bytes  = { 0u, 255u, 128u, 0u, 255u };

    D_TEST_EXPECT(r3::seen_bytes(shares) == bytes);

    return true;
}

}  // namespace testing
}  // namespace djinterp
