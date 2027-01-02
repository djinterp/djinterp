/*******************************************************************************
* djinterp [container]                              linked_list_traits_codes.hpp
*
* The values of linked_list_traits.hpp's DLinkedListOption, as #defines. Each
* value is defined and commented here and nowhere else:
* linked_list_traits.hpp's enum takes its values from these names. This file
* includes nothing and defines nothing but these names, each ending in _V, so a
* program can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/list/linked/linked_list_traits_codes.hpp"
*     if (value == D_LINKED_LIST_OPTION_NONE_V)
*         ...
*   or include linked_list_traits.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/container/list/linked/linked_list_traits_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DLinkedListOption
    -----------------
    1.  D_LINKED_LIST_OPTION_NONE_V
    2.  D_LINKED_LIST_OPTION_SINGLY_V
    3.  D_LINKED_LIST_OPTION_DOUBLY_V
    4.  D_LINKED_LIST_OPTION_XOR_LINKED_V
    5.  D_LINKED_LIST_OPTION_HEAD_ONLY_V
    6.  D_LINKED_LIST_OPTION_TAIL_ONLY_V
    7.  D_LINKED_LIST_OPTION_HEAD_AND_TAIL_V
    8.  D_LINKED_LIST_OPTION_CIRCULAR_V
    9.  D_LINKED_LIST_OPTION_HEAD_SENTINEL_V
    10. D_LINKED_LIST_OPTION_TAIL_SENTINEL_V
    11. D_LINKED_LIST_OPTION_BOTH_SENTINELS_V
    12. D_LINKED_LIST_OPTION_INTRUSIVE_V
    13. D_LINKED_LIST_OPTION_HIERARCHICAL_V
*/

#ifndef DJINTERP_CONTAINER_LIST_LINKED_LIST_TRAITS_CODES_HPP
#define DJINTERP_CONTAINER_LIST_LINKED_LIST_TRAITS_CODES_HPP 1


//==============================================================================
// 1.  DLinkedListOption
//==============================================================================
// DLinkedListOption's values (linked_list_traits.hpp, 8).

// 1.1
// D_LINKED_LIST_OPTION_NONE_V
//   value: every axis at its default.
#define D_LINKED_LIST_OPTION_NONE_V            0x000u

// 1.2
// D_LINKED_LIST_OPTION_SINGLY_V
//   value: a node links to the next one.
#define D_LINKED_LIST_OPTION_SINGLY_V          0x001u

// 1.3
// D_LINKED_LIST_OPTION_DOUBLY_V
//   value: a node links to the next one and the one before.
#define D_LINKED_LIST_OPTION_DOUBLY_V          0x002u

// 1.4
// D_LINKED_LIST_OPTION_XOR_LINKED_V
//   value: a node keeps both links in one word, XOR-ed.
#define D_LINKED_LIST_OPTION_XOR_LINKED_V      0x004u

// 1.5
// D_LINKED_LIST_OPTION_HEAD_ONLY_V
//   value: the list keeps its first node.
#define D_LINKED_LIST_OPTION_HEAD_ONLY_V       0x008u

// 1.6
// D_LINKED_LIST_OPTION_TAIL_ONLY_V
//   value: the list keeps its last node.
#define D_LINKED_LIST_OPTION_TAIL_ONLY_V       0x010u

// 1.7
// D_LINKED_LIST_OPTION_HEAD_AND_TAIL_V
//   value: the list keeps both.
#define D_LINKED_LIST_OPTION_HEAD_AND_TAIL_V   0x020u

// 1.8
// D_LINKED_LIST_OPTION_CIRCULAR_V
//   value: the last node links to the first.
#define D_LINKED_LIST_OPTION_CIRCULAR_V        0x040u

// 1.9
// D_LINKED_LIST_OPTION_HEAD_SENTINEL_V
//   value: a node without a value stands before the first.
#define D_LINKED_LIST_OPTION_HEAD_SENTINEL_V   0x080u

// 1.10
// D_LINKED_LIST_OPTION_TAIL_SENTINEL_V
//   value: a node without a value stands after the last.
#define D_LINKED_LIST_OPTION_TAIL_SENTINEL_V   0x100u

// 1.11
// D_LINKED_LIST_OPTION_BOTH_SENTINELS_V
//   value: a sentinel at each end.
#define D_LINKED_LIST_OPTION_BOTH_SENTINELS_V  0x200u

// 1.12
// D_LINKED_LIST_OPTION_INTRUSIVE_V
//   value: the links are in the values, which the list does not own.
#define D_LINKED_LIST_OPTION_INTRUSIVE_V       0x400u

// 1.13
// D_LINKED_LIST_OPTION_HIERARCHICAL_V
//   value: a node may hold children.
#define D_LINKED_LIST_OPTION_HIERARCHICAL_V    0x800u


#endif  // DJINTERP_CONTAINER_LIST_LINKED_LIST_TRAITS_CODES_HPP
