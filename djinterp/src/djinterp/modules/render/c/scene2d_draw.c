/*******************************************************************************
* djinterp [render]                                               scene2d_draw.c
*
*   A walk through the scene, each item an outline that is filled and stroked
* (scene2d_draw.h). A group that is clear, or held to a box, is a frame: a
* surface of its own, or a mask, for as long as the walk is in it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_draw.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw.h"  // its header
// std
#include <math.h>    // ceil, floor, fmax, fmin, hypot, sqrt
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // free, malloc
// djinterp
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode_ex
#include "../../../../../inc/djinterp/modules/render/c/font2d.h"  // dj_font2d
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/png.h"  // d_png_write
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"  // dj_raster2d
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
#include "./render_room.h"  // d_render_internal_room
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  DRAWING
//==============================================================================

// NEAR_MOST, NEAR_LEAST
//   constants: how many pixels a picture is asked for at most: so many times
// those of what it is drawn on, and of one that is as small as this. One that
// is nearer than that is mostly out of sight, and is enlarged.
#define NEAR_MOST  16.0
#define NEAR_LEAST 65536.0

// dj_internal_draw_frame
//   struct: what is drawn on, and what holds it in, from when a group begins
// until it ends. The surface, the raster and the mask are its own where the
// group needs them, and otherwise those of the frame before.
struct dj_internal_draw_frame
{
    struct dj_internal_draw_frame* before;
    uint32_t                       group;    // whose it is
    struct dj_raster2d*            raster;
    const struct dj_mask2d*        clip;     // NULL for none
    long                           x;        // the raster's near corner, in the
    long                           y;        // pixels of the first frame
    double                         opacity;  // of its own surface, laid down
    bool                           apart;    // it has one
    bool                           held;     // it has a clip of its own
    struct dj_surface2d            own_surface;
    struct dj_raster2d             own_raster;
    struct dj_mask2d               own_clip;
};

// dj_internal_draw_painter
//   struct: a scene being drawn: the frames, and memory that is kept from one
// item to the next.
struct dj_internal_draw_painter
{
    const struct dj_scene2d*              scene;
    const struct dj_scene2d_draw_options* options;
    struct dj_internal_draw_frame*        top;
    struct dj_path2d                      path;
    struct dj_paint2d_stop*               stops;
    uint32_t                              stop_room;
    bool                                  lost;
};

/**
 * @brief From an item's space to the pixels of the frame that is drawn on.
 *
 * @param[in] _painter  the painter.
 * @param[in] _by       from the item's space to the first frame's pixels.
 * @return the transform.
 */
static
struct dj_affine2d
d_internal_draw_by(
    const struct dj_internal_draw_painter* _painter,
    const struct dj_affine2d*              _by
)
{
    struct dj_affine2d by = *_by;

    by.e -= (double)_painter->top->x;
    by.f -= (double)_painter->top->y;

    return by;
}

/**
 * @brief How far from its box an item may be painted, in its own space: by its
 *        line, or by letters that hang below theirs.
 *
 * @param[in] _item  the item.
 * @return the distance.
 */
static
double
d_internal_draw_item_reach(
    const struct dj_scene2d_item* _item
)
{
    const double line  =
        (d_scene2d_stroke_draws(&_item->stroke)) ? _item->stroke.width : 0.0;
    const double miter =
        (_item->stroke.join == D_PATH2D_JOIN_MITER) ? 2.0 : 0.75;

    return (line * miter) + ( (_item->shape == D_SCENE2D_SHAPE_TEXT)
                              ? (0.4 * _item->em)
                              : 0.0);
}

/**
 * @brief The pixels an item may be painted on, and all that is in it.
 *
 * @param[in] _painter  the painter.
 * @param[in] _at       the item's number.
 * @param[in] _by       from the space the item is in to the first frame's
 *                      pixels.
 * @return the box, in the pixels of the first frame; one that holds nothing
 *         where nothing is painted.
 */
static
struct dj_rect2d
d_internal_draw_extent(
    const struct dj_internal_draw_painter* _painter,
    uint32_t                               _at,
    const struct dj_affine2d*              _by
)
{
    const struct dj_scene2d* scene  = _painter->scene;
    const uint32_t           around = scene->items[_at].parent;
    struct dj_rect2d         all    = d_rect2d_none();

    for (uint32_t at = _at; at < scene->items[_at].end; ++at)
    {
        const struct dj_scene2d_item* item = &scene->items[at];
        struct dj_rect2d              box  = scene->boxes[at];
        struct dj_affine2d            by   = d_affine2d_identity();

        if ( (item->shape == D_SCENE2D_SHAPE_GROUP) ||
             (d_rect2d_is_none(box)) )
        {
            continue;
        }

        const double reach = d_internal_draw_item_reach(item);

        box = d_rect2d_add(d_rect2d_add(box,
                                        box.x0 - reach,
                                        box.y0 - reach),
                           box.x1 + reach,
                           box.y1 + reach);

        if ( (item->shadow != 0u) &&
             (_painter->options->shadows) )
        {
            const struct dj_scene2d_shadow* shadow =
                &scene->shadows[item->shadow - 1u];
            const double                    spread = 1.5 * fmax(0.0,
                                                                shadow->blur);
            const struct dj_rect2d          cast   = box;

            box = d_rect2d_add(d_rect2d_add(box,
                                            cast.x0 + shadow->dx - spread,
                                            cast.y0 + shadow->dy - spread),
                               cast.x1 + shadow->dx + spread,
                               cast.y1 + shadow->dy + spread);
        }

        // out through the groups between it and the one that is asked of
        uint32_t group = item->parent;

        while (group != around)
        {
            by    = d_affine2d_after(d_scene2d_transform_of(
                                         scene,
                                         &scene->items[group]),
                                     by);
            group = scene->items[group].parent;
        }

        by  = d_affine2d_after(*_by,
                               by);
        all = d_rect2d_join(all,
                            d_affine2d_apply_rect(&by,
                                                  box));
    }

    return all;
}

/**
 * @brief Ends the frame that is drawn on: a surface of its own is laid over the
 *        one before.
 *
 * @param[in,out] _painter  the painter, which has more than one.
 */
static
void
d_internal_draw_frame_end(
    struct dj_internal_draw_painter* _painter
)
{
    struct dj_internal_draw_frame* frame  = _painter->top;
    struct dj_internal_draw_frame* before = frame->before;

    d_raster2d_clip(before->raster,
                    NULL,
                    (frame->held) ? &frame->own_clip : before->clip);

    if (frame->apart)
    {
        const struct dj_affine2d place = d_affine2d_make_translate(
                                             (double)(frame->x - before->x),
                                             (double)(frame->y - before->y));

        d_raster2d_draw_surface(before->raster,
                                &frame->own_surface,
                                &place,
                                frame->opacity);
        _painter->lost = ( (_painter->lost) ||
                           (!d_raster2d_is_whole(&frame->own_raster)) );
        d_raster2d_release(&frame->own_raster);
        d_surface2d_release(&frame->own_surface);
    }

    d_raster2d_clip(before->raster,
                    NULL,
                    before->clip);

    if (frame->held)
    {
        d_mask2d_release(&frame->own_clip);
    }

    _painter->top = before;
    free(frame);

    return;
}

/**
 * @brief Begins a frame like the one that is drawn on.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _group    the number of the item it is for.
 * @return the frame, which d_internal_draw_frame_end ends; NULL without memory.
 */
static
struct dj_internal_draw_frame*
d_internal_draw_frame_begin(
    struct dj_internal_draw_painter* _painter,
    uint32_t                         _group
)
{
    struct dj_internal_draw_frame* before = _painter->top;
    struct dj_internal_draw_frame* frame  =
        (struct dj_internal_draw_frame*)malloc(sizeof(*frame));

    if (!frame)
    {
        _painter->lost = true;

        return NULL;
    }

    frame->before  = before;
    frame->group   = _group;
    frame->raster  = before->raster;
    frame->clip    = before->clip;
    frame->x       = before->x;
    frame->y       = before->y;
    frame->opacity = 1.0;
    frame->apart   = false;
    frame->held    = false;
    _painter->top  = frame;

    return frame;
}

/**
 * @brief Gives the frame that is drawn on a surface of its own, clear, as large
 *        as what will be painted.
 *
 * @param[in,out] _painter  the painter, whose last frame has none.
 * @param[in]     _extent   what will be painted, in the pixels of the first
 *                          frame.
 * @param[in]     _opacity  how much of it is laid down when the frame ends.
 * @return true, or false without memory, the frame as it was.
 */
static
bool
d_internal_draw_frame_apart(
    struct dj_internal_draw_painter* _painter,
    struct dj_rect2d                 _extent,
    double                           _opacity
)
{
    struct dj_internal_draw_frame* frame = _painter->top;
    const struct dj_surface2d*     under = frame->raster->surface;
    const struct dj_rect2d         seen  = d_rect2d_make((double)frame->x,
                                                         (double)frame->y,
                                                         (double)under->width,
                                                         (double)under->height);
    const struct dj_rect2d         box   = d_rect2d_meet(_extent,
                                                         seen);

    // nothing of it is seen: a surface of nothing
    const bool   none   = d_rect2d_is_none(box);
    const double x0     = (none) ? (double)frame->x : floor(box.x0);
    const double y0     = (none) ? (double)frame->y : floor(box.y0);
    const size_t width  = (none) ? 1u : (size_t)fmax(1.0,
                                                     ceil(box.x1) - x0);
    const size_t height = (none) ? 1u : (size_t)fmax(1.0,
                                                     ceil(box.y1) - y0);

    if (!d_surface2d_init(&frame->own_surface,
                          width,
                          height))
    {
        _painter->lost = true;

        return false;
    }

    d_raster2d_init(&frame->own_raster,
                    &frame->own_surface);
    frame->raster  = &frame->own_raster;
    frame->clip    = NULL;
    frame->apart   = true;
    frame->opacity = _opacity;
    frame->x       = (long)x0;
    frame->y       = (long)y0;

    return true;
}

/**
 * @brief Holds the frame that is drawn on to the box of its group.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _group    the group.
 * @param[in]     _by       from the space in it to the first frame's pixels.
 */
static
void
d_internal_draw_frame_clip(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _group,
    const struct dj_affine2d*        _by
)
{
    struct dj_internal_draw_frame* frame = _painter->top;
    const struct dj_affine2d       by    = d_internal_draw_by(_painter,
                                                              _by);

    d_path2d_clear(&_painter->path);
    d_scene2d_outline(_painter->scene,
                      _group,
                      &_painter->path);

    if (!d_raster2d_cover(frame->raster,
                          &_painter->path,
                          &by,
                          D_PATH2D_NONZERO,
                          0u,
                          &frame->own_clip))
    {
        _painter->lost = true;

        return;
    }

    frame->held = true;

    if (frame->clip)
    {
        d_mask2d_meet(&frame->own_clip,
                      frame->clip);
    }

    frame->clip = &frame->own_clip;
    d_raster2d_clip(frame->raster,
                    NULL,
                    frame->clip);

    return;
}

/**
 * @brief Comes to a group: a frame for one that is clear, or held to a box.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _group    the group.
 * @param[in]     _by       from the space in it to the first frame's pixels.
 */
static
void
d_internal_draw_group_begin(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _group,
    const struct dj_affine2d*        _by
)
{
    const struct dj_scene2d* scene = _painter->scene;
    const uint32_t           at    = (uint32_t)(_group - scene->items);

    if ( ( (_group->opacity >= 1.0) &&
           (!_group->clip) ) ||
         (!d_internal_draw_frame_begin(_painter,
                                       at)) )
    {
        return;
    }

    if (_group->clip)
    {
        d_internal_draw_frame_clip(_painter,
                                   _group,
                                   _by);
    }

    if (_group->opacity < 1.0)
    {
        struct dj_affine2d       out;  // filled before it is read
        const struct dj_affine2d in     = d_scene2d_transform_of(scene,
                                                                 _group);
        struct dj_rect2d         extent = d_rect2d_none();

        // the space it is in, where its box is
        if (d_affine2d_invert(in,
                              &out))
        {
            out    = d_affine2d_after(*_by,
                                      out);
            extent = d_internal_draw_extent(_painter,
                                            at,
                                            &out);
        }

        (void)d_internal_draw_frame_apart(_painter,
                                          extent,
                                          fmax(0.0,
                                               _group->opacity));
    }

    return;
}

/**
 * @brief A gradient's colours, as djinterp has them.
 *
 * @param[in,out] _painter   the painter.
 * @param[in]     _gradient  the gradient.
 * @return them, the painter's, good until they are asked for again; NULL
 *         without memory.
 */
static
const struct dj_paint2d_stop*
d_internal_draw_stops(
    struct dj_internal_draw_painter*  _painter,
    const struct dj_scene2d_gradient* _gradient
)
{
    if (!d_render_internal_room((void**)&_painter->stops,
                                &_painter->stop_room,
                                _gradient->count,
                                sizeof(struct dj_paint2d_stop)))
    {
        _painter->lost = true;

        return NULL;
    }

    for (uint32_t at = 0u; at < _gradient->count; ++at)
    {
        const struct dj_scene2d_stop* stop =
            &_painter->scene->stops[_gradient->first + at];

        _painter->stops[at].offset = stop->at;
        _painter->stops[at].color  = stop->color;
    }

    return _painter->stops;
}

/**
 * @brief A paint, as djinterp has one, over a shape's box.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _paint    the paint.
 * @param[in]     _box      the shape's box, its line left out.
 * @return the paint, whose colours are the painter's.
 */
static
struct dj_paint2d
d_internal_draw_paint(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_paint*   _paint,
    struct dj_rect2d                 _box
)
{
    struct dj_paint2d paint = d_paint2d_solid(_paint->color);

    if (_paint->kind != D_SCENE2D_PAINT_GRADIENT)
    {
        return paint;
    }

    const struct dj_scene2d_gradient* gradient =
        &_painter->scene->gradients[_paint->gradient];
    const struct dj_paint2d_stop*     stops    =
        d_internal_draw_stops(_painter,
                              gradient);
    const double                      width    = _box.x1 - _box.x0;
    const double                      height   = _box.y1 - _box.y0;

    // a box of no width has no gradient over it: its first colour
    if ( (!stops) ||
         ( (!gradient->in_space) &&
           (!( (width > 0.0) &&
               (height > 0.0) )) ) )
    {
        return paint;
    }

    if (gradient->radial)
    {
        paint = d_paint2d_radial(gradient->from,
                                 gradient->radius,
                                 stops,
                                 gradient->count);
    }
    else
    {
        paint = d_paint2d_linear(gradient->from,
                                 gradient->to,
                                 stops,
                                 gradient->count);
    }

    if (!gradient->in_space)
    {
        paint.place   = d_affine2d_make_scale(width,
                                              height);
        paint.place.e = _box.x0;
        paint.place.f = _box.y0;
    }

    return paint;
}

/**
 * @brief Fills and strokes the painter's path.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _item     the item whose path it is.
 * @param[in]     _by       from its space to the first frame's pixels.
 * @param[in]     _opacity  how much of it is painted.
 */
static
void
d_internal_draw_path(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    struct dj_raster2d*      raster = _painter->top->raster;
    const struct dj_affine2d by     = d_internal_draw_by(_painter,
                                                         _by);
    const struct dj_rect2d   box    = d_path2d_bounds(&_painter->path);

    if (_item->fill.kind != D_SCENE2D_PAINT_NONE)
    {
        const struct dj_paint2d fill = d_internal_draw_paint(_painter,
                                                             &_item->fill,
                                                             box);

        d_raster2d_fill(raster,
                        &_painter->path,
                        &by,
                        D_PATH2D_NONZERO,
                        &fill,
                        _opacity);
    }

    if (d_scene2d_stroke_draws(&_item->stroke))
    {
        const struct dj_paint2d line = d_internal_draw_paint(
                                           _painter,
                                           &_item->stroke.paint,
                                           box);
        struct dj_path2d_stroke stroke;  // filled before it is read

        d_path2d_stroke_init(&stroke);
        stroke.width      = _item->stroke.width;
        stroke.cap        = _item->stroke.cap;
        stroke.join       = _item->stroke.join;
        stroke.dashes     =
            (_item->stroke.dash_count > 0u)
            ? &_painter->scene->numbers[_item->stroke.dashes]
            : NULL;
        stroke.dash_count = _item->stroke.dash_count;
        d_raster2d_stroke(raster,
                          &_painter->path,
                          &by,
                          &stroke,
                          &line,
                          _opacity);
    }

    return;
}

/**
 * @brief Draws a line of text in the painter's path.
 *
 * @param[in,out] _painter  the painter, its path empty.
 * @param[in]     _item     the text.
 */
static
void
d_internal_draw_letters(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item
)
{
    const struct dj_scene2d_draw_options* options = _painter->options;
    const char*                           text    = d_scene2d_text_of(
                                                        _painter->scene,
                                                        _item);
    struct dj_font2d                      own;  // filled before it is read
    const struct dj_font2d*               font    =
        ( (_item->weight >= 600) &&
          (options->bold) ) ? options->bold : options->font;

    if (!font)
    {
        // as heavy as the weight asks: 400 is regular, 700 bold
        d_font2d_init_builtin(
            &own,
            D_FONT2D_REGULAR +
                              ((D_FONT2D_BOLD - D_FONT2D_REGULAR) *
                               ((double)(_item->weight - 400) / 300.0)));
        font = &own;
    }

    double   x      = _item->x;
    double   apart  = 0.0;
    uint32_t before = 0u;
    size_t   count  = 0u;
    double   width  = d_font2d_text_width(font,
                                          text,
                                          _item->count,
                                          _item->em);

    if (options->fit)
    {
        const double wanted = d_text2d_width(text,
                                             _item->count,
                                             _item->em,
                                             _item->weight);

        for (size_t at = 0u; at < _item->count; ++at)
        {
            count += (((unsigned char)text[at] & 0xC0u) != 0x80u) ? 1u : 0u;
        }

        // what is left over goes between the letters, and about the ends
        apart = (count > 0u) ? ((wanted - width) / (double)count) : 0.0;
        width = wanted;
    }

    x +=
        (apart / 2.0) - ( (_item->anchor == D_SCENE2D_ANCHOR_START)
                          ? 0.0
                          : (_item->anchor == D_SCENE2D_ANCHOR_MIDDLE)
                          ? (width / 2.0)
                          : width);

    for (size_t at = 0u; at < _item->count; )
    {
        uint32_t     letter = 0u;
        const size_t taken  = d_utf8_decode_ex(text + at,
                                               _item->count - at,
                                               D_UTF_REPLACE,
                                               &letter);

        x += (before != 0u) ? (d_font2d_kern(font,
                                             before,
                                             letter) * _item->em) : 0.0;
        d_font2d_add_glyph(font,
                           letter,
                           _item->em,
                           x,
                           _item->y,
                           &_painter->path);
        x     += (d_font2d_advance(font,
                                   letter) * _item->em) + apart;
        before = letter;
        at    += (taken > 0u) ? taken : 1u;
    }

    return;
}

/**
 * @brief Draws a picture.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _item     the picture.
 * @param[in]     _by       from its space to the first frame's pixels.
 * @param[in]     _opacity  how much of it is painted.
 */
static
void
d_internal_draw_picture(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_picture2d* picture =
        (_item->count > 0u) ? &_painter->scene->pictures[_item->first] : NULL;
    const struct dj_raster2d*  raster  = _painter->top->raster;
    const struct dj_affine2d   by      = d_internal_draw_by(_painter,
                                                            _by);
    const struct dj_rect2d     own     = d_rect2d_make(_item->x,
                                                       _item->y,
                                                       _item->width,
                                                       _item->height);
    const struct dj_rect2d     room    = d_rect2d_make(
                                             (double)raster->x0,
                                             (double)raster->y0,
                                             (double)(raster->x1 - raster->x0),
                                             (double)(raster->y1 - raster->y0));
    const struct dj_rect2d     seen    = d_rect2d_meet(d_affine2d_apply_rect(
                                                           &by,
                                                           own),
                                                       room);
    const double               limit   = fmin(8192.0,
                                              (double)_painter->options->limit);
    const double               most    = NEAR_MOST * fmax(
        NEAR_LEAST,
        (double)raster->surface->width * (double)raster->surface->height);
    const double               wide    =
        ceil(hypot(by.a,
                   by.b) * _item->width - 1e-6);
    const double               high    =
        ceil(hypot(by.c,
                   by.d) * _item->height - 1e-6);
    struct dj_surface2d        pixels;  // filled before it is read

    if ( (!picture)                ||
         (d_rect2d_is_none(seen))  ||
         (!( (wide > 0.0) &&
             (high > 0.0) )) )
    {
        return;
    }

    const double less = fmin(1.0,
                             sqrt(most / (wide * high)));

    if (!d_surface2d_init(&pixels,
                          (size_t)fmax(1.0,
                                       fmin(wide * less,
                                            limit)),
                          (size_t)fmax(1.0,
                                       fmin(high * less,
                                            limit))))
    {
        _painter->lost = true;

        return;
    }

    if (picture->ops->draw(picture->state,
                           &pixels))
    {
        struct dj_affine2d place = d_affine2d_make_scale(
                                       _item->width / (double)pixels.width,
                                       _item->height / (double)pixels.height);

        place.e = _item->x;
        place.f = _item->y;
        place   = d_affine2d_after(by,
                                   place);
        d_raster2d_draw_surface(_painter->top->raster,
                                &pixels,
                                &place,
                                _opacity);
    }
    else
    {
        _painter->lost = true;
    }

    d_surface2d_release(&pixels);

    return;
}

/**
 * @brief Paints an item, its shadow left out.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _item     the item.
 * @param[in]     _by       from its space to the first frame's pixels.
 * @param[in]     _opacity  how much of it is painted.
 */
static
void
d_internal_draw_shape(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    if (_item->shape == D_SCENE2D_SHAPE_PICTURE)
    {
        d_internal_draw_picture(_painter,
                                _item,
                                _by,
                                _opacity);

        return;
    }

    d_path2d_clear(&_painter->path);

    if (_item->shape == D_SCENE2D_SHAPE_TEXT)
    {
        d_internal_draw_letters(_painter,
                                _item);
    }
    else
    {
        d_scene2d_outline(_painter->scene,
                          _item,
                          &_painter->path);
    }

    d_internal_draw_path(_painter,
                         _item,
                         _by,
                         _opacity);

    return;
}

// SHADOW_FARTHEST
//   constant: how many pixels off a shadow may be before it is taken to be that
// far, where a long still holds it.
static const double SHADOW_FARTHEST = 1e9;

/**
 * @brief How many whole pixels off a shadow is.
 *
 * @param[in] _off  how far off it is, in pixels.
 * @return it, to the nearest, held to SHADOW_FARTHEST either way.
 */
static
long
d_internal_draw_off(
    double _off
)
{
    return (long)floor(fmax(-SHADOW_FARTHEST,
                            fmin(SHADOW_FARTHEST,
                                 _off)) + 0.5);
}

/**
 * @brief Casts the shadow of what is on a surface.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _shape    what casts it, on a surface of its own.
 * @param[in]     _x        that surface's near corner, in the pixels of the
 *                          first frame.
 * @param[in]     _y        the same, down.
 * @param[in]     _shadow   the shadow.
 * @param[in]     _by       from the shape's space to the first frame's pixels.
 */
static
void
d_internal_draw_cast(
    struct dj_internal_draw_painter* _painter,
    const struct dj_surface2d*       _shape,
    long                             _x,
    long                             _y,
    const struct dj_scene2d_shadow*  _shadow,
    const struct dj_affine2d*        _by
)
{
    const double            scale     = d_affine2d_scale_of(_by);
    const double            deviation = fmax(0.0,
                                             _shadow->blur * scale) / 2.0;
    const size_t            margin    = (size_t)ceil(fmin(3.0 * deviation,
                                                          1024.0));
    const double            dx        =
        (_by->a * _shadow->dx) + (_by->c * _shadow->dy);
    const double            dy        =
        (_by->b * _shadow->dx) + (_by->d * _shadow->dy);
    const struct dj_paint2d paint     = d_paint2d_solid(_shadow->color);
    struct dj_mask2d        mask;  // filled before it is read

    if (!d_mask2d_init(&mask,
                       _x - (long)margin,
                       _y - (long)margin,
                       _shape->width + (2u * margin),
                       _shape->height + (2u * margin)))
    {
        _painter->lost = true;

        return;
    }

    // how much of each pixel the shape covers
    for (size_t y = 0u; y < _shape->height; ++y)
    {
        const uint8_t* from = _shape->pixels + (y * _shape->stride);
        uint8_t*       to   = mask.cover + ((y + margin) * mask.width) + margin;

        for (size_t x = 0u; x < _shape->width; ++x)
        {
            to[x] = from[(4u * x) + 3u];
        }
    }

    if (d_mask2d_blur(&mask,
                      deviation))
    {
        d_raster2d_paint_mask(_painter->top->raster,
                              &mask,
                              d_internal_draw_off(dx) - _painter->top->x,
                              d_internal_draw_off(dy) - _painter->top->y,
                              &paint,
                              1.0);
    }
    else
    {
        _painter->lost = true;
    }

    d_mask2d_release(&mask);

    return;
}

/**
 * @brief Draws an item with its shadow.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _item     the item, which has one.
 * @param[in]     _by       from its space to the first frame's pixels.
 */
static
void
d_internal_draw_shaded(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item,
    const struct dj_affine2d*        _by
)
{
    const uint32_t                 at     =
        (uint32_t)(_item - _painter->scene->items);
    const struct dj_rect2d         extent = d_internal_draw_extent(_painter,
                                                                   at,
                                                                   _by);
    struct dj_internal_draw_frame* shape  = d_internal_draw_frame_begin(
                                                _painter,
                                                at);

    if (!shape)
    {
        return;
    }

    if (d_internal_draw_frame_apart(_painter,
                                    extent,
                                    1.0))
    {
        d_internal_draw_shape(_painter,
                              _item,
                              _by,
                              1.0);

        // under it, on the frame before
        _painter->top = shape->before;
        d_internal_draw_cast(_painter,
                             &shape->own_surface,
                             shape->x,
                             shape->y,
                             &_painter->scene->shadows[_item->shadow - 1u],
                             _by);
        _painter->top = shape;
    }

    d_internal_draw_frame_end(_painter);

    return;
}

/**
 * @brief Draws an item.
 *
 * @param[in,out] _painter  the painter.
 * @param[in]     _item     the item; no group.
 * @param[in]     _by       from its space to the first frame's pixels.
 */
static
void
d_internal_draw_item(
    struct dj_internal_draw_painter* _painter,
    const struct dj_scene2d_item*    _item,
    const struct dj_affine2d*        _by
)
{
    const bool     shaded = ( (_item->shadow != 0u) &&
                              (_painter->options->shadows) );
    const bool     both   = ( (_item->fill.kind != D_SCENE2D_PAINT_NONE) &&
                              (d_scene2d_stroke_draws(&_item->stroke)) );
    const uint32_t at     = (uint32_t)(_item - _painter->scene->items);
    const bool     clear  = (_item->opacity < 1.0);

    if (!(_item->opacity > 0.0))
    {
        return;
    }

    // what is painted twice is laid down once, or its line would show its fill
    const bool apart = ( (clear) &&
                         ( (shaded) ||
                           (both) ) );

    if ( (apart) &&
         ( (!d_internal_draw_frame_begin(_painter,
                                         at)) ||
           (!d_internal_draw_frame_apart(_painter,
                                         d_internal_draw_extent(_painter,
                                                                at,
                                                                _by),
                                         _item->opacity)) ) )
    {
        return;
    }

    if (shaded)
    {
        d_internal_draw_shaded(_painter,
                               _item,
                               _by);
    }
    else
    {
        d_internal_draw_shape(_painter,
                              _item,
                              _by,
                              (apart) ? 1.0 : _item->opacity);
    }

    if (apart)
    {
        d_internal_draw_frame_end(_painter);
    }

    return;
}

/**
 * @brief Draws a scene, or an item of one and what is in it.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in]     _item     the item; NULL for them all.
 * @param[in]     _by       from the space the item is in, or the scene's, to
 *                          the surface's pixels.
 * @param[in]     _options  how.
 * @param[in,out] _out      the surface.
 * @return true, or false where memory ran out for something, which was left
 *         out.
 */
static
bool
d_internal_draw_run(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_item*         _item,
    struct dj_affine2d                    _by,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
)
{
    struct dj_internal_draw_painter painter;  // filled before it is read
    struct dj_internal_draw_frame   first;    // likewise
    struct dj_raster2d              raster;   // likewise
    struct dj_scene2d_walk          walk;     // likewise

    d_raster2d_init(&raster,
                    _out);
    first.before      = NULL;
    first.group       = 0u;
    first.raster      = &raster;
    first.clip        = NULL;
    first.x           = 0;
    first.y           = 0;
    first.opacity     = 1.0;
    first.apart       = false;
    first.held        = false;
    painter.scene     = _scene;
    painter.options   = _options;
    painter.top       = &first;
    painter.stops     = NULL;
    painter.stop_room = 0u;
    painter.lost      = false;
    d_path2d_init(&painter.path);

    if (_item)
    {
        d_scene2d_walk_begin_item(&walk,
                                  _scene,
                                  _item,
                                  _by);
    }
    else
    {
        d_scene2d_walk_begin(&walk,
                             _scene,
                             _by);
    }

    while (d_scene2d_walk_next(&walk))
    {
        const uint32_t at = (uint32_t)(walk.item - _scene->items);

        if (walk.leaves)
        {
            if ( (painter.top->group == at) &&
                 (painter.top->before) )
            {
                d_internal_draw_frame_end(&painter);
            }
        }
        else if (walk.item->shape == D_SCENE2D_SHAPE_GROUP)
        {
            d_internal_draw_group_begin(&painter,
                                        walk.item,
                                        &walk.by);
        }
        else
        {
            d_internal_draw_item(&painter,
                                 walk.item,
                                 &walk.by);
        }
    }

    const bool whole = ( (!painter.lost)                 &&
                         (d_raster2d_is_whole(&raster))  &&
                         (d_path2d_is_whole(&painter.path)) );

    free(painter.stops);
    d_path2d_release(&painter.path);
    d_raster2d_release(&raster);

    return whole;
}

/*
d_scene2d_draw
  The background over the whole surface, as a page's is, and then every item.
*/
bool
d_scene2d_draw(
    const struct dj_scene2d*              _scene,
    const struct dj_affine2d*             _by,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
)
{
    struct dj_scene2d_draw_options defaults;  // filled before it is read

    d_scene2d_draw_options_init(&defaults);

    const struct dj_scene2d_draw_options* options =
        (_options) ? _options : &defaults;
    const struct dj_affine2d              by      =
        (_by) ? *_by : d_affine2d_make_translate(-_scene->x,
                                                 -_scene->y);
    bool                                  paper   = true;

    if ( (options->background) &&
         (_scene->background.kind == D_SCENE2D_PAINT_SOLID) )
    {
        struct dj_raster2d      raster;  // likewise
        struct dj_path2d        page;    // likewise
        const struct dj_paint2d paint =
            d_paint2d_solid(_scene->background.color);

        d_raster2d_init(&raster,
                        _out);
        d_path2d_init(&page);
        d_path2d_add_rect(&page,
                          d_rect2d_make(0.0,
                                        0.0,
                                        (double)_out->width,
                                        (double)_out->height));
        d_raster2d_fill(&raster,
                        &page,
                        NULL,
                        D_PATH2D_NONZERO,
                        &paint,
                        1.0);
        paper = d_raster2d_is_whole(&raster);
        d_path2d_release(&page);
        d_raster2d_release(&raster);
    }

    // a scene that is not finished has no boxes to draw by
    const bool drawn =
        ( (_scene->item_count == 0u) ||
          ( (_scene->boxes != NULL) &&
            (d_internal_draw_run(_scene,
                                 NULL,
                                 by,
                                 options,
                                 _out)) ) );

    return ( (paper) &&
             (drawn) );
}

/*
d_scene2d_draw_item
  The same walk, over a part.
*/
bool
d_scene2d_draw_item(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_item*         _item,
    struct dj_affine2d                    _by,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
)
{
    struct dj_scene2d_draw_options defaults;  // filled before it is read

    d_scene2d_draw_options_init(&defaults);

    // the group of them all is the scene
    return ( (_scene->boxes != NULL) &&
             (d_internal_draw_run(_scene,
                                  (_item == _scene->items) ? NULL : _item,
                                  _by,
                                  (_options) ? _options : &defaults,
                                  _out)) );
}

/*
d_scene2d_extent
  Each item's box, grown by what may be past it.
*/
struct dj_rect2d
d_scene2d_extent(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_item*         _item,
    struct dj_affine2d                    _by,
    const struct dj_scene2d_draw_options* _options
)
{
    struct dj_scene2d_draw_options  defaults;  // filled before it is read
    struct dj_internal_draw_painter painter;   // likewise, what is asked of it

    d_scene2d_draw_options_init(&defaults);
    painter.scene   = _scene;
    painter.options = (_options) ? _options : &defaults;

    return (_scene->boxes) ? d_internal_draw_extent(
                                 &painter,
                                 (uint32_t)(_item - _scene->items),
                                 &_by) : d_rect2d_none();
}


//==============================================================================
// 2.  PICTURES
//==============================================================================

/*
d_scene2d_to_surface
  At the scale of the options, or as near it as their limit lets.
*/
bool
d_scene2d_to_surface(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
)
{
    struct dj_scene2d_draw_options defaults;  // filled before it is read

    d_scene2d_draw_options_init(&defaults);

    const struct dj_scene2d_draw_options* options =
        (_options) ? _options : &defaults;
    const double                          most    =
        fmax(1.0,
             (double)options->limit);
    const double                          longer  = fmax(_scene->width,
                                                         _scene->height);

    // no side past the limit, and the shape kept
    const double       scale  =
        (longer * options->scale > most) ? (most / longer) : options->scale;
    const double       width  = ceil((_scene->width * scale) - 1e-6);
    const double       height = ceil((_scene->height * scale) - 1e-6);
    struct dj_affine2d by     = d_affine2d_make_scale(scale,
                                                      scale);

    by.e = -_scene->x * scale;
    by.f = -_scene->y * scale;

    if ( (!( (width > 0.0) &&
             (height > 0.0) )) ||
         (!d_surface2d_init(_out,
                            (size_t)width,
                            (size_t)height)) )
    {
        d_surface2d_wrap(_out,
                         NULL,
                         0u,
                         0u,
                         0u);

        return false;
    }

    if (!d_scene2d_draw(_scene,
                        &by,
                        options,
                        _out))
    {
        d_surface2d_release(_out);

        return false;
    }

    return true;
}

/*
d_scene2d_write_png
  The pixels' size in the file says the scale, so that a page shows it at the
scene's own.
*/
bool
d_scene2d_write_png(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_draw_options* _options,
    struct dj_pack_sink                   _sink
)
{
    struct dj_surface2d pixels;  // filled before it is read

    if (!d_scene2d_to_surface(_scene,
                              _options,
                              &pixels))
    {
        return false;
    }

    const bool whole = d_png_write(&pixels,
                                   (_options) ? _options->scale : 1.0,
                                   _sink);

    d_surface2d_release(&pixels);

    return whole;
}
