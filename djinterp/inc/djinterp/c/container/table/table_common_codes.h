/*******************************************************************************
* djinterp [container]                                      table_common_codes.h
*
* The values of table_common.h's dj_table_status, as #defines. Each value is
* defined and commented here and nowhere else: table_common.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/container/table/table_common_codes.h"
*     if (value == D_TABLE_STATUS_OK_V)
*         ...
*   or include table_common.h, which includes this file.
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
* path:      /inc/djinterp/c/container/table/table_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_table_status
    ---------------
    1.  D_TABLE_STATUS_OK_V
    2.  D_TABLE_STATUS_DOMAIN_V
    3.  D_TABLE_STATUS_SHAPE_V
    4.  D_TABLE_STATUS_RANK_V
    5.  D_TABLE_STATUS_COVER_V
    6.  D_TABLE_STATUS_INVALID_ARGUMENT_V
    7.  D_TABLE_STATUS_CAPACITY_V
    8.  D_TABLE_STATUS_NO_MEMORY_V
    9.  D_TABLE_STATUS_OVERFLOW_V
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_COMMON_CODES_H
#define DJINTERP_C_CONTAINER_TABLE_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_table_status
//==============================================================================
// dj_table_status's values (table_common.h, 1.4).

// 1.1
// D_TABLE_STATUS_OK_V
//   value: success.
#define D_TABLE_STATUS_OK_V                0

// 1.2
// D_TABLE_STATUS_DOMAIN_V
//   value: index outside I_T.
#define D_TABLE_STATUS_DOMAIN_V            0x001

// 1.3
// D_TABLE_STATUS_SHAPE_V
//   value: would break rectangularity.
#define D_TABLE_STATUS_SHAPE_V             0x002

// 1.4
// D_TABLE_STATUS_RANK_V
//   value: ranks disagree, or exceed the build's cap.
#define D_TABLE_STATUS_RANK_V              0x003

// 1.5
// D_TABLE_STATUS_COVER_V
//   value: the cells do not partition I_T.
#define D_TABLE_STATUS_COVER_V             0x004

// 1.6
// D_TABLE_STATUS_INVALID_ARGUMENT_V
//   value: a required argument was null.
#define D_TABLE_STATUS_INVALID_ARGUMENT_V  0x100

// 1.7
// D_TABLE_STATUS_CAPACITY_V
//   value: no room, and no allocator.
#define D_TABLE_STATUS_CAPACITY_V          0x101

// 1.8
// D_TABLE_STATUS_NO_MEMORY_V
//   value: the strategy refused.
#define D_TABLE_STATUS_NO_MEMORY_V         0x102

// 1.9
// D_TABLE_STATUS_OVERFLOW_V
//   value: extent or byte count overflow.
#define D_TABLE_STATUS_OVERFLOW_V          0x103


#endif  // DJINTERP_C_CONTAINER_TABLE_COMMON_CODES_H
