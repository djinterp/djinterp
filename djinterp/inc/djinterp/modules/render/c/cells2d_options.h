/*******************************************************************************
* djinterp [render]                                            cells2d_options.h
*
* How a scene is drawn in a terminal's cells, and how those are written: the
* options of cells2d.h and scene2d_cells.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_cells2d_options options;
*
*     d_cells2d_options_init(&options);
*     d_cells2d_options_of_terminal(&options);
*     options.columns = 100u;
*
* OPTIONS
* -------
*   dj_cells2d_options:
*     columns     how many cells across; 80
*     rows        how many down; 0, as many as the scene needs at that width
*     aspect      how high a cell is over how wide; 2
*     camera      which part of the scene is seen and how large, in cells; NULL
*                 for all of it, as large as fits
*     colors      how many colours there are; D_CELLS2D_FULL
*     ascii       only the characters of ASCII are used: no block, no line but
*                 of - and |, no dots; false
*     background  the scene's own colour is painted where nothing is; true. For
*                 false the terminal's own shows, and the scene's colours had
*                 better go with it
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/cells2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is drawn
         1.  dj_cells2d_colors
         2.  d_cells2d_options_init
         3.  d_cells2d_options_of_terminal
*/

#ifndef DJINTERP_C_RENDER_CELLS2D_OPTIONS_H
#define DJINTERP_C_RENDER_CELLS2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./camera2d.h"           // dj_camera2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a scene is drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_cells2d_colors
//   enum: how many colours a terminal has.
enum dj_cells2d_colors
{
    D_CELLS2D_MONO = 0,  // none: what is filled is a pattern
    D_CELLS2D_16   = 1,
    D_CELLS2D_256  = 2,
    D_CELLS2D_FULL = 3
};

// dj_cells2d_options
//   struct: how a scene is drawn; what each does is under OPTIONS above.
struct dj_cells2d_options
{
    uint32_t                  columns;
    uint32_t                  rows;
    double                    aspect;
    const struct dj_camera2d* camera;
    enum dj_cells2d_colors    colors;
    bool                      ascii;
    bool                      background;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_cells2d_options_init(
    struct dj_cells2d_options* _options
);

// 1.1.3
/**
 * @brief Sets what the environment says of the terminal: its colours, by
 *        NO_COLOR, COLORTERM and TERM; and whether it has more characters than
 *        ASCII's, by LC_ALL, LC_CTYPE and LANG.
 *
 * @param[in,out] _options  the options.
 */
void
d_cells2d_options_of_terminal(
    struct dj_cells2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CELLS2D_OPTIONS_H
