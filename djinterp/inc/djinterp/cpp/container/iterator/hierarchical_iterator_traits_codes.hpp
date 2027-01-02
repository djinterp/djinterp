/*******************************************************************************
* djinterp [container]                    hierarchical_iterator_traits_codes.hpp
*
* The values of hierarchical_iterator_traits.hpp's DTraversalCapability, as
* #defines. Each value is defined and commented here and nowhere else:
* hierarchical_iterator_traits.hpp's enum takes its values from these names.
* This file includes nothing and defines nothing but these names, each ending
* in _V, so a program can take every value without the module, and any value
* works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/iterator/hierarchical_iterator_traits_codes.hpp"
*     if (value == D_TRAVERSAL_CAPABILITY_NONE_V)
*         ...
*   or include hierarchical_iterator_traits.hpp, which includes this file.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/hierarchical_iterator_traits_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DTraversalCapability
    --------------------
    1.  D_TRAVERSAL_CAPABILITY_NONE_V
    2.  D_TRAVERSAL_CAPABILITY_PRE_ORDER_V
    3.  D_TRAVERSAL_CAPABILITY_POST_ORDER_V
    4.  D_TRAVERSAL_CAPABILITY_IN_ORDER_V
    5.  D_TRAVERSAL_CAPABILITY_LEVEL_ORDER_V
    6.  D_TRAVERSAL_CAPABILITY_LEAF_ONLY_V
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_TRAITS_CODES_HPP
#define DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_TRAITS_CODES_HPP 1


//==============================================================================
// 1.  DTraversalCapability
//==============================================================================
// DTraversalCapability's values (hierarchical_iterator_traits.hpp, 5).

// 1.1
// D_TRAVERSAL_CAPABILITY_NONE_V
//   value: no order.
#define D_TRAVERSAL_CAPABILITY_NONE_V         0x00

// 1.2
// D_TRAVERSAL_CAPABILITY_PRE_ORDER_V
//   value: a node before its children.
#define D_TRAVERSAL_CAPABILITY_PRE_ORDER_V    0x01

// 1.3
// D_TRAVERSAL_CAPABILITY_POST_ORDER_V
//   value: a node after its children.
#define D_TRAVERSAL_CAPABILITY_POST_ORDER_V   0x02

// 1.4
// D_TRAVERSAL_CAPABILITY_IN_ORDER_V
//   value: a node between its children.
#define D_TRAVERSAL_CAPABILITY_IN_ORDER_V     0x04

// 1.5
// D_TRAVERSAL_CAPABILITY_LEVEL_ORDER_V
//   value: one level after another.
#define D_TRAVERSAL_CAPABILITY_LEVEL_ORDER_V  0x08

// 1.6
// D_TRAVERSAL_CAPABILITY_LEAF_ONLY_V
//   value: the leaves alone.
#define D_TRAVERSAL_CAPABILITY_LEAF_ONLY_V    0x10


#endif  // DJINTERP_CONTAINER_ITERATOR_HIERARCHICAL_ITERATOR_TRAITS_CODES_HPP
