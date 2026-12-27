/*******************************************************************************
* djinterp [render]                                             path2d_options.h
*
* How a path is stroked.
*   The options of path2d.h's d_path2d_outline, in a header of their own: the
* line's width, its ends and corners, and its dashes, with
* d_path2d_stroke_init's defaults, which are SVG's. path2d.h includes this
* header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/render/c/path2d_options.h"
*     struct dj_path2d_stroke s;
*     d_path2d_stroke_init(&s);
*     s.width = 3.0;
*     s.cap   = D_PATH2D_CAP_ROUND;
*   then hand it to path2d.h's d_path2d_outline, or to raster2d.h's
* d_raster2d_stroke.
*
* OPTIONS
* -------
*   dj_path2d_stroke: the width, the cap (dj_path2d_cap), the join
* (dj_path2d_join) and its limit, and the dashes with where they begin.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/path2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Ends and corners
         1.  dj_path2d_cap
         2.  dj_path2d_join
    2.  Strokes
         1.  dj_path2d_stroke
2.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_path2d_stroke_init
*/

#ifndef DJINTERP_C_RENDER_PATH2D_OPTIONS_H
#define DJINTERP_C_RENDER_PATH2D_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Ends and corners
//------------------------------------------------------------------------------
// 1.1.1
// dj_path2d_cap
//   enum: how a line that is not closed ends.
enum dj_path2d_cap
{
    D_PATH2D_CAP_BUTT   = 0,  // square, at its last point
    D_PATH2D_CAP_ROUND  = 1,  // a half circle about it
    D_PATH2D_CAP_SQUARE = 2   // square, half the width past it
};

// 1.1.2
// dj_path2d_join
//   enum: how a line turns a corner.
enum dj_path2d_join
{
    D_PATH2D_JOIN_MITER = 0,  // its sides run on until they meet, or as a
                              // bevel where that is past the limit
    D_PATH2D_JOIN_ROUND = 1,  // a circle's arc about the corner
    D_PATH2D_JOIN_BEVEL = 2   // straight across from side to side
};

// 1.2    Strokes
//------------------------------------------------------------------------------
// 1.2.1
// dj_path2d_stroke
//   struct: how a path is stroked. d_path2d_stroke_init gives every field its
// default.
struct dj_path2d_stroke
{
    double              width;        // 1
    enum dj_path2d_cap  cap;          // butt
    enum dj_path2d_join join;         // miter
    double              miter_limit;  // how many widths a miter may reach: 4
    const double*       dashes;       // the lengths of a dash, a gap, a dash
                                      // and so on, round and round; NULL for a
                                      // whole line
    size_t              dash_count;   // how many; an odd count goes round twice
                                      // before it repeats, as SVG's
    double              dash_offset;  // how far into them the path begins: 0
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Initialization
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Gives every field of a dj_path2d_stroke its default: a whole line
 *        one wide, its ends butt and its corners mitred to a limit of 4.
 *
 * @param[out] _stroke  the stroke to fill; NULL does nothing.
 */
void
d_path2d_stroke_init(
    struct dj_path2d_stroke* _stroke
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PATH2D_OPTIONS_H
