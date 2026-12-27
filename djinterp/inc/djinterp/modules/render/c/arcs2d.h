/*******************************************************************************
* djinterp [render]                                                     arcs2d.h
*
* Things in a row, and the lines between them as arcs over it: how far a line
* reaches is how far its arc does. For things that have an order - lines of a
* text, steps of a run, days - and for groups that stand side by side.
*   The things and the lines are the rows of a diagram (diagram2d.h), which
* outlive the row: it reads what is given in them, and writes where each thing
* is and how large. A line from a thing to itself is no arc.
*
* HOW TO USE
* ----------
*     struct dj_arcs2d row;
*
*     if (d_arcs2d_lay(&row, nodes, 5u, links, 7u, NULL, &look, NULL))
*     {
*         d_scene2d_set_view(&scene, row.box.x0, row.box.y0,
*                            row.box.x1 - row.box.x0,
*                            row.box.y1 - row.box.y0);
*         d_arcs2d_draw(&row, &look, &scene);
*     }
*
*     d_arcs2d_release(&row);
*
* OPTIONS
* -------
*   dj_arcs2d_options, in arcs2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/arcs2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A ROW
    -----
    1.  The type
         1.  dj_arcs2d
    2.  Laying it out
         1.  d_arcs2d_lay
         2.  d_arcs2d_release
2.  DRAWING IT
    ----------
    1.  All of it
         1.  d_arcs2d_draw
*/

#ifndef DJINTERP_C_RENDER_ARCS2D_H
#define DJINTERP_C_RENDER_ARCS2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
#include "./arcs2d_options.h"     // dj_arcs2d_options
#include "./diagram2d.h"          // dj_diagram2d_node
#include "./look2d.h"             // dj_look2d
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A ROW
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_arcs2d
//   struct: a row of things and its arcs, laid out. The first thing is at 0, 0.
struct dj_arcs2d
{
    struct dj_arcs2d_options        how;
    struct dj_diagram2d_node*       nodes;   // the program's
    uint32_t                        node_count;
    const struct dj_diagram2d_link* links;   // likewise
    uint32_t                        link_count;
    uint32_t*                       places;  // where in the row each is,
    uint32_t*                       order;   // and which is at each place
    double                          step;    // from one to the next
    struct dj_rect2d                box;     // what all of it is in
};

// 1.2    Laying it out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays a row of things out, with its arcs.
 *
 * @param[out]    _out         the row, which d_arcs2d_release frees.
 * @param[in,out] _nodes       the things, which outlive it; receives where each
 *                             is, and how large.
 * @param[in]     _node_count  how many.
 * @param[in]     _links       the lines, likewise; each one's things are there.
 * @param[in]     _link_count  how many.
 * @param[in]     _order       which thing is at each place, each of them once;
 *                             NULL for as they are given.
 * @param[in]     _look        what it looks like, for how large its names are.
 * @param[in]     _options     how it is drawn; NULL for the defaults.
 * @return true, or false without memory.
 */
bool
d_arcs2d_lay(
    struct dj_arcs2d*               _out,
    struct dj_diagram2d_node*       _nodes,
    uint32_t                        _node_count,
    const struct dj_diagram2d_link* _links,
    uint32_t                        _link_count,
    const uint32_t*                 _order,
    const struct dj_look2d*         _look,
    const struct dj_arcs2d_options* _options
);

// 1.2.2
/**
 * @brief Frees what a row holds; its things and its lines are the program's.
 *
 * @param[in,out] _row  the row.
 */
void
d_arcs2d_release(
    struct dj_arcs2d* _row
);


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

// 2.1    All of it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a row: its arcs, faint enough for one to be seen through
 *        another, and its things over them, each called what its row says.
 *
 * @param[in]     _row    the row.
 * @param[in]     _look   what it looks like.
 * @param[in,out] _scene  the scene.
 */
void
d_arcs2d_draw(
    const struct dj_arcs2d* _row,
    const struct dj_look2d* _look,
    struct dj_scene2d*      _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_ARCS2D_H
