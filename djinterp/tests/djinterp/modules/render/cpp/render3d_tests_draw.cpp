/*******************************************************************************
* djinterp [render]                                      render3d_tests_draw.cpp
*
* Unit tests for render3d's renderer: what a picture of a scene shows.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_draw.cpp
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

// red_at
//   the red of a pixel of a picture 60 wide.
unsigned int
red_at(
    const r3::DImage& _picture,
    std::size_t       _x,
    std::size_t       _y
)
{
    return _picture.m_pixels[(_y * 60u + _x) * 4u];
}

// pixel
//   a pixel of it as one number: red, green, blue, opacity.
unsigned long
pixel(
    const r3::DImage& _picture,
    std::size_t       _x,
    std::size_t       _y
)
{
    unsigned long result = 0;

    for (std::size_t i = 0; i < 4; ++i)
    {
        result = result * 256u + _picture.m_pixels[(_y * 60u + _x) * 4u + i];
    }

    return result;
}

// plain
//   a surface shown as it is: one colour, no light.
r3::DSurface<double>
plain(
    const vec3& _color
)
{
    r3::DSurface<double> result;

    result.m_color = _color;
    result.m_lit   = 0.0;

    return result;
}

// card
//   a square that faces the viewer, 2 _half wide, at _x and a depth.
drawable
card(
    double                      _half,
    double                      _x,
    double                      _depth,
    const r3::DSurface<double>& _surface
)
{
    r3::mesh<double> square;

    square.m_positions = { vec3(_x - _half,
                                -_half,
                                _depth),
                           vec3(_x + _half,
                                -_half,
                                _depth),
                           vec3(_x + _half,
                                _half,
                                _depth),
                           vec3(_x - _half,
                                _half,
                                _depth) };
    square.m_indices   = { 0u, 1u, 2u, 0u, 2u, 3u };

    auto result = r3::make_drawable(square,
                                    _surface);

    result.m_uvs = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f };

    return result;
}

// front
//   a camera straight in front, that sees 3 up and 3 across.
r3::DOrthoCamera<double>
front()
{
    r3::DOrthoCamera<double> camera;

    camera.m_pitch  = 0.0;
    camera.m_height = 3.0;

    return camera;
}

}  // anonymous namespace

/*
tests_draw_surface
  one surface in a picture
  Tests the following:
  - it shows its colour where it is, and nothing around it
  - its texture lies on it the right way up, its tints colour its corners
  - a picture without pixels, and one of nothing, are no error
*/
bool
tests_draw_surface()
{
    const auto  camera = front();
    const auto  rig    = studio();
    const vec3  red(1.0,
                    0.0,
                    0.0);
    r3::DImage  map    = r3::make_image(1,
                                        2);

    // a map with a green row over a blue one
    map.m_pixels = { 0u, 255u, 0u, 255u, 0u, 0u, 255u, 255u };

    auto picture = r3::draw(scene{ card(1.0,
                                        0.0,
                                        0.0,
                                        plain(red)) },
                            camera,
                            60,
                            60,
                            rig);

    D_TEST_REQUIRE(picture.m_pixels.size() == 14400u);
    D_TEST_EXPECT(pixel(picture,
                        30,
                        30) == 0xFF0000FFul);
    D_TEST_EXPECT(pixel(picture,
                        10,
                        10) == 0xFF0000FFul);
    D_TEST_EXPECT(pixel(picture,
                        9,
                        10) == 0ul);
    D_TEST_EXPECT(pixel(picture,
                        30,
                        51) == 0ul);

    // textured
    auto textured = card(1.0,
                         0.0,
                         0.0,
                         plain(vec3(1.0,
                                    1.0,
                                    1.0)));

    textured.m_surface.m_map = &map;
    picture                  = r3::draw(scene{ textured },
                                        camera,
                                        60,
                                        60,
                                        rig);

    D_TEST_EXPECT(pixel(picture,
                        30,
                        20) == 0x00FF00FFul);
    D_TEST_EXPECT(pixel(picture,
                        30,
                        40) == 0x0000FFFFul);

    // tinted: the left side black
    auto tinted = card(1.0,
                       0.0,
                       0.0,
                       plain(red));

    tinted.m_tints.assign(16,
                          static_cast<re_std::uint8_t>(255));
    tinted.m_tints[0]  = 0u;
    tinted.m_tints[12] = 0u;
    picture            = r3::draw(scene{ tinted },
                                  camera,
                                  60,
                                  60,
                                  rig);

    D_TEST_EXPECT(pixel(picture,
                        49,
                        30) > pixel(picture,
                                    30,
                                    30));
    D_TEST_EXPECT(pixel(picture,
                        30,
                        30) > pixel(picture,
                                    10,
                                    30));

    // nothing to draw, and nowhere
    D_TEST_EXPECT(r3::draw(scene(),
                           camera,
                           60,
                           60,
                           rig).m_pixels == r3::make_image(60,
                                                           60).m_pixels);
    D_TEST_EXPECT(r3::draw(scene{ tinted },
                           camera,
                           0,
                           60,
                           rig).m_pixels.empty());

    return true;
}

/*
tests_draw_order
  what is in front is seen, whichever is drawn first and by either camera
  Tests the following:
  - a near card over a far one, listed before it and after it
  - the same through a camera with perspective
  - a card behind such a camera is not drawn
*/
bool
tests_draw_order()
{
    const auto         rig   = studio();
    const auto         flat  = front();
    const auto         nearer  = card(0.5,
                                      0.0,
                                      0.5,
                                      plain(vec3(1.0,
                                                 0.0,
                                                 0.0)));
    const auto         farther = card(1.0,
                                      0.0,
                                      -0.5,
                                      plain(vec3(0.0,
                                                 0.0,
                                                 1.0)));
    r3::camera<double> deep;

    deep.m_pitch    = 0.0;
    deep.m_distance = 6.0;
    deep.m_fov_y    = 0.5;

    const auto one   = r3::draw(scene{ nearer, farther },
                                flat,
                                60,
                                60,
                                rig);
    const auto other = r3::draw(scene{ farther, nearer },
                                flat,
                                60,
                                60,
                                rig);
    const auto third = r3::draw(scene{ farther, nearer },
                                deep,
                                60,
                                60,
                                rig);

    // the near one in the middle, the far one around it
    D_TEST_EXPECT(pixel(one,
                        30,
                        30) == 0xFF0000FFul);
    D_TEST_EXPECT(pixel(one,
                        14,
                        30) == 0x0000FFFFul);
    D_TEST_EXPECT(one.m_pixels == other.m_pixels);

    // in perspective
    D_TEST_EXPECT(pixel(third,
                        30,
                        30) == 0xFF0000FFul);
    D_TEST_EXPECT(pixel(third,
                        14,
                        30) == 0x0000FFFFul);

    // behind the viewer
    const auto behind = card(1.0,
                             0.0,
                             9.0,
                             plain(vec3(1.0,
                                        0.0,
                                        0.0)));

    D_TEST_EXPECT(pixel(r3::draw(scene{ behind },
                                 deep,
                                 60,
                                 60,
                                 rig),
                        30,
                        30) == 0ul);

    return true;
}

/*
tests_draw_light
  the light in a picture
  Tests the following:
  - a card facing the viewer has the light the rig gives that side
  - what its bake says it does not see darkens it
  - a smooth surface shows more than a matte one where a lamp's mirror lies
  - a card in another's shadow is darker than without it
*/
bool
tests_draw_light()
{
    const auto  camera = front();
    const vec3  facing(0.0,
                       0.0,
                       1.0);
    const auto  rig    = r3::balanced(studio(),
                                      facing,
                                      0.5);
    auto        white  = card(1.0,
                              0.0,
                              0.0,
                              r3::DSurface<double>());
    const auto  bright = r3::draw(scene{ white },
                                  camera,
                                  60,
                                  60,
                                  rig);
    const auto  half   = r3::encode_byte(0.5);

    // half the light, on each channel
    D_TEST_EXPECT(red_at(bright,
                         30,
                         30) == half);
    D_TEST_EXPECT((pixel(bright,
                         30,
                         30) >> 8) == half * 0x010101ul);

    // it sees none
    white.m_seen.assign(16,
                        static_cast<re_std::uint8_t>(0));

    D_TEST_EXPECT(pixel(r3::draw(scene{ white },
                                 camera,
                                 60,
                                 60,
                                 rig),
                        30,
                        30) == 0x000000FFul);

    // a ball that shines
    auto smooth = r3::make_drawable(ball_mesh(1.0,
                                              24));

    smooth.m_surface.m_specular  = 0.04;
    smooth.m_surface.m_roughness = 0.2;

    r3::DDrawOptions<double> options;
    const auto               shiny = r3::draw(scene{ smooth },
                                              camera,
                                              60,
                                              60,
                                              rig);

    options.m_gloss = false;

    const auto  matte    = r3::draw(scene{ smooth },
                                    camera,
                                    60,
                                    60,
                                    rig,
                                    {},
                                    options);
    std::size_t brighter = 0;

    for (std::size_t i = 0; i < shiny.m_pixels.size(); i += 4u)
    {
        brighter += (shiny.m_pixels[i] > matte.m_pixels[i] + 20) ? 1u : 0u;
    }

    // a spot, not the whole ball
    D_TEST_EXPECT(brighter > 5u);
    D_TEST_EXPECT(brighter < 400u);

    // a card before another's left side, where the key lamp is
    const auto  any    = r3::DSurface<double>();
    const scene both   = { card(1.0,
                                0.0,
                                0.0,
                                any),
                           card(1.0,
                                -1.0,
                                1.0,
                                any) };
    const auto  light  = r3::draw(both,
                                  camera,
                                  60,
                                  60,
                                  rig);
    const auto  shade  = r3::draw(both,
                                  camera,
                                  60,
                                  60,
                                  rig,
                                  r3::make_shadow_maps(both,
                                                       rig));

    // the lamp is up as well: the shadow falls down
    D_TEST_EXPECT(red_at(shade,
                         38,
                         40) < red_at(light,
                                      38,
                                      40));
    D_TEST_EXPECT(red_at(shade,
                         38,
                         18) == red_at(light,
                                       38,
                                       18));

    return true;
}

/*
tests_draw_ink
  what is drawn over the rest and around it
  Tests the following:
  - an overlay lies over what is behind it by its opacity, once a pixel
  - over nothing it is as see-through as it says
  - one behind a card is hidden
  - an outline goes round a ball, outside it, and leaves its face alone
*/
bool
tests_draw_ink()
{
    const auto camera = front();
    const auto rig    = studio();
    const auto below  = card(0.5,
                             0.0,
                             0.0,
                             plain(vec3(1.0,
                                        1.0,
                                        1.0)));
    auto       veil   = card(1.0,
                             0.0,
                             0.1,
                             plain(vec3(0.0,
                                        0.0,
                                        0.0)));

    veil.m_surface.m_overlay = true;
    veil.m_surface.m_opacity = 0.4;

    // its triangles twice: each pixel is still laid once
    veil.m_indices.insert(veil.m_indices.end(),
                          { 0u, 1u, 2u, 0u, 2u, 3u });

    const auto over = r3::draw(scene{ veil, below },
                               camera,
                               60,
                               60,
                               rig);

    D_TEST_EXPECT(pixel(over,
                        30,
                        30) == 0x999999FFul);
    D_TEST_EXPECT(pixel(over,
                        12,
                        30) == 0x00000066ul);

    // behind
    for (std::size_t i = 0; i < 4; ++i)
    {
        veil.m_positions[i * 3u + 2u] = -0.1f;
    }

    D_TEST_EXPECT(pixel(r3::draw(scene{ veil, below },
                                 camera,
                                 60,
                                 60,
                                 rig),
                        30,
                        30) == 0xFFFFFFFFul);

    // a white ball, 20 pixels from its middle to its edge, and a line of 2
    auto       ball = r3::make_drawable(ball_mesh(1.0,
                                                  32),
                                        plain(vec3(1.0,
                                                   1.0,
                                                   1.0)));
    const auto line = r3::make_outline(ball,
                                       0.1);
    const auto both = r3::draw(scene{ ball, line },
                               camera,
                               60,
                               60,
                               rig);

    D_TEST_EXPECT(pixel(both,
                        30,
                        30) == 0xFFFFFFFFul);
    D_TEST_EXPECT(pixel(both,
                        47,
                        30) == 0xFFFFFFFFul);
    D_TEST_EXPECT(pixel(both,
                        50,
                        30) == 0x000000FFul);
    D_TEST_EXPECT(pixel(both,
                        53,
                        30) == 0ul);

    return true;
}

}  // namespace testing
}  // namespace djinterp
