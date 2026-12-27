/*******************************************************************************
* djinterp [render]                                        scene2d_cells_words.h
*
* The words of a scene that is drawn in cells: each line is kept until every
* shape is there, finds room between what else is, and is cut where there is
* none. And the painter that draws both. Nothing installs it.
*
* HOW TO USE
* ----------
*     d_scene2d_cells_internal_keep(&painter, item, &by);   // for each text
*     d_scene2d_cells_internal_words(&painter);             // and at the end
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /src/djinterp/modules/render/c/scene2d_cells_words.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PAINTER
    -----------
    1.  What it knows
         1.  dj_scene2d_cells_under
         2.  dj_scene2d_cells_words
         3.  D_SCENE2D_CELLS_INTERNAL_LOW
         4.  dj_scene2d_cells_painter
    2.  Asking it
         1.  d_scene2d_cells_internal_under
         2.  d_scene2d_cells_internal_over
2.  WORDS
    -----
    1.  Their places
         1.  d_scene2d_cells_internal_keep
    2.  Writing them
         1.  d_scene2d_cells_internal_words
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_CELLS_WORDS_H
#define DJINTERP_C_RENDER_SCENE2D_CELLS_WORDS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_affine2d
#include "../../../../../inc/djinterp/modules/render/c/cells2d.h"  // dj_cells2d
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"  // dj_raster2d
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // dj_surface2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PAINTER
//==============================================================================

// 1.1    What it knows
//------------------------------------------------------------------------------
// 1.1.1
// dj_scene2d_cells_under
//   struct: what is known of a cell while a scene is drawn: which item covered
// it last, which drew the line that is in it, and the colour words on it are
// written on.
struct dj_scene2d_cells_under
{
    // those that were filled last, of some of it
    uint64_t                parts;
    uint32_t                covered;
    uint32_t                drawn;
    struct dj_color_rgba_u8 paper;
};

// 1.1.2
// dj_scene2d_cells_words
//   struct: a line of text that waits until every shape is there.
struct dj_scene2d_cells_words
{
    uint32_t         item;
    double           x;        // its anchor, in cells
    double           y;        // its middle
    double           span;     // how wide the scene has it, in cells
    long             needed;   // how many cells its letters take
    long             row;
    long             first;    // the cells it has for itself
    long             last;
    bool             upright;  // its letters stand on one another
    struct dj_rect2d held;     // the box it is held to
};

// 1.1.3
// D_SCENE2D_CELLS_INTERNAL_LOW
//   constant: how many low boxes are remembered: what a word is in was drawn
// not long before it.
#define D_SCENE2D_CELLS_INTERNAL_LOW 32u

// 1.1.4
// dj_scene2d_cells_painter
//   struct: a scene being drawn.
struct dj_scene2d_cells_painter
{
    struct dj_cells2d*               cells;
    const struct dj_scene2d*         scene;
    const struct dj_cells2d_options* options;
    struct dj_surface2d              none;       // all the cells' parts, and no
                                                 // pixels
    struct dj_raster2d               raster;     // on that
    struct dj_scene2d_cells_under*   under;
    struct dj_scene2d_cells_words*   words;
    uint32_t                         word_count;
    uint32_t                         word_room;
    // the last low boxes
    struct dj_rect2d                 low[D_SCENE2D_CELLS_INTERNAL_LOW];
    uint32_t                         low_count;  // how many there were
    struct dj_rect2d*                held;       // each open group's box
    uint32_t                         held_count;
    uint32_t                         held_room;
    struct dj_path2d                 path;       // memory that is kept from
    struct dj_path2d                 flat;       // one item to the next
    bool                             lost;
};

// 1.2    Asking it
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief What is known of a cell.
 *
 * @param[in] _t     the painter.
 * @param[in] _cell  the cell.
 * @return it.
 */
D_STATIC_INLINE
struct dj_scene2d_cells_under*
d_scene2d_cells_internal_under(
    const struct dj_scene2d_cells_painter* _t,
    const struct dj_cells2d_cell*          _cell
)
{
    return &_t->under[_cell - _t->cells->items];
}

// 1.2.2
/**
 * @brief Lays a colour over another.
 *
 * @param[in] _under    the one under.
 * @param[in] _over     the one over.
 * @param[in] _opacity  how much of it there is, 0 to 1.
 * @return what is seen.
 */
struct dj_color_rgba_u8
d_scene2d_cells_internal_over(
    struct dj_color_rgba_u8 _under,
    struct dj_color_rgba_u8 _over,
    double                  _opacity
);


//==============================================================================
// 2.  WORDS
//==============================================================================

// 2.1    Their places
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Keeps a line of text for when every shape is there.
 *
 * @param[in,out] _t     the painter.
 * @param[in]     _item  which item: a text.
 * @param[in]     _by    from its space to cells.
 */
void
d_scene2d_cells_internal_keep(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by
);

// 2.2    Writing them
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Writes the words that were kept, where they have room.
 *
 * @param[in,out] _t  the painter.
 */
void
d_scene2d_cells_internal_words(
    struct dj_scene2d_cells_painter* _t
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_CELLS_WORDS_H
