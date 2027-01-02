/*******************************************************************************
* djinterp [container]                                         graph_options.hpp
*
* What a DGraph is made with, and the choices its type fixes.
*   The options of graph.hpp's graphs, in a header of their own: DGraphFlag,
* the kinds a graph is made with; DGraphDefaultOptions, the options of a
* DGraph that names none and the base to derive others from; DGraphKind, which
* fixes the kind in the type; and the types the options name by default,
* DGraphNoData and the adjacency indices. graph.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/graph/graph_options.hpp"
*     struct DSmallOptions : djinterp::DGraphDefaultOptions
*     {
*         typedef re_std::uint16_t index_type;
*     };
*   then name it as a DGraph's fourth parameter.
*
* OPTIONS
* -------
*   DGraphDefaultOptions: fixes_kind and kind, property_type, index_type,
* lock_policy, adjacency_index (DGraphNoIndex or DGraphSortedIndex), and the
* bounds; DGraphKind sets the first two.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KINDS AND OPTIONS
    -----------------
    1.  Kinds
         1.  DGraphFlag
    2.  No value
         1.  DGraphNoData
    3.  Adjacency indices
         1.  DGraphNoIndex
         2.  DGraphSortedIndex
    4.  Options
         1.  DGraphDefaultOptions
         2.  DGraphKind
*/

#ifndef DJINTERP_CONTAINER_GRAPH_OPTIONS_HPP
#define DJINTERP_CONTAINER_GRAPH_OPTIONS_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../djinterp.hpp"                                // framework root
#include "../../sync/lock_policy.hpp"                        // DNullLockPolicy
#include "../../../c/container/graph/graph_options_codes.h"  // D_GRAPH_FLAG_*_V
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP


//==============================================================================
// 1.  KINDS AND OPTIONS
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// DGraphFlag
//   struct: the choices a graph is made with, OR-ed together. With none, the
// graph is directed and simple: no two edges join the same vertices the same
// way, and no edge joins a vertex to itself. Values: C's,
// graph_options_codes.h, 1.
struct DGraphFlag
{
    enum value
    {
        directed   = D_GRAPH_FLAG_DIRECTED_V,
        undirected = D_GRAPH_FLAG_UNDIRECTED_V,
        parallel   = D_GRAPH_FLAG_PARALLEL_V,
        loops      = D_GRAPH_FLAG_LOOPS_V,
        acyclic    = D_GRAPH_FLAG_ACYCLIC_V,

        // every flag
        mask       = ( D_GRAPH_FLAG_UNDIRECTED_V |
                       D_GRAPH_FLAG_PARALLEL_V   |
                       D_GRAPH_FLAG_LOOPS_V      |
                       D_GRAPH_FLAG_ACYCLIC_V )
    };
};

// 1.2    No value
//------------------------------------------------------------------------------
// 1.2.1
// DGraphNoData
//   struct: the value of a vertex or an edge that carries none, the default
// of both: a graph keeps no storage for it.
struct DGraphNoData
{};

// 1.3    Adjacency indices
//------------------------------------------------------------------------------
// 1.3.1
// DGraphNoIndex
//   struct: the adjacency index of a graph that keeps none, the default:
// find_edge, has_edge and count_edges walk the shorter of the two vertices'
// edge lists.
struct DGraphNoIndex
{};

// 1.3.2
// DGraphSortedIndex
//   struct: the adjacency index that keeps, for each vertex, its neighbours
// sorted, each with the edge that joins them: find_edge, has_edge and
// count_edges, and the check a simple graph makes of each new edge, search
// it in time logarithmic in the vertex's degree. It costs two indices for
// each edge (four undirected), and an edge's addition time linear in its
// source's degree.
struct DGraphSortedIndex
{};

// 1.4    Options
//------------------------------------------------------------------------------
// 1.4.1
// DGraphDefaultOptions
//   struct: the options of a DGraph that names none, and the base to derive
// others from, hiding the members that change. Each member is read only as a
// value, so a derived struct needs no definitions of its own.
struct DGraphDefaultOptions
{
    // whether the type fixes the kind of every graph of it, and that kind:
    // DGraphFlag values, OR-ed
    static const bool         fixes_kind = false;
    static const unsigned int kind       = 0u;

    // property_type
    //   type: the value the graph itself carries.
    typedef DGraphNoData property_type;

    // index_type
    //   type: the unsigned integer of the slots' indices and generations.
    typedef re_std::uint32_t index_type;

    // lock_policy
    //   type: what each call locks.
    typedef DNullLockPolicy lock_policy;

    // adjacency_index
    //   type: the index of each vertex's neighbours.
    typedef DGraphNoIndex adjacency_index;

    // the most vertices, the most edges joining two vertices the same way,
    // and the longest path, in edges: 0 for no bound
    static const std::size_t max_vertices = 0u;
    static const std::size_t max_parallel = 0u;
    static const std::size_t max_depth    = 0u;
};

// 1.4.2
// DGraphKind
//   struct: Base's options, with the kind fixed to Flags: every graph of the
// type is of that kind, normalized as DGraph::normalize_flags normalizes.
template<unsigned int Flags,
         typename     Base = DGraphDefaultOptions>
struct DGraphKind
    : public Base
{
    static const bool         fixes_kind = true;
    static const unsigned int kind       = Flags;
};

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_OPTIONS_HPP
