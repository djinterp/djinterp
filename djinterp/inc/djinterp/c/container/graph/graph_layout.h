/*******************************************************************************
* djinterp [container]                                            graph_layout.h
*
*   Where a graph's vertices go in a picture: a point for each, and for a link
* that has to pass other nodes the points it passes through.
*   A layout works on plain arrays, the nodes' sizes and the links between
* them, so that it serves a dj_graph (d_graph_layout_of), the C++ DGraph, and
* a program that keeps its graph in no container at all
* (d_graph_layout_new). It draws nothing and knows no units: sizes in give
* positions out.
*   Six kinds (graph_layout_options.h). A layered layout puts each node after
* every node that links to it: of a cycle one link runs back, and as few of them
* as may be, never one that is in no cycle; the layers are the ones that make
* the links shortest in total (network simplex), nodes are ordered within them
* so that few links cross, and each is then placed so that links run straight,
* long ones first (Brandes and Koepf's method, with the nodes' sizes and the
* points on their sides where the links attach). A tree is drawn as Reingold and
* Tilford's tidy trees are, or wound about its root. A circle is ordered so that
* few links cross. A spring layout puts nodes as far apart as the paths between
* them are long, by stochastic gradient descent, then parts any that touch. A
* grid is rows and columns.
*   Parts of a graph that no link joins are laid out one by one and packed in
* rows. The same input always gives the same layout.
*   The layout's corner is at (0, 0): every node's box, and every bend, lies
* between it and d_graph_layout_extent. y grows downward, as a page's does.
*
* HOW TO USE
* ----------
*     struct dj_graph_layout_node nodes[3] = { { 120.0, 60.0, 0u },
*                                              { 120.0, 60.0, 0u },
*                                              { 120.0, 90.0, 0u } };
*     struct dj_graph_layout_link links[2] = { { 0u, 1u, 0.0, 0.0 },
*                                              { 1u, 2u, 0.0, 0.0 } };
*     struct dj_graph_layout*     layout   = NULL;
*
*     if (d_container_ok(d_graph_layout_new(nodes, 3, links, 2,
*                                           NULL, &layout)))
*     {
*         struct dj_graph_layout_point at = d_graph_layout_position(layout, 1);
*         ...  // the middle of node 1's box
*     }
*     d_graph_layout_free(layout);
*
*   Over a dj_graph, a node's number is its vertex's index, and a link's its
* edge's:
*     d_graph_layout_of(graph, sizes, &options, &layout);
*     d_graph_layout_position(layout, vertex.index);
*   A program whose own numbers have gaps, as handles' indices do once
* something is removed, says so: D_GRAPH_LAYOUT_NODE_ABSENT among a node's
* flags, D_GRAPH_LAYOUT_NO_LINK for a link's first node.
*
* OPTIONS
* -------
*   dj_graph_layout_options (graph_layout_options.h); NULL takes the
* defaults.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_layout.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  What is laid out
         1.  dj_graph_layout_node_flag
         2.  dj_graph_layout_node
         3.  D_GRAPH_LAYOUT_NO_LINK
         4.  dj_graph_layout_link
    2.  What comes back
         1.  dj_graph_layout_point
         2.  dj_graph_layout
2.  MAKING A LAYOUT
    ---------------
    1.  From arrays
         1.  d_graph_layout_new
    2.  From a graph
         1.  d_graph_layout_of
    3.  Copies, and its end
         1.  d_graph_layout_new_copy
         2.  d_graph_layout_free
3.  READING A LAYOUT
    ----------------
    1.  Nodes
         1.  d_graph_layout_node_count
         2.  d_graph_layout_position
         3.  d_graph_layout_layer
         4.  d_graph_layout_layer_count
    2.  Links
         1.  d_graph_layout_link_count
         2.  d_graph_layout_route
         3.  d_graph_layout_crossings
    3.  The whole
         1.  d_graph_layout_extent
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_LAYOUT_H
#define DJINTERP_C_CONTAINER_GRAPH_LAYOUT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"          // framework root
#include "../container_codes.h"      // dj_container_status_t
#include "./graph.h"                 // dj_graph
#include "./graph_layout_options.h"  // dj_graph_layout_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    What is laid out
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_layout_node_flag
//   enum: what a node asks for, OR-ed together in its flags.
enum dj_graph_layout_node_flag
{
    D_GRAPH_LAYOUT_NODE_PLAIN  = 0x0u,
    D_GRAPH_LAYOUT_NODE_FIRST  = 0x1u,  // the first layer, where no link leads
                                        // to it; a tree's root
    D_GRAPH_LAYOUT_NODE_LAST   = 0x2u,  // the last layer, where no link leaves
                                        // it
    D_GRAPH_LAYOUT_NODE_ABSENT = 0x4u   // no node has this number: it is given
                                        // no room, and no link may name it
};

// 1.1.2
// dj_graph_layout_node
//   struct: a node as a layout sees it: its box, and what it asks for. A
// size that is negative or not a number counts as 0.
struct dj_graph_layout_node
{
    double       width;
    double       height;
    unsigned int flags;   // dj_graph_layout_node_flag values
};

// 1.1.3
// D_GRAPH_LAYOUT_NO_LINK
//   constant: as a link's first node, no link has this number.
#define D_GRAPH_LAYOUT_NO_LINK ((uint32_t)-1)

// 1.1.4
// dj_graph_layout_link
//   struct: a link between two nodes, by their numbers, and how far from the
// middle of each node's side it attaches, down for a layout that runs to the
// right or the left, rightward for one that runs down or up. A link from a
// node to itself is allowed, and moves nothing.
struct dj_graph_layout_link
{
    uint32_t from;
    uint32_t to;
    double   from_at;
    double   to_at;
};

// 1.2    What comes back
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_layout_point
//   struct: a place in a layout.
struct dj_graph_layout_point
{
    double x;
    double y;
};

// 1.2.2
// dj_graph_layout
//   struct: a graph laid out. Its fields are its sources' alone
// (graph_layout.c).
// forward declarations
struct dj_graph_layout;


//==============================================================================
// 2.  MAKING A LAYOUT
//==============================================================================

// 2.1    From arrays
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Lays out nodes and the links between them.
 *
 * @param[in]  _nodes       the nodes; may be NULL only where _node_count is
 *                          0.
 * @param[in]  _node_count  how many; below UINT32_MAX / 4.
 * @param[in]  _links       the links; may be NULL only where _link_count is
 *                          0.
 * @param[in]  _link_count  how many; below UINT32_MAX / 4.
 * @param[in]  _options     how; NULL for the defaults.
 * @param[out] _out         receives the layout; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the layout, which
 *         d_graph_layout_free releases; NULL_ARGUMENT for a pointer that must
 *         not be NULL; INVALID_ARGUMENT for a kind, a direction or a flag the
 *         options do not define, a gap, a grid or an aspect that is negative
 *         or not finite, or an align outside [0, 1]; INDEX_RANGE for a link
 *         that names a node past _node_count, or one that is absent;
 *         OVERFLOW for too many nodes or links; NO_MEMORY if the work cannot
 *         be allocated. On a failure, *_out is NULL.
 */
dj_container_status_t
d_graph_layout_new(
    const struct dj_graph_layout_node*    _nodes,
    size_t                                _node_count,
    const struct dj_graph_layout_link*    _links,
    size_t                                _link_count,
    const struct dj_graph_layout_options* _options,
    struct dj_graph_layout**              _out
);

// 2.2    From a graph
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Lays out a graph's vertices and edges.
 *
 * @note An undirected graph is laid out as D_GRAPH_LAYOUT_FLAG_UNDIRECTED
 *       says, whatever the options' flags.
 *
 * @param[in]  _graph    the graph.
 * @param[in]  _nodes    each vertex's size and flags, by its handle's index:
 *                       room for d_graph_vertex_bound, of which those of no
 *                       vertex are not read. NULL makes each a point.
 * @param[in]  _options  how; NULL for the defaults.
 * @param[out] _out      receives the layout, whose nodes are numbered by
 *                       their vertices' indices and whose links by their
 *                       edges'; must not be NULL.
 * @return as d_graph_layout_new; NULL_ARGUMENT also if _graph is NULL.
 */
dj_container_status_t
d_graph_layout_of(
    const struct dj_graph*                _graph,
    const struct dj_graph_layout_node*    _nodes,
    const struct dj_graph_layout_options* _options,
    struct dj_graph_layout**              _out
);

// 2.3    Copies, and its end
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Copies a layout.
 *
 * @param[in]  _layout  the layout; NULL gives NULL.
 * @param[out] _out     receives the copy, which d_graph_layout_free releases;
 *                      must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _out is NULL; NO_MEMORY if
 *         the copy cannot be allocated, with *_out NULL.
 */
dj_container_status_t
d_graph_layout_new_copy(
    const struct dj_graph_layout* _layout,
    struct dj_graph_layout**      _out
);

// 2.3.2
/**
 * @brief Frees a layout.
 *
 * @param[in] _layout  the layout; NULL does nothing.
 * @post _layout is invalid, and every route read from it.
 */
void
d_graph_layout_free(
    struct dj_graph_layout* _layout
);


//==============================================================================
// 3.  READING A LAYOUT
//==============================================================================

// 3.1    Nodes
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief How many nodes a layout has numbers for.
 *
 * @param[in] _layout  the layout.
 * @return the nodes it was made of, or the graph's vertex bound; 0 for NULL.
 */
size_t
d_graph_layout_node_count(
    const struct dj_graph_layout* _layout
);

// 3.1.2
/**
 * @brief Where a node goes: the middle of its box.
 *
 * @param[in] _layout  the layout.
 * @param[in] _node    the node's number.
 * @return the place; (0, 0) for NULL, a number the layout does not have, or
 *         one no node had.
 */
struct dj_graph_layout_point
d_graph_layout_position(
    const struct dj_graph_layout* _layout,
    size_t                        _node
);

// 3.1.3
/**
 * @brief The layer a node is in, from 0: a layered layout's layer, a tree's
 *        or a radial tree's depth, a grid's row; 0 in the other kinds.
 *
 * @param[in] _layout  the layout.
 * @param[in] _node    the node's number.
 * @return the layer; 0 for NULL or a number the layout does not have.
 */
uint32_t
d_graph_layout_layer(
    const struct dj_graph_layout* _layout,
    size_t                        _node
);

// 3.1.4
/**
 * @brief How many layers a layout has: one more than the greatest
 *        d_graph_layout_layer gives.
 *
 * @param[in] _layout  the layout.
 * @return the count; 0 for NULL, or a layout of no nodes.
 */
uint32_t
d_graph_layout_layer_count(
    const struct dj_graph_layout* _layout
);

// 3.2    Links
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief How many links a layout has numbers for.
 *
 * @param[in] _layout  the layout.
 * @return the links it was made of, or the graph's edge bound; 0 for NULL.
 */
size_t
d_graph_layout_link_count(
    const struct dj_graph_layout* _layout
);

// 3.2.2
/**
 * @brief The points a link bends at, in order from its first node to its
 *        second, its two ends left out.
 *
 * @note Only a layered layout bends links, and only those that pass a layer:
 *       two points a layer, where the link enters its depth and where it
 *       leaves it, level with each other, or one where the layer has no
 *       depth. A link with none is drawn from end to end.
 *
 * @param[in]  _layout  the layout.
 * @param[in]  _link    the link's number.
 * @param[out] _count   receives how many points; must not be NULL.
 * @return the points, valid until the layout is freed; NULL, with *_count 0,
 *         where there are none.
 */
const struct dj_graph_layout_point*
d_graph_layout_route(
    const struct dj_graph_layout* _layout,
    size_t                        _link,
    size_t*                       _count
);

// 3.2.3
/**
 * @brief How many times links cross in a layered layout or on a circle.
 *
 * @param[in] _layout  the layout.
 * @return the crossings its order left; 0 for NULL, and for the kinds that do
 *         not count them.
 */
size_t
d_graph_layout_crossings(
    const struct dj_graph_layout* _layout
);

// 3.3    The whole
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief How far a layout reaches: the corner across from (0, 0).
 *
 * @param[in] _layout  the layout.
 * @return the width and the height, as a point; (0, 0) for NULL.
 */
struct dj_graph_layout_point
d_graph_layout_extent(
    const struct dj_graph_layout* _layout
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_LAYOUT_H
