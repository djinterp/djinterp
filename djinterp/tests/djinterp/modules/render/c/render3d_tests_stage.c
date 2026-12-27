/*******************************************************************************
* djinterp [render]                                       render3d_tests_stage.c
*
* The 3D suite, block "stage": the eye that looks at a box, and a stage drawn by
* C's own painter.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests_stage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render3d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs, fmin
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // memcmp
// tested
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_to_linear
#include "../../../../../inc/djinterp/modules/render/c/lens3d.h"  // dj_lens3d
#include "../../../../../inc/djinterp/modules/render/c/stage3d.h"  // dj_stage3d
#include "../../../../../inc/djinterp/modules/render/c/stage3d_plain.h"  // d_stage3d_painter_plain
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw.h"  // d_scene2d_to_surface
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// WIDTH, HEIGHT
//   constants: how large the pictures here are.
#define WIDTH  160u
#define HEIGHT 120u

/**
 * @brief Puts a solid on a stage, moved to its place.
 *
 * @param[in,out] _stage    the stage.
 * @param[in,out] _mesh     the solid, which the stage takes.
 * @param[in]     _at       its place.
 * @param[in]     _surface  how it looks.
 * @param[in]     _picked   whether a line is about it.
 * @return true, or false without memory.
 */
static
bool
d_internal_tests_render3d_put(
    struct dj_stage3d*        _stage,
    struct dj_mesh3d*         _mesh,
    struct dj_vec3d           _at,
    struct dj_stage3d_surface _surface,
    bool                      _picked
)
{
    d_mesh3d_place(_mesh,
                   0u,
                   d_vec3d_make(0.0,
                                0.0,
                                0.0),
                   _at);

    return d_stage3d_add(_stage,
                         _mesh,
                         _surface,
                         _picked);
}

/**
 * @brief Makes a stage with a red ball before a blue box, on a floor; and
 *        before both a green pane as opaque as is said.
 *
 * @param[in] _turn     from how far round it is looked at, in degrees.
 * @param[in] _picked   whether a line is about the ball.
 * @param[in] _opacity  the pane's; less than 0 for no pane.
 * @return the stage, for d_stage3d_free; NULL without memory.
 */
static
struct dj_stage3d*
d_internal_tests_render3d_stage(
    double _turn,
    bool   _picked,
    double _opacity
)
{
    struct dj_stage3d* const  stage = d_stage3d_new(NULL);
    struct dj_stage3d_eye     eye   = d_stage3d_eye_plain();
    struct dj_stage3d_surface pane  =
        d_stage3d_surface_flat(d_color_rgba_u8_from_rgb_hex(0x00FF00u));
    struct dj_mesh3d          mesh;

    if (!stage)
    {
        return NULL;
    }

    d_mesh3d_init(&mesh);
    d_mesh3d_add_ball(&mesh,
                      0.5,
                      24u);
    d_internal_tests_render3d_put(
        stage,
        &mesh,
        d_vec3d_make(0.0,
                     0.0,
                     2.0),
        d_stage3d_surface_of(d_color_rgba_u8_from_rgb_hex(0xE02020u)),
        _picked);
    d_mesh3d_init(&mesh);
    d_mesh3d_add_box(&mesh,
                     d_vec3d_make(2.0,
                                  1.0,
                                  1.0));
    d_internal_tests_render3d_put(
        stage,
        &mesh,
        d_vec3d_make(0.0,
                     0.0,
                     -2.0),
        d_stage3d_surface_of(d_color_rgba_u8_from_rgb_hex(0x2040E0u)),
        false);

    if (_opacity >= 0.0)
    {
        pane.opacity = _opacity;
        pane.over    = true;
        d_mesh3d_init(&mesh);
        d_mesh3d_add_box(&mesh,
                         d_vec3d_make(1.6,
                                      1.0,
                                      0.1));
        d_internal_tests_render3d_put(stage,
                                      &mesh,
                                      d_vec3d_make(0.4,
                                                   0.0,
                                                   2.6),
                                      pane,
                                      false);
    }

    eye.turn = _turn;
    eye.tilt = 5.0;
    d_stage3d_look(stage,
                   d_vec3d_make(-1.0,
                                -0.5,
                                -2.5),
                   d_vec3d_make(1.0,
                                0.5,
                                2.5),
                   &eye,
                   (double)WIDTH,
                   (double)HEIGHT,
                   d_color_rgba_u8_from_rgb_hex(0xFFFFFFu),
                   d_color_rgba_u8_from_rgb_hex(0x000000u));

    return stage;
}

/**
 * @brief The pixel of a surface where a point of a stage is.
 *
 * @param[in] _stage  the stage.
 * @param[in] _on     the surface.
 * @param[in] _point  the point.
 * @return its four bytes.
 */
static
const uint8_t*
d_internal_tests_render3d_pixel(
    const struct dj_stage3d*   _stage,
    const struct dj_surface2d* _on,
    struct dj_vec3d            _point
)
{
    const struct dj_point2d at = d_stage3d_place(_stage,
                                                 _point);

    return _on->pixels + ((size_t)at.y * _on->stride) + ((size_t)at.x * 4u);
}

/**
 * @brief How many pixels are partly clear, and how many are black.
 *
 * @param[in]  _on     the surface, its rows one after another.
 * @param[out] _part   how many are partly clear.
 * @param[out] _black  how many are black.
 */
static
void
d_internal_tests_render3d_count(
    const struct dj_surface2d* _on,
    size_t*                    _part,
    size_t*                    _black
)
{
    *_part  = 0u;
    *_black = 0u;

    for (size_t at = 0u; at < (_on->width * _on->height); ++at)
    {
        const uint8_t* const pixel = &_on->pixels[at * 4u];

        *_part  += ( (pixel[3] > 0u) &&
                     (pixel[3] < 200u) ) ? 1u : 0u;
        *_black += ( (pixel[3] == 255u)  &&
                     (pixel[0] < 12u)    &&
                     (pixel[1] < 12u)    &&
                     (pixel[2] < 12u) ) ? 1u : 0u;
    }

    return;
}

/**
 * @brief How much light a wall of chalk says is on it.
 *
 * @param[in] _rgb    the wall's colour, a grey.
 * @param[in] _shade  whether it has the colour from a run of them, all the
 *                    same, and not as its own.
 * @return the light that is thrown back over what its colour would throw back
 *         of all there could be; less than 0 without memory.
 */
static
double
d_internal_tests_render3d_lit(
    uint32_t _rgb,
    bool     _shade
)
{
    const struct dj_color_rgba_u8 color = d_color_rgba_u8_from_rgb_hex(_rgb);
    struct dj_stage3d* const      stage = d_stage3d_new(NULL);
    struct dj_stage3d_surface     chalk =
        d_stage3d_surface_of((_shade)
                             ? d_color_rgba_u8_from_rgb_hex(0xFF0000u)
                             : color);
    struct dj_stage3d_eye         eye   = d_stage3d_eye_plain();
    // filled before it is read
    struct dj_color_rgba_u8       ramp[D_STAGE3D_RAMP];
    struct dj_surface2d           drawn;  // filled before it is read
    struct dj_mesh3d              mesh;

    if ( (!stage) ||
         (!d_surface2d_init(&drawn,
                            WIDTH,
                            HEIGHT)) )
    {
        d_stage3d_free(stage);

        return -1.0;
    }

    d_mesh3d_init(&mesh);
    d_mesh3d_add_box(&mesh,
                     d_vec3d_make(2.0,
                                  1.5,
                                  0.2));

    if (_shade)
    {
        for (size_t at = 0u; at < D_STAGE3D_RAMP; ++at)
        {
            ramp[at] = color;
        }

        d_stage3d_colors(stage,
                         ramp);
        d_mesh3d_shaded(&mesh);
    }

    chalk.roughness = 1.0;
    chalk.specular  = 0.0;
    eye.turn        = 0.0;
    eye.tilt        = 0.0;
    eye.floor       = false;
    d_internal_tests_render3d_put(stage,
                                  &mesh,
                                  d_vec3d_make(0.0,
                                               0.0,
                                               0.0),
                                  chalk,
                                  false);
    d_stage3d_look(stage,
                   d_vec3d_make(-1.0,
                                -0.75,
                                -0.1),
                   d_vec3d_make(1.0,
                                0.75,
                                0.1),
                   &eye,
                   (double)WIDTH,
                   (double)HEIGHT,
                   d_color_rgba_u8_from_rgb_hex(0xFFFFFFu),
                   d_color_rgba_u8_from_rgb_hex(0x000000u));

    double light = -1.0;

    if (d_stage3d_draw(stage,
                       &drawn))
    {
        const uint8_t* const       pixel = d_internal_tests_render3d_pixel(
                                               stage,
                                               &drawn,
                                               d_vec3d_make(0.0,
                                                            0.0,
                                                            0.1));
        const struct dj_color_rgba back  =
            d_color_rgba_u8_to_linear(d_color_rgba_u8_make(pixel[0],
                                                           pixel[1],
                                                           pixel[2],
                                                           pixel[3]));

        light = (double)back.r / (double)d_color_rgba_u8_to_linear(color).r;
    }

    d_stage3d_free(stage);
    d_surface2d_release(&drawn);

    return light;
}

/*
d_tests_render3d_stage_lens
  - from any side every corner is in the picture, by the edge that is asked
  - one that is to be turned is as large as lets it stay in the picture the
    whole way round
  - what is looked at is in the middle, as far off as the eye is
*/
bool
d_tests_render3d_stage_lens(void)
{
    const struct dj_vec3d low   = d_vec3d_make(-1.0,
                                               0.0,
                                               -2.0);
    const struct dj_vec3d high  = d_vec3d_make(3.0,
                                               1.0,
                                               1.0);
    struct dj_lens3d      lens;  // filled before it is read
    double                least = 1e9;
    bool                  seen  = true;

    for (uint32_t turn = 0u; turn < 360u; turn += 15u)
    {
        d_lens3d_frame(&lens,
                       low,
                       high,
                       (double)turn * D_TESTS_RENDER3D_PI / 180.0,
                       0.4,
                       0.6,
                       640.0,
                       440.0,
                       20.0);

        for (uint32_t corner = 0u; corner < 8u; ++corner)
        {
            const struct dj_vec3d point  = d_vec3d_make(
                ((corner & 1u) != 0u) ? high.x : low.x,
                ((corner & 2u) != 0u) ? high.y : low.y,
                ((corner & 4u) != 0u) ? high.z : low.z);
            const struct dj_vec3d at     = d_lens3d_project(&lens,
                                                            point,
                                                            640.0,
                                                            440.0);
            const double          across = fmin(at.x,
                                                640.0 - at.x);
            const double          down   = fmin(at.y,
                                                440.0 - at.y);

            seen  = ( (seen)            &&
                      (at.z > 0.0)      &&
                      (across >= 19.9)  &&
                      (down >= 19.9) );
            least = fmin(least,
                         fmin(across,
                              down));
        }
    }

    D_TEST_EXPECT(seen);
    D_TEST_EXPECT(least < 30.0);

    const struct dj_vec3d middle = d_lens3d_project(&lens,
                                                    lens.target,
                                                    640.0,
                                                    440.0);

    D_TEST_EXPECT( (fabs(middle.x - 320.0) < 1e-6)  &&
                   (fabs(middle.y - 220.0) < 1e-6)  &&
                   (fabs(middle.z - lens.distance) < 1e-6) );

    return true;
}

/*
d_tests_render3d_stage_before
  - the ball is before the box, and the box before the ball from the other side
  - nothing is drawn where nothing is
*/
bool
d_tests_render3d_stage_before(void)
{
    const struct dj_vec3d ball  = d_vec3d_make(0.0,
                                               0.0,
                                               2.0);
    const struct dj_vec3d box   = d_vec3d_make(0.0,
                                               0.0,
                                               -2.0);
    struct dj_surface2d   drawn;  // filled before it is read
    struct dj_stage3d*    stage = d_internal_tests_render3d_stage(0.0,
                                                                  false,
                                                                  -1.0);

    D_TEST_REQUIRE( (stage != NULL) &&
                    (stage->painter == d_stage3d_painter_plain()) );
    D_TEST_REQUIRE(d_surface2d_init(&drawn,
                                    WIDTH,
                                    HEIGHT));
    D_TEST_EXPECT(d_stage3d_depth(stage,
                                  ball) < d_stage3d_depth(stage,
                                                          box));
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &drawn));

    const uint8_t* const before = d_internal_tests_render3d_pixel(stage,
                                                                  &drawn,
                                                                  box);

    D_TEST_EXPECT( (before[0] > (before[2] + 60u)) &&
                   (before[3] == 255u) );
    D_TEST_EXPECT(drawn.pixels[3] == 0u);
    d_stage3d_free(stage);
    stage = d_internal_tests_render3d_stage(180.0,
                                            false,
                                            -1.0);
    D_TEST_REQUIRE(stage != NULL);
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &drawn));

    const uint8_t* const behind = d_internal_tests_render3d_pixel(stage,
                                                                  &drawn,
                                                                  ball);

    D_TEST_EXPECT( (behind[2] > (behind[0] + 60u)) &&
                   (behind[3] == 255u) );
    d_stage3d_free(stage);
    d_surface2d_release(&drawn);

    return true;
}

/*
d_tests_render3d_stage_over
  - one that is not to be seen leaves everything as it was
  - half of one has half of itself, and all of one all
  - a surface has each colour multiplied by its alpha
*/
bool
d_tests_render3d_stage_over(void)
{
    static const double   PANES[4] = { -1.0, 0.0, 0.5, 1.5 };
    const struct dj_vec3d ball     = d_vec3d_make(0.0,
                                                  0.0,
                                                  2.0);
    const struct dj_vec3d beside   = d_vec3d_make(1.1,
                                                  0.0,
                                                  2.6);
    struct dj_surface2d   drawn[4];
    uint8_t               on[4][4];
    uint8_t               by[4][4];

    for (size_t at = 0u; at < 4u; ++at)
    {
        struct dj_stage3d* const stage = d_internal_tests_render3d_stage(
                                             0.0,
                                             false,
                                             PANES[at]);

        D_TEST_REQUIRE( (stage != NULL) &&
                        (d_surface2d_init(&drawn[at],
                                          WIDTH,
                                          HEIGHT)) );
        D_TEST_EXPECT(d_stage3d_draw(stage,
                                     &drawn[at]));

        for (size_t each = 0u; each < 4u; ++each)
        {
            on[at][each] = d_internal_tests_render3d_pixel(stage,
                                                           &drawn[at],
                                                           ball)[each];
            by[at][each] = d_internal_tests_render3d_pixel(stage,
                                                           &drawn[at],
                                                           beside)[each];
        }

        d_stage3d_free(stage);
    }

    D_TEST_EXPECT(memcmp(drawn[0].pixels,
                         drawn[1].pixels,
                         drawn[0].stride * HEIGHT) == 0);
    D_TEST_EXPECT( (on[2][1] > (on[0][1] + 60u))  &&
                   (on[2][0] > 60u)               &&
                   (on[2][3] == 255u) );
    D_TEST_EXPECT( (by[0][3] == 0u)   &&
                   (by[2][3] > 120u)  &&
                   (by[2][3] < 136u) );
    D_TEST_EXPECT( (by[2][1] == by[2][3]) &&
                   (by[2][0] == 0u) );
    D_TEST_EXPECT( (on[3][0] == 0u)    &&
                   (on[3][1] == 255u)  &&
                   (on[3][3] == 255u)  &&
                   (by[3][3] == 255u) );

    for (size_t at = 0u; at < 4u; ++at)
    {
        d_surface2d_release(&drawn[at]);
    }

    return true;
}

/*
d_tests_render3d_stage_floor
  - there are shadows where there is a floor, and none without
  - there is a line about what is picked, in the ink that is asked, and none
    otherwise
*/
bool
d_tests_render3d_stage_floor(void)
{
    struct dj_surface2d drawn;  // filled before it is read
    struct dj_stage3d*  stage = d_internal_tests_render3d_stage(-30.0,
                                                                false,
                                                                -1.0);
    size_t              part  = 0u;
    size_t              black = 0u;
    size_t              none  = 0u;

    D_TEST_REQUIRE( (stage != NULL) &&
                    (d_surface2d_init(&drawn,
                                      WIDTH,
                                      HEIGHT)) );
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &drawn));
    d_internal_tests_render3d_count(&drawn,
                                    &part,
                                    &black);
    D_TEST_EXPECT( (part > 150u) &&
                   (black == 0u) );

    // with no floor there is no shadow, but edges that are partly clear
    stage->eye.floor = false;
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &drawn));
    d_internal_tests_render3d_count(&drawn,
                                    &none,
                                    &black);
    D_TEST_EXPECT(none < (part * 2u / 3u));
    d_stage3d_free(stage);
    stage = d_internal_tests_render3d_stage(-30.0,
                                            true,
                                            -1.0);
    D_TEST_REQUIRE(stage != NULL);
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &drawn));
    d_internal_tests_render3d_count(&drawn,
                                    &part,
                                    &black);
    D_TEST_EXPECT(black > 20u);
    d_stage3d_free(stage);
    d_surface2d_release(&drawn);

    return true;
}

/*
d_tests_render3d_stage_light
  - a colour is lit as light, and what is seen of it written as colours are: a
    white wall and one that is nearly black say that there is as much light on
    them, where the numbers of the one are along the bend of sRGB's curve and
    those of the other are on its straight end
  - so is a colour that comes from a run of them
*/
bool
d_tests_render3d_stage_light(void)
{
    const double white = d_internal_tests_render3d_lit(0xFFFFFFu,
                                                       false);
    const double black = d_internal_tests_render3d_lit(0x0A0A0Au,
                                                       false);

    // some of it, and not so much that it is cut
    D_TEST_EXPECT( (white > 0.3) &&
                   (white < 0.9) );

    // a tenth of what is nearly black is one of its ten steps
    D_TEST_EXPECT(fabs(white - black) < 0.08);
    D_TEST_EXPECT(fabs(white - d_internal_tests_render3d_lit(0xFFFFFFu,
                                                             true)) < 0.01);
    D_TEST_EXPECT(fabs(black - d_internal_tests_render3d_lit(0x0A0A0Au,
                                                             true)) < 0.01);

    return true;
}

/*
d_tests_render3d_stage_kept
  - whoever made the stage may be done with it, and the scene its picture is in
    too
  - no stage makes no picture
*/
bool
d_tests_render3d_stage_kept(void)
{
    struct dj_stage3d* const stage = d_internal_tests_render3d_stage(-30.0,
                                                                     false,
                                                                     -1.0);
    struct dj_picture2d      picture;  // filled before they are read
    struct dj_scene2d        scene;
    struct dj_scene2d        copy;
    struct dj_surface2d      alone;
    struct dj_surface2d      drawn;

    D_TEST_REQUIRE( (stage != NULL) &&
                    (d_surface2d_init(&alone,
                                      WIDTH,
                                      HEIGHT)) );
    D_TEST_EXPECT(d_stage3d_draw(stage,
                                 &alone));
    D_TEST_REQUIRE(d_stage3d_picture(stage,
                                     &picture));
    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       (double)WIDTH,
                       (double)HEIGHT);
    d_scene2d_picture(&scene,
                      0.0,
                      0.0,
                      (double)WIDTH,
                      (double)HEIGHT,
                      &picture);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    d_stage3d_free(stage);
    D_TEST_REQUIRE(d_scene2d_copy(&copy,
                                  &scene));
    d_scene2d_release(&scene);
    D_TEST_REQUIRE(d_scene2d_to_surface(&copy,
                                        NULL,
                                        &drawn));
    D_TEST_EXPECT( (drawn.width == WIDTH) &&
                   (memcmp(drawn.pixels,
                           alone.pixels,
                           alone.stride * HEIGHT) == 0) );
    d_surface2d_release(&drawn);
    d_surface2d_release(&alone);
    d_scene2d_release(&copy);
    D_TEST_EXPECT( (!d_stage3d_picture(NULL,
                                       &picture)) &&
                   (picture.state == NULL) );

    return true;
}

/*
d_tests_render3d_stage_outline
  - every point of the mesh is in its outline, moved by the corner of the
    picture
  - what is drawn of a ball is in its outline, and what is a little past that is
    not
*/
bool
d_tests_render3d_stage_outline(void)
{
    struct dj_stage3d* const stage  = d_internal_tests_render3d_stage(20.0,
                                                                      false,
                                                                      -1.0);
    const struct dj_point2d  corner = { 1000.0, 500.0 };
    struct dj_path2d         path;
    struct dj_rect2d         box;  // filled before it is read
    bool                     within = true;

    D_TEST_REQUIRE(stage != NULL);
    d_path2d_init(&path);

    const struct dj_mesh3d* const ball = &stage->parts[0].mesh;

    D_TEST_EXPECT(d_stage3d_outline(stage,
                                    ball,
                                    corner,
                                    &path,
                                    &box));

    for (uint32_t at = 0u; at < ball->point_count; ++at)
    {
        const struct dj_point2d place = d_stage3d_place(stage,
                                                        d_mesh3d_at(ball,
                                                                    at));
        const double            x     = corner.x + place.x;
        const double            y     = corner.y + place.y;

        within = ( (within)              &&
                   (x >= box.x0 - 1e-6)  &&
                   (x <= box.x1 + 1e-6)  &&
                   (y >= box.y0 - 1e-6)  &&
                   (y <= box.y1 + 1e-6) );
        within = ( (within) &&
                   ( (d_path2d_contains(&path,
                                        x,
                                        y,
                                        D_PATH2D_NONZERO,
                                        0.01)) ||
                     (d_path2d_distance(&path,
                                        x,
                                        y,
                                        0.01) < 1e-3) ) );
    }

    D_TEST_EXPECT(within);
    D_TEST_EXPECT(!d_path2d_contains(&path,
                                     box.x0 - 2.0,
                                     (box.y0 + box.y1) / 2.0,
                                     D_PATH2D_NONZERO,
                                     0.01));

    // a ball is round: the corners of its box are not in it
    D_TEST_EXPECT(!d_path2d_contains(&path,
                                     box.x0 + 0.5,
                                     box.y0 + 0.5,
                                     D_PATH2D_NONZERO,
                                     0.01));
    d_path2d_release(&path);
    d_stage3d_free(stage);

    return true;
}
