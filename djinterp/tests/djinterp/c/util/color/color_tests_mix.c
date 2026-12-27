/*******************************************************************************
* djinterp [utility]                                           color_tests_mix.c
*
* The color suite, block "mix": colors made by how they look, from others, and
* how they stand to each other; and a color as light.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/color/color_tests_mix.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./color_tests.h"  // corresponding header

// std
#include <math.h>     // fabs
#include <stdbool.h>  // bool
// tested
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_mix
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief An opaque color, by its number.
 *
 * @param[in] _rgb  the number.
 * @return it.
 */
static
struct dj_color_rgba_u8
d_internal_tests_color_hex(
    uint32_t _rgb
)
{
    return d_color_rgba_u8_from_rgb_hex(_rgb);
}

/*
d_tests_color_mix_made
  - a number is red, green and blue, and opaque; what is above 24 bits says
    nothing
  - lightness 0 is black, and 100 white, whatever the hue
  - a color without strength is a grey, of the lightness asked for
  - colors of one lightness and strength stand out alike, whichever their hue
  - the alpha is held between 0 and 1
*/
bool
d_tests_color_mix_made(void)
{
    const struct dj_color_rgba_u8 black = d_internal_tests_color_hex(0x000000u);
    const struct dj_color_rgba_u8 white = d_internal_tests_color_hex(0xFFFFFFu);
    struct dj_color_rgba_u8       color =
        d_internal_tests_color_hex(0x12345678u);

    D_TEST_EXPECT( (color.r == 0x34u)  &&
                   (color.g == 0x56u)  &&
                   (color.b == 0x78u)  &&
                   (color.a == 255u) );
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_from_lch(0.0,
                                                                 0.0,
                                                                 77.0,
                                                                 1.0),
                                        black));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_from_lch(100.0,
                                                                 0.0,
                                                                 200.0,
                                                                 1.0),
                                        white));

    // L* 50 is #777777
    color = d_color_rgba_u8_from_lch(50.0,
                                     0.0,
                                     0.0,
                                     1.0);
    D_TEST_EXPECT( (color.r == color.g) &&
                   (color.g == color.b) );
    D_TEST_EXPECT(d_color_rgba_u8_distance(
                      color,
                      d_internal_tests_color_hex(0x777777u)) < 1.5);

    const double red = d_color_rgba_u8_contrast(d_color_rgba_u8_from_lch(68.0,
                                                                         34.0,
                                                                         20.0,
                                                                         1.0),
                                                black);

    for (double hue = 0.0; hue < 360.0; hue += 45.0)
    {
        D_TEST_EXPECT(fabs(d_color_rgba_u8_contrast(d_color_rgba_u8_from_lch(
                                                        68.0,
                                                        34.0,
                                                        hue,
                                                        1.0),
                                                    black) - red) < 0.6);
    }

    D_TEST_EXPECT(d_color_rgba_u8_from_lch(50.0,
                                           10.0,
                                           0.0,
                                           2.0).a == 255u);
    D_TEST_EXPECT(d_color_rgba_u8_from_lch(50.0,
                                           10.0,
                                           0.0,
                                           -1.0).a == 0u);
    D_TEST_EXPECT(d_color_rgba_u8_from_lch(50.0,
                                           10.0,
                                           0.0,
                                           0.5).a == 128u);

    return true;
}

/*
d_tests_color_mix_way
  - a way of 0 is the first and of 1 the second, whole
  - the way is even to the eye, and the alpha goes along
  - lighter and darker are as far as asked, and end at white and black
  - another alpha leaves the rest as it was
*/
bool
d_tests_color_mix_way(void)
{
    const struct dj_color_rgba_u8 black = d_internal_tests_color_hex(0x000000u);
    const struct dj_color_rgba_u8 white = d_internal_tests_color_hex(0xFFFFFFu);
    const struct dj_color_rgba_u8 from  = d_internal_tests_color_hex(0x1F7A6Bu);
    const struct dj_color_rgba_u8 to    = d_color_rgba_u8_make(0xC0u,
                                                               0x30u,
                                                               0x20u,
                                                               55u);

    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_mix(from,
                                                            to,
                                                            0.0),
                                        from));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_mix(from,
                                                            to,
                                                            1.0),
                                        to));
    D_TEST_EXPECT(d_color_rgba_u8_mix(from,
                                      to,
                                      0.5).a == 155u);

    const struct dj_color_rgba_u8 half = d_color_rgba_u8_mix(black,
                                                             white,
                                                             0.5);

    D_TEST_EXPECT(fabs(d_color_rgba_u8_distance(half,
                                                black) -
                       d_color_rgba_u8_distance(
                                                             half,
                                                             white)) < 1.0);
    D_TEST_EXPECT(fabs(d_color_rgba_u8_distance(
                           d_color_rgba_u8_lighten(
                               d_internal_tests_color_hex(0x303030u),
                               10.0),
                           d_internal_tests_color_hex(0x303030u)) - 10.0) <
                  0.6);
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_lighten(white,
                                                                20.0),
                                        white));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_lighten(black,
                                                                -20.0),
                                        black));
    D_TEST_EXPECT(d_color_rgba_u8_lighten(to,
                                          5.0).a == 55u);

    const struct dj_color_rgba_u8 thin = d_color_rgba_u8_with_alpha(from,
                                                                    0.25);

    D_TEST_EXPECT( (thin.r == from.r)  &&
                   (thin.g == from.g)  &&
                   (thin.b == from.b)  &&
                   (thin.a == 64u) );

    return true;
}

/*
d_tests_color_mix_beside
  - two that are one are 0 apart, and black and white 100
  - WCAG's ratio is 21 for black on white and 1 for one on itself, the same both
    ways
  - the easier to read of two is the one that stands out more
*/
bool
d_tests_color_mix_beside(void)
{
    const struct dj_color_rgba_u8 black = d_internal_tests_color_hex(0x000000u);
    const struct dj_color_rgba_u8 white = d_internal_tests_color_hex(0xFFFFFFu);

    D_TEST_EXPECT(d_color_rgba_u8_distance(white,
                                           white) == 0.0);
    D_TEST_EXPECT(fabs(d_color_rgba_u8_distance(black,
                                                white) - 100.0) < 0.01);
    D_TEST_EXPECT(fabs(d_color_rgba_u8_contrast(black,
                                                white) - 21.0) < 0.01);
    D_TEST_EXPECT(d_color_rgba_u8_contrast(white,
                                           black) == d_color_rgba_u8_contrast(
                                                         black,
                                                         white));
    D_TEST_EXPECT(fabs(d_color_rgba_u8_contrast(white,
                                                white) - 1.0) < 1e-6);

    // #767676 is the lightest grey that text of a page may have on white
    D_TEST_EXPECT(d_color_rgba_u8_contrast(
                      d_internal_tests_color_hex(0x767676u),
                      white) >= 4.5);
    D_TEST_EXPECT(d_color_rgba_u8_contrast(
                      d_internal_tests_color_hex(0x777777u),
                      white) < 4.5);
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_readable_on(
        d_internal_tests_color_hex(0x1F7A6Bu),
        white,
        black),
                                        white));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_color_rgba_u8_readable_on(
        d_internal_tests_color_hex(0xBFE6DCu),
        white,
        black),
                                        black));
    D_TEST_EXPECT(!d_color_rgba_u8_equal(white,
                                         d_color_rgba_u8_make(255u,
                                                              255u,
                                                              255u,
                                                              254u)));

    return true;
}

/*
d_tests_color_mix_light
  - black is no light and white all of it, and the grey half way along the
    numbers a fifth: the values are IEC 61966-2-1's
  - half of the light is written 188
  - the alpha goes along as it is, and light past its ends is held to them
  - every color comes back as it was
*/
bool
d_tests_color_mix_light(void)
{
    const struct dj_color_rgba light =
        d_color_rgba_u8_to_linear(d_color_rgba_u8_make(128u,
                                                       0u,
                                                       255u,
                                                       51u));
    bool                       same  = true;

    D_TEST_EXPECT(fabs((double)light.r - 0.2158605) < 1e-5);
    D_TEST_EXPECT( (light.g == 0.0f) &&
                   (fabs((double)light.b - 1.0) < 1e-6) );
    D_TEST_EXPECT(fabs((double)light.a - 0.2) < 1e-6);
    D_TEST_EXPECT(d_color_rgba_u8_equal(
                      d_color_rgba_u8_from_linear(d_color_rgba_make(0.5f,
                                                                    2.0f,
                                                                    -1.0f,
                                                                    0.5f)),
                      d_color_rgba_u8_make(188u,
                                           255u,
                                           0u,
                                           128u)));

    for (uint32_t at = 0u; at < 256u; ++at)
    {
        const struct dj_color_rgba_u8 each = d_color_rgba_u8_make(
                                                 (uint8_t)at,
                                                 (uint8_t)(255u - at),
                                                 (uint8_t)((at * 7u) & 0xFFu),
                                                 (uint8_t)at);
        const struct dj_color_rgba_u8 back =
            d_color_rgba_u8_from_linear(d_color_rgba_u8_to_linear(each));

        same = ( (same) &&
                 (d_color_rgba_u8_equal(each,
                                        back)) );
    }

    D_TEST_EXPECT(same);

    return true;
}
