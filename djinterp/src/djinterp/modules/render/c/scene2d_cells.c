/*******************************************************************************
* djinterp [render]                                              scene2d_cells.c
*
*   Shapes first, by what they cover of each cell, and then the words between
* them (scene2d_cells.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_cells.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d_cells.h"  // its header
// std
#include <math.h>    // ceil, fabs, floor, fmax, fmin, sqrt
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_from_rgb_hex
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_affine2d
#include "../../../../../inc/djinterp/modules/render/c/camera2d.h"  // d_camera2d_fit_cells
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"  // d_raster2d_cover
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // d_surface2d_init
#include "./cells2d_glyphs.h"  // d_cells2d_internal_glyph_like
#include "./render_room.h"  // d_render_internal_room
#include "./scene2d_cells_words.h"  // dj_scene2d_cells_painter
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t, uint8_t


//==============================================================================
// 1.  SHAPES
//==============================================================================

// NEAR_MOST, NEAR_LEAST
//   constants: how many pixels a picture is asked for at most: so many times
// those of the terminal, and of one that is as small as this. One that is
// nearer than that is mostly out of sight, and is enlarged.
#define NEAR_MOST  16.0
#define NEAR_LEAST 4096.0

/**
 * @brief The colour of a gradient at a part of its way.
 *
 * @param[in] _scene     the scene.
 * @param[in] _gradient  the gradient.
 * @param[in] _at        where, 0 to 1.
 * @return it.
 */
static
struct dj_color_rgba_u8
d_internal_cells_gradient_color(
    const struct dj_scene2d*          _scene,
    const struct dj_scene2d_gradient* _gradient,
    double                            _at
)
{
    const struct dj_scene2d_stop* stops = &_scene->stops[_gradient->first];
    const uint32_t                count = _gradient->count;

    if ( (count == 1u) ||
         (_at <= stops[0].at) )
    {
        return stops[0].color;
    }

    for (uint32_t each = 1u; each < count; ++each)
    {
        if (_at <= stops[each].at)
        {
            const double                  way  =
                stops[each].at - stops[each - 1u].at;
            const double                  part =
                (way > 0.0) ? ((_at - stops[each - 1u].at) / way) : 1.0;
            const struct dj_color_rgba_u8 from = stops[each - 1u].color;
            const struct dj_color_rgba_u8 to   = stops[each].color;
            struct dj_color_rgba_u8       color;  // filled before it is read

            color.r =
                (uint8_t)((double)from.r +
                          (((double)to.r - (double)from.r) * part) + 0.5);
            color.g =
                (uint8_t)((double)from.g +
                          (((double)to.g - (double)from.g) * part) + 0.5);
            color.b =
                (uint8_t)((double)from.b +
                          (((double)to.b - (double)from.b) * part) + 0.5);
            color.a =
                (uint8_t)((double)from.a +
                          (((double)to.a - (double)from.a) * part) + 0.5);

            return color;
        }
    }

    return stops[count - 1u].color;
}

/**
 * @brief The colour of a paint in the middle of a cell.
 *
 * @param[in] _t       the painter.
 * @param[in] _paint   the paint.
 * @param[in] _by      from the item's space to cells.
 * @param[in] _item    the item.
 * @param[in] _column  which column.
 * @param[in] _row     which row.
 * @return it.
 */
static
struct dj_color_rgba_u8
d_internal_cells_paint_at(
    const struct dj_scene2d_cells_painter* _t,
    const struct dj_scene2d_paint*         _paint,
    const struct dj_affine2d*              _by,
    uint32_t                               _item,
    long                                   _column,
    long                                   _row
)
{
    struct dj_affine2d back;  // filled before it is read

    if ( (_paint->kind != D_SCENE2D_PAINT_GRADIENT)       ||
         (_paint->gradient >= _t->scene->gradient_count)  ||
         (!d_affine2d_invert(*_by,
                             &back)) )
    {
        return _paint->color;
    }

    const struct dj_scene2d_gradient* gradient =
        &_t->scene->gradients[_paint->gradient];
    const struct dj_rect2d            box      = _t->scene->boxes[_item];
    struct dj_point2d                 at       = d_affine2d_apply(
                                                     &back,
                                                     (double)_column + 0.5,
                                                     (double)_row + 0.5);

    if (!gradient->in_space)
    {
        at.x = (at.x - box.x0) / fmax(1e-9,
                                      box.x1 - box.x0);
        at.y = (at.y - box.y0) / fmax(1e-9,
                                      box.y1 - box.y0);
    }

    const double dx  = gradient->to.x - gradient->from.x;
    const double dy  = gradient->to.y - gradient->from.y;
    const double x   = at.x - gradient->from.x;
    const double y   = at.y - gradient->from.y;
    const double way = (gradient->radial) ? (sqrt((x * x) + (y * y)) / fmax(
        1e-9,
        gradient->radius)) : (((x * dx) + (y * dy)) / fmax(
                                                          1e-9,
                                                          (dx * dx) +
                                                           (dy * dy)));

    return d_internal_cells_gradient_color(_t->scene,
                                           gradient,
                                           way);
}

/**
 * @brief A cell, if there is one there and what is drawn may be in it.
 *
 * @param[in] _t       the painter.
 * @param[in] _column  which column.
 * @param[in] _row     which row.
 * @return it; NULL for none.
 */
static
struct dj_cells2d_cell*
d_internal_cells_at(
    const struct dj_scene2d_cells_painter* _t,
    long                                   _column,
    long                                   _row
)
{
    const struct dj_rect2d* held =
        (_t->held_count > 0u) ? &_t->held[_t->held_count - 1u] : NULL;
    const double            x    = (double)_column + 0.5;
    const double            y    = (double)_row + 0.5;

    if ( (_column < 0)                          ||
         (_row < 0)                             ||
         (_column >= (long)_t->cells->columns)  ||
         (_row >= (long)_t->cells->rows) )
    {
        return NULL;
    }

    if ( (held) &&
         ( (x < held->x0)  ||
           (x > held->x1)  ||
           (y < held->y0)  ||
           (y > held->y1) ) )
    {
        return NULL;
    }

    return d_cells2d_at(_t->cells,
                        (uint32_t)_column,
                        (uint32_t)_row);
}

/**
 * @brief Fills some parts of a cell.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item does.
 * @param[in,out] _cell     the cell.
 * @param[in]     _parts    the parts.
 * @param[in]     _color    the colour.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_cell_fill(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    struct dj_cells2d_cell*          _cell,
    uint64_t                         _parts,
    struct dj_color_rgba_u8          _color,
    double                           _opacity
)
{
    struct dj_scene2d_cells_under* under =
        d_scene2d_cells_internal_under(_t,
                                       _cell);
    const struct dj_cells2d_glyph  glyph = d_cells2d_internal_glyph_like(
                                               _parts,
                                               _t->options->ascii);
    const bool                     solid =
        ((_opacity * ((double)_color.a / 255.0)) >= 0.5);
    const struct dj_color_rgba_u8  color = d_scene2d_cells_internal_over(
                                               _cell->paper,
                                               _color,
                                               _opacity);

    const uint32_t half  =
        (D_CELLS2D_INTERNAL_PART * D_CELLS2D_INTERNAL_PART) / 2u;
    const bool     again = ( (_cell->code == glyph.code) &&
                             (under->parts == glyph.parts) );

    // a little of the paper it is on hides no line that is in the cell
    if ( (glyph.parts == 0u) ||
         ( (d_cells2d_internal_parts_count(_parts) < half) &&
           (d_color_rgba_u8_equal(color,
                                  _cell->paper)) ) )
    {
        return;
    }

    if (glyph.parts == D_CELLS2D_INTERNAL_ALL)
    {
        // what shows through what is thin is coloured by it
        _cell->ink    = (solid) ? _cell->ink : d_scene2d_cells_internal_over(
                                                   _cell->ink,
                                                   _color,
                                                   _opacity);
        _cell->code   = (solid) ? 0u : _cell->code;
        _cell->paper  = color;
        _cell->flags |= D_CELLS2D_PAINTED;
        under->paper  = color;
        under->parts  = 0u;
    }
    else if ( (solid) ||
              (_cell->code == 0u) )
    {
        // the same parts again are of another colour, and the rest is as it was
        _cell->code   = glyph.code;
        _cell->ink    =
            (!glyph.turned) ? color : (again) ? _cell->ink : _cell->paper;
        _cell->paper  = (glyph.turned) ? color : _cell->paper;
        _cell->flags |= (glyph.turned) ? (uint32_t)D_CELLS2D_PAINTED : 0u;
        under->paper  =
            (d_cells2d_internal_parts_count(glyph.parts) >= half)
            ? color
            : under->paper;
        under->parts  = glyph.parts;
    }

    if ( (solid) &&
         (d_cells2d_internal_parts_count(glyph.parts) >= half) )
    {
        under->covered = _item;
    }

    return;
}

/**
 * @brief Which parts of a cell a mask covers.
 *
 * @param[in] _mask    the mask, a pixel a part.
 * @param[in] _column  which column.
 * @param[in] _row     which row.
 * @return them.
 */
static
uint64_t
d_internal_cells_mask_parts(
    const struct dj_mask2d* _mask,
    long                    _column,
    long                    _row
)
{
    uint64_t parts = 0u;

    for (long down = 0; down < D_CELLS2D_INTERNAL_PART; ++down)
    {
        const long y = ((_row * D_CELLS2D_INTERNAL_PART) + down) - _mask->y;

        for (long across = 0; ( (y >= 0)                   &&
                                (y < (long)_mask->height)  &&
                                (across < D_CELLS2D_INTERNAL_PART) ); ++across)
        {
            const long x =
                ((_column * D_CELLS2D_INTERNAL_PART) + across) - _mask->x;

            if ( (x >= 0)                  &&
                 (x < (long)_mask->width)  &&
                 (_mask->cover[((size_t)y * _mask->width) + (size_t)x] >=
                  128u) )
            {
                parts |=
                    UINT64_C(1) << ((down * D_CELLS2D_INTERNAL_PART) + across);
            }
        }
    }

    return parts;
}

/**
 * @brief Fills what a path encloses.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item.
 * @param[in]     _path     the path.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _paint    the paint.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_fill(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_path2d*          _path,
    const struct dj_affine2d*        _by,
    const struct dj_scene2d_paint*   _paint,
    double                           _opacity
)
{
    const struct dj_affine2d parts = d_affine2d_make_scale(
                                         (double)D_CELLS2D_INTERNAL_PART,
                                         (double)D_CELLS2D_INTERNAL_PART);
    const struct dj_affine2d by    = d_affine2d_after(parts,
                                                      *_by);
    struct dj_mask2d         mask;  // filled before it is read

    if (!d_raster2d_cover(&_t->raster,
                          _path,
                          &by,
                          D_PATH2D_NONZERO,
                          0u,
                          &mask))
    {
        _t->lost = true;

        return;
    }

    const long columns =
        (long)((mask.x + (long)mask.width + D_CELLS2D_INTERNAL_PART - 1) /
               D_CELLS2D_INTERNAL_PART);
    const long rows    =
        (long)((mask.y + (long)mask.height + D_CELLS2D_INTERNAL_PART - 1) /
               D_CELLS2D_INTERNAL_PART);

    for (long row = mask.y / D_CELLS2D_INTERNAL_PART; ( (mask.cover) &&
                                                        (row < rows) ); ++row)
    {
        for (long column = mask.x / D_CELLS2D_INTERNAL_PART;
             column < columns;
             ++column)
        {
            struct dj_cells2d_cell* cell = d_internal_cells_at(_t,
                                                               column,
                                                               row);
            const uint64_t          some = (cell) ? d_internal_cells_mask_parts(
                                                        &mask,
                                                        column,
                                                        row) : 0u;

            if (some != 0u)
            {
                d_internal_cells_cell_fill(_t,
                                           _item,
                                           cell,
                                           some,
                                           d_internal_cells_paint_at(_t,
                                                                     _paint,
                                                                     _by,
                                                                     _item,
                                                                     column,
                                                                     row),
                                           _opacity);
            }
        }
    }

    d_mask2d_release(&mask);

    return;
}

/**
 * @brief Puts a dot of a line in a cell.
 *
 * @param[in,out] _t      the painter.
 * @param[in]     _item   which item.
 * @param[in]     _x      across, in cells.
 * @param[in]     _y      down.
 * @param[in]     _color  its colour.
 * @param[in]     _plain  the character that stands for it where there are no
 *                        dots.
 */
static
void
d_internal_cells_cell_dot(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    double                           _x,
    double                           _y,
    struct dj_color_rgba_u8          _color,
    uint32_t                         _plain
)
{
    static const uint32_t   DOTS[4][2] =
        { { 0x01u, 0x08u }, { 0x02u, 0x10u }, { 0x04u, 0x20u },
          { 0x40u, 0x80u } };
    const double            column     = floor(_x);
    const double            row        = floor(_y);
    struct dj_cells2d_cell* cell       =
        ( (fabs(_x) < 1e6) &&
          (fabs(_y) < 1e6) ) ? d_internal_cells_at(_t,
                                                   (long)column,
                                                   (long)row) : NULL;

    if (!cell)
    {
        return;
    }

    struct dj_scene2d_cells_under* under  =
        d_scene2d_cells_internal_under(_t,
                                       cell);
    const uint32_t                 across = ((_x - column) >= 0.5) ? 1u : 0u;
    const uint32_t                 down   = (uint32_t)fmin(
        3.0,
        floor((_y - row) * 4.0));

    // a line goes over another one in a cell, and over a block
    if ( (under->drawn != _item)  ||
         (cell->code < 0x2800u)   ||
         (cell->code > 0x28FFu) )
    {
        cell->paper = under->paper;
        cell->code  = 0x2800u;
    }

    cell->code   =
        (_t->options->ascii) ? _plain : (cell->code | DOTS[down][across]);
    cell->ink    = _color;
    under->drawn = _item;

    return;
}

/**
 * @brief Draws a straight piece of a line in dots.
 *
 * @param[in,out] _t      the painter.
 * @param[in]     _item   which item.
 * @param[in]     _a      where it begins, in cells.
 * @param[in]     _b      where it ends.
 * @param[in]     _color  its colour.
 */
static
void
d_internal_cells_dots(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    struct dj_point2d                _a,
    struct dj_point2d                _b,
    struct dj_color_rgba_u8          _color
)
{
    const double dx     = _b.x - _a.x;
    const double dy     = _b.y - _a.y;
    const bool   beside = ( (fmax(_a.x,
                                  _b.x) < 0.0)                         ||
                            (fmax(_a.y,
                                  _b.y) < 0.0)                         ||
                            (fmin(_a.x,
                                  _b.x) > (double)_t->cells->columns)  ||
                            (fmin(_a.y,
                                  _b.y) > (double)_t->cells->rows) );

    if (beside)
    {
        return;
    }

    // as many as there are dots on the way, whichever way it goes more
    const double   steps = fmin(20000.0,
                                ceil(fmax(fabs(dx) * 2.0,
                                          fabs(dy) * 4.0)) + 1.0);
    const double   lean  = fabs(dy) * _t->options->aspect;
    const uint32_t plain =
        (lean < (fabs(dx) * 0.4))
        ? (uint32_t)'-'
        : (lean > (fabs(dx) * 2.4))
        ? (uint32_t)'|'
        : ((dx * dy) > 0.0)
        ? (uint32_t)'\\'
        : (uint32_t)'/';

    for (double at = 0.0; at <= steps; at += 1.0)
    {
        const double part = at / steps;

        d_internal_cells_cell_dot(_t,
                                  _item,
                                  _a.x + (dx * part),
                                  _a.y + (dy * part),
                                  _color,
                                  plain);
    }

    return;
}

/**
 * @brief Puts a line of the terminal's own in a cell, joined to the one that is
 *        there.
 *
 * @param[in,out] _t       the painter.
 * @param[in]     _item    which item.
 * @param[in]     _column  which column.
 * @param[in]     _row     which row.
 * @param[in]     _sides   which sides it goes to.
 * @param[in]     _color   its colour.
 * @param[in]     _broken  whether it is in dashes.
 */
static
void
d_internal_cells_cell_line(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    long                             _column,
    long                             _row,
    uint32_t                         _sides,
    struct dj_color_rgba_u8          _color,
    bool                             _broken
)
{
    struct dj_cells2d_cell* cell = d_internal_cells_at(_t,
                                                       _column,
                                                       _row);

    if (!cell)
    {
        return;
    }

    struct dj_scene2d_cells_under* under    = d_scene2d_cells_internal_under(
                                                  _t,
                                                  cell);
    const bool                     joined   = ( (under->drawn == _item) ||
                                                (d_color_rgba_u8_equal(
                                                     cell->ink,
                                                     _color)) );
    const uint32_t                 sides    =
        _sides | ((joined) ? d_cells2d_internal_line_sides(cell->code) : 0u);
    const bool                     across   = ((sides & 12u) == 0u);
    const bool                     downward = ((sides & 3u) == 0u);

    // a shape that ends in this cell ends at the line, which it would hide
    if ( (cell->code >= 0x2580u) &&
         (cell->code <= 0x259Fu) )
    {
        return;
    }

    if (d_cells2d_internal_line_sides(cell->code) == 0u)
    {
        cell->paper = under->paper;
    }

    if (_t->options->ascii)
    {
        cell->code =
            (across)
            ? (uint32_t)'-'
            : (downward)
            ? (uint32_t)'|'
            : (uint32_t)'+';
    }
    else
    {
        cell->code =
            ( (_broken) &&
              (across) ) ? 0x2504u : ( (_broken) &&
                                       (downward) )
            ? 0x2506u
            : d_cells2d_internal_line_of(sides);
    }

    cell->ink    = _color;
    under->drawn = _item;

    return;
}

/**
 * @brief The cell a place on a line is in, along one way. One that is on the
 *        edge of two but for what the sums round is in the second, so that a
 *        line on an edge keeps to one side of it.
 *
 * @param[in] _at    the place, in cells.
 * @param[in] _most  how many cells there are; what is past an edge is as good
 *                   as beside it.
 * @return which cell.
 */
static
long
d_internal_cells_cell_of(
    double   _at,
    uint32_t _most
)
{
    return (long)fmax(-2.0,
                      fmin((double)_most + 1.0,
                           floor(_at + 1e-6)));
}

/**
 * @brief Draws a piece of a line along the cells: across, and then down.
 *
 * @param[in,out] _t       the painter.
 * @param[in]     _item    which item.
 * @param[in]     _a       where it begins, in cells.
 * @param[in]     _b       where it ends.
 * @param[in]     _color   its colour.
 * @param[in]     _broken  whether it is in dashes.
 */
static
void
d_internal_cells_along(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    struct dj_point2d                _a,
    struct dj_point2d                _b,
    struct dj_color_rgba_u8          _color,
    bool                             _broken
)
{
    const uint32_t wide   = _t->cells->columns;
    const uint32_t high   = _t->cells->rows;
    long           column = d_internal_cells_cell_of(_a.x,
                                                     wide);
    long           row    = d_internal_cells_cell_of(_a.y,
                                                     high);
    const long     to     = d_internal_cells_cell_of(_b.x,
                                                     wide);
    const long     down   = d_internal_cells_cell_of(_b.y,
                                                     high);

    if ( (column == to) &&
         (row == down) )
    {
        return;
    }

    for (const long way = (to > column) ? 1 : -1; column != to; column += way)
    {
        d_internal_cells_cell_line(_t,
                                   _item,
                                   column,
                                   row,
                                   (way > 0) ? 2u : 1u,
                                   _color,
                                   _broken);
        d_internal_cells_cell_line(_t,
                                   _item,
                                   column + way,
                                   row,
                                   (way > 0) ? 1u : 2u,
                                   _color,
                                   _broken);
    }

    for (const long way = (down > row) ? 1 : -1; row != down; row += way)
    {
        d_internal_cells_cell_line(_t,
                                   _item,
                                   column,
                                   row,
                                   (way > 0) ? 8u : 4u,
                                   _color,
                                   _broken);
        d_internal_cells_cell_line(_t,
                                   _item,
                                   column,
                                   row + way,
                                   (way > 0) ? 4u : 8u,
                                   _color,
                                   _broken);
    }

    return;
}

/**
 * @brief Whether a line in straight pieces runs along the cells, but for where
 *        it turns a corner.
 *
 * @param[in] _flat  the line, in cells.
 * @return true if so.
 */
static
bool
d_internal_cells_path_square(
    const struct dj_path2d* _flat
)
{
    struct dj_point2d turn    = { 0.0, 0.0 };
    double            square  = 0.0;
    bool              turning = false;
    size_t            point   = 0u;

    for (size_t at = 0u; at < _flat->verb_count; ++at)
    {
        const bool              piece =
            (_flat->verbs[at] == (uint8_t)D_PATH2D_LINE);
        const struct dj_point2d to    =
            (point < _flat->point_count) ? _flat->points[point] : turn;
        const struct dj_point2d from  =
            (piece) ? _flat->points[point - 1u] : to;
        const double            dx    = fabs(to.x - from.x);
        const double            dy    = fabs(to.y - from.y);
        const bool              along = ( (dx < 0.02) ||
                                          (dy < 0.02) );

        turn    = ( (piece)   &&
                    (!along)  &&
                    (!turning) ) ? from : turn;
        turning = ( (piece) &&
                    (!along) );
        square += (along) ? (dx + dy) : 0.0;

        if ( (turning) &&
             ( (fabs(to.x - turn.x) > 2.2) ||
               (fabs(to.y - turn.y) > 1.2) ) )
        {
            return false;
        }

        point += (_flat->verbs[at] == (uint8_t)D_PATH2D_CLOSE) ? 0u : 1u;
    }

    return (square >= 1.0);
}

/**
 * @brief Draws a small bend of a line as a character: the point of an arrow
 *        where both its sides are as long, and a tick where they are not.
 *
 * @param[in,out] _t      the painter.
 * @param[in]     _item   which item.
 * @param[in]     _three  the three points it goes through, in cells.
 * @param[in]     _color  its colour.
 * @return true if so; false for one that is no small bend, which is not drawn.
 */
static
bool
d_internal_cells_bend(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_point2d*         _three,
    struct dj_color_rgba_u8          _color
)
{
    static const uint32_t   POINTS[4] = { 0x25BAu, 0x25C4u, 0x25BCu, 0x25B2u };
    static const char       PLAIN[4]  = { '>', '<', 'v', '^' };
    const double            aspect    = _t->options->aspect;
    const struct dj_point2d a         = _three[0];
    const struct dj_point2d tip       = _three[1];
    const struct dj_point2d b         = _three[2];
    const double            wide      = fmax(fmax(a.x,
                                                  b.x),
                                             tip.x) - fmin(fmin(a.x,
                                                                b.x),
                                                           tip.x);
    const double            high      = fmax(fmax(a.y,
                                                  b.y),
                                             tip.y) - fmin(fmin(a.y,
                                                                b.y),
                                                           tip.y);
    const double            first     =
        sqrt(((tip.x - a.x) * (tip.x - a.x)) +
             ((tip.y - a.y) * (tip.y - a.y) * aspect * aspect));
    const double            second    =
        sqrt(((tip.x - b.x) * (tip.x - b.x)) +
             ((tip.y - b.y) * (tip.y - b.y) * aspect * aspect));
    const double            dx        = tip.x - ((a.x + b.x) / 2.0);
    const double            dy        = (tip.y - ((a.y + b.y) / 2.0)) * aspect;
    const bool              across    = (fabs(dx) > fabs(dy));
    const uint32_t          way       =
        (across) ? ((dx > 0.0) ? 0u : 1u) : ((dy > 0.0) ? 2u : 3u);

    if ( (wide > 2.8)  ||
         (high > 1.6)  ||
         ((wide + high) < 0.2) )
    {
        return false;
    }

    // between its sides, for the tip is where something else begins
    struct dj_cells2d_cell* cell = d_internal_cells_at(
        _t,
        d_internal_cells_cell_of(tip.x - (dx * 0.5),
                                 _t->cells->columns),
        d_internal_cells_cell_of(tip.y - ((dy / aspect) * 0.5),
                                 _t->cells->rows));

    if (cell)
    {
        struct dj_scene2d_cells_under* under = d_scene2d_cells_internal_under(
                                                   _t,
                                                   cell);
        const bool                     even  =
            (fabs(first - second) < (0.25 * fmax(first,
                                                 second)));

        cell->code   =
            (even)
            ? ((_t->options->ascii) ? (uint32_t)PLAIN[way] : POINTS[way])
            : ((_t->options->ascii) ? (uint32_t)'x' : 0x2713u);
        cell->ink    = _color;
        cell->paper  = under->paper;
        under->drawn = _item;
    }

    return true;
}

/**
 * @brief Draws a line in straight pieces.
 *
 * @param[in,out] _t       the painter.
 * @param[in]     _item    which item.
 * @param[in]     _color   its colour.
 * @param[in]     _broken  whether it is in dashes.
 */
static
void
d_internal_cells_pieces(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    struct dj_color_rgba_u8          _color,
    bool                             _broken
)
{
    const struct dj_path2d* flat   = &_t->flat;
    const bool              square = d_internal_cells_path_square(flat);
    struct dj_point2d       start  = { 0.0, 0.0 };
    struct dj_point2d       last   = { 0.0, 0.0 };
    size_t                  point  = 0u;

    for (size_t at = 0u; at < flat->verb_count; ++at)
    {
        const bool              closes =
            (flat->verbs[at] == (uint8_t)D_PATH2D_CLOSE);
        const bool              begins =
            (flat->verbs[at] == (uint8_t)D_PATH2D_MOVE);
        const struct dj_point2d to     = (closes) ? start : flat->points[point];
        const size_t            left   = flat->verb_count - at;
        const bool              bend   =
            ( (begins)                                          &&
              (left >= 3u)                                      &&
              (flat->verbs[at + 1u] == (uint8_t)D_PATH2D_LINE)  &&
              (flat->verbs[at + 2u] == (uint8_t)D_PATH2D_LINE)  &&
              ( (left == 3u) ||
                (flat->verbs[at + 3u] == (uint8_t)D_PATH2D_MOVE) ) );

        if ( (bend) &&
             (d_internal_cells_bend(_t,
                                    _item,
                                    &flat->points[point],
                                    _color)) )
        {
            at    += 2u;
            point += 3u;

            continue;
        }

        if (begins)
        {
            start = to;
        }
        else if (square)
        {
            d_internal_cells_along(_t,
                                   _item,
                                   last,
                                   to,
                                   _color,
                                   _broken);
        }
        else
        {
            d_internal_cells_dots(_t,
                                  _item,
                                  last,
                                  to,
                                  _color);
        }

        last   = to;
        point += (closes) ? 0u : 1u;
    }

    return;
}

/**
 * @brief Draws an item's line.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item.
 * @param[in]     _path     its outline.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_stroke(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_path2d*          _path,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_stroke* stroke = &_t->scene->items[_item].stroke;
    const double                    dots   = stroke->width * fmin(
        fabs(_by->a) + fabs(_by->c),
        (fabs(_by->b) + fabs(_by->d)) * _t->options->aspect) * 2.0;
    const struct dj_color_rgba_u8   color  = d_scene2d_cells_internal_over(
                                                 _t->cells->paper,
                                                 stroke->paint.color,
                                                 _opacity);
    struct dj_path2d_stroke         pen;  // filled before it is read

    if ( (!d_scene2d_stroke_draws(stroke)) ||
         ((_opacity * ((double)stroke->paint.color.a / 255.0)) < 0.12) )
    {
        return;
    }

    d_path2d_clear(&_t->flat);

    if (dots > 3.0)
    {
        // one that is as wide as a cell is a shape
        d_path2d_stroke_init(&pen);
        pen.width = stroke->width;
        pen.cap   = stroke->cap;
        pen.join  = stroke->join;
        d_path2d_outline(_path,
                         &pen,
                         0.1,
                         &_t->flat);
        d_internal_cells_fill(_t,
                              _item,
                              &_t->flat,
                              _by,
                              &stroke->paint,
                              _opacity);

        return;
    }

    struct dj_path2d there;

    d_path2d_init(&there);
    d_path2d_add_path(&there,
                      _path,
                      _by);

    if (!d_path2d_flatten(&there,
                          0.05,
                          &_t->flat))
    {
        _t->lost = true;
    }

    d_path2d_release(&there);
    d_internal_cells_pieces(_t,
                            _item,
                            color,
                            (stroke->dash_count > 0u));

    return;
}

// CORNERS
//   constant: the corners of a box, near and far above, near and far below:
// four that are sharp, and four that are round.
static const uint32_t CORNERS[8] = { 0x250Cu, 0x2510u, 0x2514u, 0x2518u,
                                     0x256Du, 0x256Eu, 0x2570u, 0x256Fu };

/**
 * @brief Puts a piece of the outline of a box in a cell.
 *
 * @param[in]     _t      the painter.
 * @param[in,out] _cell   the cell.
 * @param[in]     _sides  which sides of it have more of the box: near, far, up,
 *                        down.
 * @param[in]     _color  the colour.
 * @param[in]     _round  whether its corners are.
 */
static
void
d_internal_cells_cell_border(
    const struct dj_scene2d_cells_painter* _t,
    struct dj_cells2d_cell*                _cell,
    uint32_t                               _sides,
    struct dj_color_rgba_u8                _color,
    bool                                   _round
)
{
    const bool     top    = ((_sides & 4u) == 0u);
    const bool     low    = ((_sides & 8u) == 0u);
    const bool     near   = ((_sides & 1u) == 0u);
    const bool     far    = ((_sides & 2u) == 0u);
    const bool     turns  = ( ( (top) ||
                                (low) ) &&
                              ( (near) ||
                                (far) ) );
    const uint32_t corner =
        (turns)
        ? CORNERS[((_round) ? 4u : 0u) + ((top) ? 0u : 2u) + ((near) ? 0u : 1u)]
        : 0u;

    _cell->code = (corner != 0u) ? corner : ( (top) ||
                                              (low) ) ? 0x2500u : 0x2502u;

    if (_t->options->ascii)
    {
        _cell->code =
            (corner != 0u) ? (uint32_t)'+' : ( (top) ||
                                               (low) )
            ? (uint32_t)'-'
            : (uint32_t)'|';
    }

    _cell->ink = _color;

    return;
}

// dj_internal_cells_panel
//   struct: the cells of a box that has an outline, the first and the last.
struct dj_internal_cells_panel
{
    long x0;
    long y0;
    long x1;
    long y1;
};

/**
 * @brief Finds the cells of a box that has an outline: as many rows as others
 *        of its height, and an odd number of them where it is low, for a word
 *        to be in its middle.
 *
 * @param[in,out] _t     the painter.
 * @param[in]     _item  which item.
 * @param[in]     _by    from its space to cells.
 * @return them.
 */
static
struct dj_internal_cells_panel
d_internal_cells_place(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by
)
{
    const struct dj_scene2d_item*  item  = &_t->scene->items[_item];
    const struct dj_rect2d         own   = d_rect2d_make(item->x,
                                                         item->y,
                                                         item->width,
                                                         item->height);
    const struct dj_rect2d         box   = d_affine2d_apply_rect(_by,
                                                                 own);
    const double                   wide  = floor((box.x1 - box.x0) + 0.5);
    const double                   high  = box.y1 - box.y0;
    const double                   lines =
        (high < 2.0) ? 1.0 : (high < 4.0) ? 3.0 : floor(high + 0.5);
    struct dj_internal_cells_panel panel;  // filled before it is read

    panel.x0 = d_cells2d_internal_cell(box.x0 + 0.5);
    panel.x1 = panel.x0 + d_cells2d_internal_cell(fmax(1.0,
                                                       wide)) - 1;
    panel.y0 = d_cells2d_internal_cell(
                   (((box.y0 + box.y1) / 2.0) - (lines / 2.0)) + 0.5);
    panel.y1 = (panel.y0 + d_cells2d_internal_cell(lines)) - 1;

    if (lines < 4.0)
    {
        // the words in it are in its middle, wherever a cell happens to end
        _t->low[_t->low_count % D_SCENE2D_CELLS_INTERNAL_LOW] = box;
        _t->low_count                                        += 1u;
    }

    return panel;
}

/**
 * @brief Draws a box that has an outline: whole cells, and a line of the
 *        terminal's own about them.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item: a box that is not turned.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_panel(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_item*        item  = &_t->scene->items[_item];
    const struct dj_internal_cells_panel panel = d_internal_cells_place(_t,
                                                                        _item,
                                                                        _by);
    const long                           x0    = panel.x0;
    const long                           x1    = panel.x1;
    const long                           y0    = panel.y0;
    const long                           y1    = panel.y1;
    const struct dj_color_rgba_u8        line  = d_scene2d_cells_internal_over(
                                                     _t->cells->paper,
                                                     item->stroke.paint.color,
                                                     _opacity);
    const bool                           lined =
        ((_opacity * ((double)item->stroke.paint.color.a / 255.0)) >= 0.12);

    const bool about = ( (lined)           &&
                         ((y1 - y0) >= 2)  &&
                         ((x1 - x0) >= 1) );

    const long left = (x0 > 0) ? x0 : 0;
    const long over = (y0 > 0) ? y0 : 0;

    // no further than what is seen, however large the box is
    for (long row = over; ( (row <= y1) &&
                            (row < (long)_t->cells->rows) ); ++row)
    {
        for (long column = left; ( (column <= x1) &&
                                   (column <
                                    (long)_t->cells->columns) ); ++column)
        {
            struct dj_cells2d_cell* cell  = d_internal_cells_at(_t,
                                                                column,
                                                                row);
            const uint32_t          sides =
                ((column > x0)
                 ? 1u
                 : 0u) | ((column < x1)
                 ? 2u
                 : 0u) | ((row > y0)
                 ? 4u
                 : 0u) | ((row < y1)
                 ? 8u
                 : 0u);

            if ( (cell) &&
                 (item->fill.kind != D_SCENE2D_PAINT_NONE) )
            {
                d_internal_cells_cell_fill(_t,
                                           _item,
                                           cell,
                                           D_CELLS2D_INTERNAL_ALL,
                                           d_internal_cells_paint_at(
                                               _t,
                                               &item->fill,
                                               _by,
                                               _item,
                                               column,
                                               row),
                                           _opacity);
            }

            if ( (cell)   &&
                 (about)  &&
                 (sides != 15u) )
            {
                d_internal_cells_cell_border(_t,
                                             cell,
                                             sides,
                                             line,
                                             (item->radius > 0.0));
            }
            else if ( (cell)     &&
                      (lined)    &&
                      (!about)   &&
                      (x1 > x0)  &&
                      ( (column == x0) ||
                        (column == x1) ) )
            {
                // too low for a line about it: one at each end
                cell->code =
                    (_t->options->ascii)
                    ? ((column == x0) ? (uint32_t)'[' : (uint32_t)']')
                    : ((column == x0) ? 0x258Cu : 0x2590u);
                cell->ink  = line;
            }
        }
    }

    return;
}

/**
 * @brief Draws a circle that is no larger than a cell, as a dot.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item: a circle.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 * @return true if so; false for one that is larger, which is not drawn.
 */
static
bool
d_internal_cells_dot(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_item* item   = &_t->scene->items[_item];
    const struct dj_point2d       at     = d_affine2d_apply(_by,
                                                            item->x,
                                                            item->y);
    const double                  wide   =
        item->radius * (fabs(_by->a) + fabs(_by->c));
    const bool                    filled =
        (item->fill.kind != D_SCENE2D_PAINT_NONE);

    if (wide > 1.25)
    {
        return false;
    }

    struct dj_cells2d_cell* cell = d_internal_cells_at(_t,
                                                       d_cells2d_internal_cell(
                                                           at.x),
                                                       d_cells2d_internal_cell(
                                                           at.y));

    if ( (cell) &&
         ( (filled) ||
           (d_scene2d_stroke_draws(&item->stroke)) ) )
    {
        struct dj_scene2d_cells_under* under = d_scene2d_cells_internal_under(
                                                   _t,
                                                   cell);
        const struct dj_color_rgba_u8  color =
            (filled) ? item->fill.color : item->stroke.paint.color;

        if (_t->options->ascii)
        {
            cell->code =
                (wide < 0.3)
                ? (uint32_t)'.'
                : (filled)
                ? (uint32_t)'*'
                : (uint32_t)'o';
        }
        else
        {
            cell->code = (wide < 0.3) ? 0x2022u : (filled) ? 0x25CFu : 0x25CBu;
        }

        cell->ink    = d_scene2d_cells_internal_over(under->paper,
                                                     color,
                                                     _opacity);
        cell->paper  = under->paper;
        under->drawn = _item;
    }

    return true;
}

/**
 * @brief Draws a box that has no outline: from cell to cell across, and to an
 *        eighth of one down, where cells are twice as high as they are wide.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item: a box that is not turned.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_box(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_item* item    = &_t->scene->items[_item];
    const struct dj_point2d       a       = d_affine2d_apply(_by,
                                                             item->x,
                                                             item->y);
    const struct dj_point2d       b       = d_affine2d_apply(
                                                _by,
                                                item->x + item->width,
                                                item->y + item->height);
    const double                  wide    = fabs(b.x - a.x);
    const double                  top     =
        floor((fmin(a.y,
                    b.y) * (double)D_CELLS2D_INTERNAL_PART) + 0.5);
    const double                  low     = fmax(
        top + ((fabs(b.y - a.y) > 0.05) ? 1.0 : 0.0),
        floor((fmax(a.y,
                    b.y) * (double)D_CELLS2D_INTERNAL_PART) + 0.5));
    const double                  least   = fmin(a.x,
                                                 b.x);
    const double                  near    =
        (wide >= 0.75)
        ? (floor(least + 0.5) * (double)D_CELLS2D_INTERNAL_PART)
        : floor((least * (double)D_CELLS2D_INTERNAL_PART) + 0.5);
    const double                  across  = fmax(
        1.0,
        floor((wide * (double)D_CELLS2D_INTERNAL_PART) + 0.5));
    const double                  far     =
        near + ((wide >= 0.75)
                ? (floor(wide + 0.5) * (double)D_CELLS2D_INTERNAL_PART)
                : across);
    const long                    rows    = d_cells2d_internal_cell(
        fmin((double)_t->cells->rows,
             ceil(low / (double)D_CELLS2D_INTERNAL_PART)));
    const long                    columns = d_cells2d_internal_cell(
        fmin((double)_t->cells->columns,
             ceil(far / (double)D_CELLS2D_INTERNAL_PART)));
    const long                    first   = d_cells2d_internal_cell(
        fmax(0.0,
             near / (double)D_CELLS2D_INTERNAL_PART));

    for (long row = d_cells2d_internal_cell(
             fmax(0.0,
                  top / (double)D_CELLS2D_INTERNAL_PART)); row < rows; ++row)
    {
        for (long column = first; column < columns; ++column)
        {
            struct dj_cells2d_cell* cell  = d_internal_cells_at(_t,
                                                                column,
                                                                row);
            uint64_t                parts = 0u;

            for (long at = 0; ( (cell) &&
                                (at <
                                 (D_CELLS2D_INTERNAL_PART *
                                  D_CELLS2D_INTERNAL_PART)) ); ++at)
            {
                const double x =
                    (double)((column * D_CELLS2D_INTERNAL_PART) +
                             (at % D_CELLS2D_INTERNAL_PART));
                const double y =
                    (double)((row * D_CELLS2D_INTERNAL_PART) +
                             (at / D_CELLS2D_INTERNAL_PART));

                parts |= ( (x >= near)  &&
                           (x < far)    &&
                           (y >= top)   &&
                           (y < low) ) ? (UINT64_C(1) << at) : 0u;
            }

            if (parts != 0u)
            {
                d_internal_cells_cell_fill(_t,
                                           _item,
                                           cell,
                                           parts,
                                           d_internal_cells_paint_at(
                                               _t,
                                               &item->fill,
                                               _by,
                                               _item,
                                               column,
                                               row),
                                           _opacity);
            }
        }
    }

    return;
}

/**
 * @brief Draws a small shape that is filled as a character that is like it: a
 *        square one, or one on its corner.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item: a box or a path.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 * @return true if so; false for one that is larger, or that is no such shape,
 *         which is not drawn.
 */
static
bool
d_internal_cells_small(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_item* item   = &_t->scene->items[_item];
    const struct dj_rect2d        own    = _t->scene->boxes[_item];
    const struct dj_rect2d        box    = d_affine2d_apply_rect(_by,
                                                                 own);
    const double                  wide   = box.x1 - box.x0;
    const double                  high   = box.y1 - box.y0;
    const double                  shape  = (own.x1 - own.x0) / fmax(
        1e-9,
        own.y1 - own.y0);
    const bool                    square =
        (item->shape == D_SCENE2D_SHAPE_RECT);

    // as wide as it is high, and no more than a cell or two
    if ( (item->fill.kind == D_SCENE2D_PAINT_NONE)  ||
         (item->clip)                               ||
         (shape < 0.6)                              ||
         (shape > 1.7)                              ||
         (wide > ((square) ? 2.6 : 2.0))            ||
         (high > 1.05)                              ||
         (wide < 0.2) )
    {
        return false;
    }

    struct dj_cells2d_cell* cell = d_internal_cells_at(
                                       _t,
                                       d_cells2d_internal_cell(
                                           (box.x0 + box.x1) / 2.0),
                                       d_cells2d_internal_cell(
                                           (box.y0 + box.y1) / 2.0));

    if (cell)
    {
        struct dj_scene2d_cells_under* under = d_scene2d_cells_internal_under(
                                                   _t,
                                                   cell);

        cell->code   =
            (_t->options->ascii)
            ? ((square) ? (uint32_t)'#' : (uint32_t)'*')
            : ((square) ? 0x25A0u : 0x25C6u);
        cell->ink    = d_scene2d_cells_internal_over(under->paper,
                                                     item->fill.color,
                                                     _opacity);
        cell->paper  = under->paper;
        under->drawn = _item;
    }

    return true;
}

/**
 * @brief The colour of a pixel, its clearness taken out of it.
 *
 * @param[in] _pixel  red, green, blue and alpha, the colour multiplied by it.
 * @return it.
 */
static
struct dj_color_rgba_u8
d_internal_cells_pixel_color(
    const uint8_t* _pixel
)
{
    const uint32_t          alpha = (_pixel[3] > 0u) ? _pixel[3] : 1u;
    struct dj_color_rgba_u8 color;  // filled before it is read

    color.r = (uint8_t)(((uint32_t)_pixel[0] * 255u) / alpha);
    color.g = (uint8_t)(((uint32_t)_pixel[1] * 255u) / alpha);
    color.b = (uint8_t)(((uint32_t)_pixel[2] * 255u) / alpha);
    color.a = (uint8_t)alpha;

    return color;
}

/**
 * @brief Which of so many pixels a place along them is in.
 *
 * @param[in] _at     the place.
 * @param[in] _whole  how long they are together.
 * @param[in] _count  how many there are.
 * @return its number.
 */
static
size_t
d_internal_cells_part(
    double _at,
    double _whole,
    size_t _count
)
{
    const size_t part = (size_t)fmax(0.0,
                                     (_at * (double)_count) / _whole);

    return (part < _count) ? part : (_count - 1u);
}

/**
 * @brief Draws a picture, two of its colours to a cell, one over the other.
 *
 * @param[in,out] _t        the painter.
 * @param[in]     _item     which item: a picture.
 * @param[in]     _by       from its space to cells.
 * @param[in]     _opacity  how much of it there is.
 */
static
void
d_internal_cells_picture(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by,
    double                           _opacity
)
{
    const struct dj_scene2d_item* item    = &_t->scene->items[_item];
    const struct dj_picture2d*    picture = &_t->scene->pictures[item->first];
    const struct dj_rect2d        own     = d_rect2d_make(item->x,
                                                          item->y,
                                                          item->width,
                                                          item->height);
    const struct dj_rect2d        box     = d_affine2d_apply_rect(_by,
                                                                  own);
    const double                  columns = (double)_t->cells->columns;
    const double                  halves  = (double)_t->cells->rows * 2.0;
    const double                  left    = floor(box.x0 + 0.5);
    const double                  top     = floor((box.y0 * 2.0) + 0.5);
    const double                  wide    = floor(box.x1 + 0.5) - left;
    const double                  high    = floor((box.y1 * 2.0) + 0.5) - top;
    const double                  x0      = fmax(0.0,
                                                 left);
    const double                  y0      = fmax(0.0,
                                                 top);
    const double                  x1      = fmin(columns,
                                                 left + wide);
    const double                  y1      = fmin(halves,
                                                 top + high);
    struct dj_surface2d           pixels;  // filled before it is read

    // where none of it is in the terminal, none of it is drawn
    if ( (!(x1 > x0)) ||
         (!(y1 > y0)) )
    {
        return;
    }

    const double most = NEAR_MOST * fmax(NEAR_LEAST,
                                         columns * halves);
    const double less = fmin(1.0,
                             sqrt(most / (wide * high)));

    if (!d_surface2d_init(&pixels,
                          (size_t)fmax(1.0,
                                       wide * less),
                          (size_t)fmax(1.0,
                                       high * less)))
    {
        _t->lost = true;

        return;
    }

    if (picture->ops->draw(picture->state,
                           &pixels))
    {
        for (long half = (long)y0; half < (long)y1; ++half)
        {
            const uint8_t* row = pixels.pixels + (d_internal_cells_part(
                                                      (double)half - top,
                                                      high,
                                                      pixels.height) *
                                                  pixels.stride);

            for (long column = (long)x0; column < (long)x1; ++column)
            {
                struct dj_cells2d_cell* cell  = d_internal_cells_at(_t,
                                                                    column,
                                                                    half / 2);
                const uint8_t*          pixel = row + (d_internal_cells_part(
                    (double)column - left,
                    wide,
                    pixels.width) * 4u);

                if ( (cell) &&
                     (pixel[3] > 0u) )
                {
                    d_internal_cells_cell_fill(
                        _t,
                        _item,
                        cell,
                        ((half % 2) == 0)
                                               ? D_CELLS2D_INTERNAL_UPPER
                                               : ~D_CELLS2D_INTERNAL_UPPER,
                        d_internal_cells_pixel_color(pixel),
                        _opacity);
                }
            }
        }
    }

    d_surface2d_release(&pixels);

    return;
}


//==============================================================================
// 2.  DRAWING
//==============================================================================

/**
 * @brief Draws an item.
 *
 * @param[in,out] _t     the painter.
 * @param[in]     _walk  the walk, at the item.
 */
static
void
d_internal_cells_item(
    struct dj_scene2d_cells_painter* _t,
    const struct dj_scene2d_walk*    _walk
)
{
    const struct dj_scene2d_item* item    = _walk->item;
    const uint32_t                at      = (uint32_t)(item - _t->scene->items);
    const double                  opacity = _walk->opacity * item->opacity;
    const bool                    square  = ( (fabs(_walk->by.b) < 1e-9) &&
                                              (fabs(_walk->by.c) < 1e-9) );

    if (opacity < 0.05)
    {
        return;
    }

    if (item->shape == D_SCENE2D_SHAPE_TEXT)
    {
        d_scene2d_cells_internal_keep(_t,
                                      at,
                                      &_walk->by);

        return;
    }

    if (item->shape == D_SCENE2D_SHAPE_PICTURE)
    {
        d_internal_cells_picture(_t,
                                 at,
                                 &_walk->by,
                                 opacity);

        return;
    }

    if ( (item->shape == D_SCENE2D_SHAPE_RECT)    &&
         (square)                                 &&
         (d_scene2d_stroke_draws(&item->stroke))  &&
         (item->height * fabs(_walk->by.d) >= 0.7) )
    {
        d_internal_cells_panel(_t,
                               at,
                               &_walk->by,
                               opacity);

        return;
    }

    if ( (item->shape == D_SCENE2D_SHAPE_CIRCLE) &&
         (d_internal_cells_dot(_t,
                               at,
                               &_walk->by,
                               opacity)) )
    {
        return;
    }

    if ( (item->shape != D_SCENE2D_SHAPE_CIRCLE) &&
         (d_internal_cells_small(_t,
                                 at,
                                 &_walk->by,
                                 opacity)) )
    {
        return;
    }

    if ( (item->shape == D_SCENE2D_SHAPE_RECT) &&
         (square) )
    {
        if (item->fill.kind != D_SCENE2D_PAINT_NONE)
        {
            d_internal_cells_box(_t,
                                 at,
                                 &_walk->by,
                                 opacity);
        }

        return;
    }

    d_path2d_clear(&_t->path);
    d_scene2d_outline(_t->scene,
                      item,
                      &_t->path);
    _t->lost = ( (_t->lost) ||
                 (!d_path2d_is_whole(&_t->path)) );

    if (item->fill.kind != D_SCENE2D_PAINT_NONE)
    {
        d_internal_cells_fill(_t,
                              at,
                              &_t->path,
                              &_walk->by,
                              &item->fill,
                              opacity);
    }

    d_internal_cells_stroke(_t,
                            at,
                            &_t->path,
                            &_walk->by,
                            opacity);

    return;
}

/**
 * @brief Begins a group, or ends one: the box it is held to goes for all that
 *        is in it.
 *
 * @param[in,out] _t     the painter.
 * @param[in]     _walk  the walk, at the group.
 * @return true, or false without memory.
 */
static
bool
d_internal_cells_group(
    struct dj_scene2d_cells_painter* _t,
    const struct dj_scene2d_walk*    _walk
)
{
    const struct dj_scene2d_item* group = _walk->item;

    if (_walk->leaves)
    {
        _t->held_count -= 1u;

        return true;
    }

    if (!d_render_internal_room((void**)&_t->held,
                                &_t->held_room,
                                (size_t)_t->held_count + 1u,
                                sizeof(struct dj_rect2d)))
    {
        return false;
    }

    struct dj_rect2d box =
        (_t->held_count > 0u) ? _t->held[_t->held_count - 1u] : d_rect2d_make(
            0.0,
            0.0,
            (double)_t->cells->columns,
            (double)_t->cells->rows);

    if (group->clip)
    {
        box =
            d_rect2d_meet(box,
                          d_affine2d_apply_rect(&_walk->by,
                                                d_rect2d_make(0.0,
                                                              0.0,
                                                              group->width,
                                                              group->height)));
    }

    _t->held[_t->held_count] = box;
    _t->held_count          += 1u;

    return true;
}

/**
 * @brief Sees that there are as many cells as are wanted, each empty, on the
 *        paper of the scene.
 *
 * @param[in,out] _cells    the cells.
 * @param[in]     _scene    the scene.
 * @param[in]     _options  the options.
 * @return true, or false without memory.
 */
static
bool
d_internal_cells_ready(
    struct dj_cells2d*               _cells,
    const struct dj_scene2d*         _scene,
    const struct dj_cells2d_options* _options
)
{
    const double                  wide    = fmax(1e-9,
                                                 _scene->width);
    const double                  aspect  = fmax(0.1,
                                                 _options->aspect);
    const uint32_t                columns =
        (_options->columns > 0u) ? _options->columns : 1u;
    const double                  own     =
        ceil((_scene->height / wide) * (double)columns / aspect);
    const uint32_t                rows    =
        (_options->rows > 0u) ? _options->rows : (uint32_t)fmin(10000.0,
                                                                fmax(1.0,
                                                                     own));
    const struct dj_color_rgba_u8 paper   =
        (_scene->background.kind != D_SCENE2D_PAINT_NONE)
        ? _scene->background.color
        : d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);

    if (!d_cells2d_open(_cells,
                        columns,
                        rows,
                        paper))
    {
        return false;
    }

    _cells->camera     =
        (_options->camera) ? *_options->camera : d_camera2d_fit_cells(
                                                     d_scene2d_view(_scene),
                                                     (double)columns,
                                                     (double)rows,
                                                     _options->aspect);
    _cells->how        = *_options;
    _cells->how.camera = NULL;

    return true;
}

/**
 * @brief Walks through a scene, and then writes its words.
 *
 * @param[in,out] _t  the painter.
 * @return true, or false without memory.
 */
static
bool
d_internal_cells_run(
    struct dj_scene2d_cells_painter* _t
)
{
    struct dj_scene2d_walk walk;  // filled before it is read

    d_scene2d_walk_begin(&walk,
                         _t->scene,
                         d_camera2d_transform(&_t->cells->camera));

    while (d_scene2d_walk_next(&walk))
    {
        if (walk.item->shape != D_SCENE2D_SHAPE_GROUP)
        {
            d_internal_cells_item(_t,
                                  &walk);
        }
        else if (!d_internal_cells_group(_t,
                                         &walk))
        {
            return false;
        }
    }

    d_scene2d_cells_internal_words(_t);

    return !_t->lost;
}

/*
d_scene2d_draw_cells
  The cells are made anew where there are not as many as are wanted.
*/
bool
d_scene2d_draw_cells(
    struct dj_cells2d*               _cells,
    const struct dj_scene2d*         _scene,
    const struct dj_cells2d_options* _options
)
{
    static const struct dj_scene2d_cells_painter EMPTY;
    struct dj_scene2d_cells_painter              t = EMPTY;
    // filled before it is read
    struct dj_cells2d_options                    defaults;

    d_cells2d_options_init(&defaults);
    t.cells   = _cells;
    t.scene   = _scene;
    t.options = (_options) ? _options : &defaults;

    if (!d_internal_cells_ready(_cells,
                                _scene,
                                t.options))
    {
        return false;
    }

    const size_t count = (size_t)_cells->columns * _cells->rows;

    t.under = (struct dj_scene2d_cells_under*)calloc(
        count,
        sizeof(struct dj_scene2d_cells_under));

    for (size_t at = 0u; ( (t.under) &&
                           (at < count) ); ++at)
    {
        t.under[at].paper = _cells->paper;
    }

    // a raster that only says what is covered needs no pixels
    t.none.width  = (size_t)_cells->columns * D_CELLS2D_INTERNAL_PART;
    t.none.height = (size_t)_cells->rows * D_CELLS2D_INTERNAL_PART;
    d_raster2d_init(&t.raster,
                    &t.none);
    d_path2d_init(&t.path);
    d_path2d_init(&t.flat);

    const bool whole = ( (t.under)                   &&
                         (_scene->boxes)             &&
                         (d_internal_cells_run(&t))  &&
                         (d_raster2d_is_whole(&t.raster)) );

    d_raster2d_release(&t.raster);
    d_path2d_release(&t.path);
    d_path2d_release(&t.flat);
    free(t.under);
    free(t.words);
    free(t.held);

    return whole;
}
