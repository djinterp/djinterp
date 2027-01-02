/*******************************************************************************
* djinterp [container]                                      graph_layout_codes.h
*
* The values of graph_layout.h's dj_graph_layout_node_flag, as #defines. Each
* value is defined and commented here and nowhere else: graph_layout.h's enum
* takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/graph/graph_layout_codes.h"
*     if (value == D_GRAPH_LAYOUT_NODE_PLAIN_V)
*         ...
*   or include graph_layout.h, which includes this file.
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
* path:      /inc/djinterp/c/container/graph/graph_layout_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_graph_layout_node_flag
    -------------------------
    1.  D_GRAPH_LAYOUT_NODE_PLAIN_V
    2.  D_GRAPH_LAYOUT_NODE_FIRST_V
    3.  D_GRAPH_LAYOUT_NODE_LAST_V
    4.  D_GRAPH_LAYOUT_NODE_ABSENT_V
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_LAYOUT_CODES_H
#define DJINTERP_C_CONTAINER_GRAPH_LAYOUT_CODES_H 1


//==============================================================================
// 1.  dj_graph_layout_node_flag
//==============================================================================
// dj_graph_layout_node_flag's values (graph_layout.h, 1.1.1).

// 1.1
// D_GRAPH_LAYOUT_NODE_PLAIN_V
//   value: no wish: the layout places the node by its links alone.
#define D_GRAPH_LAYOUT_NODE_PLAIN_V   0x0u

// 1.2
// D_GRAPH_LAYOUT_NODE_FIRST_V
//   value: the first layer, where no link leads to it; a tree's root.
#define D_GRAPH_LAYOUT_NODE_FIRST_V   0x1u

// 1.3
// D_GRAPH_LAYOUT_NODE_LAST_V
//   value: the last layer, where no link leaves it.
#define D_GRAPH_LAYOUT_NODE_LAST_V    0x2u

// 1.4
// D_GRAPH_LAYOUT_NODE_ABSENT_V
//   value: no node has this number: it is given no room, and no link may name
// it.
#define D_GRAPH_LAYOUT_NODE_ABSENT_V  0x4u


#endif  // DJINTERP_C_CONTAINER_GRAPH_LAYOUT_CODES_H
