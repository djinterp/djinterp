/*******************************************************************************
* djinterp [render]                                     render3d_tests_light.cpp
*
* Unit tests for render3d's light: lamps, the room, a rig, and how a surface
* shines.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_light.cpp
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

// sky
//   a room bright in its upper half and dark in its lower.
vec3
sky(
    const vec3& _direction
)
{
    const double light = (_direction[1] > 0.0) ? 1.0 : 0.0;

    return vec3(light,
                light,
                light);
}

}  // anonymous namespace

/*
tests_light_lamp
  a disc lamp's light on a surface, from facing it to turned away
  Tests the following:
  - in full view it is the cosine of the angle to it
  - at its rise and set the light goes on without a step
  - behind the surface it is none
  - its directions are unit length and lie on the disc
*/
bool
tests_light_lamp()
{
    const r3::DLamp<double> lamp(vec3(0.0,
                                      3.0,
                                      0.0),
                                 vec3(1.0,
                                      0.5,
                                      0.25),
                                 0.3);
    const double            spread = std::sin(0.3);

    // where it lies is kept as a unit direction
    D_TEST_EXPECT(near_vec(lamp.m_toward,
                           vec3(0.0,
                                1.0,
                                0.0)));

    // facing it, and turned by an angle
    D_TEST_EXPECT(near(r3::lamp_reach(lamp,
                                      vec3(0.0,
                                           1.0,
                                           0.0)),
                       1.0));
    D_TEST_EXPECT(near(r3::lamp_reach(lamp,
                                      vec3(0.6,
                                           0.8,
                                           0.0)),
                       0.8));

    // no step where it begins to set, and none where it has
    D_TEST_EXPECT(near(r3::disc_reach(spread,
                                      spread),
                       spread));
    D_TEST_EXPECT(near(r3::disc_reach(-spread,
                                      spread),
                       0.0));
    D_TEST_EXPECT(near(r3::disc_reach(0.0,
                                      spread),
                       spread / 4.0));

    // turned away
    D_TEST_EXPECT(near(r3::lamp_reach(lamp,
                                      vec3(0.0,
                                           -1.0,
                                           0.0)),
                       0.0));

    const auto points = r3::lamp_directions(lamp,
                                            12);

    D_TEST_EXPECT(points.size() == 12u);

    // each on the disc
    for (const vec3& each : points)
    {
        D_TEST_EXPECT(near(la::norm(each),
                           1.0));
        D_TEST_EXPECT(each[1] >= std::cos(0.3));
    }

    return true;
}

/*
tests_light_room
  a room's light, from its nine terms
  Tests the following:
  - a room of one brightness lights every side by it, and glows with it
  - a bright sky over a dark floor: 1 up, 0.5 to the side, 0 down
  - no room is no light
*/
bool
tests_light_room()
{
    const auto even = r3::room_from<double>([](const vec3&)
    {
        return vec3(0.5,
                    0.25,
                    0.125);
    });
    const auto half = r3::room_from<double>(sky,
                                            4096);
    const vec3 side(0.36,
                    0.48,
                    0.8);

    // one brightness
    D_TEST_EXPECT(near_vec(r3::room_light(even,
                                          side),
                           vec3(0.5,
                                0.25,
                                0.125),
                           1e-3));
    D_TEST_EXPECT(near_vec(r3::room_glow(even,
                                         side),
                           vec3(0.5,
                                0.25,
                                0.125),
                           1e-3));

    // a sky
    D_TEST_EXPECT(near(r3::room_light(half,
                                      vec3(0.0,
                                           1.0,
                                           0.0))[0],
                       1.0,
                       1e-3));
    D_TEST_EXPECT(near(r3::room_light(half,
                                      vec3(1.0,
                                           0.0,
                                           0.0))[1],
                       0.5,
                       1e-3));
    D_TEST_EXPECT(near(r3::room_light(half,
                                      vec3(0.0,
                                           -1.0,
                                           0.0))[2],
                       0.0,
                       1e-3));

    // none
    D_TEST_EXPECT(near_vec(r3::room_light(r3::DRoom<double>(),
                                          side),
                           vec3(0.0,
                                0.0,
                                0.0)));

    return true;
}

/*
tests_light_rig
  a rig's points and its balance
  Tests the following:
  - it has as many points of its key lamp as asked for
  - its gain makes up for what they lose by pointing apart
  - what the bake found, and shadow, weaken the light they belong to
  - balanced, white facing one way is lit by exactly the level
*/
bool
tests_light_rig()
{
    const auto rig = studio();
    const vec3 front(0.0,
                     0.0,
                     1.0);
    const auto open = r3::DSeen<double>();
    vec3       sum;

    D_TEST_EXPECT(rig.m_points.size() == 8u);

    for (const vec3& each : rig.m_points)
    {
        sum = sum + each;
    }

    // the points together, against their number
    D_TEST_EXPECT(near(la::norm(sum) * rig.m_gain,
                       8.0));

    // the key lamp alone is what its shadow takes
    const vec3 lit    = r3::surface_light(rig,
                                          front,
                                          open);
    const vec3 shaded = r3::surface_light(rig,
                                          front,
                                          open,
                                          0.0);
    const vec3 key    = rig.m_key.m_color * r3::lamp_reach(rig.m_key,
                                                           front);

    D_TEST_EXPECT(near_vec(lit - shaded,
                           key));

    // nothing seen is nothing lit
    r3::DSeen<double> closed;

    closed.m_all = 0.0;

    D_TEST_EXPECT(near_vec(r3::surface_light(rig,
                                             front,
                                             closed),
                           vec3(0.0,
                                0.0,
                                0.0)));

    // white, lit by 0.9
    const auto level = r3::balanced(rig,
                                    front,
                                    0.9);

    D_TEST_EXPECT(near_vec(r3::surface_light(level,
                                             front,
                                             open),
                           vec3(0.9,
                                0.9,
                                0.9)));

    return true;
}

/*
tests_light_gloss
  how a surface shines
  Tests the following:
  - without a mirror's share a surface is matte
  - a metal has no matte part and shines in its own colour
  - in a mirror a lamp is as bright as its disc, and beside it dark
  - the rougher, the wider and the dimmer
*/
bool
tests_light_gloss()
{
    const vec3 red(0.8,
                   0.1,
                   0.1);
    const auto matte = r3::surface_gloss(0.5,
                                         0.0,
                                         0.0,
                                         red,
                                         1.0);
    const auto metal = r3::surface_gloss(0.3,
                                         0.5,
                                         1.0,
                                         red,
                                         1.0);

    // matte
    D_TEST_EXPECT(near(matte.m_matte,
                       1.0));
    D_TEST_EXPECT(near_vec(matte.m_shine,
                           vec3(0.0,
                                0.0,
                                0.0)));

    // metal
    D_TEST_EXPECT(near(metal.m_matte,
                       0.0));
    D_TEST_EXPECT(metal.m_shine[0] > 4.0 * metal.m_shine[1]);

    // a mirror, near enough: the lamp gives its colour over its disc's area
    const r3::DLamp<double> lamp(vec3(0.0,
                                      1.0,
                                      0.0),
                                 vec3(1.0,
                                      1.0,
                                      1.0),
                                 0.3);
    const vec3              up(0.0,
                               1.0,
                               0.0);
    const vec3              beside(std::sin(0.6),
                                   std::cos(0.6),
                                   0.0);
    const double            disc   = 1.0 / (std::sin(0.3) * std::sin(0.3));
    const double            sharp  = r3::lamp_shine(lamp,
                                                    up,
                                                    1e-4)[0];
    const double            blurry = r3::lamp_shine(lamp,
                                                    up,
                                                    0.4)[0];

    D_TEST_EXPECT(near(sharp,
                       disc,
                       disc * 1e-3));
    D_TEST_EXPECT(near(r3::lamp_shine(lamp,
                                      beside,
                                      1e-4)[0],
                       0.0,
                       disc * 1e-3));

    // the rougher
    D_TEST_EXPECT(blurry < sharp);
    D_TEST_EXPECT(r3::lamp_shine(lamp,
                                 beside,
                                 0.4)[0] > 0.0);

    return true;
}

}  // namespace testing
}  // namespace djinterp
