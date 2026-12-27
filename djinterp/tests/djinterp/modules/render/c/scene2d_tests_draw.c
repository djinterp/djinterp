/*******************************************************************************
* djinterp [render]                                         scene2d_tests_draw.c
*
* The scenes' suite, block "draw": scenes drawn over a surface, whole, in part
* and as a PNG file.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_draw.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <stdlib.h>   // abs
#include <string.h>   // memcmp, memset
// tested
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw.h"  // d_scene2d_draw
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Whether a pixel is a colour, or a shade off it.
 *
 * @param[in] _pixels  the pixels.
 * @param[in] _x       which across.
 * @param[in] _y       which down.
 * @param[in] _rgb     the colour.
 * @param[in] _alpha   how opaque it is.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_is(
    const struct dj_surface2d* _pixels,
    uint32_t                   _x,
    uint32_t                   _y,
    uint32_t                   _rgb,
    uint8_t                    _alpha
)
{
    const struct dj_color_rgba_u8 want = d_color_rgba_u8_from_rgb_hex(_rgb);
    const struct dj_color_rgba_u8 got  = d_surface2d_pixel(_pixels,
                                                           _x,
                                                           _y);

    return ( (abs((int)got.r - (int)want.r) <= 1)  &&
             (abs((int)got.g - (int)want.g) <= 1)  &&
             (abs((int)got.b - (int)want.b) <= 1)  &&
             (abs((int)got.a - (int)_alpha) <= 1) );
}

/**
 * @brief How far the pixels of two surfaces of one size are apart at most.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return it, of 255.
 */
static
int
d_internal_tests_scene2d_apart(
    const struct dj_surface2d* _a,
    const struct dj_surface2d* _b
)
{
    int most = 0;

    for (size_t y = 0u; y < _a->height; ++y)
    {
        const unsigned char* const from = _a->pixels + (y * _a->stride);
        const unsigned char* const to   = _b->pixels + (y * _b->stride);

        for (size_t at = 0u; at < ((size_t)_a->width * 4u); ++at)
        {
            const int apart = abs((int)from[at] - (int)to[at]);

            most = (apart > most) ? apart : most;
        }
    }

    return most;
}

/*
d_tests_scene2d_draw_color
  - a surface is as large as what the scene shows, whose near corner is its own
  - a shape half clear is half of what is under it
  - a group held to a box shows nothing past it, and one held to nothing shows
    nothing
  - twice as large, and without the scene's own colour, where that is asked
*/
bool
d_tests_scene2d_draw_color(void)
{
    struct dj_scene2d              scene;  // filled before they are read
    struct dj_surface2d            pixels;
    struct dj_scene2d_draw_options options;
    struct dj_scene2d_item*        item = NULL;

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       -10.0,
                       -10.0,
                       100.0,
                       60.0);
    scene.background                                        =
        d_tests_scene2d_paint(0xFFFFFFu);
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   20.0,
                   20.0,
                   0.0)->fill = d_tests_scene2d_paint(0xC80000u);
    item                                                    = d_scene2d_rect(
                                                                  &scene,
                                                                  30.0,
                                                                  0.0,
                                                                  20.0,
                                                                  20.0,
                                                                  0.0);
    item->fill                                              =
        d_tests_scene2d_paint(0x000000u);
    item->opacity                                           = 0.5;

    for (uint32_t at = 0u; at < 2u; ++at)
    {
        const double size = (at == 0u) ? 10.0 : 0.0;

        d_scene2d_clip(d_scene2d_begin(&scene,
                                       0u,
                                       60.0,
                                       20.0 * (double)at),
                       size,
                       size,
                       0.0);
        d_scene2d_rect(&scene,
                       -5.0,
                       -5.0,
                       40.0,
                       40.0,
                       0.0)->fill = d_tests_scene2d_paint(0x0000C8u);
        d_scene2d_end(&scene);
    }

    D_TEST_EXPECT(!d_scene2d_to_surface(&scene,
                                        NULL,
                                        &pixels));
    D_TEST_EXPECT(pixels.pixels == NULL);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        NULL,
                                        &pixels));
    D_TEST_EXPECT( (pixels.width == 100u) &&
                   (pixels.height == 60u) );
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              20u,
                                              20u,
                                              0xC80000u,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              5u,
                                              5u,
                                              0xFFFFFFu,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              50u,
                                              20u,
                                              0x808080u,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              75u,
                                              15u,
                                              0x0000C8u,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              85u,
                                              15u,
                                              0xFFFFFFu,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              75u,
                                              35u,
                                              0xFFFFFFu,
                                              255u));
    d_surface2d_release(&pixels);
    d_scene2d_draw_options_init(&options);
    options.scale      = 2.0;
    options.background = false;
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        &options,
                                        &pixels));
    D_TEST_EXPECT( (pixels.width == 200u) &&
                   (pixels.height == 120u) );
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              40u,
                                              40u,
                                              0xC80000u,
                                              255u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              5u,
                                              5u,
                                              0x000000u,
                                              0u));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&pixels,
                                              100u,
                                              40u,
                                              0x000000u,
                                              128u));
    d_surface2d_release(&pixels);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_draw_camera
  - a scene drawn a whole number of units to one side is the same pixels, moved
  - what is past the surface is not drawn, and what is on it already is left
    where nothing is
*/
bool
d_tests_scene2d_draw_camera(void)
{
    struct dj_scene2d              scene;  // filled before they are read
    struct dj_surface2d            whole;
    struct dj_surface2d            part;
    struct dj_scene2d_draw_options options;
    bool                           same = true;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        NULL,
                                        &whole));
    D_TEST_REQUIRE(d_surface2d_init(&part,
                                    200u,
                                    150u));

    const struct dj_affine2d by = d_affine2d_make_translate(-400.0,
                                                            -10.0);

    D_TEST_EXPECT(d_scene2d_draw(&scene,
                                 &by,
                                 NULL,
                                 &part));

    for (uint32_t y = 0u; y < 150u; ++y)
    {
        same = ( (memcmp(
                      part.pixels + (y * part.stride),
                      whole.pixels + ((size_t)(y + 10u) * whole.stride) + 1600u,
                      800u) == 0) &&
                 (same) );
    }

    D_TEST_EXPECT(same);

    // far from all there is, nothing is laid over what was there
    d_scene2d_draw_options_init(&options);
    options.background = false;
    d_surface2d_clear(&part,
                      d_color_rgba_u8_from_rgb_hex(0x123456u));

    const struct dj_affine2d far = d_affine2d_make_translate(5000.0,
                                                             0.0);

    D_TEST_EXPECT(d_scene2d_draw(&scene,
                                 &far,
                                 &options,
                                 &part));
    D_TEST_EXPECT(d_internal_tests_scene2d_is(&part,
                                              100u,
                                              75u,
                                              0x123456u,
                                              255u));
    d_surface2d_release(&part);
    d_surface2d_release(&whole);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_draw_item
  - every item at the scene's own level, drawn after the one before it, is the
    scene
  - no pixel is painted outside the box an item says it may paint in
*/
bool
d_tests_scene2d_draw_item(void)
{
    struct dj_scene2d              scene;  // filled before they are read
    struct dj_surface2d            whole;
    struct dj_surface2d            each;
    struct dj_surface2d            alone;
    struct dj_scene2d_draw_options options;
    const struct dj_affine2d       by     = d_affine2d_make_translate(0.0,
                                                                      0.0);
    bool                           within = true;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));
    d_scene2d_draw_options_init(&options);
    options.background = false;
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        &options,
                                        &whole));
    D_TEST_REQUIRE( (d_surface2d_init(&each,
                                      whole.width,
                                      whole.height)) &&
                    (d_surface2d_init(&alone,
                                      whole.width,
                                      whole.height)) );

    for (uint32_t at = 1u; at < scene.item_count; at = scene.items[at].end)
    {
        const struct dj_scene2d_item* const item = &scene.items[at];
        const struct dj_rect2d              box  = d_scene2d_extent(&scene,
                                                                    item,
                                                                    by,
                                                                    &options);

        D_TEST_EXPECT(d_scene2d_draw_item(&scene,
                                          item,
                                          by,
                                          &options,
                                          &each));
        memset(alone.pixels,
               0,
               alone.stride * alone.height);
        D_TEST_EXPECT(d_scene2d_draw_item(&scene,
                                          item,
                                          by,
                                          &options,
                                          &alone));

        for (uint32_t y = 0u; y < alone.height; ++y)
        {
            for (uint32_t x = 0u; x < alone.width; ++x)
            {
                const bool in = ( ((double)x + 1.0 > box.x0)  &&
                                  ((double)x < box.x1)        &&
                                  ((double)y + 1.0 > box.y0)  &&
                                  ((double)y < box.y1) );

                within = ( (within) &&
                           ( (in) ||
                             (d_surface2d_pixel(&alone,
                                                x,
                                                y).a == 0u) ) );
            }
        }
    }

    D_TEST_EXPECT(within);
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&whole,
                                                 &each) == 0);
    d_surface2d_release(&alone);
    d_surface2d_release(&each);
    d_surface2d_release(&whole);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_draw_words
  - a text ends where the scene says it does, at whichever end its anchor is
  - without the fit it is as wide as its letters
  - a shadow is cast only where shadows are asked for
*/
bool
d_tests_scene2d_draw_words(void)
{
    struct dj_scene2d              scene;  // filled before they are read
    struct dj_surface2d            pixels;
    struct dj_scene2d_draw_options options;
    size_t                         ends[2] = { 0u, 0u };

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       300.0,
                       40.0);

    struct dj_scene2d_item* const word = d_scene2d_text(&scene,
                                                        290.0,
                                                        28.0,
                                                        "wide words",
                                                        10u,
                                                        24.0,
                                                        400,
                                                        D_SCENE2D_ANCHOR_END);

    word->fill = d_tests_scene2d_paint(0x000000u);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    d_scene2d_draw_options_init(&options);

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        options.fit = (way == 0u);
        D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                            &options,
                                            &pixels));

        size_t first = pixels.width;

        for (size_t at = 0u; at < (pixels.width * pixels.height); ++at)
        {
            const size_t x = at % pixels.width;

            if (d_surface2d_pixel(&pixels,
                                  x,
                                  at / pixels.width).a > 128u)
            {
                first     = (x < first) ? x : first;
                ends[way] = (x > ends[way]) ? x : ends[way];
            }
        }

        D_TEST_EXPECT( (ends[way] > 280u) &&
                       (ends[way] <= 290u) );
        D_TEST_EXPECT( (way == 1u) ||
                       ((double)first >= scene.boxes[1].x0 - 1.0) );
        D_TEST_EXPECT( (way == 1u) ||
                       ((double)first <= scene.boxes[1].x0 + 4.0) );
        d_surface2d_release(&pixels);
    }

    d_scene2d_clear(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       60.0,
                       60.0);

    struct dj_scene2d_item* const box = d_scene2d_rect(&scene,
                                                       10.0,
                                                       10.0,
                                                       20.0,
                                                       20.0,
                                                       0.0);

    box->fill = d_tests_scene2d_paint(0xFFFFFFu);
    d_scene2d_shadow(&scene,
                     box,
                     15.0,
                     15.0,
                     2.0,
                     d_color_rgba_u8_from_rgb_hex(0x000000u));
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    options.fit = true;
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        &options,
                                        &pixels));
    D_TEST_EXPECT(d_surface2d_pixel(&pixels,
                                    38u,
                                    38u).a > 200u);
    d_surface2d_release(&pixels);
    options.shadows = false;
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        &options,
                                        &pixels));
    D_TEST_EXPECT(d_surface2d_pixel(&pixels,
                                    38u,
                                    38u).a == 0u);
    d_surface2d_release(&pixels);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_draw_file
  - a scene drawn twice is the same pixels, and its file is a PNG of its size
  - a picture larger than the limit is drawn that much smaller, and a scene that
    shows nothing has none
*/
bool
d_tests_scene2d_draw_file(void)
{
    static struct dj_tests_scene2d_text file;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_surface2d                 first;
    struct dj_surface2d                 second;
    struct dj_scene2d_draw_options      options;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));
    D_TEST_REQUIRE( (d_scene2d_to_surface(&scene,
                                          NULL,
                                          &first)) &&
                    (d_scene2d_to_surface(&scene,
                                          NULL,
                                          &second)) );
    D_TEST_EXPECT( (first.width == 640u) &&
                   (first.height == 420u) );
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&first,
                                                 &second) == 0);
    D_TEST_EXPECT(d_scene2d_write_png(&scene,
                                      NULL,
                                      d_tests_scene2d_sink(&file)));
    D_TEST_EXPECT( (file.size > 1000u) &&
                   (memcmp(file.text,
                           "\x89PNG\r\n\x1A\n",
                           8u) == 0) );

    // how wide and how high it is, the first of what it says
    D_TEST_EXPECT(memcmp(file.text + 16u,
                         "\0\0\x02\x80\0\0\x01\xA4",
                         8u) == 0);
    d_scene2d_draw_options_init(&options);
    options.limit = 320u;
    d_surface2d_release(&second);
    D_TEST_REQUIRE(d_scene2d_to_surface(&scene,
                                        &options,
                                        &second));
    D_TEST_EXPECT( (second.width == 320u) &&
                   (second.height == 210u) );
    d_scene2d_clear(&scene);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(!d_scene2d_write_png(&scene,
                                       NULL,
                                       d_tests_scene2d_sink(&file)));
    d_surface2d_release(&second);
    d_surface2d_release(&first);
    d_scene2d_release(&scene);

    return true;
}
