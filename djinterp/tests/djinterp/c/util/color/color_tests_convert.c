/*******************************************************************************
* djinterp [utility]                                       color_tests_convert.c
*
* The color suite, block "convert": the RGB family's bytes, hex and alpha, and
* the conversions between the models, held to their definitions, computed here
* in double precision, and to their inverses.
*   An RGB color's components are sRGB-encoded, as files, style sheets and
* screens have them, so the values other programs give for a color are the ones
* expected here.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/color/color_tests_convert.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./color_tests.h"  // corresponding header
// std
#include <math.h>    // fabs, fmod, INFINITY, NAN
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_convert.h"  // tested
#include "../../../../../inc/djinterp/c/util/color/color_rgb.h"      // tested
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_INTERNAL_TESTS_COLOR_STEPS
//   constant: the values a component takes in the lattice of colors tested,
// from 0 to 1; seventeen, so that a half and a quarter are among them.
#define D_INTERNAL_TESTS_COLOR_STEPS 17

/**
 * @brief Gives a color of the lattice.
 *
 * @param[in] _index  which, below the cube of the steps.
 * @return the color.
 */
static
struct dj_color_rgb
d_internal_tests_color_at(
    int _index
)
{
    const int   n    = D_INTERNAL_TESTS_COLOR_STEPS;
    const float last = (float)(n - 1);

    return d_color_rgb_make((float)(_index / (n * n)) / last,
                            (float)((_index / n) % n) / last,
                            (float)(_index % n) / last);
}

/**
 * @brief Whether two colors' components are each within a tolerance.
 *
 * @param[in] _got        one color.
 * @param[in] _want       the other.
 * @param[in] _tolerance  the tolerance.
 * @return true when they are.
 */
static
bool
d_internal_tests_color_near(
    struct dj_color_rgb _got,
    struct dj_color_rgb _want,
    double              _tolerance
)
{
    return ( (fabs((double)_got.r - (double)_want.r) <= _tolerance)  &&
             (fabs((double)_got.g - (double)_want.g) <= _tolerance)  &&
             (fabs((double)_got.b - (double)_want.b) <= _tolerance) );
}

/**
 * @brief Gives a color's hue by its definition: 60 degrees a sixth of the way
 *        round, from the component that is greatest.
 *
 * @param[in] _rgb    the color.
 * @param[in] _most   its greatest component.
 * @param[in] _range  what its greatest exceeds its least by, not 0.
 * @return the hue, from 0 to below 360.
 */
static
double
d_internal_tests_color_hue(
    struct dj_color_rgb _rgb,
    double              _most,
    double              _range
)
{
    const double r = (double)_rgb.r;
    const double g = (double)_rgb.g;
    const double b = (double)_rgb.b;

    if (r == _most)
    {
        return fmod((60.0 * ((g - b) / _range)) + 360.0,
                    360.0);
    }

    return (g == _most) ? (60.0 * (((b - r) / _range) + 2.0))
                        : (60.0 * (((r - g) / _range) + 4.0));
}

/*
d_tests_color_convert_bytes
  Eight bits a component, and hex.
  Tests the following:
  - each of the 256 values of a byte comes back as it was, alpha's too, and so
    do a lattice of packed colors and their "#rrggbb"
  - a component is its byte over 255: #336699 is (0.2, 0.4, 0.6)
  - components past the ends are held to them, infinities included, and one
    that is no number is 0
  - a text that isn't a '#' and the digits is refused
*/
bool
d_tests_color_convert_bytes(void)
{
    struct dj_color_rgb read   = { 0.0f, 0.0f, 0.0f };
    char                text[] = "#000000";
    int                 i      = 0;

    for (i = 0; i < 256; ++i)
    {
        const struct dj_color_rgba_u8 bytes =
            d_color_rgba_u8_make((uint8_t)i,
                                 (uint8_t)(255 - i),
                                 (uint8_t)((i * 7) % 256),
                                 (uint8_t)((i * 13) % 256));
        const struct dj_color_rgba_u8 back  =
            d_color_rgba_to_u8(d_color_rgba_from_u8(bytes));

        D_TEST_REQUIRE( (back.r == bytes.r)  &&
                        (back.g == bytes.g)  &&
                        (back.b == bytes.b)  &&
                        (back.a == bytes.a) );
    }

    for (i = 0; i < 4096; ++i)
    {
        static const char    digits[] = "0123456789abcdef";
        const dj_color_rgb_hex packed =
            (dj_color_rgb_hex)(((i & 0xF00) << 12)  |
                               ((i & 0x0F0) << 8)   |
                               ((i & 0x00F) << 4)   |
                               ((i * 5) & 0x0F0F0F));

        text[1] = digits[(packed >> 20) & 15u];
        text[2] = digits[(packed >> 16) & 15u];
        text[3] = digits[(packed >> 12) & 15u];
        text[4] = digits[(packed >> 8) & 15u];
        text[5] = digits[(packed >> 4) & 15u];
        text[6] = digits[packed & 15u];
        D_TEST_REQUIRE(d_color_rgb_to_hex(d_color_rgb_from_hex(packed)) ==
                       packed);
        D_TEST_REQUIRE( (d_color_rgb_from_hex_string(text,
                                                     &read)) &&
                        (d_color_rgb_to_hex(read) == packed) );
    }

    D_TEST_EXPECT(d_internal_tests_color_near(d_color_rgb_from_hex(0x336699u),
                                              d_color_rgb_make(0.2f,
                                                               0.4f,
                                                               0.6f),
                                              1e-6));

    const struct dj_color_rgb_u8 ends =
        d_color_rgb_to_u8(d_color_rgb_make(2.0f,
                                           -1.0f,
                                           INFINITY));
    const struct dj_color_rgb_u8 none =
        d_color_rgb_to_u8(d_color_rgb_make(NAN,
                                           -INFINITY,
                                           1.0f));

    D_TEST_EXPECT( (ends.r == 255u)  &&
                   (ends.g == 0u)    &&
                   (ends.b == 255u) );
    D_TEST_EXPECT( (none.r == 0u)  &&
                   (none.g == 0u)  &&
                   (none.b == 255u) );
    D_TEST_EXPECT( (!d_color_rgb_from_hex_string("#12345g",
                                                 &read))  &&
                   (!d_color_rgb_from_hex_string("#12345",
                                                 &read))  &&
                   (!d_color_rgb_from_hex_string("",
                                                 &read)) );

    return true;
}

/*
d_tests_color_convert_cylinders
  HSL and HSV.
  Tests the following:
  - over the lattice, both are what they are defined to be: the hue, the two
    saturations, the lightness and the value
  - both give the color back, straight and by way of the other
*/
bool
d_tests_color_convert_cylinders(void)
{
    const int n = D_INTERNAL_TESTS_COLOR_STEPS;
    int       i = 0;

    for (i = 0; i < n * n * n; ++i)
    {
        const struct dj_color_rgb rgb   = d_internal_tests_color_at(i);
        const struct dj_color_hsl hsl   = d_color_convert_rgb_to_hsl(rgb);
        const struct dj_color_hsv hsv   = d_color_convert_rgb_to_hsv(rgb);
        const double              most  = (double)d_color_max3(rgb.r,
                                                               rgb.g,
                                                               rgb.b);
        const double              least = (double)d_color_min3(rgb.r,
                                                               rgb.g,
                                                               rgb.b);
        const double              range = most - least;
        const double              light = (most + least) / 2.0;
        const double              edge  = 1.0 - fabs((2.0 * light) - 1.0);

        // a gray has no hue, and no saturation
        if (range > 0.0)
        {
            const double hue = d_internal_tests_color_hue(rgb,
                                                          most,
                                                          range);

            D_TEST_REQUIRE( (fabs((double)hsl.h - hue) <= 1e-3) &&
                            (fabs((double)hsv.h - hue) <= 1e-3) );
        }

        D_TEST_REQUIRE( (fabs((double)hsl.s -
                              ((range > 0.0) ? (range / edge) : 0.0)) <=
                             1e-5)                             &&
                        (fabs((double)hsl.l - light) <= 1e-6)  &&
                        (fabs((double)hsv.s -
                              ((most > 0.0) ? (range / most) : 0.0)) <=
                             1e-5)                             &&
                        (fabs((double)hsv.v - most) <= 1e-6) );
        D_TEST_REQUIRE( (d_internal_tests_color_near(
                             d_color_convert_hsl_to_rgb(hsl),
                             rgb,
                             1e-5))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_hsv_to_rgb(hsv),
                             rgb,
                             1e-5))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_hsv_to_rgb(
                                 d_color_convert_hsl_to_hsv(hsl)),
                             rgb,
                             1e-4))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_hsl_to_rgb(
                                 d_color_convert_hsv_to_hsl(hsv)),
                             rgb,
                             1e-4)) );
    }

    return true;
}

/*
d_tests_color_convert_others
  CMYK, YCbCr, XYZ and L*a*b*.
  Tests the following:
  - each gives every color of the lattice back
  - white is the reference white in XYZ, and L* = 100 with no a* or b*; sRGB's
    red has the L*a*b* that its published conversion gives
*/
bool
d_tests_color_convert_others(void)
{
    const struct dj_color_rgb white = { 1.0f, 1.0f, 1.0f };
    const struct dj_color_rgb red   = { 1.0f, 0.0f, 0.0f };
    const int                 n     = D_INTERNAL_TESTS_COLOR_STEPS;
    int                       i     = 0;

    for (i = 0; i < n * n * n; ++i)
    {
        const struct dj_color_rgb rgb = d_internal_tests_color_at(i);

        D_TEST_REQUIRE( (d_internal_tests_color_near(
                             d_color_convert_cmyk_to_rgb(
                                 d_color_convert_rgb_to_cmyk(rgb)),
                             rgb,
                             1e-5))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_ycbcr_to_rgb(
                                 d_color_convert_rgb_to_ycbcr(rgb)),
                             rgb,
                             1e-3))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_xyz_to_rgb(
                                 d_color_convert_rgb_to_xyz(rgb)),
                             rgb,
                             1e-4))  &&
                        (d_internal_tests_color_near(
                             d_color_convert_lab_to_rgb(
                                 d_color_convert_rgb_to_lab(rgb)),
                             rgb,
                             1e-3)) );
    }

    const struct dj_color_xyz xyz = d_color_convert_rgb_to_xyz(white);
    const struct dj_color_lab lab = d_color_convert_rgb_to_lab(white);
    const struct dj_color_lab hot = d_color_convert_rgb_to_lab(red);

    D_TEST_EXPECT( (fabs((double)xyz.x - 0.95047) <= 1e-4)  &&
                   (fabs((double)xyz.y - 1.0) <= 1e-4)      &&
                   (fabs((double)xyz.z - 1.08883) <= 1e-4) );
    D_TEST_EXPECT( (fabs((double)lab.l - 100.0) <= 1e-3)  &&
                   (fabs((double)lab.a) <= 1e-2)          &&
                   (fabs((double)lab.b) <= 1e-2) );
    D_TEST_EXPECT( (fabs((double)hot.l - 53.24) <= 0.01)  &&
                   (fabs((double)hot.a - 80.09) <= 0.01)  &&
                   (fabs((double)hot.b - 67.20) <= 0.01) );

    return true;
}

/*
d_tests_color_convert_known
  One color, #865081, in every model, and what is measured of it.
  Tests the following:
  - its HSL and HSV are the ones CSS and design programs give, and its CMYK
    and YCbCr those that their definitions give from its bytes
  - its XYZ and L*a*b* are what an independent color library gives
  - its gray has its luminance, and #767676 on white has the contrast of 4.54
    that is published for it
  - light goes to a color and back
*/
bool
d_tests_color_convert_known(void)
{
    const struct dj_color_rgb   rgb   = d_color_rgb_from_hex(0x865081u);
    const struct dj_color_hsl   hsl   = d_color_convert_rgb_to_hsl(rgb);
    const struct dj_color_hsv   hsv   = d_color_convert_rgb_to_hsv(rgb);
    const struct dj_color_cmyk  cmyk  = d_color_convert_rgb_to_cmyk(rgb);
    const struct dj_color_ycbcr ycbcr = d_color_convert_rgb_to_ycbcr(rgb);
    const struct dj_color_xyz   xyz   = d_color_convert_rgb_to_xyz(rgb);
    const struct dj_color_lab   lab   = d_color_convert_rgb_to_lab(rgb);
    const struct dj_color_rgb   gray  = d_color_rgb_to_grayscale(rgb);

    D_TEST_EXPECT( (fabs((double)hsl.h - 305.5556) <= 1e-3)  &&
                   (fabs((double)hsl.s - 0.252336) <= 1e-5)  &&
                   (fabs((double)hsl.l - 0.419608) <= 1e-5) );
    D_TEST_EXPECT( (fabs((double)hsv.h - 305.5556) <= 1e-3)  &&
                   (fabs((double)hsv.s - 0.402985) <= 1e-5)  &&
                   (fabs((double)hsv.v - 0.525490) <= 1e-5) );
    D_TEST_EXPECT( (fabs((double)cmyk.c) <= 1e-6)             &&
                   (fabs((double)cmyk.m - 0.402985) <= 1e-5)  &&
                   (fabs((double)cmyk.y - 0.037313) <= 1e-5)  &&
                   (fabs((double)cmyk.k - 0.474510) <= 1e-5) );
    D_TEST_EXPECT( (fabs((double)ycbcr.y - 0.398949) <= 1e-5)   &&
                   (fabs((double)ycbcr.cb - 0.060346) <= 1e-5)  &&
                   (fabs((double)ycbcr.cr - 0.090258) <= 1e-5) );
    D_TEST_EXPECT( (fabs((double)xyz.x - 0.166619) <= 1e-4)  &&
                   (fabs((double)xyz.y - 0.123911) <= 1e-4)  &&
                   (fabs((double)xyz.z - 0.222837) <= 1e-4) );
    D_TEST_EXPECT( (fabs((double)lab.l - 41.8311) <= 0.01)  &&
                   (fabs((double)lab.a - 30.5618) <= 0.01)  &&
                   (fabs((double)lab.b + 18.1445) <= 0.01) );

    D_TEST_EXPECT( (d_color_rgb_to_hex(gray) == 0x636363u)  &&
                   (fabs((double)d_color_rgb_luminance(gray) -
                         (double)d_color_rgb_luminance(rgb)) <= 1e-5) );
    D_TEST_EXPECT(fabs((double)d_color_rgb_contrast_ratio(
                           d_color_rgb_from_hex(0x767676u),
                           d_color_rgb_from_hex(0xFFFFFFu)) - 4.5422) <= 1e-3);
    D_TEST_EXPECT( (d_internal_tests_color_near(d_color_rgb_from_srgb(rgb),
                                                d_color_rgb_make(0.238398f,
                                                                 0.080220f,
                                                                 0.219526f),
                                                1e-5))  &&
                   (d_internal_tests_color_near(
                        d_color_rgb_to_srgb(d_color_rgb_from_srgb(rgb)),
                        rgb,
                        1e-5)) );

    return true;
}

/*
d_tests_color_convert_alpha
  Compositing, and contrast.
  Tests the following:
  - one color over another is the sum of what each shows, by the straight form
    and by the premultiplied one
  - over nothing it is itself, and nothing over it leaves it
  - black and white have a contrast of 21, whichever comes first
*/
bool
d_tests_color_convert_alpha(void)
{
    const struct dj_color_rgba clear = { 0.0f, 0.0f, 0.0f, 0.0f };
    const struct dj_color_rgb  black = { 0.0f, 0.0f, 0.0f };
    const struct dj_color_rgb  white = { 1.0f, 1.0f, 1.0f };
    int                        i     = 0;

    for (i = 1; i <= 64; ++i)
    {
        const struct dj_color_rgba over  =
            d_color_rgba_make((float)i / 64.0f,
                              0.25f,
                              1.0f - (float)i / 64.0f,
                              (float)(i % 9) / 8.0f);
        const struct dj_color_rgba under =
            d_color_rgba_make(0.5f,
                              (float)i / 64.0f,
                              0.75f,
                              (float)(1 + (i % 8)) / 8.0f);
        const struct dj_color_rgba got   =
            d_color_rgba_blend_over_straight(over,
                                             under);
        const struct dj_color_rgba again =
            d_color_rgba_unpremultiply(
                d_color_rgba_blend_over(d_color_rgba_premultiply(over),
                                        d_color_rgba_premultiply(under)));
        const double               rest  = (double)under.a *
                                           (1.0 - (double)over.a);
        const double               alpha = (double)over.a + rest;
        const double               shown = (((double)over.r *
                                             (double)over.a) +
                                            ((double)under.r * rest)) / alpha;

        D_TEST_REQUIRE( (fabs((double)got.a - alpha) <= 1e-5)    &&
                        (fabs((double)got.r - shown) <= 1e-5)    &&
                        (fabs((double)again.a - alpha) <= 1e-5)  &&
                        (fabs((double)again.r - shown) <= 1e-5) );

        const struct dj_color_rgba alone  =
            d_color_rgba_blend_over_straight(under,
                                             clear);
        const struct dj_color_rgba hidden =
            d_color_rgba_blend_over_straight(clear,
                                             under);

        D_TEST_REQUIRE( (fabs((double)alone.g - (double)under.g) <= 1e-5)   &&
                        (fabs((double)alone.a - (double)under.a) <= 1e-5)   &&
                        (fabs((double)hidden.g - (double)under.g) <= 1e-5)  &&
                        (fabs((double)hidden.a - (double)under.a) <= 1e-5) );
    }

    D_TEST_EXPECT( (fabs((double)d_color_rgb_contrast_ratio(black,
                                                            white) -
                         21.0) <= 1e-4) &&
                   (fabs((double)d_color_rgb_contrast_ratio(white,
                                                            black) -
                         21.0) <= 1e-4) );

    return true;
}
