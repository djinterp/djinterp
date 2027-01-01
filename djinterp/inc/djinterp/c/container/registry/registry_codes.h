/*******************************************************************************
* djinterp [container]                                          registry_codes.h
*
* The values of registry.h's dj_registry_flag, as #defines. Each value is
* defined and commented here and nowhere else: registry.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/registry/registry_codes.h"
*     if (value == D_REGISTRY_FLAG_NONE_V)
*         ...
*   or include registry.h, which includes this file.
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
* path:      /inc/djinterp/c/container/registry/registry_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_registry_flag
    ----------------
    1.  D_REGISTRY_FLAG_NONE_V
    2.  D_REGISTRY_FLAG_CASE_INSENSITIVE_V
    3.  D_REGISTRY_FLAG_OWNS_ROWS_V
    4.  D_REGISTRY_FLAG_STATIC_ROWS_V
    5.  D_REGISTRY_FLAG_SORTED_V
    6.  D_REGISTRY_FLAG_FROZEN_V
    7.  D_REGISTRY_FLAG_BATCH_ATOMIC_V
    8.  D_REGISTRY_FLAG_BATCH_PARTIAL_V
*/

#ifndef DJINTERP_C_CONTAINER_REGISTRY_CODES_H
#define DJINTERP_C_CONTAINER_REGISTRY_CODES_H 1


//==============================================================================
// 1.  dj_registry_flag
//==============================================================================
// dj_registry_flag's values (registry.h, 3.1).

// 1.1
// D_REGISTRY_FLAG_NONE_V
//   value: no flag: keys compare by case, and the caller owns the rows.
#define D_REGISTRY_FLAG_NONE_V              0x00

// 1.2
// D_REGISTRY_FLAG_CASE_INSENSITIVE_V
//   value: key comparisons ignore case.
#define D_REGISTRY_FLAG_CASE_INSENSITIVE_V  0x01

// 1.3
// D_REGISTRY_FLAG_OWNS_ROWS_V
//   value: registry frees row memory.
#define D_REGISTRY_FLAG_OWNS_ROWS_V         0x02

// 1.4
// D_REGISTRY_FLAG_STATIC_ROWS_V
//   value: rows are static, never free.
#define D_REGISTRY_FLAG_STATIC_ROWS_V       0x04

// 1.5
// D_REGISTRY_FLAG_SORTED_V
//   value: rows maintained in key order.
#define D_REGISTRY_FLAG_SORTED_V            0x08

// 1.6
// D_REGISTRY_FLAG_FROZEN_V
//   value: no modifications allowed.
#define D_REGISTRY_FLAG_FROZEN_V            0x10

// 1.7
// D_REGISTRY_FLAG_BATCH_ATOMIC_V
//   value: a batch is all or nothing.
#define D_REGISTRY_FLAG_BATCH_ATOMIC_V      0x20

// 1.8
// D_REGISTRY_FLAG_BATCH_PARTIAL_V
//   value: a batch keeps what it added.
#define D_REGISTRY_FLAG_BATCH_PARTIAL_V     0x40


#endif  // DJINTERP_C_CONTAINER_REGISTRY_CODES_H
