/*******************************************************************************
* djinterp [container]                                           graph_tests.hpp
*
* The C++ graph's suite, in DTest's C face (modules/test/c/test_suite.h), so
* that it runs at every level from strict C++98: graph.hpp's handles, kinds,
* vertices, edges, walks, value lifetimes, exception safety and allocators,
* and the searches, algorithms and paths of graph_traverse.hpp,
* graph_algo.hpp and graph_path.hpp over the same small graph the C suite
* builds (tests/djinterp/c/container/graph/graph_tests.h), whose results they
* must match; what a graph's Options make it; and graph_layout.hpp's face over
* the C layouts.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/cpp/container/graph/graph_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The graph (graph_tests_graph.cpp)
    2.  Searches, algorithms and paths (graph_tests_search.cpp)
    3.  The options (graph_tests_options.cpp)
    4.  Layouts (graph_tests_layout.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_graph_spec
*/

#ifndef DJINTERP_TESTS_CPP_CONTAINER_GRAPH_TESTS_HPP
#define DJINTERP_TESTS_CPP_CONTAINER_GRAPH_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The graph (graph_tests_graph.cpp)
//------------------------------------------------------------------------------
bool
tests_graph_handles();

bool
tests_graph_hash();

bool
tests_graph_kinds();

bool
tests_graph_vertices();

bool
tests_graph_edges();

bool
tests_graph_reconnect();

bool
tests_graph_walks();

bool
tests_graph_lifetime();

bool
tests_graph_moves();

bool
tests_graph_safety();

bool
tests_graph_allocator();

bool
tests_graph_bare();

bool
tests_graph_emplace();

// 1.2    Searches, algorithms and paths (graph_tests_search.cpp)
//------------------------------------------------------------------------------
bool
tests_graph_bfs();

bool
tests_graph_dfs();

bool
tests_graph_reach();

bool
tests_graph_order();

bool
tests_graph_cycles();

bool
tests_graph_components();

bool
tests_graph_paths();

bool
tests_graph_path_errors();

// 1.3    The options (graph_tests_options.cpp)
//------------------------------------------------------------------------------
bool
tests_graph_option_kinds();

bool
tests_graph_option_property();

bool
tests_graph_option_index_type();

bool
tests_graph_option_bounds();

bool
tests_graph_option_tree();

bool
tests_graph_option_index();

bool
tests_graph_option_lock();

// 1.4    Layouts (graph_tests_layout.cpp)
//------------------------------------------------------------------------------
bool
tests_graph_layout_same();

bool
tests_graph_layout_owned();

bool
tests_graph_layout_options();


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The suite as DTest runs it: four blocks, a row for each test.
 *
 * @return the module spec.
 */
const struct dj_test_module_spec*
tests_graph_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_CONTAINER_GRAPH_TESTS_HPP
