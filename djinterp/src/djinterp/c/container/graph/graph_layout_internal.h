/*******************************************************************************
* djinterp [container]                                   graph_layout_internal.h
*
*   The layouts' insides, for their own sources alone: graph_layout.c, which
* takes the input apart and puts the answer together, and
* graph_layout_layered.c, graph_layout_tree.c and graph_layout_spring.c, which
* lay out one part each time they are called. Nothing installs it, and nothing
* outside this folder includes it.
*   A part is a piece of the graph that links hold together. Its nodes are
* numbered from 0, its loops are left out, and it is seen along and across the
* way its links run, whichever way that is on the page: a node's depth is its
* size along, its breadth its size across. A layout writes where each node's
* middle goes, anywhere on the plane, and graph_layout.c moves the whole.
*   All of a layout's work is allocated from one arena, so that no failure has
* anything to give back one array at a time.
*
* HOW TO USE
* ----------
*   Include it from a layout's source, after the public header.
* d_graph_internal_layout_ends_make lists each node's links, and
* d_graph_internal_layout_sort puts things in the order of their keys and
* counts how many pairs it had to turn round, which is how crossings are
* counted.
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
* path:      /src/djinterp/c/container/graph/graph_layout_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Constants
         1.  D_INTERNAL_GRAPH_LAYOUT_NIL
    2.  A part
         1.  dj_graph_layout_part
         2.  dj_graph_layout_ends
2.  OPERATIONS
    ----------
    1.  Memory
         1.  D_INTERNAL_GRAPH_LAYOUT_ARRAY
    2.  Shared work
         1.  d_graph_internal_layout_ends_make
         2.  d_graph_internal_layout_sort
    3.  The layouts
         1.  d_graph_internal_layout_layered
         2.  d_graph_internal_layout_tree
         3.  d_graph_internal_layout_radial
         4.  d_graph_internal_layout_circle
         5.  d_graph_internal_layout_spring
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_LAYOUT_INTERNAL_H
#define DJINTERP_C_CONTAINER_GRAPH_LAYOUT_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // types
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_INTERNAL_GRAPH_LAYOUT_NIL
//   constant: no node, no link, no layer.
#define D_INTERNAL_GRAPH_LAYOUT_NIL ((uint32_t)-1)

// 1.2    A part
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_layout_part
//   struct: one part of a graph, and what its layout answers. The arrays are
// graph_layout.c's; the layouts write the answers and nothing else.
struct dj_graph_layout_part
{
    struct dj_arena*                      arena;       // for the layout's work
    const struct dj_graph_layout_options* options;
    uint32_t                              node_count;  // at least 1
    uint32_t                              link_count;
    const double*                         depth;       // each node's size along
    const double*                         breadth;     // and across
    const unsigned int*                   flags;       // what each asks for
    const uint32_t*                       from;        // each link's ends
    const uint32_t*                       to;
    const double*                         from_at;     // where it attaches,
    const double*                         to_at;       // across from the middle

    // the answers
    double*                       along;       // each node's middle
    double*                       across;
    uint32_t*                     layer;       // each node's layer, 0 at first
    size_t                        crossings;
    uint32_t*                     bend_first;  // each link's first bend, and
                                               // one past the last link's; NULL
                                               // where no link bends
    struct dj_graph_layout_point* bends;       // x along, y across
};

// 1.2.2
// dj_graph_layout_ends
//   struct: the links at each node, listed node by node: node v's are
// link[first[v]] up to link[first[v + 1]], in the links' order.
struct dj_graph_layout_ends
{
    uint32_t* first;
    uint32_t* link;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Memory
//------------------------------------------------------------------------------
// 2.1.1
// D_INTERNAL_GRAPH_LAYOUT_ARRAY
//   macro: `_count` elements of `_type`, zeroed, from an arena; NULL without
// memory. A macro because the type is an argument: a function would give back
// void* for each caller to cast, and take a size that could disagree with it.
#define D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena, _type, _count)                  \
    ((_type*)d_arena_allocate_zeroed_array((_arena),                          \
                                           (dj_mem_size)(_count),             \
                                           sizeof(_type),                     \
                                           0u))

// 2.2    Shared work
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Lists each node's links by one of their ends.
 *
 * @param[in]  _arena       where the lists go.
 * @param[in]  _node_count  the nodes.
 * @param[in]  _ends        the end to list by, for each link.
 * @param[in]  _link_count  the links.
 * @param[out] _out         receives the lists.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_ends_make(
    struct dj_arena*             _arena,
    uint32_t                     _node_count,
    const uint32_t*              _ends,
    uint32_t                     _link_count,
    struct dj_graph_layout_ends* _out
);

// 2.2.2
/**
 * @brief Puts items in the order of their keys, those of equal keys in the
 *        order they were in.
 *
 * @param[in,out] _items  the items, each an index into the keys.
 * @param[in]     _keys   the keys, none of them NaN.
 * @param[in]     _count  the items.
 * @param[in]     _spare  room for as many again.
 * @return how many pairs stood the wrong way round: a before b, a's key the
 *         greater.
 */
size_t
d_graph_internal_layout_sort(
    uint32_t*     _items,
    const double* _keys,
    uint32_t      _count,
    uint32_t*     _spare
);

// 2.3    The layouts
//------------------------------------------------------------------------------
//   Each lays out a part whose answers are zeroed, and returns false only
// without memory.

// 2.3.1
/**
 * @brief Lays a part out in layers (graph_layout_layered.c).
 *
 * @param[in,out] _part  the part.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_layered(
    struct dj_graph_layout_part* _part
);

// 2.3.2
/**
 * @brief Lays a part out as a tidy tree (graph_layout_tree.c).
 *
 * @param[in,out] _part  the part.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_tree(
    struct dj_graph_layout_part* _part
);

// 2.3.3
/**
 * @brief Lays a part out as a tree wound about its root
 *        (graph_layout_tree.c).
 *
 * @param[in,out] _part  the part.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_radial(
    struct dj_graph_layout_part* _part
);

// 2.3.4
/**
 * @brief Lays a part out on a circle (graph_layout_spring.c).
 *
 * @param[in,out] _part  the part.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_circle(
    struct dj_graph_layout_part* _part
);

// 2.3.5
/**
 * @brief Lays a part out with its nodes as far apart as their paths are long
 *        (graph_layout_spring.c).
 *
 * @param[in,out] _part  the part.
 * @return true, or false without memory.
 */
bool
d_graph_internal_layout_spring(
    struct dj_graph_layout_part* _part
);


#endif  // DJINTERP_C_CONTAINER_GRAPH_LAYOUT_INTERNAL_H
