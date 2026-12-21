/*******************************************************************************
* djinterp [utility]                                                  cfg_sort.h
*
*   Build-time tuning for the C++ sort subsystem. One knob so far: the size
* below which quicksort stops partitioning and finishes a sub-range with
* insertion sort. It changes how fast a sort runs, never what it produces -
* every value sorts correctly - so it is a tuning knob rather than a policy.
*
*   targets:  cpp/util/sort/quick_sort_common.hpp
*             -> D_INTERNAL_SORT_QUICK_INSERTION_THRESHOLD
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Define the knob before the first djinterp header, or on the compiler's
* command line: -DD_CFG_SORT_QUICK_INSERTION_THRESHOLD=32 hands sub-ranges of
* up to 32 elements to insertion sort. A value out of range stops the build
* with its #error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The threshold changes
* only speed, and quick_sort_traits::insertion_threshold holds it as a constant.
*
* CONFIGURATION
* -------------
*   D_CFG_SORT_QUICK_INSERTION_THRESHOLD, 0 to 32767 (16).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/util/sort/cfg_sort.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Quicksort
         1.  D_CFG_SORT_QUICK_INSERTION_THRESHOLD
2.  VALIDATION
    ----------
    1.  Ranges
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_SORT_QUICK_INSERTION_THRESHOLD
*/

#ifndef DJINTERP_CONFIG_CPP_UTIL_SORT_CFG_SORT_H
#define DJINTERP_CONFIG_CPP_UTIL_SORT_CFG_SORT_H 1

// djinterp
#include "../../../cfg_common.h"  // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Quicksort
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_SORT_QUICK_INSERTION_THRESHOLD
//   knob: quicksort hands a sub-range of this many elements or fewer to
// insertion sort instead of partitioning it. 16 is the default: below it,
// insertion sort's low constant factor beats another round of partitioning.
// 0 makes quicksort partition every sub-range down to single elements.
#ifndef D_CFG_SORT_QUICK_INSERTION_THRESHOLD
    #define D_CFG_SORT_QUICK_INSERTION_THRESHOLD 16
#endif  // D_CFG_SORT_QUICK_INSERTION_THRESHOLD


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Ranges
//------------------------------------------------------------------------------
// the ceiling keeps the value inside an int on every platform, 16-bit ones
// included; insertion sort on sub-ranges anywhere near it would be quadratic
// long before the limit mattered.
#if ( (D_CFG_NORM(D_CFG_SORT_QUICK_INSERTION_THRESHOLD) < 0) ||               \
      (D_CFG_NORM(D_CFG_SORT_QUICK_INSERTION_THRESHOLD) > 32767) )
    #error "D_CFG_SORT_QUICK_INSERTION_THRESHOLD must be 0 to 32767"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_SORT_QUICK_INSERTION_THRESHOLD
//   resolved: the knob as the integer quick_sort_traits::insertion_threshold
// holds.
#define D_INTERNAL_SORT_QUICK_INSERTION_THRESHOLD                             \
    D_CFG_NORM(D_CFG_SORT_QUICK_INSERTION_THRESHOLD)


#endif  // DJINTERP_CONFIG_CPP_UTIL_SORT_CFG_SORT_H
