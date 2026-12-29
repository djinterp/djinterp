/*******************************************************************************
* djinterp [container]                                    graph_layout_layered.h
*
*   The layered layout's steps, for its four sources alone: graph_layout_turn.c,
* which turns round a link of each circle; graph_layout_rank.c, which gives
* layers; graph_layout_order.c, which orders the nodes in them; and
* graph_layout_layered.c, which places them and calls the rest. Nothing
* installs it.
*   A link longer than one layer is taken as a chain of steps from each layer
* to the next, with a node of no size standing in for it in every layer it
* passes. So every step joins two layers side by side, and a layer holds
* everything that has to have room in it.
*
* HOW TO USE
* ----------
*   Include it from one of the four sources. A dj_graph_layout_flow is filled
* step by step, in the order its operations are declared.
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
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_layered.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The flow
         1.  dj_graph_layout_flow
2.  THE STEPS
    ---------
    1.  Layers
         1.  d_graph_internal_layout_turn
         2.  d_graph_internal_layout_rank
    2.  Order
         1.  d_graph_internal_layout_order
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_LAYOUT_LAYERED_H
#define DJINTERP_C_CONTAINER_GRAPH_LAYOUT_LAYERED_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "./graph_layout_internal.h"                 // dj_graph_layout_part
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The flow
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_layout_flow
//   struct: a part as a flow: its links all running forward, the layers, and
// the steps between each layer and the next. The nodes past the part's own
// stand in for links that pass a layer.
struct dj_graph_layout_flow
{
    struct dj_graph_layout_part* part;

    // the links, those that closed a cycle turned round
    bool*     turned;
    uint32_t* tail;
    uint32_t* head;
    double*   tail_at;
    double*   head_at;

    // the steps, a link's in a run from its tail to its head
    uint32_t  layer_count;
    uint32_t  node_count;  // the part's nodes and the stand-ins
    uint32_t  step_count;
    uint32_t* layer;       // each node's layer
    double*   breadth;     // 0 for a stand-in
    uint32_t* step_first;  // each link's first step, and one past the last's
    uint32_t* step_tail;
    uint32_t* step_head;
    double*   step_tail_at;
    double*   step_head_at;

    // the order: layer l's nodes are order[layer_first[l]] up to
    // order[layer_first[l + 1]]
    uint32_t*                   layer_first;
    uint32_t*                   order;
    uint32_t*                   place;     // each node's place in its layer
    double*                     tail_key;  // where each step ends among its
    double*                     head_key;  // layer's places, by its place and
                                           // where it attaches
    struct dj_graph_layout_ends out;       // each node's steps as their tail,
    struct dj_graph_layout_ends in;        // and as their head, each in the
                                           // order of the other end
};


//==============================================================================
// 2.  THE STEPS
//==============================================================================

// 2.1    Layers
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Turns round a link of every circle, and as few of them as may be, so
 *        that the rest follow a direction (graph_layout_turn.c).
 *
 * @param[in,out] _flow  the flow, room for its links made.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_turn(
    struct dj_graph_layout_flow* _flow
);

// 2.1.2
/**
 * @brief Gives each of the part's nodes its layer, in the part's own answer,
 *        and counts the layers (graph_layout_rank.c).
 *
 * @param[in,out] _flow  the flow, its links turned.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_rank(
    struct dj_graph_layout_flow* _flow
);

// 2.2    Order
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Orders the nodes of each layer so that few steps cross, and lists
 *        each node's steps in the order of their other ends
 *        (graph_layout_order.c).
 *
 * @param[in,out] _flow  the flow, its steps made.
 * @return true, with the crossings left in the part's answer; false without
 *         memory.
 */
bool
d_graph_internal_layout_order(
    struct dj_graph_layout_flow* _flow
);


#endif  // DJINTERP_C_CONTAINER_GRAPH_LAYOUT_LAYERED_H
