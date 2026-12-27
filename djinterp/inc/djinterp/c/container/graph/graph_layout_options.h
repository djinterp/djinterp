/*******************************************************************************
* djinterp [container]                                    graph_layout_options.h
*
* How a graph is laid out.
*   The options of graph_layout.h's layouts, in a header of their own: which
* layout, which way it runs, the gaps it keeps, and how long it may search for
* a better one, with d_graph_layout_options_init's defaults. graph_layout.h
* includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/graph/graph_layout_options.h"
*     struct dj_graph_layout_options o;
*     d_graph_layout_options_init(&o);
*     o.kind      = D_GRAPH_LAYOUT_TREE;
*     o.direction = D_GRAPH_LAYOUT_DOWN;
*   then hand them to graph_layout.h's d_graph_layout_new or
* d_graph_layout_of.
*
* OPTIONS
* -------
*   dj_graph_layout_options: the kind (dj_graph_layout_kind), the direction
* (dj_graph_layout_direction), the flags (dj_graph_layout_flag), the gaps
* between nodes, layers, links and parts, where a node stands in its layer,
* the grid its corner is put on, the shape wanted of the whole, and the
* searches' lengths and seed.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_layout_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Kinds
         1.  dj_graph_layout_kind
         2.  D_GRAPH_LAYOUT_KIND_COUNT
         3.  dj_graph_layout_direction
         4.  D_GRAPH_LAYOUT_DIRECTION_COUNT
         5.  dj_graph_layout_flag
         6.  D_GRAPH_LAYOUT_FLAG_MASK
    2.  Options
         1.  dj_graph_layout_options
2.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_graph_layout_options_init
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_LAYOUT_OPTIONS_H
#define DJINTERP_C_CONTAINER_GRAPH_LAYOUT_OPTIONS_H 1

// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_layout_kind
//   enum: what decides where a node goes.
enum dj_graph_layout_kind
{
    D_GRAPH_LAYOUT_LAYERED = 0,  // layers every link runs forward through,
                                 // ordered so that few links cross: a flow, a
                                 // build, a node editor
    D_GRAPH_LAYOUT_TREE    = 1,  // each parent over the middle of its
                                 // children, the subtrees side by side
    D_GRAPH_LAYOUT_RADIAL  = 2,  // the same tree wound about its root
    D_GRAPH_LAYOUT_CIRCLE  = 3,  // every node on one circle, ordered so that
                                 // few links cross
    D_GRAPH_LAYOUT_SPRING  = 4,  // every pair of nodes as far apart as the
                                 // path between them is long: a network
    D_GRAPH_LAYOUT_GRID    = 5   // rows, in the order the nodes came
};

// 1.1.2
// D_GRAPH_LAYOUT_KIND_COUNT
//   constant: how many kinds there are; a kind is refused from here up.
#define D_GRAPH_LAYOUT_KIND_COUNT 6

// 1.1.3
// dj_graph_layout_direction
//   enum: the way a layered layout's or a tree's links run. The other kinds
// have none.
enum dj_graph_layout_direction
{
    D_GRAPH_LAYOUT_RIGHT = 0,
    D_GRAPH_LAYOUT_DOWN  = 1,
    D_GRAPH_LAYOUT_LEFT  = 2,
    D_GRAPH_LAYOUT_UP    = 3
};

// 1.1.4
// D_GRAPH_LAYOUT_DIRECTION_COUNT
//   constant: how many directions there are.
#define D_GRAPH_LAYOUT_DIRECTION_COUNT 4

// 1.1.5
// dj_graph_layout_flag
//   enum: choices OR-ed together in the options' flags.
enum dj_graph_layout_flag
{
    D_GRAPH_LAYOUT_FLAG_NONE       = 0x0u,
    // links have no direction: a tree is hung from the middle of its longest
    // path, where no node asks to be first; layers still read a link as
    // running from its first node to its second
    D_GRAPH_LAYOUT_FLAG_UNDIRECTED = 0x1u
};

// 1.1.6
// D_GRAPH_LAYOUT_FLAG_MASK
//   constant: every flag dj_graph_layout_flag defines.
#define D_GRAPH_LAYOUT_FLAG_MASK 0x1u

// 1.2    Options
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_layout_options
//   struct: how a graph is laid out. d_graph_layout_options_init gives every
// field its default; a caller changes the ones it needs. Lengths are in the
// caller's own unit, the one its nodes' sizes are in.
struct dj_graph_layout_options
{
    enum dj_graph_layout_kind      kind;
    enum dj_graph_layout_direction direction;
    unsigned int                   flags;       // dj_graph_layout_flag values
    double                         gap;         // between neighbours: 24
    double                         layer_gap;   // between a layer and the
                                                // next, a parent and its
                                                // children, or the ends of a
                                                // spring's link: 64
    double                         link_gap;    // between a long link and what
                                                // it runs past: 12
    double                         part_gap;    // between parts no link
                                                // joins: 48
    double                         align;       // where a node stands in the
                                                // depth of its layer: 0 at its
                                                // near side, 1 at its far
                                                // side; 0.5, its middle
    double                         grid;        // each node's corner is put on
                                                // a multiple of this; 0 leaves
                                                // it where it fell
    double                         aspect;      // the width over the height
                                                // wanted where parts are
                                                // packed, and of a grid: 1.6
    uint32_t                       sweeps;      // the most passes that order
                                                // layers or a circle: 24
    uint32_t                       rounds;      // a spring layout's rounds: 40
    uint64_t                       seed;        // a spring layout's own order
                                                // of work; the same seed gives
                                                // the same layout
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Initialization
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Gives every field of a dj_graph_layout_options its default: layers
 *        running to the right, and the gaps and lengths named at its fields.
 *
 * @param[out] _options  the options to fill; NULL does nothing.
 */
void
d_graph_layout_options_init(
    struct dj_graph_layout_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_LAYOUT_OPTIONS_H
