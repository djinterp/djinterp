/*******************************************************************************
* djinterp [container]                               radix_tree_common_codes.hpp
*
* The values of radix_tree_common.hpp's DContainerOption, as #defines. Each
* value is defined and commented here and nowhere else: radix_tree_common.hpp's
* enum takes its values from these names. This file includes nothing and
* defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/tree/radix/radix_tree_common_codes.hpp"
*     if (value == D_CONTAINER_OPTION_NONE_V)
*         ...
*   or include radix_tree_common.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/container/tree/radix/radix_tree_common_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DContainerOption
    ----------------
    1.  D_CONTAINER_OPTION_NONE_V
    2.  D_CONTAINER_OPTION_WRITABLE_V
    3.  D_CONTAINER_OPTION_IMMUTABLE_V
    4.  D_CONTAINER_OPTION_COMPILE_TIME_V
    5.  D_CONTAINER_OPTION_ORDERED_V
    6.  D_CONTAINER_OPTION_UNORDERED_V
    7.  D_CONTAINER_OPTION_FIXED_SIZE_V
    8.  D_CONTAINER_OPTION_DYNAMIC_SIZE_V
*/

#ifndef DJINTERP_CONTAINER_TREE_RADIX_TREE_COMMON_CODES_HPP
#define DJINTERP_CONTAINER_TREE_RADIX_TREE_COMMON_CODES_HPP 1


//==============================================================================
// 1.  DContainerOption
//==============================================================================
// DContainerOption's values (radix_tree_common.hpp, 5.1).

// 1.1
// D_CONTAINER_OPTION_NONE_V
//   value: every axis at its default.
#define D_CONTAINER_OPTION_NONE_V          0x00u

// 1.2
// D_CONTAINER_OPTION_WRITABLE_V
//   value: DContainerLifetime::mutable_storage.
#define D_CONTAINER_OPTION_WRITABLE_V      0x01u

// 1.3
// D_CONTAINER_OPTION_IMMUTABLE_V
//   value: DContainerLifetime::immutable.
#define D_CONTAINER_OPTION_IMMUTABLE_V     0x02u

// 1.4
// D_CONTAINER_OPTION_COMPILE_TIME_V
//   value: DContainerLifetime::constexpr_storage.
#define D_CONTAINER_OPTION_COMPILE_TIME_V  0x04u

// 1.5
// D_CONTAINER_OPTION_ORDERED_V
//   value: DContainerOrdering::ordered.
#define D_CONTAINER_OPTION_ORDERED_V       0x08u

// 1.6
// D_CONTAINER_OPTION_UNORDERED_V
//   value: DContainerOrdering::unordered.
#define D_CONTAINER_OPTION_UNORDERED_V     0x10u

// 1.7
// D_CONTAINER_OPTION_FIXED_SIZE_V
//   value: DContainerStorageKind::static_storage.
#define D_CONTAINER_OPTION_FIXED_SIZE_V    0x20u

// 1.8
// D_CONTAINER_OPTION_DYNAMIC_SIZE_V
//   value: DContainerStorageKind::dynamic_storage.
#define D_CONTAINER_OPTION_DYNAMIC_SIZE_V  0x40u


#endif  // DJINTERP_CONTAINER_TREE_RADIX_TREE_COMMON_CODES_HPP
