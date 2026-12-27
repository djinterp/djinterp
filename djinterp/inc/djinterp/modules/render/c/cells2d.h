/*******************************************************************************
* djinterp [render]                                                    cells2d.h
*
* A grid of the cells a terminal has: characters, each with a colour of its own
* and one behind it, to be written out with the terminal's own codes or handed
* to curses or to any other toolkit of characters.
*   A cell is a struct to be read and changed, and what is put in one stays
* until something else is. A scene is drawn in them by scene2d_cells.h; camera
* then says where its points are, so that a mouse at a cell is a place in the
* scene.
*
* HOW TO USE
* ----------
*     struct dj_cells2d cells;
*
*     d_cells2d_init(&cells);
*
*     if (d_cells2d_open(&cells, 80u, 24u, paper))
*     {
*         d_cells2d_put_text(&cells, 2, 1, "Ready", 5u, ink,
*                            (uint32_t)D_CELLS2D_BOLD);
*         d_cells2d_write(&cells, NULL, sink);  // for a terminal
*     }
*
*     d_cells2d_release(&cells);
*
* OPTIONS
* -------
*   dj_cells2d_options, in cells2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/cells2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CELLS
    -----
    1.  The types
         1.  dj_cells2d_cell
    2.  Their life
         1.  d_cells2d_init
         2.  d_cells2d_open
         3.  d_cells2d_release
    3.  What is in them
         1.  d_cells2d_at
         2.  d_cells2d_put_text
         3.  d_cells2d_outline
2.  OUT TO A TERMINAL
    -----------------
    1.  Its colours
         1.  d_cells2d_color_256
         2.  d_cells2d_color_16
         3.  d_cells2d_plain
    2.  Its codes
         1.  d_cells2d_write
*/

#ifndef DJINTERP_C_RENDER_CELLS2D_H
#define DJINTERP_C_RENDER_CELLS2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../c/util/sink_common.h"      // dj_pack_sink
#include "./affine2d.h"                       // dj_rect2d
#include "./camera2d.h"                       // dj_camera2d
#include "./cells2d_options.h"                // dj_cells2d_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CELLS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_cells2d_flag
//   enum: what is so of a cell.
enum dj_cells2d_flag
{
    D_CELLS2D_PAINTED = 1,  // its paper is not the grid's own
    D_CELLS2D_BOLD    = 2,
    D_CELLS2D_WIDE    = 4,  // its character takes the next cell too
    D_CELLS2D_AFTER   = 8   // it is that next cell, and has none
};

// dj_cells2d_cell
//   struct: a character on a colour.
struct dj_cells2d_cell
{
    uint32_t                code;  // the character; 0 for none
    struct dj_color_rgba_u8 ink;
    struct dj_color_rgba_u8 paper;
    uint32_t                flags;
};

// dj_cells2d
//   struct: a grid of them, row by row from the top; where a scene that is
// drawn on it is, and how it was drawn.
struct dj_cells2d
{
    struct dj_cells2d_cell*   items;
    uint32_t                  columns;
    uint32_t                  rows;
    size_t                    room;    // how many cells there is memory for
    struct dj_color_rgba_u8   paper;   // its own, where nothing is
    struct dj_camera2d        camera;  // from a scene's units to cells
    struct dj_cells2d_options how;     // its camera is the one above, and NULL
};

// 1.2    Their life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Makes cells that hold nothing, and no memory.
 *
 * @param[out] _cells  the cells.
 */
void
d_cells2d_init(
    struct dj_cells2d* _cells
);

// 1.2.2
/**
 * @brief Sees that there are as many cells as are wanted, each empty.
 *
 * @param[in,out] _cells    the cells.
 * @param[in]     _columns  how many across.
 * @param[in]     _rows     how many down.
 * @param[in]     _paper    the colour behind them all; it is taken as opaque.
 * @return true, or false without memory, the cells as they were.
 */
bool
d_cells2d_open(
    struct dj_cells2d*      _cells,
    uint32_t                _columns,
    uint32_t                _rows,
    struct dj_color_rgba_u8 _paper
);

// 1.2.3
/**
 * @brief Frees the cells' memory, and leaves none.
 *
 * @param[in,out] _cells  the cells.
 */
void
d_cells2d_release(
    struct dj_cells2d* _cells
);

// 1.3    What is in them
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A cell.
 *
 * @param[in] _cells   the cells.
 * @param[in] _column  which column, from 0; there is one such.
 * @param[in] _row     which row.
 * @return it, to be read or changed.
 */
D_STATIC_INLINE
struct dj_cells2d_cell*
d_cells2d_at(
    const struct dj_cells2d* _cells,
    uint32_t                 _column,
    uint32_t                 _row
)
{
    return &_cells->items[((size_t)_row * _cells->columns) + _column];
}

// 1.3.2
/**
 * @brief Writes a line of text in a row of cells, on the paper that is there.
 *
 * @param[in,out] _cells   the cells.
 * @param[in]     _column  where it begins; less than 0 for a text whose
 *                         beginning is out of sight.
 * @param[in]     _row     which row.
 * @param[in]     _text    the text, UTF-8; may be NULL only where _size is 0.
 * @param[in]     _size    its length in bytes.
 * @param[in]     _ink     its colour.
 * @param[in]     _flags   D_CELLS2D_BOLD, or 0.
 * @return the column after it; the grid's own end for one that goes past it.
 */
long
d_cells2d_put_text(
    struct dj_cells2d*      _cells,
    long                    _column,
    long                    _row,
    const char*             _text,
    size_t                  _size,
    struct dj_color_rgba_u8 _ink,
    uint32_t                _flags
);

// 1.3.3
/**
 * @brief Draws a line about a box of a scene, over what is there: for the thing
 *        the keys are on.
 *
 * @param[in,out] _cells  the cells.
 * @param[in]     _box    the box, in the scene's units.
 * @param[in]     _color  the colour.
 * @param[in]     _ascii  whether only what ASCII has will do.
 */
void
d_cells2d_outline(
    struct dj_cells2d*      _cells,
    struct dj_rect2d        _box,
    struct dj_color_rgba_u8 _color,
    bool                    _ascii
);


//==============================================================================
// 2.  OUT TO A TERMINAL
//==============================================================================

// 2.1    Its colours
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The nearest of the 256 colours most terminals have.
 *
 * @param[in] _color  the colour.
 * @return its number, 16 to 255.
 */
uint8_t
d_cells2d_color_256(
    struct dj_color_rgba_u8 _color
);

// 2.1.2
/**
 * @brief The nearest of the 16 colours any terminal has.
 *
 * @param[in] _color  the colour.
 * @return its number, 0 to 15, those from 8 the bright ones.
 */
uint8_t
d_cells2d_color_16(
    struct dj_color_rgba_u8 _color
);

// 2.1.3
/**
 * @brief The character of a cell where there are no colours: its own, or, where
 *        it is no more than paper, a pattern, the denser the more that stands
 *        out from the grid's own.
 *
 * @param[in] _cells  the cells.
 * @param[in] _cell   one of them.
 * @param[in] _ascii  whether only what ASCII has will do.
 * @return it; a blank where there is nothing to see.
 */
uint32_t
d_cells2d_plain(
    const struct dj_cells2d*      _cells,
    const struct dj_cells2d_cell* _cell,
    bool                          _ascii
);

// 2.2    Its codes
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Writes cells to a terminal, each row a line.
 *
 * @param[in] _cells    the cells.
 * @param[in] _options  the options; NULL for those they were drawn with.
 * @param[in] _sink     where the text goes.
 * @return true if the sink took all of it.
 */
bool
d_cells2d_write(
    const struct dj_cells2d*         _cells,
    const struct dj_cells2d_options* _options,
    struct dj_pack_sink              _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CELLS2D_H
