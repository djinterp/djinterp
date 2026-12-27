/*******************************************************************************
* djinterp [render]                                               nodes2d_tidy.h
*
* Places for the nodes that nobody has placed (nodes2d.h), in one of two ways.
* In columns they stand as a person lays a graph out: from what feeds to what is
* fed, each node level with the link a reader follows into it. That is for a
* dozen nodes someone will move.
*   By one of a graph's layouts (graph_layout.h) links are kept from crossing,
* and long ones have room to pass; that is for graphs no one will.
*   Nodes that were placed are laid out with the rest, and then put back where
* they were.
*
* HOW TO USE
* ----------
*     d_nodes2d_measure(&nodes);
*
*     if (d_nodes2d_tidy(&nodes))
*     {
*         ... nodes.nodes[at].at ...
*     }
*
* OPTIONS
* -------
*   column_gap, node_gap, grid and afresh of the nodes' own options
* (nodes2d_options.h), and dj_graph_layout_options.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/nodes2d_tidy.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PLACES
    ------
    1.  In columns
         1.  d_nodes2d_tidy
    2.  By a graph's layouts
         1.  d_nodes2d_arrange
*/

#ifndef DJINTERP_C_RENDER_NODES2D_TIDY_H
#define DJINTERP_C_RENDER_NODES2D_TIDY_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/container/graph/graph_layout_options.h"  // dj_graph_layout_options
#include "../../../c/djinterp.h"  // framework root
#include "./nodes2d.h"  // dj_nodes2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PLACES
//==============================================================================

// 1.1    In columns
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Places the nodes that nobody has placed in columns, from what feeds to
 *        what is fed.
 *
 * @param[in,out] _nodes  the nodes, measured.
 * @return true, or false without memory, the nodes where they were.
 */
bool
d_nodes2d_tidy(
    struct dj_nodes2d* _nodes
);

// 1.2    By a graph's layouts
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Places the nodes that nobody has placed by one of a graph's layouts,
 *        each link leaving and arriving where its sockets are.
 *
 * @param[in,out] _nodes    the nodes, measured.
 * @param[in]     _options  which layout, and how; NULL for its defaults, layers
 *                          from left to right.
 * @return true, or false without memory, the nodes where they were.
 */
bool
d_nodes2d_arrange(
    struct dj_nodes2d*                    _nodes,
    const struct dj_graph_layout_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_NODES2D_TIDY_H
