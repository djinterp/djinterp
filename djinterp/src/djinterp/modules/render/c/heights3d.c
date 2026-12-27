/*******************************************************************************
* djinterp [render]                                                  heights3d.c
*
*   A mesh of a table's numbers, and its lines (heights3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/heights3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/heights3d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, floor, fmax, fmin, isnan, sqrt
#include <stdlib.h>  // calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_from_rgb_hex
#include "./render_room.h"  // d_render_internal_room


//==============================================================================
// 1.  NUMBERS OVER A FLOOR
//==============================================================================

// WIDE, HIGH
//   constants: how large the box is that numbers are in where nobody says.
#define WIDE 2.0
#define HIGH 1.05

/*
d_heights3d_of
  Its scale begins and ends where a person would count from and to.
*/
struct dj_heights3d
d_heights3d_of(
    const double* _numbers,
    uint32_t      _columns,
    uint32_t      _rows
)
{
    const size_t        count = (size_t)_columns * _rows;
    const double        along = fmax(1.0,
                                     (double)_columns);
    const double        deep  = fmax(0.8,
                                     fmin(WIDE,
                                          WIDE * sqrt((double)_rows / along)));
    struct dj_heights3d land;  // filled before it is read

    land.numbers = _numbers;
    land.columns = _columns;
    land.rows    = _rows;
    land.behind  = false;
    land.whole   = true;
    land.least   = HUGE_VAL;
    land.most    = -HUGE_VAL;
    land.low     = d_vec3d_make(-WIDE / 2.0,
                                0.0,
                                -deep / 2.0);
    land.high    = d_vec3d_make(WIDE / 2.0,
                                HIGH,
                                deep / 2.0);

    for (size_t at = 0u; at < count; ++at)
    {
        const double each = _numbers[at];

        land.least = (each < land.least) ? each : land.least;
        land.most  = (each > land.most) ? each : land.most;
        land.whole = ( (land.whole) &&
                       ( (isnan(each)) ||
                         (each == floor(each)) ) );
    }

    land.scale =
        (land.least > land.most) ? d_scale2d_linear(0.0,
                                                    1.0,
                                                    5u,
                                                    false) : d_scale2d_linear(
                                                                 land.least,
                                                                 land.most,
                                                                 5u,
                                                                 false);

    return land;
}

/*
d_heights3d_place
  As far along as its column is among them, and as far behind as its row.
*/
struct dj_vec3d
d_heights3d_place(
    const struct dj_heights3d* _land,
    uint32_t                   _column,
    uint32_t                   _row,
    double                     _height
)
{
    const struct dj_vec3d size   = d_vec3d_sub(_land->high,
                                               _land->low);
    const double          across =
        (double)_column / (double)(_land->columns - 1u);
    const double          behind = (double)_row / (double)(_land->rows - 1u);

    // what comes first stands nearest, or numbers grow toward the reader
    const double part = (_land->behind) ? (1.0 - behind) : behind;

    return d_vec3d_make(_land->low.x + (size.x * across),
                        _land->low.y + (size.y * d_scale2d_place(&_land->scale,
                                                                 _height)),
                        _land->low.z + (size.z * part));
}


//==============================================================================
// 2.  ITS MESH
//==============================================================================

/**
 * @brief Adds the faces between the numbers. A place with a number missing at a
 *        corner is a hole.
 *
 * @param[in]     _land  the numbers.
 * @param[in,out] _mesh  a mesh that has a point for each number and nothing
 *                       else, and room for its faces.
 */
static
void
d_internal_heights3d_faces(
    const struct dj_heights3d* _land,
    struct dj_mesh3d*          _mesh
)
{
    const double* numbers = _land->numbers;

    for (uint32_t row = 0u; (row + 1u) < _land->rows; ++row)
    {
        for (uint32_t column = 0u; (column + 1u) < _land->columns; ++column)
        {
            const uint32_t a = (row * _land->columns) + column;
            const uint32_t b = a + _land->columns;

            if ( (isnan(numbers[a]))       ||
                 (isnan(numbers[a + 1u]))  ||
                 (isnan(numbers[b]))       ||
                 (isnan(numbers[b + 1u])) )
            {
                continue;
            }

            // the rows go one way or the other, and the faces look up in both
            if (!_land->behind)
            {
                d_mesh3d_face(_mesh,
                              a,
                              b,
                              b + 1u);
                d_mesh3d_face(_mesh,
                              a,
                              b + 1u,
                              a + 1u);
            }
            else
            {
                d_mesh3d_face(_mesh,
                              b,
                              a,
                              a + 1u);
                d_mesh3d_face(_mesh,
                              b,
                              a + 1u,
                              b + 1u);
            }
        }
    }

    return;
}

/*
d_heights3d_add_faces
  A point for each number, two faces between four of them, and the way out of
the faces about it at each point.
*/
bool
d_heights3d_add_faces(
    const struct dj_heights3d* _land,
    struct dj_mesh3d*          _mesh
)
{
    const size_t     count = (size_t)_land->columns * _land->rows;
    struct dj_mesh3d made;  // filled before it is read

    d_mesh3d_init(&made);

    bool whole = ( (d_mesh3d_reserve(&made,
                                     count,
                                     count * 2u)) &&
                   (d_mesh3d_shaded(&made)) );

    for (size_t at = 0u; ( (whole) &&
                           (at < count) ); ++at)
    {
        const double          height = _land->numbers[at];
        const double          known  = (isnan(height)) ? _land->least : height;
        const double          part   =
            (_land->most > _land->least)
            ? ((known - _land->least) / (_land->most - _land->least))
            : 0.5;
        const struct dj_vec3d place  = d_heights3d_place(
                                           _land,
                                           (uint32_t)(at % _land->columns),
                                           (uint32_t)(at / _land->columns),
                                           known);
        const uint32_t        point  = d_mesh3d_point(&made,
                                                      place,
                                                      d_vec3d_make(0.0,
                                                                   1.0,
                                                                   0.0));

        // never quite at an end, where the next colour is another's
        made.shades[point] = (float)(0.002 + (part * 0.996));
    }

    if (whole)
    {
        d_internal_heights3d_faces(_land,
                                   &made);
        whole = d_mesh3d_smooth(&made);
    }

    if ( (whole) &&
         (_mesh->point_count == 0u) )
    {
        d_mesh3d_release(_mesh);
        *_mesh = made;

        return true;
    }

    whole = ( (whole) &&
              (d_mesh3d_add(_mesh,
                            &made)) );
    d_mesh3d_release(&made);

    return whole;
}

/**
 * @brief Adds a line along a landscape, or behind it, broken where a number is
 *        missing.
 *
 * @param[in]     _land    the numbers.
 * @param[in]     _along   whether it goes along.
 * @param[in]     _which   which of them.
 * @param[in]     _thick   how thick it is.
 * @param[in,out] _points  room for as many points as it has.
 * @param[in,out] _mesh    the lines.
 * @return true, or false without memory.
 */
static
bool
d_internal_heights3d_line(
    const struct dj_heights3d* _land,
    bool                       _along,
    uint32_t                   _which,
    double                     _thick,
    struct dj_vec3d*           _points,
    struct dj_mesh3d*          _mesh
)
{
    const uint32_t far   = (_along) ? _land->columns : _land->rows;
    uint32_t       count = 0u;
    bool           whole = true;

    for (uint32_t at = 0u; at < far; ++at)
    {
        const uint32_t column = (_along) ? at : _which;
        const uint32_t row    = (_along) ? _which : at;
        const double   height = d_heights3d_at(_land,
                                               column,
                                               row);

        if (isnan(height))
        {
            whole = ( (d_mesh3d_add_tube(_mesh,
                                         _points,
                                         count,
                                         _thick,
                                         4u)) &&
                      (whole) );
            count = 0u;
        }
        else
        {
            _points[count] = d_heights3d_place(_land,
                                               column,
                                               row,
                                               height);
            count         += 1u;
        }
    }

    return ( (d_mesh3d_add_tube(_mesh,
                                _points,
                                count,
                                _thick,
                                4u)) &&
             (whole) );
}

/*
d_heights3d_add_lines
  Tubes, for a mesh of their own.
*/
bool
d_heights3d_add_lines(
    const struct dj_heights3d* _land,
    double                     _thick,
    struct dj_mesh3d*          _mesh
)
{
    struct dj_vec3d* points = NULL;
    uint32_t         room   = 0u;
    bool             whole  = d_render_internal_room(
                                  (void**)&points,
                                  &room,
                                  (size_t)_land->columns + _land->rows,
                                  sizeof(struct dj_vec3d));

    for (uint32_t row = 0u; ( (whole) &&
                              (row < _land->rows) ); ++row)
    {
        whole = d_internal_heights3d_line(_land,
                                          true,
                                          row,
                                          _thick,
                                          points,
                                          _mesh);
    }

    for (uint32_t column = 0u; ( (whole) &&
                                 (column < _land->columns) ); ++column)
    {
        whole = d_internal_heights3d_line(_land,
                                          false,
                                          column,
                                          _thick,
                                          points,
                                          _mesh);
    }

    free(points);

    return whole;
}


//==============================================================================
// 3.  ON A STAGE
//==============================================================================

// LINE
//   constant: how thick the lines on a landscape are.
#define LINE 0.007

/**
 * @brief Says which colours the least to the most of a landscape have: one hue,
 *        or two about nothing where it goes over it and under it.
 *
 * @param[in]     _land     the numbers.
 * @param[in]     _palette  the colours.
 * @param[in,out] _stage    the stage.
 * @return true, or false without memory.
 */
static
bool
d_internal_heights3d_colors(
    const struct dj_heights3d* _land,
    const struct dj_palette2d* _palette,
    struct dj_stage3d*         _stage
)
{
    const bool              two    = ( (_land->least < 0.0) &&
                                       (_land->most > 0.0) );
    const double            middle =
        (two) ? (-_land->least / (_land->most - _land->least)) : 0.0;
    struct dj_color_rgba_u8 ramp[D_STAGE3D_RAMP];  // filled before it is read

    for (size_t at = 0u; at < D_STAGE3D_RAMP; ++at)
    {
        const double part  = (double)at / (double)(D_STAGE3D_RAMP - 1u);
        const double reach = (part < middle) ? middle : (1.0 - middle);
        const double side  = (part - middle) / fmax(1e-9,
                                                    reach);

        ramp[at] = (two) ? d_palette2d_diverging(_palette,
                                                 side) : d_palette2d_ramp(
                                                             _palette,
                                                             part);
    }

    return d_stage3d_colors(_stage,
                            ramp);
}

/*
d_heights3d_stand
  Two meshes, the lines laid on the faces.
*/
bool
d_heights3d_stand(
    const struct dj_heights3d* _land,
    const struct dj_palette2d* _palette,
    bool                       _lines,
    struct dj_stage3d*         _stage
)
{
    const uint32_t            line   = (_palette->dark) ? 0x000000u : 0x08183Cu;
    struct dj_stage3d_surface ground =
        d_stage3d_surface_of(d_color_rgba_u8_from_rgb_hex(0xFFFFFFu));
    struct dj_stage3d_surface over   =
        d_stage3d_surface_flat(d_color_rgba_u8_from_rgb_hex(line));
    struct dj_mesh3d          mesh;  // filled before it is read

    ground.roughness = 0.7;
    ground.specular  = 0.2;
    over.over        = true;
    over.opacity     = 0.34;
    d_mesh3d_init(&mesh);

    if ( (!d_heights3d_add_faces(_land,
                                 &mesh))  ||
         (!d_stage3d_add(_stage,
                         &mesh,
                         ground,
                         false))          ||
         (!d_internal_heights3d_colors(_land,
                                       _palette,
                                       _stage)) )
    {
        d_mesh3d_release(&mesh);

        return false;
    }

    if (!_lines)
    {
        return true;
    }

    d_mesh3d_init(&mesh);

    if (!d_heights3d_add_lines(_land,
                               LINE,
                               &mesh))
    {
        d_mesh3d_release(&mesh);

        return false;
    }

    return d_stage3d_add(_stage,
                         &mesh,
                         over,
                         false);
}

/*
d_heights3d_order
  By where each number is.
*/
bool
d_heights3d_order(
    const struct dj_heights3d* _land,
    const struct dj_stage3d*   _stage,
    uint32_t*                  _out,
    uint32_t*                  _count
)
{
    const size_t     all    = (size_t)_land->rows * _land->columns;
    struct dj_vec3d* points = (struct dj_vec3d*)calloc(all + 1u,
                                                       sizeof(struct dj_vec3d));
    uint32_t*        which  = (uint32_t*)calloc((all * 2u) + 1u,
                                                sizeof(uint32_t));
    uint32_t*        order  = (which) ? (which + all) : NULL;
    uint32_t         count  = 0u;
    bool             whole  = ( (points != NULL) &&
                                (which != NULL) );

    for (size_t at = 0u; ( (whole) &&
                           (at < all) ); ++at)
    {
        if (!isnan(_land->numbers[at]))
        {
            points[count] = d_heights3d_place(_land,
                                              (uint32_t)(at % _land->columns),
                                              (uint32_t)(at / _land->columns),
                                              _land->numbers[at]);
            which[count]  = (uint32_t)at;
            count        += 1u;
        }
    }

    whole = ( (whole) &&
              (d_stage3d_order(_stage,
                               points,
                               count,
                               order)) );

    for (uint32_t at = 0u; ( (whole) &&
                             (at < count) ); ++at)
    {
        _out[at] = which[order[at]];
    }

    *_count = (whole) ? count : 0u;
    free(points);
    free(which);

    return whole;
}
