/*******************************************************************************
* djinterp [render]                                                   matrix2d.h
*
* What is tied to what, as a table: a row for each thing a tie leaves and a
* column for each it reaches, a cell where one does, as dark as it is heavy. No
* line crosses another here, so thousands of ties are as easy to read as ten;
* what belongs together stands together where the program puts it so.
*   Where there are groups, a cell between two things of one has its colour, and
* any other is grey; where there are none, one hue says how heavy it is.
*
* HOW TO USE
* ----------
*     struct dj_matrix2d_thing things[3];
*     struct dj_matrix2d_tie   ties[2];
*     struct dj_matrix2d       table;
*
*     things[0] = d_matrix2d_thing_of("read", 0u, paint);
*     ...
*     ties[0].from   = 0u;
*     ties[0].to     = 1u;
*     ties[0].weight = 2.5;
*
*     if (d_matrix2d_lay(&table, things, 3u, ties, 2u, &look, NULL))
*     {
*         d_scene2d_set_view(&scene, table.box.x0, table.box.y0,
*                            table.box.x1 - table.box.x0,
*                            table.box.y1 - table.box.y0);
*         d_matrix2d_draw(&table, &look, &scene);
*     }
*
*     d_matrix2d_release(&table);
*
* OPTIONS
* -------
*   dj_matrix2d_options, in matrix2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/matrix2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A TABLE OF TIES
    ---------------
    1.  The types
         1.  D_MATRIX2D_MOST
         2.  D_MATRIX2D_GAP
         3.  dj_matrix2d_thing
         4.  dj_matrix2d_tie
         5.  dj_matrix2d
         6.  d_matrix2d_thing_of
    2.  Laying it out
         1.  d_matrix2d_lay
         2.  d_matrix2d_release
         3.  d_matrix2d_weight
         4.  d_matrix2d_middle
2.  DRAWING IT
    ----------
    1.  All of it
         1.  d_matrix2d_draw
*/

#ifndef DJINTERP_C_RENDER_MATRIX2D_H
#define DJINTERP_C_RENDER_MATRIX2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
#include "./look2d.h"             // dj_look2d
#include "./matrix2d_options.h"   // dj_matrix2d_options
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A TABLE OF TIES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// D_MATRIX2D_MOST
//   constant: how many things there may be: a table of that many is all a
// screen has pixels for.
#define D_MATRIX2D_MOST 4096u

// 1.1.2
// D_MATRIX2D_GAP
//   constant: the paper between two cells.
#define D_MATRIX2D_GAP 2.0

// 1.1.3
// dj_matrix2d_thing
//   struct: a thing: a row and a column.
struct dj_matrix2d_thing
{
    const char*             label;  // terminated
    uint32_t                group;  // which it is of; one number for all where
                                    // there are none
    struct dj_scene2d_paint paint;  // the group's
    uint32_t                ref;    // what its name is called in a scene; 0 for
                                    // nothing
};

// 1.1.4
// dj_matrix2d_tie
//   struct: what goes from one thing to another. Those between the same two
// add up.
struct dj_matrix2d_tie
{
    uint32_t from;    // the things' numbers
    uint32_t to;
    double   weight;  // 0 or more; 1 each where none of them says how much
};

// 1.1.5
// dj_matrix2d
//   struct: a table, laid out. Its first cell is at 0, 0.
struct dj_matrix2d
{
    struct dj_matrix2d_options      how;
    const struct dj_matrix2d_thing* things;    // the program's
    uint32_t                        count;
    double*                         cells;     // by row and then column; below
                                               // 0 for no tie
    double*                         starts;    // where each row begins, and the
                                               // end of the last
    double                          size;      // a cell's, its gap with it
    double                          most;      // the heaviest of them
    double                          names;     // how wide the names are
    double                          text;      // their size; 0 for none
    bool                            weighted;  // some tie says how much
    bool                            several;   // there are groups
    struct dj_rect2d                box;       // what all of it is in
};

// 1.1.6
/**
 * @brief A thing.
 *
 * @param[in] _label  what it is called, terminated.
 * @param[in] _group  which group it is of.
 * @param[in] _paint  the group's colour.
 * @return it.
 */
D_STATIC_INLINE
struct dj_matrix2d_thing
d_matrix2d_thing_of(
    const char*             _label,
    uint32_t                _group,
    struct dj_scene2d_paint _paint
)
{
    struct dj_matrix2d_thing thing;  // filled before it is read

    thing.label = _label;
    thing.group = _group;
    thing.paint = _paint;
    thing.ref   = 0u;

    return thing;
}

// 1.2    Laying it out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays a table of ties out.
 *
 * @param[out] _out        the table, which d_matrix2d_release frees; an empty
 *                         one for D_MATRIX2D_MOST things or more.
 * @param[in]  _things     the things in the order they stand in, which outlive
 *                         it.
 * @param[in]  _count      how many.
 * @param[in]  _ties       what goes between them; each one's things are there.
 * @param[in]  _tie_count  how many.
 * @param[in]  _look       what it looks like, for how large its names are.
 * @param[in]  _options    how it is drawn; NULL for the defaults.
 * @return true, or false without memory; released either way.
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
);

// 1.2.2
/**
 * @brief Frees what a table holds.
 *
 * @param[in,out] _table  the table.
 */
void
d_matrix2d_release(
    struct dj_matrix2d* _table
);

// 1.2.3
/**
 * @brief How much goes from one thing to another.
 *
 * @param[in] _table   the table.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return it; below 0 for no tie.
 */
D_STATIC_INLINE
double
d_matrix2d_weight(
    const struct dj_matrix2d* _table,
    uint32_t                  _row,
    uint32_t                  _column
)
{
    return _table->cells[((size_t)_row * _table->count) + _column];
}

// 1.2.4
/**
 * @brief Where the middle of a row is, down, and that of its column, across.
 *
 * @param[in] _table  the table.
 * @param[in] _at     which.
 * @return it.
 */
D_STATIC_INLINE
double
d_matrix2d_middle(
    const struct dj_matrix2d* _table,
    uint32_t                  _at
)
{
    return _table->starts[_at] + ((_table->size - D_MATRIX2D_GAP) / 2.0);
}


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

// 2.1    All of it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a table of ties: its cells, and the names of its things along
 *        two sides, where they are large enough for them.
 *
 * @param[in]     _table  the table.
 * @param[in]     _look   what it looks like.
 * @param[in,out] _scene  the scene.
 */
void
d_matrix2d_draw(
    const struct dj_matrix2d* _table,
    const struct dj_look2d*   _look,
    struct dj_scene2d*        _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_MATRIX2D_H
