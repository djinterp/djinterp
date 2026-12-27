/*******************************************************************************
* djinterp [render]                                              stage3d_plain.c
*
*   Faces over a grid of samples, what is nearest in front, and the light on
* them (stage3d_plain.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/stage3d_plain.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/stage3d_plain.h"  // its header
// std
#include <math.h>     // acos, ceil, cos, exp2, fabs, floor, fmax, fmin, sin
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_to_linear
#include "./stage3d_paint.h"  // d_stage3d_internal_soften
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  THE PAINTER
//==============================================================================

// PIXELS_MOST, SHADE_STEPS
//   constants: up to how many pixels a picture is drawn at twice its size, for
// its edges to be smooth; and into how many steps light is parted before it is
// a byte.
#define PIXELS_MOST 1600000u
#define SHADE_STEPS 4096u

// dj_internal_plain_lamp
//   struct: a lamp far away, seen as a disc: the way to it, the colour a white
// thing has that faces it, the angle from its middle to its edge, and the sine
// of that.
struct dj_internal_plain_lamp
{
    struct dj_vec3d toward;
    double          color[3];
    double          size;
    double          spread;
};

// dj_internal_plain_spot
//   struct: a point of a mesh as it is drawn: where in the grid, 1 over how far
// it is, 0 for one that is not in front of the eye; and there, on the side that
// is seen from outside and on the other, what the light does to a colour and
// what it adds to it.
struct dj_internal_plain_spot
{
    double x;
    double y;
    double share;
    double shade;
    double matte[2][3];
    double shine[2][3];
};

// dj_internal_plain_grid
//   struct: what is drawn on: samples, one or four a pixel.
struct dj_internal_plain_grid
{
    const struct dj_stage3d*      stage;
    struct dj_internal_plain_lamp lamps[3];
    size_t                        times;   // samples to a pixel, across and
                                           // down
    size_t                        width;
    size_t                        height;
    float*                        depths;  // 1 over how far; 0 where nothing is
    uint8_t*                      pixels;  // red, green, blue, alpha
    // for one thing: where it has been drawn
    uint8_t*                      marks;
    uint8_t*                      bytes;   // light as bytes, SHADE_STEPS of
                                           // them and one
    double                        ramp[D_STAGE3D_RAMP][3];
    double                        color[3];
    double                        opacity;
    bool                          ramped;
};

/**
 * @brief A lamp, where it is as the reader sees it.
 *
 * @param[in] _stage  the stage.
 * @param[in] _way    the way to it: to the right, up, and toward the reader.
 * @param[in] _color  its colour.
 * @param[in] _size   the angle from its middle to its edge.
 * @return the lamp.
 */
static
struct dj_internal_plain_lamp
d_internal_plain_lamp_at(
    const struct dj_stage3d* _stage,
    struct dj_vec3d          _way,
    struct dj_vec3d          _color,
    double                   _size
)
{
    const double                  turn = _stage->lens.yaw;
    struct dj_internal_plain_lamp lamp;  // filled before it is read

    lamp.toward   = d_vec3d_unit(d_vec3d_make(
        (cos(turn) * _way.x) + (sin(turn) * _way.z),
        _way.y,
        (cos(turn) * _way.z) - (sin(turn) * _way.x)));
    lamp.color[0] = _color.x;
    lamp.color[1] = _color.y;
    lamp.color[2] = _color.z;
    lamp.size     = _size;
    lamp.spread   = sin(_size);

    return lamp;
}

/**
 * @brief Makes a grid for a picture.
 *
 * @param[in]  _stage   the stage.
 * @param[in]  _width   how many pixels across.
 * @param[in]  _height  how many down.
 * @param[out] _out     receives the grid, clear.
 * @return true, or false without memory; d_internal_plain_grid_close frees it
 *         either way.
 */
static
bool
d_internal_plain_grid_open(
    const struct dj_stage3d*       _stage,
    size_t                         _width,
    size_t                         _height,
    struct dj_internal_plain_grid* _out
)
{
    _out->stage    = _stage;
    _out->lamps[0] = d_internal_plain_lamp_at(_stage,
                                              d_vec3d_make(-0.55,
                                                           1.15,
                                                           0.75),
                                              d_vec3d_make(0.60,
                                                           0.585,
                                                           0.56),
                                              0.10);
    _out->lamps[1] = d_internal_plain_lamp_at(_stage,
                                              d_vec3d_make(0.9,
                                                           0.25,
                                                           0.6),
                                              d_vec3d_make(0.07,
                                                           0.075,
                                                           0.09),
                                              0.30);
    _out->lamps[2] = d_internal_plain_lamp_at(_stage,
                                              d_vec3d_make(0.35,
                                                           0.5,
                                                           -1.0),
                                              d_vec3d_make(0.12,
                                                           0.12,
                                                           0.13),
                                              0.20);
    _out->times    = ( (_stage->eye.fine) &&
                       ((_width * _height) <= PIXELS_MOST) ) ? 2u : 1u;
    _out->width    = _width * _out->times;
    _out->height   = _height * _out->times;
    _out->depths   = (float*)calloc((_out->width * _out->height) + 1u,
                                    sizeof(float));
    _out->pixels   = (uint8_t*)calloc((_out->width * _out->height) + 1u,
                                      4u);
    _out->marks    = (uint8_t*)calloc((_out->width * _out->height) + 1u,
                                      1u);
    _out->bytes    = (uint8_t*)calloc(SHADE_STEPS + 1u,
                                      1u);
    _out->opacity  = 1.0;
    _out->ramped   = (_stage->ramp != NULL);

    for (size_t at = 0u; ( (_out->bytes) &&
                           (at <= SHADE_STEPS) ); ++at)
    {
        const float light = (float)at / (float)SHADE_STEPS;

        _out->bytes[at] =
            d_color_rgba_u8_from_linear(d_color_rgba_make(light,
                                                          light,
                                                          light,
                                                          1.0f)).r;
    }

    for (size_t at = 0u; ( (_stage->ramp) &&
                           (at < D_STAGE3D_RAMP) ); ++at)
    {
        const struct dj_color_rgba light =
            d_color_rgba_u8_to_linear(_stage->ramp[at]);

        _out->ramp[at][0] = (double)light.r;
        _out->ramp[at][1] = (double)light.g;
        _out->ramp[at][2] = (double)light.b;
    }

    return ( (_out->depths != NULL)  &&
             (_out->pixels != NULL)  &&
             (_out->marks != NULL)   &&
             (_out->bytes != NULL) );
}

/**
 * @brief Frees a grid's memory.
 *
 * @param[in,out] _grid  the grid.
 */
static
void
d_internal_plain_grid_close(
    struct dj_internal_plain_grid* _grid
)
{
    free(_grid->depths);
    free(_grid->pixels);
    free(_grid->marks);
    free(_grid->bytes);

    return;
}


//==============================================================================
// 2.  LIGHT
//==============================================================================

/**
 * @brief How much of a lamp a surface has that looks some way, one that is half
 *        behind it half.
 *
 * @param[in] _lamp    the lamp.
 * @param[in] _normal  the way it looks.
 * @return it, 0 to 1.
 */
static
double
d_internal_plain_lamp_reach(
    const struct dj_internal_plain_lamp* _lamp,
    struct dj_vec3d                      _normal
)
{
    const double cosine = d_vec3d_dot(_lamp->toward,
                                      _normal);
    const double above  = cosine + _lamp->spread;

    return (cosine > _lamp->spread)
           ? cosine
           : (above < 0.0)
           ? 0.0
           : ((above * above) / (4.0 * _lamp->spread));
}

/**
 * @brief How bright a lamp's image is in a surface that is not quite a mirror.
 *
 * @param[in] _lamp    the lamp.
 * @param[in] _mirror  the way what is seen in it comes from.
 * @param[in] _blur    how far it is blurred.
 * @return it.
 */
static
double
d_internal_plain_lamp_shine(
    const struct dj_internal_plain_lamp* _lamp,
    struct dj_vec3d                      _mirror,
    double                               _blur
)
{
    const double square = _blur * _blur;
    const double angle  = acos(fmax(-1.0,
                                    fmin(1.0,
                                         d_vec3d_dot(_lamp->toward,
                                                     _mirror))));
    const double inner  = tan((_lamp->size - angle) * 0.5);
    const double outer  = tan(fmin((_lamp->size + angle) * 0.5,
                                   1.5));
    const double across = tan(_lamp->size * 0.5);
    const double strip  =
        ((inner / sqrt(square + (inner * inner))) +
         (outer / sqrt(square + (outer * outer)))) * 0.5;

    return (strip > 0.0)
           ? ((strip * (across / sqrt(square + (across * across)))) /
              (_lamp->spread * _lamp->spread))
           : 0.0;
}

/**
 * @brief Works out the light at a point on one of its sides: the lamps, and a
 *        room that is lighter above than below.
 *
 * @param[in]  _grid     the grid.
 * @param[in]  _surface  what it is of.
 * @param[in]  _normal   the way it looks there.
 * @param[in]  _toward   the way to the eye.
 * @param[out] _matte    receives what its colour is multiplied by.
 * @param[out] _shine    receives what is added to that.
 */
static
void
d_internal_plain_light(
    const struct dj_internal_plain_grid* _grid,
    const struct dj_stage3d_surface*     _surface,
    struct dj_vec3d                      _normal,
    struct dj_vec3d                      _toward,
    double                               _matte[3],
    double                               _shine[3]
)
{
    static const double   DARK[3] = { 0.17, 0.17, 0.18 };
    static const double   MORE[3] = { 0.27, 0.28, 0.31 };
    const double          facing  = fabs(d_vec3d_dot(_normal,
                                                     _toward));
    const struct dj_vec3d mirror  = d_vec3d_sub(d_vec3d_scale(
                                                    _normal,
                                                    d_vec3d_dot(_normal,
                                                                _toward) * 2.0),
                                                _toward);

    // a layer that throws light back, by how rough it is and how steeply it is
    // looked at: djinterp's surface_gloss
    const double rough = _surface->roughness;
    const double least = fmin((1.0 - rough) * (1.0 - rough),
                              exp2(-9.28 * facing));
    const double edge  = (least * (1.0 - rough)) + (0.0425 - (rough * 0.0275));
    const double scale = (1.04 - (rough * 0.572)) - (edge * 1.04);
    const double bias  = (edge * 1.04) + ((rough * 0.022) - 0.04);
    const double edges = fmin(
        1.0,
        25.0 * _surface->specular * (1.0 + (50.0 * _surface->specular)));
    const double back  =
        (_surface->specular > 0.0)
        ? ((_surface->specular * scale) + (edges * bias))
        : 0.0;
    const double left  =
        (_surface->specular > 0.0)
        ? ((1.0 - (_surface->specular * scale)) - (edges * bias))
        : 1.0;
    const double blur  = (rough * rough) / (1.0 + (0.65 * rough * rough));

    for (size_t each = 0u; each < 3u; ++each)
    {
        double matte = DARK[each] + (MORE[each] * (0.5 + (_normal.y / 3.0)));
        double shine = DARK[each] + (MORE[each] * ((mirror.y + 1.0) / 2.0));

        for (size_t lamp = 0u; lamp < 3u; ++lamp)
        {
            matte +=
                d_internal_plain_lamp_reach(&_grid->lamps[lamp],
                                            _normal) *
                _grid->lamps[lamp].color[each];
            shine += (back > 0.0) ? (d_internal_plain_lamp_shine(
                                         &_grid->lamps[lamp],
                                         mirror,
                                         blur) *
                                     _grid->lamps[lamp].color[each]) : 0.0;
        }

        _matte[each] = (1.0 - _surface->lit) + (_surface->lit * matte * left);
        _shine[each] = _surface->lit * shine * back;
    }

    return;
}

/**
 * @brief Finds where a point is in a grid.
 *
 * @param[in]  _grid   the grid.
 * @param[in]  _point  the point.
 * @param[out] _out    receives where.
 */
static
void
d_internal_plain_spot_place(
    const struct dj_internal_plain_grid* _grid,
    struct dj_vec3d                      _point,
    struct dj_internal_plain_spot*       _out
)
{
    const struct dj_vec3d seen = d_lens3d_project(&_grid->stage->lens,
                                                  _point,
                                                  (double)_grid->width,
                                                  (double)_grid->height);

    _out->x     = seen.x;
    _out->y     = seen.y;
    _out->share =
        (seen.z > (_grid->stage->lens.least * 1e-3)) ? (1.0 / seen.z) : 0.0;

    return;
}

/**
 * @brief Finds where every point of a mesh is, and the light on it.
 *
 * @param[in] _grid  the grid.
 * @param[in] _part  the mesh and what it is of.
 * @param[in] _lit   whether the light is asked for.
 * @return them, which free frees; NULL without memory.
 */
static
struct dj_internal_plain_spot*
d_internal_plain_spots(
    const struct dj_internal_plain_grid* _grid,
    const struct dj_stage3d_part*        _part,
    bool                                 _lit
)
{
    const struct dj_mesh3d*        mesh  = &_part->mesh;
    struct dj_internal_plain_spot* spots =
        (struct dj_internal_plain_spot*)calloc(
            (size_t)mesh->point_count + 1u,
            sizeof(struct dj_internal_plain_spot));

    for (uint32_t at = 0u; ( (spots) &&
                             (at < mesh->point_count) ); ++at)
    {
        const struct dj_vec3d point  = d_mesh3d_at(mesh,
                                                   at);
        const float*          out    = &mesh->normals[(size_t)at * 3u];
        const struct dj_vec3d toward = d_vec3d_unit(d_vec3d_sub(
                                                        _grid->stage->lens.eye,
                                                        point));
        const struct dj_vec3d normal =
            d_vec3d_unit(d_vec3d_make((double)out[0],
                                      (double)out[1],
                                      (double)out[2]));

        d_internal_plain_spot_place(_grid,
                                    point,
                                    &spots[at]);
        spots[at].shade = (mesh->shades) ? (double)mesh->shades[at] : 0.0;

        if (_lit)
        {
            // the back of a surface is lit from its own side
            const bool away = (d_vec3d_dot(normal,
                                           toward) < 0.0);

            d_internal_plain_light(_grid,
                                   &_part->surface,
                                   normal,
                                   toward,
                                   spots[at].matte[0],
                                   spots[at].shine[0]);
            d_internal_plain_light(_grid,
                                   &_part->surface,
                                   (away) ? d_vec3d_scale(normal,
                                                          -1.0) : normal,
                                   toward,
                                   spots[at].matte[1],
                                   spots[at].shine[1]);
        }
    }

    return spots;
}


//==============================================================================
// 3.  FACES
//==============================================================================

// d_internal_plain_put
//   type: does something to the sample a face covers, at some weights of its
// three corners.
typedef void (*d_internal_plain_put)(
    struct dj_internal_plain_grid*             _grid,
    size_t                                     _at,
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3],
    bool                                       _behind);

/**
 * @brief The colour a face has at a sample.
 *
 * @param[in]  _grid     the grid.
 * @param[in]  _corners  its corners.
 * @param[in]  _weights  how near the sample is to each.
 * @param[in]  _behind   whether it is seen from its back.
 * @param[out] _out      receives the colour.
 */
static
void
d_internal_plain_face_color(
    const struct dj_internal_plain_grid*       _grid,
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3],
    bool                                       _behind,
    uint8_t                                    _out[3]
)
{
    const size_t side  = (_behind) ? 1u : 0u;
    double       parts[3];
    double       sum   = 0.0;
    double       shade = 0.0;

    // the weights freed of the perspective
    for (size_t at = 0u; at < 3u; ++at)
    {
        parts[at] = _weights[at] * _corners[at]->share;
        sum      += parts[at];
    }

    for (size_t at = 0u; at < 3u; ++at)
    {
        parts[at] /= sum;
        shade     += parts[at] * _corners[at]->shade;
    }

    const size_t step = (size_t)fmax(0.0,
                                     fmin((double)D_STAGE3D_RAMP - 1.0,
                                          shade * (double)D_STAGE3D_RAMP));

    for (size_t each = 0u; each < 3u; ++each)
    {
        double matte = 0.0;
        double shine = 0.0;

        for (size_t at = 0u; at < 3u; ++at)
        {
            matte += parts[at] * _corners[at]->matte[side][each];
            shine += parts[at] * _corners[at]->shine[side][each];
        }

        const double light =
            (((_grid->ramped)
              ? _grid->ramp[step][each]
              : _grid->color[each]) * matte) + shine;

        _out[each] =
            _grid->bytes[(size_t)(fmax(0.0,
                                       fmin(1.0,
                                            light)) * (double)SHADE_STEPS +
                                  0.5)];
    }

    return;
}

/**
 * @brief How near a sample of a face is.
 *
 * @param[in] _corners  its corners.
 * @param[in] _weights  how near the sample is to each.
 * @return 1 over how far.
 */
static
float
d_internal_plain_face_depth(
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3]
)
{
    return (float)(((_weights[0] * _corners[0]->share) +
                    (_weights[1] * _corners[1]->share)) +
                   (_weights[2] * _corners[2]->share));
}

/**
 * @brief Paints a sample, where nothing is nearer.
 *
 * @param[in,out] _grid     the grid.
 * @param[in]     _at       the sample.
 * @param[in]     _corners  the face's corners.
 * @param[in]     _weights  how near the sample is to each.
 * @param[in]     _behind   whether it is seen from its back.
 */
static
void
d_internal_plain_put_solid(
    struct dj_internal_plain_grid*             _grid,
    size_t                                     _at,
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3],
    bool                                       _behind
)
{
    const float depth = d_internal_plain_face_depth(_corners,
                                                    _weights);

    if (depth > _grid->depths[_at])
    {
        _grid->depths[_at] = depth;
        d_internal_plain_face_color(_grid,
                                    _corners,
                                    _weights,
                                    _behind,
                                    &_grid->pixels[_at * 4u]);
        _grid->pixels[(_at * 4u) + 3u] = 255u;
    }

    return;
}

/**
 * @brief Lays a colour over a sample, once for each thing, where nothing is
 *        nearer: as a screen does, by its bytes.
 *
 * @param[in,out] _grid     the grid.
 * @param[in]     _at       the sample.
 * @param[in]     _corners  the face's corners.
 * @param[in]     _weights  how near the sample is to each.
 * @param[in]     _behind   whether it is seen from its back.
 */
static
void
d_internal_plain_put_over(
    struct dj_internal_plain_grid*             _grid,
    size_t                                     _at,
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3],
    bool                                       _behind
)
{
    uint8_t*     to    = &_grid->pixels[_at * 4u];
    const double there = ((double)to[3] / 255.0) * (1.0 - _grid->opacity);
    const double whole = _grid->opacity + there;
    uint8_t      color[3];

    if ( (_grid->marks[_at] != 0u) ||
         (d_internal_plain_face_depth(_corners,
                                      _weights) <= _grid->depths[_at]) )
    {
        return;
    }

    _grid->marks[_at] = 1u;
    d_internal_plain_face_color(_grid,
                                _corners,
                                _weights,
                                _behind,
                                color);

    for (size_t each = 0u; each < 3u; ++each)
    {
        to[each] =
            (uint8_t)(((((double)color[each] * _grid->opacity) +
                        ((double)to[each] * there)) / whole) + 0.5);
    }

    to[3] = (uint8_t)((whole * 255.0) + 0.5);

    return;
}

/**
 * @brief Marks a sample.
 *
 * @param[in,out] _grid     the grid.
 * @param[in]     _at       the sample.
 * @param[in]     _corners  the face's corners.
 * @param[in]     _weights  how near the sample is to each.
 * @param[in]     _behind   whether it is seen from its back.
 */
static
void
d_internal_plain_put_mark(
    struct dj_internal_plain_grid*             _grid,
    size_t                                     _at,
    const struct dj_internal_plain_spot* const _corners[3],
    const double                               _weights[3],
    bool                                       _behind
)
{
    (void)_corners;
    (void)_weights;
    (void)_behind;
    _grid->marks[_at] = 1u;

    return;
}

/**
 * @brief Goes over the samples a face covers.
 *
 * @param[in,out] _grid     the grid.
 * @param[in]     _corners  its corners.
 * @param[in]     _put      what is done to each.
 */
static
void
d_internal_plain_face_draw(
    struct dj_internal_plain_grid*             _grid,
    const struct dj_internal_plain_spot* const _corners[3],
    d_internal_plain_put                       _put
)
{
    const struct dj_internal_plain_spot* a    = _corners[0];
    const struct dj_internal_plain_spot* b    = _corners[1];
    const struct dj_internal_plain_spot* c    = _corners[2];
    const double                         area =
        ((b->x - a->x) * (c->y - a->y)) - ((b->y - a->y) * (c->x - a->x));

    // one that is not all before the eye, or is seen from its edge
    if ( (a->share <= 0.0)  ||
         (b->share <= 0.0)  ||
         (c->share <= 0.0)  ||
         (!(fabs(area) > 1e-12)) )
    {
        return;
    }

    const double left   = fmax(0.0,
                               ceil(fmin(a->x,
                                         fmin(b->x,
                                              c->x)) - 0.5));
    const double right  = fmin((double)_grid->width - 1.0,
                               floor(fmax(a->x,
                                          fmax(b->x,
                                               c->x)) - 0.5));
    const double top    = fmax(0.0,
                               ceil(fmin(a->y,
                                         fmin(b->y,
                                              c->y)) - 0.5));
    const double bottom = fmin((double)_grid->height - 1.0,
                               floor(fmax(a->y,
                                          fmax(b->y,
                                               c->y)) - 0.5));

    for (double row = top; row <= bottom; row += 1.0)
    {
        for (double column = left; column <= right; column += 1.0)
        {
            const double x = (column + 0.5) - a->x;
            const double y = (row + 0.5) - a->y;
            double       weights[3];

            weights[1] = ((x * (c->y - a->y)) - (y * (c->x - a->x))) / area;
            weights[2] = ((y * (b->x - a->x)) - (x * (b->y - a->y))) / area;
            weights[0] = (1.0 - weights[1]) - weights[2];

            if ( (weights[0] >= 0.0)  &&
                 (weights[1] >= 0.0)  &&
                 (weights[2] >= 0.0) )
            {
                _put(_grid,
                     ((size_t)row * _grid->width) + (size_t)column,
                     _corners,
                     weights,
                     (area > 0.0));
            }
        }
    }

    return;
}

/**
 * @brief Goes over every face of a mesh.
 *
 * @param[in,out] _grid   the grid.
 * @param[in]     _mesh   the mesh.
 * @param[in]     _spots  where its points are.
 * @param[in]     _put    what is done to each sample they cover.
 */
static
void
d_internal_plain_faces_draw(
    struct dj_internal_plain_grid*       _grid,
    const struct dj_mesh3d*              _mesh,
    const struct dj_internal_plain_spot* _spots,
    d_internal_plain_put                 _put
)
{
    for (uint32_t at = 0u; at < _mesh->face_count; ++at)
    {
        const uint32_t*                      face =
            &_mesh->faces[(size_t)at * 3u];
        const struct dj_internal_plain_spot* corners[3];

        corners[0] = &_spots[face[0]];
        corners[1] = &_spots[face[1]];
        corners[2] = &_spots[face[2]];
        d_internal_plain_face_draw(_grid,
                                   corners,
                                   _put);
    }

    return;
}


//==============================================================================
// 4.  WHAT IT DRAWS
//==============================================================================

/**
 * @brief Draws one part, with the light on it.
 *
 * @param[in,out] _grid  the grid.
 * @param[in]     _part  the part.
 * @return true, or false without memory.
 */
static
bool
d_internal_plain_part(
    struct dj_internal_plain_grid* _grid,
    const struct dj_stage3d_part*  _part
)
{
    const struct dj_color_rgba light =
        d_color_rgba_u8_to_linear(_part->surface.color);

    // what nothing is seen of has no colour to lay over what is there
    if ( (_part->surface.over) &&
         (!(_part->surface.opacity > 0.0)) )
    {
        return true;
    }

    struct dj_internal_plain_spot* spots = d_internal_plain_spots(_grid,
                                                                  _part,
                                                                  true);

    if (!spots)
    {
        return false;
    }

    _grid->color[0] = (double)light.r;
    _grid->color[1] = (double)light.g;
    _grid->color[2] = (double)light.b;
    _grid->opacity  = fmin(1.0,
                           _part->surface.opacity);
    _grid->ramped   = ( (_grid->stage->ramp != NULL) &&
                        (_part->mesh.shades != NULL) );

    for (size_t at = 0u; ( (_part->surface.over) &&
                           (at < (_grid->width * _grid->height)) ); ++at)
    {
        _grid->marks[at] = 0u;
    }

    d_internal_plain_faces_draw(
        _grid,
        &_part->mesh,
        spots,
        (_part->surface.over)
                                ? &d_internal_plain_put_over
                                : &d_internal_plain_put_solid);
    free(spots);

    return true;
}

/**
 * @brief Gives each pixel the colour of its samples, each as strong as it is
 *        opaque.
 *
 * @param[in]     _grid    the grid.
 * @param[in,out] _out     the pixels.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 */
static
void
d_internal_plain_shrink(
    const struct dj_internal_plain_grid* _grid,
    uint8_t*                             _out,
    size_t                               _width,
    size_t                               _height
)
{
    for (size_t at = 0u; at < (_width * _height); ++at)
    {
        const size_t left    = (at % _width) * _grid->times;
        const size_t top     = (at / _width) * _grid->times;
        uint32_t     sums[4] = { 0u, 0u, 0u, 0u };

        for (size_t each = 0u; each < (_grid->times * _grid->times); ++each)
        {
            const uint8_t* from =
                &_grid->pixels[(((top + (each / _grid->times)) * _grid->width) +
                                left + (each % _grid->times)) * 4u];

            sums[0] += (uint32_t)from[0] * from[3];
            sums[1] += (uint32_t)from[1] * from[3];
            sums[2] += (uint32_t)from[2] * from[3];
            sums[3] += from[3];
        }

        for (size_t each = 0u; ( (sums[3] > 0u) &&
                                 (each < 3u) ); ++each)
        {
            _out[(at * 4u) + each] =
                (uint8_t)((sums[each] + (sums[3] / 2u)) / sums[3]);
        }

        _out[(at * 4u) + 3u] =
            (uint8_t)(sums[3] / (uint32_t)(_grid->times * _grid->times));
    }

    return;
}

/**
 * @brief How many of the samples of a pixel are marked.
 *
 * @param[in] _grid  the grid.
 * @param[in] _x     the pixel, across.
 * @param[in] _y     the same, down.
 * @return a part of them, 0 to 1.
 */
static
double
d_internal_plain_marked(
    const struct dj_internal_plain_grid* _grid,
    size_t                               _x,
    size_t                               _y
)
{
    uint32_t count = 0u;

    for (size_t each = 0u; each < (_grid->times * _grid->times); ++each)
    {
        count +=
            _grid->marks[(((_y * _grid->times) + (each / _grid->times)) *
                          _grid->width) + (_x * _grid->times) +
                         (each % _grid->times)];
    }

    return (double)count / (double)(_grid->times * _grid->times);
}

/**
 * @brief Draws the parts: those that are solid, and then what is laid over
 *        them.
 *
 * @param[in]     _stage   the stage.
 * @param[in,out] _out     the pixels.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @return true, or false without memory.
 */
static
bool
d_internal_plain_things(
    const struct dj_stage3d* _stage,
    uint8_t*                 _out,
    size_t                   _width,
    size_t                   _height
)
{
    struct dj_internal_plain_grid grid;  // filled before it is read
    bool                          whole = d_internal_plain_grid_open(_stage,
                                                                     _width,
                                                                     _height,
                                                                     &grid);

    for (uint32_t at = 0u; at < (_stage->count * 2u); ++at)
    {
        const struct dj_stage3d_part* part = &_stage->parts[at % _stage->count];

        if (part->surface.over == (at >= _stage->count))
        {
            whole = ( (whole) &&
                      (d_internal_plain_part(&grid,
                                             part)) );
        }
    }

    if (whole)
    {
        d_internal_plain_shrink(&grid,
                                _out,
                                _width,
                                _height);
    }

    d_internal_plain_grid_close(&grid);

    return whole;
}

/**
 * @brief Marks where a part throws its shadow, as the first lamp does, on a
 *        floor under all of them.
 *
 * @param[in,out] _grid  the grid.
 * @param[in]     _part  the part.
 * @return true, or false without memory.
 */
static
bool
d_internal_plain_shadow(
    struct dj_internal_plain_grid* _grid,
    const struct dj_stage3d_part*  _part
)
{
    const struct dj_vec3d          lamp  = _grid->lamps[0].toward;
    struct dj_internal_plain_spot* spots = d_internal_plain_spots(_grid,
                                                                  _part,
                                                                  false);

    for (uint32_t at = 0u; ( (spots) &&
                             (at < _part->mesh.point_count) ); ++at)
    {
        const struct dj_vec3d point = d_mesh3d_at(&_part->mesh,
                                                  at);
        const double          rise  = (point.y - _grid->stage->low.y) / lamp.y;

        d_internal_plain_spot_place(_grid,
                                    d_vec3d_sub(point,
                                                d_vec3d_scale(lamp,
                                                              rise)),
                                    &spots[at]);
    }

    if (spots)
    {
        d_internal_plain_faces_draw(_grid,
                                    &_part->mesh,
                                    spots,
                                    &d_internal_plain_put_mark);
    }

    free(spots);

    return (spots != NULL);
}

/**
 * @brief How dark the shadows are: half the light is the first lamp's, and the
 *        farther from the middle of one the less it is dark.
 *
 * @param[in]     _stage   the stage.
 * @param[in,out] _out     the pixels.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @return true, or false without memory.
 */
static
bool
d_internal_plain_shadows(
    const struct dj_stage3d* _stage,
    float*                   _out,
    size_t                   _width,
    size_t                   _height
)
{
    struct dj_internal_plain_grid grid;  // filled before it is read
    bool                          whole = d_internal_plain_grid_open(_stage,
                                                                     _width,
                                                                     _height,
                                                                     &grid);

    for (uint32_t at = 0u; at < _stage->count; ++at)
    {
        whole = ( (whole) &&
                  ( (_stage->parts[at].surface.over) ||
                    (d_internal_plain_shadow(&grid,
                                             &_stage->parts[at])) ) );
    }

    for (size_t at = 0u; ( (whole) &&
                           (at < (_width * _height)) ); ++at)
    {
        _out[at] =
            (float)(d_internal_plain_marked(&grid,
                                            at % _width,
                                            at / _width) * 0.5 *
                    _stage->shadow);
    }

    d_internal_plain_grid_close(&grid);

    return ( (whole) &&
             (d_stage3d_internal_soften(_out,
                                        _width,
                                        _height,
                                        1u + (_height / 110u))) );
}

/**
 * @brief How much of each pixel is of what is picked.
 *
 * @param[in]     _stage   the stage.
 * @param[in,out] _out     the pixels.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @return true, or false without memory.
 */
static
bool
d_internal_plain_picked(
    const struct dj_stage3d* _stage,
    uint8_t*                 _out,
    size_t                   _width,
    size_t                   _height
)
{
    struct dj_internal_plain_grid grid;  // filled before it is read
    bool                          whole = d_internal_plain_grid_open(_stage,
                                                                     _width,
                                                                     _height,
                                                                     &grid);

    for (uint32_t at = 0u; at < _stage->count; ++at)
    {
        const struct dj_stage3d_part* part = &_stage->parts[at];

        if ( (whole) &&
             (part->picked) )
        {
            struct dj_internal_plain_spot* spots =
                d_internal_plain_spots(&grid,
                                       part,
                                       false);

            whole = (spots != NULL);

            if (whole)
            {
                d_internal_plain_faces_draw(&grid,
                                            &part->mesh,
                                            spots,
                                            &d_internal_plain_put_mark);
            }

            free(spots);
        }
    }

    for (size_t at = 0u; ( (whole) &&
                           (at < (_width * _height)) ); ++at)
    {
        _out[at] =
            (uint8_t)((d_internal_plain_marked(&grid,
                                               at % _width,
                                               at / _width) * 255.0) + 0.5);
    }

    d_internal_plain_grid_close(&grid);

    return whole;
}

/*
d_stage3d_painter_plain
  It keeps nothing.
*/
const struct dj_stage3d_painter*
d_stage3d_painter_plain(void)
{
    static const struct dj_stage3d_painter PLAIN =
        { NULL, &d_internal_plain_things, &d_internal_plain_shadows,
          &d_internal_plain_picked, NULL };

    return &PLAIN;
}
