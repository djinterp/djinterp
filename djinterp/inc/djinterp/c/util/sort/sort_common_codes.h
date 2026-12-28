/*******************************************************************************
* djinterp [utility]                                         sort_common_codes.h
*
* The values of sort_common.h's enum, as #defines: dj_sort_status. Each value is
* defined and commented here and nowhere else: sort_common.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/util/sort/sort_common_codes.h"
*
*     if (status == D_SORT_STATUS_INVALID_ARGUMENT_V)
*     {
*         ...
*     }
*
*   or include sort_common.h, which includes this file.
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
* path:      /inc/djinterp/c/util/sort/sort_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_sort_status
    --------------
    1.  D_SORT_STATUS_OK_V
    2.  D_SORT_STATUS_INVALID_ARGUMENT_V
    3.  D_SORT_STATUS_OVERFLOW_V
    4.  D_SORT_STATUS_BUFFER_TOO_SMALL_V
*/

#ifndef DJINTERP_C_UTIL_SORT_COMMON_CODES_H
#define DJINTERP_C_UTIL_SORT_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_sort_status
//==============================================================================
// dj_sort_status's values (sort_common.h, 1). A formal status sits below 0x100,
// D_SORT_STATUS_MECHANICAL_FLOOR, and a mechanical one at or above it.

// 1.1
// D_SORT_STATUS_OK_V
//   value: the request was well formed, and the call did what it says.
#define D_SORT_STATUS_OK_V                0

// 1.2
// D_SORT_STATUS_INVALID_ARGUMENT_V
//   value: formal: the request describes no range: no comparator or comparison
// function, an element width of 0, or a NULL base with a count.
#define D_SORT_STATUS_INVALID_ARGUMENT_V  0x001

// 1.3
// D_SORT_STATUS_OVERFLOW_V
//   value: formal: the count times the element width does not fit in a size_t.
#define D_SORT_STATUS_OVERFLOW_V          0x002

// 1.4
// D_SORT_STATUS_BUFFER_TOO_SMALL_V
//   value: mechanical: the scratch buffer the caller gave is smaller than the
// algorithm needs; the call may be retried with more.
#define D_SORT_STATUS_BUFFER_TOO_SMALL_V  0x100


#endif  // DJINTERP_C_UTIL_SORT_COMMON_CODES_H
