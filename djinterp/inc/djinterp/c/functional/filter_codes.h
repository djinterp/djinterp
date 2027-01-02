/*******************************************************************************
* djinterp [functional]                                           filter_codes.h
*
* The values of filter.h's dj_filter_result_type, as #defines. Each value is
* defined and commented here and nowhere else: filter.h's enum takes its values
* from these names. This file includes nothing and defines nothing but these
* names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/functional/filter_codes.h"
*     if (value == D_FILTER_RESULT_SUCCESS_V)
*         ...
*   or include filter.h, which includes this file.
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
* path:      /inc/djinterp/c/functional/filter_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_filter_result_type
    ---------------------
    1.  D_FILTER_RESULT_SUCCESS_V
    2.  D_FILTER_RESULT_EMPTY_V
    3.  D_FILTER_RESULT_ERROR_V
    4.  D_FILTER_RESULT_INVALID_V
    5.  D_FILTER_RESULT_NO_MEMORY_V
*/

#ifndef DJINTERP_C_FUNCTIONAL_FILTER_CODES_H
#define DJINTERP_C_FUNCTIONAL_FILTER_CODES_H 1


//==============================================================================
// 1.  dj_filter_result_type
//==============================================================================
// dj_filter_result_type's values (filter.h, 2.2).

// 1.1
// D_FILTER_RESULT_SUCCESS_V
//   value: operation succeeded.
#define D_FILTER_RESULT_SUCCESS_V    0

// 1.2
// D_FILTER_RESULT_EMPTY_V
//   value: no elements matched.
#define D_FILTER_RESULT_EMPTY_V      1

// 1.3
// D_FILTER_RESULT_ERROR_V
//   value: operation failed.
#define D_FILTER_RESULT_ERROR_V      (-1)

// 1.4
// D_FILTER_RESULT_INVALID_V
//   value: invalid parameters.
#define D_FILTER_RESULT_INVALID_V    (-2)

// 1.5
// D_FILTER_RESULT_NO_MEMORY_V
//   value: allocation failed.
#define D_FILTER_RESULT_NO_MEMORY_V  (-3)


#endif  // DJINTERP_C_FUNCTIONAL_FILTER_CODES_H
