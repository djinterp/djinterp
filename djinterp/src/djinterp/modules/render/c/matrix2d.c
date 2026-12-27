/*******************************************************************************
* djinterp [render]                                                   matrix2d.c
*
*   Cells of a table, and the names along two of its sides (matrix2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/matrix2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/matrix2d.h"  // its header
// std
#include <math.h>    // fmax, fmin
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_mix
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_ramp
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  A TABLE OF TIES
//==============================================================================

// LABEL_MOST, GROUP_GAP, EMPTIES_MOST
//   constants: how wide a name may be, the paper between two groups, and up to
// how many things each empty cell is drawn.
#define LABEL_MOST   150.0
#define GROUP_GAP    6.0
#define EMPTIES_MOST 40u

/**
 * @brief Adds up what each thing sends each other.
 *
 * @param[in,out] _table      the table, its cells there.
 * @param[in]     _ties       the ties.
 * @param[in]     _tie_count  how many.
 */
static
void
d_internal_matrix2d_fill(
    struct dj_matrix2d*           _table,
    const struct dj_matrix2d_tie* _ties,
    uint32_t                      _tie_count
)
{
    const size_t count = _table->count;

    for (size_t at = 0u; at < (count * count); ++at)
    {
        _table->cells[at] = -1.0;
    }

    for (uint32_t at = 0u; at < _tie_count; ++at)
    {
        _table->weighted = ( (_table->weighted) ||
                             (_ties[at].weight > 0.0) );
    }

    for (uint32_t at = 0u; at < _tie_count; ++at)
    {
        const uint32_t row    = _ties[at].from;
        const uint32_t column = _ties[at].to;
        const double   weight = (_table->weighted) ? _ties[at].weight : 1.0;
        double*        there  = &_table->cells[(row * count) + column];

        *there       = fmax(*there,
                            0.0) + weight;
        _table->most = fmax(_table->most,
                            *there);

        if ( (_table->how.symmetric) &&
             (row != column) )
        {
            _table->cells[(column * count) + row] = *there;
        }
    }

    return;
}

/**
 * @brief Says how large the cells and the names are, and where the rows begin.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _text   how large the names may be.
 */
static
void
d_internal_matrix2d_measure(
    struct dj_matrix2d* _table,
    double              _text
)
{
    const uint32_t count = _table->count;
    double         at    = 0.0;

    _table->size =
        (count <= 12u)
        ? 30.0
        : (count <= 24u)
        ? 24.0
        : (count <= 48u)
        ? 16.0
        : (count <= 96u)
        ? 10.0
        : fmax(
            3.0,
            960.0 / (double)count);
    _table->text = (_table->size >= 14.0) ? fmin(_text,
                                                 _table->size * 0.78) : 0.0;

    for (uint32_t row = 0u; row < count; ++row)
    {
        const struct dj_matrix2d_thing* thing = &_table->things[row];
        const bool                      next  =
            ( (row > 0u) &&
              (thing->group != _table->things[row - 1u].group) );

        _table->several     = ( (_table->several) ||
                                (thing->group != _table->things[0].group) );
        at                 += ( (next) &&
                                (_table->how.grouped) ) ? GROUP_GAP : 0.0;
        _table->starts[row] = at;
        at                 += _table->size;
        _table->names       = fmax(_table->names,
                                   d_text2d_width(thing->label,
                                                  strlen(thing->label),
                                                  _table->text,
                                                  400));
    }

    _table->starts[count] = at;
    _table->names         =
        (_table->text > 0.0) ? (fmin(_table->names,
                                     LABEL_MOST) + 10.0) : 0.0;
    _table->box           = d_rect2d_make(-_table->names,
                                          -_table->names,
                                          _table->names + at,
                                          _table->names + at);

    return;
}

/*
d_matrix2d_lay
  What is in the cells, and then how large they are.
*/
bool
d_matrix2d_lay(
    struct dj_matrix2d*               _out,
    const struct dj_matrix2d_thing*   _things,
    uint32_t                          _count,
    const struct dj_matrix2d_tie*     _ties,
    uint32_t                          _tie_count,
    const struct dj_look2d*           _look,
    const struct dj_matrix2d_options* _options
)
{
    const bool fits = (_count < D_MATRIX2D_MOST);

    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_matrix2d_options_init(&_out->how);
    }

    _out->things   = _things;
    _out->count    = (fits) ? _count : 0u;
    _out->size     = 0.0;
    _out->most     = 0.0;
    _out->names    = 0.0;
    _out->text     = 0.0;
    _out->weighted = false;
    _out->several  = false;
    _out->cells    = (double*)calloc(((size_t)_out->count * _out->count) + 1u,
                                     sizeof(double));
    _out->starts   = (double*)calloc((size_t)_out->count + 1u,
                                     sizeof(double));

    if ( (!_out->cells) ||
         (!_out->starts) )
    {
        return false;
    }

    d_internal_matrix2d_fill(_out,
                             _ties,
                             (fits) ? _tie_count : 0u);
    d_internal_matrix2d_measure(_out,
                                _look->text);

    return true;
}

/*
d_matrix2d_release
  Its cells, and where they are.
*/
void
d_matrix2d_release(
    struct dj_matrix2d* _table
)
{
    free(_table->cells);
    free(_table->starts);
    _table->cells  = NULL;
    _table->starts = NULL;

    return;
}


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

/**
 * @brief What a cell is filled with: a group's colour for what stays in it, one
 *        hue for the rest.
 *
 * @param[in] _table   the table.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @param[in] _look    what it looks like.
 * @return it.
 */
static
struct dj_scene2d_paint
d_internal_matrix2d_paint(
    const struct dj_matrix2d* _table,
    uint32_t                  _row,
    uint32_t                  _column,
    const struct dj_look2d*   _look
)
{
    const struct dj_matrix2d_thing* from    = &_table->things[_row];
    const struct dj_matrix2d_thing* to      = &_table->things[_column];
    const struct dj_palette2d*      palette = &_look->palette;
    const double                    share   =
        (_table->most > 0.0) ? (d_matrix2d_weight(_table,
                                                  _row,
                                                  _column) /
                                _table->most) : 1.0;

    if (_table->several)
    {
        const bool                    within = (from->group == to->group);
        const struct dj_color_rgba_u8 color  =
            (within) ? from->paint.color : d_color_rgba_u8_mix(palette->paper,
                                                               palette->ink,
                                                               0.5);

        return d_scene2d_paint_solid(d_color_rgba_u8_mix(palette->paper,
                                                         color,
                                                         0.3 + (share * 0.7)),
                                     0u);
    }

    return (_table->weighted) ? d_scene2d_paint_solid(d_palette2d_ramp(palette,
                                                                       share),
                                                      0u) : d_look2d_series(
                                                                _look,
                                                                0u);
}

/**
 * @brief Draws a cell, and what is in it where that is asked for.
 *
 * @param[in]     _table   the table.
 * @param[in]     _row     the row.
 * @param[in]     _column  the column.
 * @param[in]     _look    what it looks like.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_matrix2d_cell(
    const struct dj_matrix2d* _table,
    uint32_t                  _row,
    uint32_t                  _column,
    const struct dj_look2d*   _look,
    struct dj_scene2d*        _scene
)
{
    const double   side = _table->size - fmin(D_MATRIX2D_GAP,
                                              _table->size * 0.2);
    const double   text = _look->text * 0.85;
    const uint32_t ref  = (_table->how.ref) ? _table->how.ref(_table->how.state,
                                                              _row,
                                                              _column) : 0u;
    char           shown[D_NUMBER_TEXT_MAX];  // filled before it is read

    // its weight is part of it, for a pointer on that is on the cell
    d_scene2d_begin(_scene,
                    ref,
                    _table->starts[_column],
                    _table->starts[_row])->hit = (ref != 0u);

    struct dj_scene2d_item* cell = d_scene2d_rect(_scene,
                                                  0.0,
                                                  0.0,
                                                  side,
                                                  side,
                                                  fmin(3.0,
                                                       side * 0.2));

    cell->fill = d_internal_matrix2d_paint(_table,
                                           _row,
                                           _column,
                                           _look);
    cell->role = _look->roles.mark;

    const struct dj_color_rgba_u8 behind = cell->fill.color;

    if (_table->how.words != D_CHART2D_WORDS_NONE)
    {
        const size_t size = d_number_text_write(&_table->how.format,
                                                d_matrix2d_weight(_table,
                                                                  _row,
                                                                  _column),
                                                shown);

        if (d_text2d_width(shown,
                           size,
                           text,
                           400) < (side - 4.0))
        {
            struct dj_scene2d_item* label = d_scene2d_text(
                _scene,
                side / 2.0,
                (side / 2.0) + (_look->text * 0.3),
                shown,
                size,
                text,
                400,
                D_SCENE2D_ANCHOR_MIDDLE);

            label->fill = d_look2d_on(behind);
        }
    }

    d_scene2d_end(_scene);

    return;
}

/**
 * @brief Draws the cells there are, and what shows that the others are empty.
 *
 * @param[in]     _table  the table.
 * @param[in]     _look   what it looks like.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_matrix2d_cells(
    const struct dj_matrix2d* _table,
    const struct dj_look2d*   _look,
    struct dj_scene2d*        _scene
)
{
    const struct dj_color_rgba_u8 color = d_color_rgba_u8_mix(
                                              _look->palette.paper,
                                              _look->palette.ink,
                                              0.045);
    const struct dj_scene2d_paint faint = d_scene2d_paint_solid(color,
                                                                0u);
    const double                  side  =
        _table->size - fmin(D_MATRIX2D_GAP,
                            _table->size * 0.2);
    const double                  all   = _table->starts[_table->count];
    const bool                    each  = (_table->count <= EMPTIES_MOST);

    if (!each)
    {
        d_scene2d_rect(_scene,
                       0.0,
                       0.0,
                       all,
                       all,
                       3.0)->fill = faint;
    }

    for (uint32_t row = 0u; row < _table->count; ++row)
    {
        for (uint32_t column = 0u; column < _table->count; ++column)
        {
            if (d_matrix2d_weight(_table,
                                  row,
                                  column) >= 0.0)
            {
                d_internal_matrix2d_cell(_table,
                                         row,
                                         column,
                                         _look,
                                         _scene);
            }
            else if (each)
            {
                d_scene2d_rect(_scene,
                               _table->starts[column],
                               _table->starts[row],
                               side,
                               side,
                               3.0)->fill = faint;
            }
        }
    }

    return;
}

/**
 * @brief Draws the name of a row, and of its column.
 *
 * @param[in]     _table  the table.
 * @param[in]     _row    which.
 * @param[in]     _look   what it looks like.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_matrix2d_name(
    const struct dj_matrix2d* _table,
    uint32_t                  _row,
    const struct dj_look2d*   _look,
    struct dj_scene2d*        _scene
)
{
    const struct dj_matrix2d_thing* thing  = &_table->things[_row];
    const size_t                    size   = strlen(thing->label);
    const double                    middle = d_matrix2d_middle(_table,
                                                               _row);
    const double                    down   = _table->text * 0.35;
    const struct dj_scene2d_paint   paint  =
        (_table->several) ? _look->ink : _look->quiet;
    struct dj_scene2d_item*         group  = d_scene2d_begin(_scene,
                                                             thing->ref,
                                                             0.0,
                                                             middle);

    group->role = _look->roles.node;
    group->hit  = (thing->ref != 0u);

    struct dj_scene2d_item* side = d_scene2d_text_within(_scene,
                                                         -8.0,
                                                         down,
                                                         thing->label,
                                                         size,
                                                         _table->text,
                                                         400,
                                                         D_SCENE2D_ANCHOR_END,
                                                         LABEL_MOST);

    side->fill = paint;
    side->role = _look->roles.label;
    d_scene2d_end(_scene);
    d_scene2d_transform(_scene,
                        d_scene2d_begin(_scene,
                                        0u,
                                        middle,
                                        0.0),
                        d_affine2d_make_rotate(-1.57079632679489661923));

    struct dj_scene2d_item* top = d_scene2d_text_within(_scene,
                                                        8.0,
                                                        down,
                                                        thing->label,
                                                        size,
                                                        _table->text,
                                                        400,
                                                        D_SCENE2D_ANCHOR_START,
                                                        LABEL_MOST);

    top->fill = paint;
    top->role = _look->roles.label;
    d_scene2d_end(_scene);

    return;
}

/*
d_matrix2d_draw
  Row by row.
*/
void
d_matrix2d_draw(
    const struct dj_matrix2d* _table,
    const struct dj_look2d*   _look,
    struct dj_scene2d*        _scene
)
{
    d_internal_matrix2d_cells(_table,
                              _look,
                              _scene);

    for (uint32_t row = 0u; ( (_table->text > 0.0) &&
                              (row < _table->count) ); ++row)
    {
        d_internal_matrix2d_name(_table,
                                 row,
                                 _look,
                                 _scene);
    }

    return;
}
