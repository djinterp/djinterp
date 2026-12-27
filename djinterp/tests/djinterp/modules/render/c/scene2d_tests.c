/*******************************************************************************
* djinterp [render]                                              scene2d_tests.c
*
* What the scenes' suite shares: a text for a sink, and a scene with something
* of everything in it.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <string.h>  // memcpy, memset, strlen, strstr


/**
 * @brief Takes bytes for a sink.
 *
 * @param[in] _context  the text.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return how many it took: all, or none where they do not fit.
 */
static
size_t
d_internal_tests_scene2d_take(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_tests_scene2d_text* text =
        (struct dj_tests_scene2d_text*)_context;

    if (_size > (D_TESTS_SCENE2D_TEXT_MOST - text->size))
    {
        return 0u;
    }

    memcpy(text->text + text->size,
           _data,
           _size);
    text->size            += _size;
    text->text[text->size] = '\0';

    return _size;
}

/*
d_tests_scene2d_sink
  The text is as long as nothing.
*/
struct dj_pack_sink
d_tests_scene2d_sink(
    struct dj_tests_scene2d_text* _text
)
{
    struct dj_pack_sink sink;  // filled before it is read

    _text->size    = 0u;
    _text->text[0] = '\0';
    sink.write     = &d_internal_tests_scene2d_take;
    sink.context   = _text;

    return sink;
}

/*
d_tests_scene2d_occurs
  From the end of one to the next.
*/
size_t
d_tests_scene2d_occurs(
    const char* _text,
    const char* _part
)
{
    size_t count = 0u;

    for (const char* at = strstr(_text,
                                 _part); at; at = strstr(at + strlen(_part),
                                                         _part))
    {
        ++count;
    }

    return count;
}

/*
d_tests_scene2d_paint
  A paint and no name.
*/
struct dj_scene2d_paint
d_tests_scene2d_paint(
    uint32_t _rgb
)
{
    return d_scene2d_paint_solid(d_color_rgba_u8_from_rgb_hex(_rgb),
                                 0u);
}

/**
 * @brief Adds gradients, corners and a hole.
 *
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_tests_scene2d_paints(
    struct dj_scene2d* _scene
)
{
    struct dj_scene2d_stop     stops[3];  // filled before they are read
    struct dj_scene2d_gradient out;
    struct dj_path2d           ring;
    struct dj_scene2d_item*    item = NULL;

    for (uint32_t at = 0u; at < 3u; ++at)
    {
        stops[at].at    = 0.5 * (double)at;
        stops[at].color =
            d_color_rgba_u8_from_rgb_hex((at == 0u)
                                         ? 0xFFF3B0u
                                         : (at == 1u)
                                         ? 0xE09F3Eu
                                         : 0x540B0Eu);
        stops[at].token = 0u;
    }

    memset(&out,
           0,
           sizeof(out));
    out.radial = true;
    out.from.x = 0.5;
    out.from.y = 0.5;
    out.radius = 0.5;

    const struct dj_scene2d_paint round = d_scene2d_gradient(_scene,
                                                             &out,
                                                             stops,
                                                             3u);

    d_scene2d_rect(_scene,
                   20.0,
                   20.0,
                   120.0,
                   80.0,
                   12.0)->fill = round;
    out.radial                                                  = false;
    out.in_space                                                = true;
    out.from.x                                                  = 160.0;
    out.from.y                                                  = 20.0;
    out.to.x                                                    = 280.0;
    out.to.y                                                    = 100.0;

    const struct dj_scene2d_paint along = d_scene2d_gradient(_scene,
                                                             &out,
                                                             stops,
                                                             3u);

    d_scene2d_rect(_scene,
                   160.0,
                   20.0,
                   120.0,
                   80.0,
                   12.0)->fill = along;
    item                                                         =
        d_scene2d_rect(_scene,
                       420.0,
                       20.0,
                       80.0,
                       80.0,
                       0.0);
    item->fill                                                   =
        d_tests_scene2d_paint(0x457B9Du);
    item->stroke                                                 =
        d_scene2d_stroke_of(d_tests_scene2d_paint(0x1D3557u),
                            4.0);
    d_scene2d_corners(_scene,
                      item,
                      0.0,
                      30.0,
                      5.0,
                      40.0);
    d_scene2d_shadow(_scene,
                     item,
                     6.0,
                     8.0,
                     14.0,
                     d_color_rgba_u8_make(0u,
                                          0u,
                                          0u,
                                          120u));

    // the way round it goes is the other: a hole
    d_path2d_init(&ring);
    d_path2d_add_ellipse(&ring,
                         570.0,
                         60.0,
                         40.0,
                         40.0);
    d_path2d_move_to(&ring,
                     590.0,
                     60.0);
    d_path2d_line_to(&ring,
                     570.0,
                     40.0);
    d_path2d_line_to(&ring,
                     550.0,
                     60.0);
    d_path2d_line_to(&ring,
                     570.0,
                     80.0);
    d_path2d_close(&ring);
    d_scene2d_path(_scene,
                   &ring)->fill = d_tests_scene2d_paint(0xE76F51u);
    d_path2d_release(&ring);

    return;
}

/**
 * @brief Adds clear groups, and groups held to a box.
 *
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_tests_scene2d_groups(
    struct dj_scene2d* _scene
)
{
    struct dj_scene2d_item* item = d_scene2d_begin(_scene,
                                                   101u,
                                                   20.0,
                                                   130.0);

    // what overlaps in it is laid down once
    item->opacity                                           = 0.5;
    d_scene2d_rect(_scene,
                   0.0,
                   0.0,
                   70.0,
                   60.0,
                   0.0)->fill = d_tests_scene2d_paint(0xD62828u);
    item                                                    = d_scene2d_circle(
                                                                  _scene,
                                                                  70.0,
                                                                  40.0,
                                                                  35.0);
    item->fill                                              =
        d_tests_scene2d_paint(0x003049u);
    item->stroke                                            =
        d_scene2d_stroke_of(d_tests_scene2d_paint(0xFCBF49u),
                            6.0);
    d_scene2d_end(_scene);
    item = d_scene2d_begin(_scene,
                           102u,
                           290.0,
                           170.0);
    d_scene2d_transform(_scene,
                        item,
                        d_affine2d_make_rotate(0.35));
    d_scene2d_clip(item,
                   110.0,
                   70.0,
                   18.0);
    d_scene2d_rect(_scene,
                   -20.0,
                   -20.0,
                   200.0,
                   200.0,
                   0.0)->fill = d_tests_scene2d_paint(0xCAF0F8u);

    for (int each = 0; each < 14; ++each)
    {
        const double at = 12.0 * (double)each;

        d_scene2d_line(_scene,
                       at - 30.0,
                       -10.0,
                       at + 30.0,
                       90.0)->stroke = d_scene2d_stroke_of(
                                           d_tests_scene2d_paint(0x0077B6u),
                                           3.0);
    }

    item          = d_scene2d_begin(_scene,
                                    103u,
                                    30.0,
                                    15.0);
    item->opacity = 0.8;
    d_scene2d_clip(item,
                   50.0,
                   40.0,
                   8.0);
    d_scene2d_rect(_scene,
                   -9.0,
                   -9.0,
                   99.0,
                   99.0,
                   0.0)->fill = d_tests_scene2d_paint(0xFFB703u);
    d_scene2d_end(_scene);
    d_scene2d_end(_scene);

    return;
}

/**
 * @brief Adds dashes, ends and joins, words, and a picture of four pixels.
 *
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_tests_scene2d_lines(
    struct dj_scene2d* _scene
)
{
    static const double     DASHES[4] = { 14.0, 6.0, 3.0, 6.0 };
    struct dj_path2d        curve;
    struct dj_surface2d     pixels;  // filled before they are read
    struct dj_picture2d     picture;
    struct dj_scene2d_item* item      = NULL;

    d_path2d_init(&curve);
    d_path2d_move_to(&curve,
                     560.0,
                     130.0);
    d_path2d_cubic_to(&curve,
                      640.0,
                      130.0,
                      540.0,
                      210.0,
                      620.0,
                      210.0);
    item         = d_scene2d_path(_scene,
                                  &curve);
    item->stroke = d_scene2d_stroke_round(d_tests_scene2d_paint(0x1982C4u),
                                          6.0);
    d_path2d_release(&curve);
    item         = d_scene2d_line(_scene,
                                  430.0,
                                  225.0,
                                  620.0,
                                  225.0);
    item->stroke = d_scene2d_stroke_of(d_tests_scene2d_paint(0xFF595Eu),
                                       4.0);
    d_scene2d_dash(_scene,
                   &item->stroke,
                   DASHES,
                   4u);
    item       = d_scene2d_text(_scene,
                                30.0,
                                380.0,
                                "R&D <3",
                                6u,
                                20.0,
                                700,
                                D_SCENE2D_ANCHOR_START);
    item->fill = d_tests_scene2d_paint(0x222222u);
    item->ref  = 104u;

    if (!d_surface2d_init(&pixels,
                          2u,
                          2u))
    {
        return;
    }

    for (uint32_t at = 0u; at < 4u; ++at)
    {
        unsigned char* const to =
            pixels.pixels + ((at / 2u) * pixels.stride) +
            ((size_t)(at % 2u) * 4u);

        to[0] = (unsigned char)(60u * at);
        to[1] = (unsigned char)(255u - (60u * at));
        to[2] = 90u;
        to[3] = 255u;
    }

    if (d_picture2d_of_surface(&pixels,
                               false,
                               &picture))
    {
        d_scene2d_picture(_scene,
                          200.0,
                          240.0,
                          80.0,
                          80.0,
                          &picture)->ref = 105u;
    }

    d_surface2d_release(&pixels);

    return;
}

/*
d_tests_scene2d_every
  Six hundred and forty by four hundred and twenty, on paper.
*/
bool
d_tests_scene2d_every(
    struct dj_scene2d* _scene
)
{
    d_scene2d_init(_scene);
    d_scene2d_set_view(_scene,
                       0.0,
                       0.0,
                       640.0,
                       420.0);
    d_scene2d_set_title(_scene,
                        "every paint",
                        11u);
    _scene->background = d_tests_scene2d_paint(0xFFFFFFu);
    d_internal_tests_scene2d_paints(_scene);
    d_internal_tests_scene2d_groups(_scene);
    d_internal_tests_scene2d_lines(_scene);

    return d_scene2d_finish(_scene);
}
