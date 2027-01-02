/*******************************************************************************
* djinterp [render]                                                    stage3d.c
*
*   A stage, and its picture put together of what its painter draws (stage3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/stage3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/stage3d.h"  // its header
// std
#include <math.h>    // ceil, floor, fmax, fmin, hypot
#include <stdlib.h>  // calloc, free, malloc, qsort
// djinterp
#include "../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_uint32
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_contrast
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_hull
#include "../../../../../inc/djinterp/modules/render/c/stage3d_plain.h"  // d_stage3d_painter_plain
#include "./render_room.h"  // d_render_internal_room
#include "./stage3d_paint.h"  // d_stage3d_internal_soften


//==============================================================================
// 1.  STAGES
//==============================================================================

// PI, LINE
//   constants: half a turn; and how wide the line about a picked thing is, in
// the units of the scene.
#define PI   3.14159265358979323846
#define LINE 1.8

// dj_internal_stage_held
//   struct: a stage, and how many have it: its maker and its pictures.
struct dj_internal_stage_held
{
    struct dj_stage3d stage;
    dj_atomic_uint32  holders;
};

/*
d_stage3d_new
  Zeroed, with one that has it.
*/
struct dj_stage3d*
d_stage3d_new(
    const struct dj_stage3d_painter* _painter
)
{
    struct dj_internal_stage_held* held =
        (struct dj_internal_stage_held*)calloc(
            1u,
            sizeof(struct dj_internal_stage_held));

    if (!held)
    {
        return NULL;
    }

    d_atomic_init_uint32(&held->holders,
                         1u);
    held->stage.parts   = NULL;
    held->stage.ramp    = NULL;
    held->stage.kept    = NULL;
    held->stage.eye     = d_stage3d_eye_plain();
    held->stage.painter = (_painter) ? _painter : d_stage3d_painter_plain();

    return &held->stage;
}

/*
d_stage3d_free
  One fewer has it.
*/
void
d_stage3d_free(
    struct dj_stage3d* _stage
)
{
    struct dj_internal_stage_held* held =
        (struct dj_internal_stage_held*)_stage;

    if ( (!held) ||
         (d_atomic_fetch_sub_uint32(&held->holders,
                                    1u) != 1u) )
    {
        return;
    }

    if (_stage->kept)
    {
        _stage->painter->end(_stage->kept);
    }

    for (uint32_t at = 0u; at < _stage->count; ++at)
    {
        d_mesh3d_release(&_stage->parts[at].mesh);
    }

    free(_stage->parts);
    free(_stage->ramp);
    free(held);

    return;
}

/*
d_stage3d_add
  The mesh is taken, not copied.
*/
bool
d_stage3d_add(
    struct dj_stage3d*        _stage,
    struct dj_mesh3d*         _mesh,
    struct dj_stage3d_surface _surface,
    bool                      _picked
)
{
    if (!d_render_internal_room((void**)&_stage->parts,
                                &_stage->capacity,
                                (size_t)_stage->count + 1u,
                                sizeof(struct dj_stage3d_part)))
    {
        d_mesh3d_release(_mesh);

        return false;
    }

    struct dj_stage3d_part* part = &_stage->parts[_stage->count];

    part->mesh     = *_mesh;
    part->surface  = _surface;
    part->picked   = _picked;
    _stage->count += 1u;
    d_mesh3d_init(_mesh);

    return true;
}

/*
d_stage3d_colors
  They are copied.
*/
bool
d_stage3d_colors(
    struct dj_stage3d*             _stage,
    const struct dj_color_rgba_u8* _ramp
)
{
    struct dj_color_rgba_u8* own = (struct dj_color_rgba_u8*)calloc(
        D_STAGE3D_RAMP,
        sizeof(struct dj_color_rgba_u8));

    for (size_t at = 0u; ( (own) &&
                           (at < D_STAGE3D_RAMP) ); ++at)
    {
        own[at] = _ramp[at];
    }

    if (own)
    {
        free(_stage->ramp);
        _stage->ramp = own;
    }

    return (own != NULL);
}

/*
d_stage3d_look
  The lens is worked out, and the painter told.
*/
void
d_stage3d_look(
    struct dj_stage3d*           _stage,
    struct dj_vec3d              _low,
    struct dj_vec3d              _high,
    const struct dj_stage3d_eye* _eye,
    double                       _width,
    double                       _height,
    struct dj_color_rgba_u8      _paper,
    struct dj_color_rgba_u8      _ink
)
{
    const double tilt = fmax(-89.0,
                             fmin(89.0,
                                  _eye->tilt));
    const double wide = fmax(1e-6,
                             d_vec3d_length(d_vec3d_sub(_high,
                                                        _low)));

    _stage->low    = _low;
    _stage->high   = _high;
    _stage->eye    = *_eye;
    _stage->width  = _width;
    _stage->height = _height;
    _stage->ink    = _ink;

    // on a dark paper a shadow has less to take away
    _stage->shadow = (d_color_rgba_u8_contrast(
                          _paper,
                          d_color_rgba_u8_from_rgb_hex(0x000000u)) > 4.0)
                     ? 0.62
                     : 0.9;

    // turning the space is walking round it the other way
    d_lens3d_frame(&_stage->lens,
                   _low,
                   _high,
                   -_eye->turn * PI / 180.0,
                   tilt * PI / 180.0,
                   ((_eye->flat) ? 2.0 : 26.0) * PI / 180.0,
                   _width,
                   _height,
                   _eye->edge);
    _stage->lens.distance *= fmax(0.05,
                                  fmin(20.0,
                                       _eye->nigh));
    _stage->lens.least     = fmax(_stage->lens.distance * 0.01,
                                  _stage->lens.distance - (wide * 4.0));
    _stage->lens.most      = _stage->lens.distance + (wide * 8.0);
    d_lens3d_aim(&_stage->lens);

    if (_stage->kept)
    {
        _stage->painter->end(_stage->kept);
    }

    _stage->kept =
        (_stage->painter->begin) ? _stage->painter->begin(_stage) : NULL;

    return;
}

/*
d_stage3d_place
  By the stage's lens.
*/
struct dj_point2d
d_stage3d_place(
    const struct dj_stage3d* _stage,
    struct dj_vec3d          _point
)
{
    const struct dj_vec3d seen = d_lens3d_project(&_stage->lens,
                                                  _point,
                                                  _stage->width,
                                                  _stage->height);
    struct dj_point2d     place;  // filled before it is read

    place.x = seen.x;
    place.y = seen.y;

    return place;
}

// dj_internal_stage3d_far
//   struct: which of some points, and how far from the eye.
struct dj_internal_stage3d_far
{
    double   depth;
    uint32_t which;
};

/**
 * @brief Which of two points is the farther.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return less than 0 for the first.
 */
static
int
d_internal_stage3d_farther(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_stage3d_far* a =
        (const struct dj_internal_stage3d_far*)_a;
    const struct dj_internal_stage3d_far* b =
        (const struct dj_internal_stage3d_far*)_b;

    if (a->depth != b->depth)
    {
        return (a->depth > b->depth) ? -1 : 1;
    }

    return (a->which < b->which) ? -1 : 1;
}

/*
d_stage3d_order
  Those that are as far as each other stay as they were.
*/
bool
d_stage3d_order(
    const struct dj_stage3d* _stage,
    const struct dj_vec3d*   _points,
    uint32_t                 _count,
    uint32_t*                _out
)
{
    struct dj_internal_stage3d_far* rows =
        (struct dj_internal_stage3d_far*)calloc(
            (size_t)_count + 1u,
            sizeof(struct dj_internal_stage3d_far));

    if (!rows)
    {
        return false;
    }

    for (uint32_t at = 0u; at < _count; ++at)
    {
        rows[at].depth = d_stage3d_depth(_stage,
                                         _points[at]);
        rows[at].which = at;
    }

    qsort(rows,
          _count,
          sizeof(struct dj_internal_stage3d_far),
          &d_internal_stage3d_farther);

    for (uint32_t at = 0u; at < _count; ++at)
    {
        _out[at] = rows[at].which;
    }

    free(rows);

    return true;
}

/*
d_stage3d_outline
  Every point in the picture, and the band about them.
*/
bool
d_stage3d_outline(
    const struct dj_stage3d* _stage,
    const struct dj_mesh3d*  _mesh,
    struct dj_point2d        _corner,
    struct dj_path2d*        _path,
    struct dj_rect2d*        _box
)
{
    const size_t       count  = _mesh->point_count;
    struct dj_point2d* points =
        (struct dj_point2d*)malloc((count + 1u) * sizeof(struct dj_point2d));

    *_box = d_rect2d_none();

    if (!points)
    {
        return false;
    }

    for (size_t at = 0u; at < count; ++at)
    {
        points[at]    = d_stage3d_place(_stage,
                                        d_mesh3d_at(_mesh,
                                                    (uint32_t)at));
        points[at].x += _corner.x;
        points[at].y += _corner.y;
        *_box         = d_rect2d_add(*_box,
                                     points[at].x,
                                     points[at].y);
    }

    const bool whole = d_path2d_add_hull(_path,
                                         points,
                                         count);

    free(points);

    return whole;
}


//==============================================================================
// 2.  PICTURES
//==============================================================================

/**
 * @brief How dark the shadows are at every pixel.
 *
 * @param[in]     _stage   the stage.
 * @param[in,out] _out     the pixels, clear.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @return true, or false without memory.
 */
static
bool
d_internal_stage3d_shade(
    const struct dj_stage3d* _stage,
    float*                   _out,
    size_t                   _width,
    size_t                   _height
)
{
    const size_t reach = 1u + (_height / 200u);

    // from under it there is no floor to see
    if ( (!_stage->eye.floor) ||
         (_stage->eye.tilt <= 0.0) )
    {
        return true;
    }

    if (!_stage->painter->shadows(_stage,
                                  _out,
                                  _width,
                                  _height))
    {
        return false;
    }

    return ( (!_stage->eye.fine) ||
             ( (d_stage3d_internal_soften(_out,
                                          _width,
                                          _height,
                                          reach)) &&
               (d_stage3d_internal_soften(_out,
                                          _width,
                                          _height,
                                          reach)) ) );
}

/**
 * @brief Draws the part of the line about what is picked that comes from one
 *        pixel at its edge.
 *
 * @param[in,out] _line   the line.
 * @param[in]     _wide   how many pixels across.
 * @param[in]     _high   how many down.
 * @param[in]     _x      the pixel, across.
 * @param[in]     _y      the same, down.
 * @param[in]     _here   how much of it has the thing.
 * @param[in]     _width  how wide the line is, in pixels.
 */
static
void
d_internal_stage3d_ring(
    float* _line,
    long   _wide,
    long   _high,
    long   _x,
    long   _y,
    float  _here,
    double _width
)
{
    const long reach = (long)ceil(_width);

    for (long dy = -reach; dy <= reach; ++dy)
    {
        for (long dx = -reach; dx <= reach; ++dx)
        {
            const double within = (_width + 0.5) - hypot((double)dx,
                                                         (double)dy);
            const long   x      = _x + dx;
            const long   y      = _y + dy;

            if ( (within > 0.0)  &&
                 (x >= 0)        &&
                 (x < _wide)     &&
                 (y >= 0)        &&
                 (y < _high) )
            {
                float*      to   = &_line[(y * _wide) + x];
                const float much = (float)fmin(1.0,
                                               within) * _here;

                *to = (much > *to) ? much : *to;
            }
        }
    }

    return;
}

/**
 * @brief How much of the line about what is picked is at every pixel: where it
 *        is not, and is no farther from it than the line is wide. It is drawn
 *        as if there were nothing before it, for it to be found.
 *
 * @param[in]     _stage   the stage.
 * @param[in,out] _out     the pixels, clear.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @return true, or false without memory.
 */
static
bool
d_internal_stage3d_line(
    const struct dj_stage3d* _stage,
    float*                   _out,
    size_t                   _width,
    size_t                   _height
)
{
    const size_t count = _width * _height;
    const double width = fmax(1.0,
                              LINE * (double)_width / fmax(1.0,
                                                           _stage->width));
    uint8_t*     mask  = (uint8_t*)calloc(count + 1u,
                                          1u);
    const bool   whole = ( (mask != NULL) &&
                           (_stage->painter->picked(_stage,
                                                    mask,
                                                    _width,
                                                    _height)) );

    for (size_t at = 0u; ( (whole) &&
                           (at < count) ); ++at)
    {
        const size_t x      = at % _width;
        const size_t y      = at / _width;
        const bool   inside = ( (mask[at] == 255u)           &&
                                (x > 0u)                     &&
                                (y > 0u)                     &&
                                ((x + 1u) < _width)          &&
                                ((y + 1u) < _height)         &&
                                (mask[at - 1u] == 255u)      &&
                                (mask[at + 1u] == 255u)      &&
                                (mask[at - _width] == 255u)  &&
                                (mask[at + _width] == 255u) );

        // only from the edge of it: inside, all about it is as it is
        if ( (mask[at] != 0u) &&
             (!inside) )
        {
            d_internal_stage3d_ring(_out,
                                    (long)_width,
                                    (long)_height,
                                    (long)x,
                                    (long)y,
                                    (float)mask[at] / 255.0f,
                                    width);
        }
    }

    for (size_t at = 0u; ( (whole) &&
                           (at < count) ); ++at)
    {
        const float left = _out[at] - ((float)mask[at] / 255.0f);

        _out[at] = (left > 0.0f) ? left : 0.0f;
    }

    free(mask);

    return whole;
}

/**
 * @brief Puts a picture together: the things over the shadow, and the line over
 *        both.
 *
 * @param[in]     _stage   the stage.
 * @param[in]     _things  the parts.
 * @param[in]     _shade   how dark the shadows are.
 * @param[in]     _line    how much of the line there is.
 * @param[in,out] _out     the surface.
 */
static
void
d_internal_stage3d_compose(
    const struct dj_stage3d* _stage,
    const uint8_t*           _things,
    const float*             _shade,
    const float*             _line,
    struct dj_surface2d*     _out
)
{
    const uint8_t ink[4] =
        { _stage->ink.r, _stage->ink.g, _stage->ink.b, 255u };

    for (size_t at = 0u; at < (_out->width * _out->height); ++at)
    {
        const uint8_t* thing = &_things[at * 4u];
        uint8_t*       to    =
            _out->pixels + ((at / _out->width) * _out->stride) +
            ((at % _out->width) * 4u);
        const double   alpha = (double)thing[3] / 255.0;
        const double   under = (double)_shade[at];
        const double   over  = (double)_line[at];

        // the colour as it is when it is multiplied by its alpha
        for (size_t each = 0u; each < 4u; ++each)
        {
            const double below =
                (each < 3u)
                ? ((double)thing[each] * alpha)
                : ((alpha + (under * (1.0 - alpha))) * 255.0);

            to[each] =
                (uint8_t)(((double)ink[each] * over) + (below * (1.0 - over)) +
                          0.5);
        }
    }

    return;
}

/*
d_stage3d_draw
  The parts, their shadows and the line, each by itself, and then together.
*/
bool
d_stage3d_draw(
    const struct dj_stage3d* _stage,
    struct dj_surface2d*     _out
)
{
    const size_t count  = (_out->width * _out->height) + 1u;
    uint8_t*     things = (uint8_t*)calloc(count,
                                           4u);
    float*       shade  = (float*)calloc(count,
                                         sizeof(float));
    float*       line   = (float*)calloc(count,
                                         sizeof(float));
    bool         picked = false;

    for (uint32_t at = 0u; at < _stage->count; ++at)
    {
        picked = ( (picked) ||
                   (_stage->parts[at].picked) );
    }

    bool whole = ( (things != NULL)  &&
                   (shade != NULL)   &&
                   (line != NULL) );

    if ( (whole)             &&
         (_out->width > 0u)  &&
         (_out->height > 0u) )
    {
        whole = ( (_stage->painter->things(_stage,
                                           things,
                                           _out->width,
                                           _out->height)) &&
                  (d_internal_stage3d_shade(_stage,
                                            shade,
                                            _out->width,
                                            _out->height)) );
        whole = ( (whole) &&
                  ( (!picked) ||
                    (d_internal_stage3d_line(_stage,
                                             line,
                                             _out->width,
                                             _out->height)) ) );
    }

    if (whole)
    {
        d_internal_stage3d_compose(_stage,
                                   things,
                                   shade,
                                   line,
                                   _out);
    }

    free(things);
    free(shade);
    free(line);

    return whole;
}

/**
 * @brief Draws a stage, for its picture.
 *
 * @param[in]     _state  the stage.
 * @param[in,out] _out    the surface.
 * @return true, or false without memory.
 */
static
bool
d_internal_stage3d_drawn(
    const void*          _state,
    struct dj_surface2d* _out
)
{
    return d_stage3d_draw((const struct dj_stage3d*)_state,
                          _out);
}

/**
 * @brief Lets another picture have a stage.
 *
 * @param[in] _state  the stage.
 * @return the stage.
 */
static
void*
d_internal_stage3d_shared(
    const void* _state
)
{
    // what it is does not change; how many have it does
    struct dj_internal_stage_held* held =
        (struct dj_internal_stage_held*)_state;

    (void)d_atomic_fetch_add_uint32(&held->holders,
                                    1u);

    return held;
}

/**
 * @brief Lets go of a stage a picture has.
 *
 * @param[in,out] _state  the stage.
 */
static
void
d_internal_stage3d_left(
    void* _state
)
{
    d_stage3d_free((struct dj_stage3d*)_state);

    return;
}

/*
d_stage3d_picture
  It has the stage, and so has every copy of it.
*/
bool
d_stage3d_picture(
    struct dj_stage3d*   _stage,
    struct dj_picture2d* _out
)
{
    static const struct dj_picture2d_ops OPS =
        { &d_internal_stage3d_drawn, &d_internal_stage3d_shared,
          &d_internal_stage3d_left };

    _out->ops    = (_stage) ? &OPS : NULL;
    _out->state  = (_stage) ? d_internal_stage3d_shared(_stage) : NULL;
    _out->width  = 0u;
    _out->height = 0u;
    _out->serial = 0u;

    return (_stage != NULL);
}
