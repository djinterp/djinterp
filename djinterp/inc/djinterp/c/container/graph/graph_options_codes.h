/*******************************************************************************
* djinterp [container]                                     graph_options_codes.h
*
* The values of graph_options.h's dj_graph_flag, as #defines. Each value is
* defined and commented here and nowhere else: graph_options.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/graph/graph_options_codes.h"
*     if (value == D_GRAPH_FLAG_DIRECTED_V)
*         ...
*   or include graph_options.h, which includes this file.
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
* path:      /inc/djinterp/c/container/graph/graph_options_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_graph_flag
    -------------
    1.  D_GRAPH_FLAG_DIRECTED_V
    2.  D_GRAPH_FLAG_UNDIRECTED_V
    3.  D_GRAPH_FLAG_PARALLEL_V
    4.  D_GRAPH_FLAG_LOOPS_V
    5.  D_GRAPH_FLAG_ACYCLIC_V
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_OPTIONS_CODES_H
#define DJINTERP_C_CONTAINER_GRAPH_OPTIONS_CODES_H 1


//==============================================================================
// 1.  dj_graph_flag
//==============================================================================
// dj_graph_flag's values (graph_options.h, 1.1.1).

// 1.1
// D_GRAPH_FLAG_DIRECTED_V
//   value: the default: each edge has a direction.
#define D_GRAPH_FLAG_DIRECTED_V    0x0u

// 1.2
// D_GRAPH_FLAG_UNDIRECTED_V
//   value: edges join their endpoints both ways.
#define D_GRAPH_FLAG_UNDIRECTED_V  0x1u

// 1.3
// D_GRAPH_FLAG_PARALLEL_V
//   value: two edges may join the same vertices.
#define D_GRAPH_FLAG_PARALLEL_V    0x2u

// 1.4
// D_GRAPH_FLAG_LOOPS_V
//   value: an edge may join a vertex to itself.
#define D_GRAPH_FLAG_LOOPS_V       0x4u

// 1.5
// D_GRAPH_FLAG_ACYCLIC_V
//   value: no edge may close a cycle: a directed graph stays a DAG, an
// undirected one a forest.
#define D_GRAPH_FLAG_ACYCLIC_V     0x8u


#endif  // DJINTERP_C_CONTAINER_GRAPH_OPTIONS_CODES_H
