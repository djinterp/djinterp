/*******************************************************************************
* djinterp [render]                                      render2d_tests_pixels.c
*
* The 2D renderer's suite, block "pixels": cover, clips, paints and masks.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests_pixels.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <math.h>    // acos, cos, fabs, floor, fmax, fmin, fmod, nan, sin, sqrt
#include <string.h>  // memcmp, memset


/**
 * @brief A surface and its raster, clear.
 *
 * @param[out] _surface  the surface; released by the caller.
 * @param[out] _raster   the raster; released by the caller.
 * @param[in]  _width    the surface's width.
 * @param[in]  _height   its height.
 * @return true, or false without memory.
 */
static
bool
d_internal_render2d_open(
    struct dj_surface2d* _surface,
    struct dj_raster2d*  _raster,
    size_t               _width,
    size_t               _height
)
{
    const bool made = d_surface2d_init(_surface,
                                       _width,
                                       _height);

    d_raster2d_init(_raster,
                    _surface);

    return made;
}

/**
 * @brief Frees a surface and its raster.
 *
 * @param[in,out] _surface  the surface.
 * @param[in,out] _raster   the raster.
 */
static
void
d_internal_render2d_shut(
    struct dj_surface2d* _surface,
    struct dj_raster2d*  _raster
)
{
    d_raster2d_release(_raster);
    d_surface2d_release(_surface);

    return;
}

/**
 * @brief The four bytes of a pixel, as the surface holds them.
 *
 * @param[in] _surface  the surface.
 * @param[in] _x        the column.
 * @param[in] _y        the row.
 * @return the bytes.
 */
static
const uint8_t*
d_internal_render2d_at(
    const struct dj_surface2d* _surface,
    size_t                     _x,
    size_t                     _y
)
{
    return _surface->pixels + (_y * _surface->stride) + (4u * _x);
}

/**
 * @brief Whether a byte is no farther from a number than another.
 *
 * @param[in] _byte    the byte.
 * @param[in] _to      the number.
 * @param[in] _within  how far it may be.
 * @return true if so.
 */
static
bool
d_internal_render2d_byte(
    uint8_t _byte,
    double  _to,
    double  _within
)
{
    return d_tests_render2d_near((double)_byte,
                                 _to,
                                 _within);
}

/*
d_tests_render2d_pixels_cover
  Cover.
  Tests the following:
  - over 200 boxes at places of any fraction, each pixel's alpha is the part of
    it the box covers, to a byte
  - over 25 stars of seven to twelve corners, none crossing itself, each
    pixel's alpha is within a hundredth of the part of its 4096 places that are
    inside, asked one by one
*/
bool
d_tests_render2d_pixels_cover(void)
{
    const double            TURN  = 4.0 * acos(0.0);
    const struct dj_paint2d white = d_paint2d_solid(d_paint2d_white());
    uint64_t                state = 0x9E3779B97F4A7C15ull;
    struct dj_surface2d     page;    // filled before it is read
    struct dj_raster2d      raster;  // filled before it is read
    struct dj_path2d        path;    // filled before it is read

    d_path2d_init(&path);

    for (uint32_t round = 0u; round < 200u; ++round)
    {
        double at[4];  // filled before it is read

        D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                                &raster,
                                                16u,
                                                16u));

        for (size_t each = 0u; each < 4u; ++each)
        {
            at[each] = (double)d_tests_render2d_next(&state,
                                                     1600u) / 100.0;
        }

        const struct dj_rect2d box =
            { fmin(at[0], at[2]), fmin(at[1], at[3]), fmax(at[0], at[2]),
              fmax(at[1], at[3]) };

        d_path2d_clear(&path);
        d_path2d_add_rect(&path,
                          box);
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);

        for (size_t place = 0u; place < 256u; ++place)
        {
            const double x    = (double)(place % 16u);
            const double y    = (double)(place / 16u);
            const double wide = fmax(0.0,
                                     fmin(box.x1,
                                          x + 1.0) - fmax(box.x0,
                                                          x));
            const double high = fmax(0.0,
                                     fmin(box.y1,
                                          y + 1.0) - fmax(box.y0,
                                                          y));

            D_TEST_EXPECT(d_internal_render2d_byte(d_internal_render2d_at(
                                                       &page,
                                                       place % 16u,
                                                       place / 16u)[3],
                                                   255.0 * wide * high,
                                                   0.502));
        }

        d_internal_render2d_shut(&page,
                                 &raster);
    }

    for (uint32_t round = 0u; round < 25u; ++round)
    {
        const size_t      corners = 7u + d_tests_render2d_next(&state,
                                                               6u);
        struct dj_point2d star[12];

        // a corner at each step round, so no line crosses another
        for (size_t each = 0u; each < corners; ++each)
        {
            const double out  =
                2.0 + ((double)d_tests_render2d_next(&state,
                                                     900u) / 100.0);
            const double turn = (TURN * (double)each) / (double)corners;

            star[each].x = 12.3 + (out * cos(turn));
            star[each].y = 11.7 + (out * sin(turn));
        }

        D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                                &raster,
                                                24u,
                                                24u));
        d_path2d_clear(&path);
        d_path2d_add_polyline(&path,
                              star,
                              corners,
                              true);
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);

        for (size_t place = 0u; place < 576u; ++place)
        {
            uint32_t inside = 0u;

            for (uint32_t each = 0u; each < 4096u; ++each)
            {
                const double x  =
                    (double)(place % 24u) +
                    (((double)(each % 64u) + 0.5) / 64.0);
                const double y  =
                    (double)(place / 24u) +
                    (((double)(each / 64u) + 0.5) / 64.0);
                bool         in = false;

                for (size_t a = 0u, b = corners - 1u; a < corners; b = a++)
                {
                    if ( ((star[a].y > y) != (star[b].y > y)) &&
                         (x <
                          (star[a].x +
                           (((y - star[a].y) * (star[b].x - star[a].x)) /
                            (star[b].y - star[a].y)))) )
                    {
                        in = !in;
                    }
                }

                inside += (in) ? 1u : 0u;
            }

            D_TEST_EXPECT(d_internal_render2d_byte(
                              d_internal_render2d_at(&page,
                                                     place % 24u,
                                                     place / 24u)[3],
                              (255.0 * (double)inside) / 4096.0,
                              2.55));
        }

        d_internal_render2d_shut(&page,
                                 &raster);
    }

    d_path2d_release(&path);

    return true;
}

/*
d_tests_render2d_pixels_rules
  The rules.
  Tests the following:
  - a star drawn in one stroke is filled in its middle by the one rule, and not
    by the other
  - a disc drawn twice over is as opaque inside as one, and by the second rule
    nothing
  - a disc with another within it drawn the other way has a hole by both rules
  - every one of the three is no darker anywhere than its paint
*/
bool
d_tests_render2d_pixels_rules(void)
{
    static const enum dj_path2d_rule RULES[2] =
        { D_PATH2D_NONZERO, D_PATH2D_EVENODD };
    static const uint8_t             MIDDLE[3][2] =
        { { 128u, 0u }, { 128u, 0u }, { 0u, 0u } };
    static const uint8_t             RIM[3][2] =
        { { 0u, 0u }, { 128u, 0u }, { 128u, 128u } };
    const struct dj_paint2d half  = d_paint2d_solid(d_paint2d_color(255u,
                                                                    255u,
                                                                    255u,
                                                                    128u));
    const double            round = 4.0 * acos(0.0);

    for (size_t shape = 0u; shape < 3u; ++shape)
    {
        for (size_t rule = 0u; rule < 2u; ++rule)
        {
            struct dj_surface2d page;    // filled before it is read
            struct dj_raster2d  raster;  // filled before it is read
            struct dj_path2d    path;    // filled before it is read

            D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                                    &raster,
                                                    100u,
                                                    100u));
            D_TEST_REQUIRE(d_tests_render2d_path(
                &path,
                (shape == 0u) ? "M50 0L79 90L2 35L98 35L21 90Z" : ""));

            if (shape > 0u)
            {
                d_path2d_add_arc(&path,
                                 50.0,
                                 50.0,
                                 40.0,
                                 0.0,
                                 round,
                                 false);
                d_path2d_add_arc(&path,
                                 50.0,
                                 50.0,
                                 (shape == 1u) ? 40.0 : 20.0,
                                 0.0,
                                 (shape == 1u) ? round : -round,
                                 false);
            }

            d_raster2d_fill(&raster,
                            &path,
                            NULL,
                            RULES[rule],
                            &half,
                            1.0);
            D_TEST_EXPECT(d_internal_render2d_at(&page,
                                                 50u,
                                                 50u)[3] ==
                          MIDDLE[shape][rule]);
            D_TEST_EXPECT(d_internal_render2d_at(&page,
                                                 17u,
                                                 50u)[3] == RIM[shape][rule]);

            for (size_t place = 0u; place < 10000u; ++place)
            {
                D_TEST_EXPECT(page.pixels[(4u * place) + 3u] <= 128u);
            }

            d_path2d_release(&path);
            d_internal_render2d_shut(&page,
                                     &raster);
        }
    }

    return true;
}

/*
d_tests_render2d_pixels_clip
  Clips.
  Tests the following:
  - over 200 random paths and boxes, what is drawn inside a box is what is
    drawn there without one, and outside it nothing is
  - a mask holds a paint to what it covers, and a box and a mask to both
  - a box past the surface, one of nothing and one of NaN are no trouble
*/
bool
d_tests_render2d_pixels_clip(void)
{
    const struct dj_paint2d white = d_paint2d_solid(d_paint2d_white());
    uint64_t                state = 0xD1B54A32D192ED03ull;
    struct dj_surface2d     free_page;    // filled before it is read
    struct dj_surface2d     page;         // filled before it is read
    struct dj_raster2d      free_raster;  // filled before it is read
    struct dj_raster2d      raster;       // filled before it is read
    struct dj_path2d        path;         // filled before it is read
    struct dj_mask2d        mask;         // filled before it is read

    for (uint32_t round = 0u; round < 200u; ++round)
    {
        const size_t x0 = d_tests_render2d_next(&state,
                                                30u);
        const size_t y0 = d_tests_render2d_next(&state,
                                                30u);
        const size_t x1 = x0 + d_tests_render2d_next(&state,
                                                     20u);
        const size_t y1 = y0 + d_tests_render2d_next(&state,
                                                     20u);
        const struct dj_rect2d   box =
            { (double)x0, (double)y0, (double)x1, (double)y1 };
        const struct dj_affine2d by = { 1.4, 0.0, 0.0, 1.4, -10.0, -10.0 };

        D_TEST_REQUIRE(d_internal_render2d_open(&free_page,
                                                &free_raster,
                                                40u,
                                                40u));
        D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                                &raster,
                                                40u,
                                                40u));
        d_tests_render2d_random(&state,
                                45.0,
                                &path);
        d_raster2d_clip(&raster,
                        &box,
                        NULL);
        d_raster2d_fill(&free_raster,
                        &path,
                        &by,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);
        d_raster2d_fill(&raster,
                        &path,
                        &by,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);

        for (size_t place = 0u; place < 1600u; ++place)
        {
            const size_t x  = place % 40u;
            const size_t y  = place / 40u;
            const bool   in = ( (x >= x0)  &&
                                (x < x1)   &&
                                (y >= y0)  &&
                                (y < y1) );

            // one byte: the sums begin at the box's side, not the surface's
            D_TEST_EXPECT(d_internal_render2d_byte(
                              d_internal_render2d_at(&page,
                                                     x,
                                                     y)[3],
                              (in) ? (double)d_internal_render2d_at(&free_page,
                                                                    x,
                                                                    y)[3] : 0.0,
                              (in) ? 1.0 : 0.0));
        }

        d_path2d_release(&path);
        d_internal_render2d_shut(&page,
                                 &raster);
        d_internal_render2d_shut(&free_page,
                                 &free_raster);
    }

    // a mask of half, over a quarter of the page
    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            40u,
                                            40u));
    D_TEST_REQUIRE(d_mask2d_init(&mask,
                                 5,
                                 5,
                                 20u,
                                 20u));
    memset(mask.cover,
           128,
           400u);

    const struct dj_rect2d all    = { -1e30, -1e30, 1e30, 1e30 };
    const struct dj_rect2d left   = { 0.0, 0.0, 10.0, 40.0 };
    const struct dj_rect2d none   = d_rect2d_none();
    const struct dj_rect2d broken = { nan(""), 0.0, nan(""), 40.0 };

    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    40.0,
                                    40.0));
    d_raster2d_clip(&raster,
                    &left,
                    &mask);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         7u,
                                         7u)[3] == 128u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         4u,
                                         7u)[3] == 0u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         12u,
                                         7u)[3] == 0u);
    d_raster2d_clip(&raster,
                    &none,
                    NULL);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         30u,
                                         30u)[3] == 0u);
    d_raster2d_clip(&raster,
                    &broken,
                    NULL);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_raster2d_clip(&raster,
                    &all,
                    NULL);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         39u,
                                         39u)[3] == 255u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         0u,
                                         0u)[3] == 255u);
    D_TEST_EXPECT(d_raster2d_is_whole(&raster));
    d_path2d_release(&path);
    d_mask2d_release(&mask);
    d_internal_render2d_shut(&page,
                             &raster);

    return true;
}

/*
d_tests_render2d_pixels_over
  One colour over another.
  Tests the following:
  - over 4000 random pairs, the pixel is what doubles make of them: the upper
    colour by its alpha and the lower by what that leaves, to a byte and a half
  - opaque over anything is itself, clear over anything changes nothing
  - a surface read straight and written back is the same surface
*/
bool
d_tests_render2d_pixels_over(void)
{
    uint64_t            state = 0x2545F4914F6CDD1Dull;
    uint8_t             under[4u * 64u];  // filled before it is read
    uint8_t             back[4u * 64u];   // filled before it is read
    struct dj_surface2d page;             // filled before it is read
    struct dj_raster2d  raster;           // filled before it is read
    struct dj_path2d    path;             // filled before it is read

    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    64.0,
                                    1.0));
    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            64u,
                                            1u));

    for (uint32_t round = 0u; round < 64u; ++round)
    {
        const uint8_t                 alpha =
            (round == 0u)
            ? (uint8_t)255u
            : (round == 1u)
            ? (uint8_t)0u
            : (uint8_t)d_tests_render2d_next(
                                                                                       &state,
                                                                                       256u);
        const struct dj_color_rgba_u8 color = d_paint2d_color(
            (uint8_t)d_tests_render2d_next(&state,
                                           256u),
            (uint8_t)d_tests_render2d_next(&state,
                                           256u),
            (uint8_t)d_tests_render2d_next(&state,
                                           256u),
            alpha);
        const double                  upper[4] =
            { (double)color.r, (double)color.g, (double)color.b, 255.0 };
        const struct dj_paint2d paint = d_paint2d_solid(color);

        for (size_t at = 0u; at < sizeof(under); ++at)
        {
            under[at] = (uint8_t)d_tests_render2d_next(&state,
                                                       256u);
        }

        d_surface2d_write_straight(&page,
                                   under);
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &paint,
                        1.0);

        for (size_t at = 0u; at < sizeof(under); ++at)
        {
            const double part = (double)alpha / 255.0;
            const double low  =
                (((at % 4u) == 3u)
                 ? 255.0
                 : (double)under[at]) *
                ((double)under[(at - (at % 4u)) + 3u] / 255.0);
            const double sum  = (upper[at % 4u] * part) + (low * (1.0 - part));

            D_TEST_EXPECT(d_internal_render2d_byte(page.pixels[at],
                                                   sum,
                                                   1.5));
        }
    }

    // colours come back whole wherever they are opaque enough to
    for (size_t at = 0u; at < sizeof(under); ++at)
    {
        under[at] =
            ((at % 4u) == 3u) ? (uint8_t)255u : (uint8_t)d_tests_render2d_next(
                                                             &state,
                                                             256u);
    }

    d_surface2d_write_straight(&page,
                               under);
    d_surface2d_read_straight(&page,
                              back);
    D_TEST_EXPECT(memcmp(under,
                         back,
                         sizeof(under)) == 0);
    d_surface2d_clear(&page,
                      d_paint2d_color(200u,
                                      100u,
                                      50u,
                                      128u));

    const struct dj_color_rgba_u8 read = d_surface2d_pixel(&page,
                                                           9u,
                                                           0u);

    D_TEST_EXPECT((d_internal_render2d_byte(read.r,
                                            200.0,
                                            1.0)) && (d_internal_render2d_byte(
                                                          read.g,
                                                          100.0,
                                                          1.0)) &&
                  (d_internal_render2d_byte(
                                                                        read.b,
                                                                        50.0,
                                                                        1.0)));
    D_TEST_EXPECT(read.a == 128u);
    D_TEST_EXPECT(d_surface2d_pixel(&page,
                                    64u,
                                    0u).a == 0u);
    D_TEST_EXPECT(d_surface2d_pixel(&page,
                                    0u,
                                    1u).a == 0u);
    d_path2d_release(&path);
    d_internal_render2d_shut(&page,
                             &raster);

    return true;
}

/*
d_tests_render2d_pixels_gradient
  Gradients.
  Tests the following:
  - from black to white along 50 pixels, each pixel is as light as its middle
    is far along, past the ends as each spread says
  - out from a point the same, by how far from it a pixel is
  - two stops at one place are an edge, and between stops alpha runs too
  - a gradient placed by a transform goes where it is put, and the shape's own
    transform moves both
  - with no stops nothing is painted; along a line of no length, the last
    stop's colour is
*/
bool
d_tests_render2d_pixels_gradient(void)
{
    static const enum dj_paint2d_spread SPREADS[3] =
        { D_PAINT2D_PAD, D_PAINT2D_REPEAT, D_PAINT2D_REFLECT };
    const struct dj_paint2d_stop        ramp[2] =
        { { 0.0, { 0u, 0u, 0u, 255u } }, { 1.0, { 255u, 255u, 255u, 255u } } };
    const struct dj_paint2d_stop        edge[4] =
        { { 0.0, { 10u, 0u, 0u, 255u } }, { 0.5, { 10u, 0u, 0u, 255u } },
          { 0.5, { 200u, 0u, 0u, 255u } }, { 1.0, { 200u, 0u, 0u, 0u } } };
    const struct dj_point2d  from  = { 25.0, 0.0 };
    const struct dj_point2d  to    = { 75.0, 0.0 };
    const struct dj_affine2d twice = d_affine2d_make_scale(2.0,
                                                           2.0);
    struct dj_surface2d      page;    // filled before it is read
    struct dj_raster2d       raster;  // filled before it is read
    struct dj_path2d         path;    // filled before it is read

    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    200.0,
                                    4.0));
    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            200u,
                                            4u));

    for (size_t way = 0u; way < 6u; ++way)
    {
        struct dj_paint2d paint =
            (way < 3u) ? d_paint2d_linear(from,
                                          to,
                                          ramp,
                                          2u) : d_paint2d_radial(from,
                                                                 50.0,
                                                                 ramp,
                                                                 2u);

        paint.spread = SPREADS[way % 3u];
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &paint,
                        1.0);

        for (size_t x = 0u; x < 200u; ++x)
        {
            const double across = ((double)x + 0.5) - 25.0;
            const double along  =
                (way < 3u)
                ? (across / 50.0)
                : (sqrt((across * across) + 2.25) / 50.0);
            const double whole  = floor(along);
            const double part   = along - whole;
            const double odd    = fmod(fabs(whole),
                                       2.0);
            const double light  = (SPREADS[way % 3u] == D_PAINT2D_PAD) ? fmax(
                0.0,
                fmin(1.0,
                     along)) : ( (SPREADS[way % 3u] == D_PAINT2D_REFLECT) &&
                                 (odd == 1.0) ) ? (1.0 - part) : part;

            // where a repeat begins again a pixel may be of either end
            if ( (SPREADS[way % 3u] != D_PAINT2D_REPEAT) ||
                 (fabs(part - 0.5) < 0.49) )
            {
                D_TEST_EXPECT(d_internal_render2d_byte(d_internal_render2d_at(
                                                           &page,
                                                           x,
                                                           1u)[1],
                                                       255.0 * light,
                                                       1.0));
            }
        }
    }

    // the edge, and alpha that runs out
    const struct dj_paint2d sharp = d_paint2d_linear(from,
                                                     to,
                                                     edge,
                                                     4u);

    d_surface2d_clear(&page,
                      d_paint2d_color(0u,
                                      0u,
                                      0u,
                                      0u));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &sharp,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         48u,
                                         0u)[0] == 10u);
    D_TEST_EXPECT(d_internal_render2d_byte(d_internal_render2d_at(&page,
                                                                  62u,
                                                                  0u)[3],
                                           127.5,
                                           3.0));
    D_TEST_EXPECT(d_internal_render2d_byte(d_surface2d_pixel(&page,
                                                             62u,
                                                             0u).r,
                                           200.0,
                                           1.0));
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         100u,
                                         0u)[3] == 0u);

    // placed 10 to the right, and all of it twice as large
    struct dj_paint2d placed = d_paint2d_linear(from,
                                                to,
                                                ramp,
                                                2u);

    placed.place = d_affine2d_make_translate(10.0,
                                             0.0);
    d_raster2d_fill(&raster,
                    &path,
                    &twice,
                    D_PATH2D_NONZERO,
                    &placed,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_byte(d_internal_render2d_at(&page,
                                                                  120u,
                                                                  0u)[0],
                                           127.5 + 2.55,
                                           1.5));

    // nothing, and the end
    const struct dj_paint2d nothing = d_paint2d_linear(from,
                                                       to,
                                                       NULL,
                                                       0u);
    const struct dj_paint2d point   = d_paint2d_linear(from,
                                                       from,
                                                       ramp,
                                                       2u);

    d_surface2d_clear(&page,
                      d_paint2d_color(1u,
                                      2u,
                                      3u,
                                      255u));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &nothing,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         50u,
                                         0u)[2] == 3u);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &point,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         90u,
                                         0u)[2] == 255u);
    d_path2d_release(&path);
    d_internal_render2d_shut(&page,
                             &raster);

    return true;
}

/*
d_tests_render2d_pixels_surface
  Surfaces as paint.
  Tests the following:
  - drawn in place on a clear surface, another is there to the byte, and at
    half its opacity at half, to a byte
  - moved by whole pixels it is moved, and what is past the side is lost
  - eight times as large and not smoothed, each pixel is a square of 64; and
    smoothed, a pixel's middle is still its own colour
  - turned a quarter, rows are columns
  - a group drawn apart and laid down as one shows what is under it once
*/
bool
d_tests_render2d_pixels_surface(void)
{
    uint64_t            state = 0x94D049BB133111EBull;
    struct dj_surface2d small;            // filled before it is read
    struct dj_surface2d page;             // filled before it is read
    struct dj_raster2d  raster;           // filled before it is read
    struct dj_path2d    path;             // filled before it is read
    uint8_t             bytes[4u * 64u];  // filled before it is read

    D_TEST_REQUIRE(d_surface2d_init(&small,
                                    8u,
                                    8u));

    for (size_t at = 0u; at < sizeof(bytes); ++at)
    {
        bytes[at] = (uint8_t)d_tests_render2d_next(&state,
                                                   256u);
    }

    d_surface2d_write_straight(&small,
                               bytes);
    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            64u,
                                            64u));
    d_raster2d_draw_surface(&raster,
                            &small,
                            NULL,
                            1.0);

    for (size_t at = 0u; at < 64u; ++at)
    {
        D_TEST_EXPECT(memcmp(d_internal_render2d_at(&page,
                                                    at % 8u,
                                                    at / 8u),
                             d_internal_render2d_at(&small,
                                                    at % 8u,
                                                    at / 8u),
                             4u) == 0);
    }

    const struct dj_color_rgba_u8 clear = d_paint2d_color(0u,
                                                          0u,
                                                          0u,
                                                          0u);
    const struct dj_affine2d      moved = d_affine2d_make_translate(60.0,
                                                                    -3.0);

    d_surface2d_clear(&page,
                      clear);
    d_raster2d_draw_surface(&raster,
                            &small,
                            &moved,
                            0.5);
    D_TEST_EXPECT(d_internal_render2d_byte(d_internal_render2d_at(&page,
                                                                  61u,
                                                                  2u)[3],
                                           (double)d_internal_render2d_at(
                                                       &small,
                                                       1u,
                                                       5u)[3] / 2.0,
                                           1.0));
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         59u,
                                         2u)[3] == 0u);

    const struct dj_affine2d large = d_affine2d_make_scale(8.0,
                                                           8.0);
    struct dj_paint2d        paint = d_paint2d_surface(&small,
                                                       large);

    paint.smooth = false;
    d_surface2d_clear(&page,
                      clear);
    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    64.0,
                                    64.0));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &paint,
                    1.0);

    for (size_t at = 0u; at < 4096u; ++at)
    {
        D_TEST_EXPECT(memcmp(d_internal_render2d_at(&page,
                                                    at % 64u,
                                                    at / 64u),
                             d_internal_render2d_at(&small,
                                                    (at % 64u) / 8u,
                                                    at / 512u),
                             4u) == 0);
    }

    // nine times as large, a pixel's middle falls on one
    const struct dj_affine2d larger = d_affine2d_make_scale(7.0,
                                                            7.0);

    d_surface2d_clear(&page,
                      clear);
    d_raster2d_draw_surface(&raster,
                            &small,
                            &larger,
                            1.0);
    D_TEST_EXPECT(memcmp(d_internal_render2d_at(&page,
                                                24u,
                                                17u),
                         d_internal_render2d_at(&small,
                                                3u,
                                                2u),
                         4u) == 0);

    const struct dj_affine2d turned = { 0.0, 1.0, -1.0, 0.0, 8.0, 0.0 };

    d_surface2d_clear(&page,
                      clear);
    d_raster2d_draw_surface(&raster,
                            &small,
                            &turned,
                            1.0);
    D_TEST_EXPECT(memcmp(d_internal_render2d_at(&page,
                                                5u,
                                                1u),
                         d_internal_render2d_at(&small,
                                                1u,
                                                2u),
                         4u) == 0);

    // two discs that overlap, as one group at half
    struct dj_surface2d     group;         // filled before it is read
    struct dj_raster2d      group_raster;  // filled before it is read
    const struct dj_paint2d white = d_paint2d_solid(d_paint2d_white());

    D_TEST_REQUIRE(d_internal_render2d_open(&group,
                                            &group_raster,
                                            64u,
                                            64u));
    d_raster2d_fill(&group_raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_raster2d_fill(&group_raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_surface2d_clear(&page,
                      d_paint2d_color(0u,
                                      0u,
                                      0u,
                                      255u));
    d_raster2d_draw_surface(&raster,
                            &group,
                            NULL,
                            0.5);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         9u,
                                         9u)[0] == 128u);
    d_path2d_release(&path);
    d_internal_render2d_shut(&group,
                             &group_raster);
    d_internal_render2d_shut(&page,
                             &raster);
    d_surface2d_release(&small);

    return true;
}

/*
d_tests_render2d_pixels_blur
  Masks blurred.
  Tests the following:
  - of a square of 21 blurred by each of 0.7, 1.5, 3 and 6 pixels, what is
    covered is kept in sum to a hundredth, and its spread is the square's own
    and the blur's, their squares added, to a fiftieth
  - it is the same from left to right, and from top to bottom
  - a blur of nothing, below it, or of next to nothing, changes nothing
  - a mask in a mask is what both cover; a raster's mask is what it would paint
*/
bool
d_tests_render2d_pixels_blur(void)
{
    static const double DEVIATIONS[4] = { 0.7, 1.5, 3.0, 6.0 };
    struct dj_mask2d    mask;   // filled before it is read
    struct dj_mask2d    other;  // filled before it is read

    for (size_t each = 0u; each < D_ARRAY_COUNT(DEVIATIONS); ++each)
    {
        double sum    = 0.0;
        double spread = 0.0;

        D_TEST_REQUIRE(d_mask2d_init(&mask,
                                     0,
                                     0,
                                     81u,
                                     81u));

        for (size_t place = 0u; place < 441u; ++place)
        {
            mask.cover[((30u + (place / 21u)) * 81u) + 30u + (place % 21u)] =
                255u;
        }

        D_TEST_REQUIRE(d_mask2d_blur(&mask,
                                     DEVIATIONS[each]));

        for (size_t place = 0u; place < 6561u; ++place)
        {
            const double x     = (double)(place % 81u) - 40.0;
            const double cover = (double)mask.cover[place];

            sum    += cover;
            spread += cover * x * x;
            D_TEST_EXPECT(d_internal_render2d_byte(
                              mask.cover[place],
                              (double)mask.cover[6560u - place],
                              1.0));
            D_TEST_EXPECT(d_internal_render2d_byte(
                mask.cover[place],
                (double)mask.cover[((place % 81u) * 81u) + (place / 81u)],
                1.0));
        }

        const double whole  = 441.0 * 255.0;
        const double square =
            (440.0 / 12.0) + (DEVIATIONS[each] * DEVIATIONS[each]);

        D_TEST_EXPECT(d_tests_render2d_near(sum,
                                            whole,
                                            whole / 100.0));
        D_TEST_EXPECT(d_tests_render2d_near(spread / sum,
                                            square,
                                            square / 50.0));
        d_mask2d_release(&mask);
    }

    D_TEST_REQUIRE(d_mask2d_init(&mask,
                                 2,
                                 3,
                                 4u,
                                 4u));
    D_TEST_REQUIRE(d_mask2d_init(&other,
                                 4,
                                 3,
                                 4u,
                                 4u));
    memset(mask.cover,
           200,
           16u);
    memset(other.cover,
           128,
           16u);
    D_TEST_EXPECT(d_mask2d_blur(&mask,
                                0.0));
    D_TEST_EXPECT(d_mask2d_blur(&mask,
                                -4.0));
    D_TEST_EXPECT(d_mask2d_blur(&mask,
                                1e-320));
    D_TEST_EXPECT( (mask.cover[0] == 200u) &&
                   (mask.cover[5] == 200u) );
    d_mask2d_meet(&mask,
                  &other);
    D_TEST_EXPECT(mask.cover[0] == 0u);
    D_TEST_EXPECT(mask.cover[1] == 0u);
    D_TEST_EXPECT(mask.cover[2] == 100u);
    d_mask2d_release(&mask);
    d_mask2d_release(&other);

    // a margin about what is covered, off the page's own side
    struct dj_surface2d     page;    // filled before it is read
    struct dj_raster2d      raster;  // filled before it is read
    struct dj_path2d        path;    // filled before it is read
    const struct dj_paint2d white = d_paint2d_solid(d_paint2d_white());

    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            30u,
                                            30u));
    d_path2d_init(&path);
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.5,
                                    10.0,
                                    10.0));
    D_TEST_REQUIRE(d_raster2d_cover(&raster,
                                    &path,
                                    NULL,
                                    D_PATH2D_NONZERO,
                                    6u,
                                    &mask));
    D_TEST_EXPECT(mask.x == -6);
    D_TEST_EXPECT(mask.y == -6);
    D_TEST_EXPECT(mask.width == 22u);
    D_TEST_EXPECT(mask.cover[(6u * mask.width) + 6u] == 128u);
    D_TEST_EXPECT(mask.cover[(7u * mask.width) + 6u] == 255u);
    D_TEST_EXPECT(mask.cover[(7u * mask.width) + 5u] == 0u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         5u,
                                         5u)[3] == 0u);
    d_raster2d_paint_mask(&raster,
                          &mask,
                          3,
                          0,
                          &white,
                          1.0);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         5u,
                                         5u)[3] == 255u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         2u,
                                         5u)[3] == 0u);
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         12u,
                                         0u)[3] == 128u);
    d_mask2d_release(&mask);
    d_path2d_release(&path);
    d_internal_render2d_shut(&page,
                             &raster);

    return true;
}

/*
d_tests_render2d_pixels_odd
  Odd places.
  Tests the following:
  - a point that is no place is left out, and the shape drawn without it
  - a shape far past the surface on every side covers it, and one as far off
    one side does not
  - a line that falls by less than any slope can tell is drawn as a level one
  - a transform that flattens, one of NaN, an opacity of NaN, a surface of no
    pixels and an empty path draw nothing, nor does a pen along a path with a
    NaN go wrong
*/
bool
d_tests_render2d_pixels_odd(void)
{
    static const double      REACHES[3] = { 1e6, 1e15, 1e300 };
    const struct dj_paint2d  white      = d_paint2d_solid(d_paint2d_white());
    const struct dj_affine2d flat       = d_affine2d_make_scale(0.0,
                                                                1.0);
    const struct dj_affine2d broken     = d_affine2d_make_scale(nan(""),
                                                                1.0);
    const double             gone[2]    = { nan(""), HUGE_VAL };
    struct dj_path2d_stroke  pen;     // filled before it is read
    struct dj_surface2d      page;    // filled before it is read
    struct dj_raster2d       raster;  // filled before it is read
    struct dj_path2d         path;    // filled before it is read

    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            20u,
                                            20u));
    d_path2d_init(&path);
    d_path2d_stroke_init(&pen);
    pen.width = 3.0;

    for (size_t each = 0u; each < 2u; ++each)
    {
        d_path2d_clear(&path);
        d_path2d_move_to(&path,
                         5.0,
                         5.0);
        d_path2d_line_to(&path,
                         10.0,
                         5.0);
        d_path2d_line_to(&path,
                         gone[each],
                         7.0);
        d_path2d_line_to(&path,
                         10.0,
                         10.0);
        d_path2d_line_to(&path,
                         5.0,
                         10.0);
        d_path2d_close(&path);
        d_path2d_move_to(&path,
                         15.0,
                         gone[each]);
        d_path2d_line_to(&path,
                         19.0,
                         15.0);
        d_path2d_cubic_to(&path,
                          gone[each],
                          1.0,
                          2.0,
                          3.0,
                          19.0,
                          19.0);
        d_surface2d_clear(&page,
                          d_paint2d_color(0u,
                                          0u,
                                          0u,
                                          0u));
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             7u,
                                             7u)[3] == 255u);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             12u,
                                             7u)[3] == 0u);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             19u,
                                             7u)[3] == 0u);
        d_raster2d_stroke(&raster,
                          &path,
                          NULL,
                          &pen,
                          &white,
                          1.0);
        D_TEST_EXPECT(d_raster2d_is_whole(&raster));
    }

    for (size_t each = 0u; each < D_ARRAY_COUNT(REACHES); ++each)
    {
        d_surface2d_clear(&page,
                          d_paint2d_color(0u,
                                          0u,
                                          0u,
                                          0u));
        d_path2d_clear(&path);
        d_path2d_add_rect(&path,
                          d_rect2d_make(REACHES[each],
                                        -REACHES[each],
                                        REACHES[each],
                                        2.0 * REACHES[each]));
        d_path2d_add_rect(&path,
                          d_rect2d_make(-2.0 * REACHES[each],
                                        -REACHES[each],
                                        REACHES[each],
                                        2.0 * REACHES[each]));
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             10u,
                                             10u)[3] == 0u);
        d_path2d_add_ellipse(&path,
                             10.0,
                             10.0,
                             REACHES[each],
                             REACHES[each]);
        d_raster2d_fill(&raster,
                        &path,
                        NULL,
                        D_PATH2D_NONZERO,
                        &white,
                        1.0);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             10u,
                                             10u)[3] == 255u);
        D_TEST_EXPECT(d_internal_render2d_at(&page,
                                             19u,
                                             0u)[3] == 255u);
    }

    // half of a square of 5, its top level but for the least number there is
    d_surface2d_clear(&page,
                      d_paint2d_color(0u,
                                      0u,
                                      0u,
                                      0u));
    d_path2d_clear(&path);
    d_path2d_move_to(&path,
                     0.0,
                     0.0);
    d_path2d_line_to(&path,
                     5.0,
                     4.9406564584124654e-324);
    d_path2d_line_to(&path,
                     5.0,
                     5.0);
    d_path2d_close(&path);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    D_TEST_EXPECT( (d_internal_render2d_at(&page,
                                           4u,
                                           0u)[3] == 255u)  &&
                   (d_internal_render2d_at(&page,
                                           2u,
                                           2u)[3] == 128u)  &&
                   (d_internal_render2d_at(&page,
                                           0u,
                                           4u)[3] == 0u)    &&
                   (d_internal_render2d_at(&page,
                                           5u,
                                           0u)[3] == 0u) );

    d_surface2d_clear(&page,
                      d_paint2d_color(0u,
                                      0u,
                                      0u,
                                      0u));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    nan(""));
    D_TEST_EXPECT(d_internal_render2d_at(&page,
                                         4u,
                                         0u)[3] == 0u);
    d_raster2d_fill(&raster,
                    &path,
                    &flat,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_raster2d_fill(&raster,
                    &path,
                    &broken,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_path2d_clear(&path);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    d_raster2d_stroke(&raster,
                      &path,
                      NULL,
                      &pen,
                      &white,
                      1.0);

    for (size_t at = 0u; at < 400u; ++at)
    {
        D_TEST_EXPECT(page.pixels[(4u * at) + 3u] == 0u);
    }

    d_internal_render2d_shut(&page,
                             &raster);
    D_TEST_REQUIRE(d_internal_render2d_open(&page,
                                            &raster,
                                            0u,
                                            7u));
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    9.0,
                                    9.0));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &white,
                    1.0);
    D_TEST_EXPECT(d_raster2d_is_whole(&raster));
    d_path2d_release(&path);
    d_internal_render2d_shut(&page,
                             &raster);

    return true;
}
