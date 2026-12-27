/*******************************************************************************
* djinterp [render]                                             nodes2d_fields.h
*
* What is in the rows of a node (nodes2d_draw.h): a name, a number with its bar,
* a truth with its box, a colour, a choice, words.
*
* HOW TO USE
* ----------
*     d_nodes2d_internal_row(&nodes, node, at, &look, &scene);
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
* path:      /src/djinterp/modules/render/c/nodes2d_fields.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  What they show
         1.  d_nodes2d_internal_row
*/

#ifndef DJINTERP_C_RENDER_NODES2D_FIELDS_H
#define DJINTERP_C_RENDER_NODES2D_FIELDS_H 1

// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/nodes2d.h"  // dj_nodes2d
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_draw.h"  // dj_nodes2d_look
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ROWS
//==============================================================================

// 1.1    What they show
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a row of a node by what it shows.
 *
 * @param[in]     _nodes  the nodes.
 * @param[in]     _node   the node.
 * @param[in]     _at     which row.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_internal_row(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_node* _node,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_NODES2D_FIELDS_H
