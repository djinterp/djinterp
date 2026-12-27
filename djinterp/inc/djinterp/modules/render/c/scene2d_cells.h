/*******************************************************************************
* djinterp [render]                                              scene2d_cells.h
*
* A scene in the cells of a terminal (cells2d.h).
*   What a scene has is said with what a terminal has. What is filled fills
* whole cells, and at its edges the blocks that are nearest to its shape; a line
* is dots, eight to a cell, or a line of the terminal's own where it runs along
* the cells; a box with an outline has one; a small circle is a dot; and words
* are words, which may take more room than the scene gives them where nothing is
* in their way, and are cut where something is.
*   A scene is made in its own units, and cells.camera says where its points
* are: a mouse at a cell is a place in the scene, so what can be asked of a
* scene (d_scene2d_hit) can be asked of a terminal too.
*
* HOW TO USE
* ----------
*     struct dj_cells2d cells;
*
*     d_cells2d_init(&cells);
*
*     if (d_scene2d_draw_cells(&cells, &scene, &options))
*     {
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
* path:      /inc/djinterp/modules/render/c/scene2d_cells.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRAWING
    -------
    1.  A scene
         1.  d_scene2d_draw_cells
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_CELLS_H
#define DJINTERP_C_RENDER_SCENE2D_CELLS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./cells2d.h"            // dj_cells2d
#include "./cells2d_options.h"    // dj_cells2d_options
#include "./scene2d.h"            // dj_scene2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DRAWING
//==============================================================================

// 1.1    A scene
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a scene in cells.
 *
 * @param[in,out] _cells    the cells.
 * @param[in]     _scene    the scene, finished.
 * @param[in]     _options  the options; NULL for the defaults.
 * @return true, or false without memory, or for a scene that is not finished.
 */
bool
d_scene2d_draw_cells(
    struct dj_cells2d*               _cells,
    const struct dj_scene2d*         _scene,
    const struct dj_cells2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_CELLS_H
