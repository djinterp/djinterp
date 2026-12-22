/*******************************************************************************
* djinterp [container]                                           graph_options.h
*
* What a graph is made with.
*   The options of graph.h's graphs, in a header of their own: the kind, as
* dj_graph_flag values OR-ed together, each payload's size, the hooks that
* drop and copy payloads, and the context passed to them, with
* d_graph_options_init's defaults. graph.h includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/graph/graph_options.h"
*     struct dj_graph_options o;
*     d_graph_options_init(&o);
*     o.flags       = D_GRAPH_FLAG_UNDIRECTED;
*     o.vertex_size = sizeof(struct point);
*   then hand them to graph.h's d_graph_new.
*
* OPTIONS
* -------
*   dj_graph_options: the flags (D_GRAPH_FLAG_UNDIRECTED, _PARALLEL, _LOOPS
* and _ACYCLIC, within D_GRAPH_FLAG_MASK), each payload's size, the
* dj_graph_drop_fn and fn_copy hooks, and the context.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Kinds
         1.  dj_graph_flag
         2.  D_GRAPH_FLAG_MASK
    2.  Hooks
         1.  dj_graph_drop_fn
    3.  Options
         1.  dj_graph_options
2.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_graph_options_init
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_OPTIONS_H
#define DJINTERP_C_CONTAINER_GRAPH_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_flag
//   enum: the choices a graph is made with, OR-ed together in its options'
// flags. With none, the graph is directed and simple: no two edges join the
// same vertices in the same direction, and no edge joins a vertex to itself.
enum dj_graph_flag
{
    D_GRAPH_FLAG_DIRECTED   = 0x0u,  // the default: each edge has a direction
    D_GRAPH_FLAG_UNDIRECTED = 0x1u,  // edges join their endpoints both ways
    D_GRAPH_FLAG_PARALLEL   = 0x2u,  // two edges may join the same vertices
    D_GRAPH_FLAG_LOOPS      = 0x4u,  // an edge may join a vertex to itself
    D_GRAPH_FLAG_ACYCLIC    = 0x8u   // no edge may close a cycle: a directed
                                     // graph stays a DAG, an undirected one a
                                     // forest
};

// 1.1.2
// D_GRAPH_FLAG_MASK
//   constant: every flag dj_graph_flag defines; a graph is refused a flag
// outside it.
#define D_GRAPH_FLAG_MASK 0xFu

// 1.2    Hooks
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_drop_fn
//   type: releases what a payload owns as its vertex or edge leaves the graph:
// removed, cleared, overwritten or freed. The payload's own bytes are the
// graph's; the hook frees only what they point to.
typedef void (*dj_graph_drop_fn)(void* _payload,
                                 void* _context);

// 1.3    Options
//------------------------------------------------------------------------------
// 1.3.1
// dj_graph_options
//   struct: what a graph is made with. d_graph_options_init gives every field
// its default; a caller changes the ones it needs.
struct dj_graph_options
{
    unsigned int     flags;        // dj_graph_flag values, OR-ed together
    size_t           vertex_size;  // each vertex's payload, in bytes; 0: none
    size_t           edge_size;    // each edge's payload, in bytes; 0: none
    dj_graph_drop_fn vertex_drop;  // drops a vertex's payload; NULL: nothing
    dj_graph_drop_fn edge_drop;    // drops an edge's payload; NULL: nothing
    fn_copy          vertex_copy;  // copies a vertex's payload; NULL: its
                                   // bytes
    fn_copy          edge_copy;    // copies an edge's payload; NULL: its bytes
    void*            context;      // passed to every hook
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Initialization
//------------------------------------------------------------------------------
// 2.1.1
// d_graph_options_init
//   function: gives every field of a dj_graph_options its default: directed
// and simple, no payloads, no hooks, no context; a NULL argument is ignored.
/**
 * @brief Gives every field of a dj_graph_options its default: directed and
 *        simple, no payloads, no hooks, no context.
 *
 * @param[out] _options  the options to fill; NULL does nothing.
 */
void
d_graph_options_init(
    struct dj_graph_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_OPTIONS_H
