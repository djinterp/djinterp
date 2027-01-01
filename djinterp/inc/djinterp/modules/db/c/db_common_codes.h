/*******************************************************************************
* djinterp [db]                                                db_common_codes.h
*
* The values of db_common.h's enums, as #defines: dj_db_status, dj_db_wait.
* Each value is defined and commented here and nowhere else: db_common.h's
* enums take their values from these names. This file includes nothing and
* defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/db_common_codes.h"
*     if (value == D_DB_OK_V)
*         ...
*   or include db_common.h, which includes this file.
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
* path:      /inc/djinterp/modules/db/c/db_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_db_status
    ------------
    1.  D_DB_OK_V
    2.  D_DB_UNSUPPORTED_V
    3.  D_DB_EXISTS_V
    4.  D_DB_NOT_FOUND_V
    5.  D_DB_INVALID_ARGUMENT_V
    6.  D_DB_MISMATCH_V
    7.  D_DB_WAIT_V
2.  dj_db_wait
    ----------
    1.  D_DB_WAIT_READ_V
    2.  D_DB_WAIT_WRITE_V
    3.  D_DB_WAIT_TIMEOUT_V
*/

#ifndef DJINTERP_C_DB_COMMON_CODES_H
#define DJINTERP_C_DB_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_db_status
//==============================================================================
// dj_db_status's values (db_common.h, 1.1.1).

// 1.1
// D_DB_OK_V
//   value: success.
#define D_DB_OK_V                0

// 1.2
// D_DB_UNSUPPORTED_V
//   value: the library or server in use cannot do this.
#define D_DB_UNSUPPORTED_V       (-1)

// 1.3
// D_DB_EXISTS_V
//   value: the thing to be created is already there.
#define D_DB_EXISTS_V            (-2)

// 1.4
// D_DB_NOT_FOUND_V
//   value: the thing named is not there, or a query that should have produced
// a row produced none.
#define D_DB_NOT_FOUND_V         (-3)

// 1.5
// D_DB_INVALID_ARGUMENT_V
//   value: an argument that cannot be right, from a vendor with no code of its
// own for that (SQLite has one: SQLITE_MISUSE).
#define D_DB_INVALID_ARGUMENT_V  (-4)

// 1.6
// D_DB_MISMATCH_V
//   value: a value read as a type it neither is nor converts to exactly.
#define D_DB_MISMATCH_V          (-5)

// 1.7
// D_DB_WAIT_V
//   value: a call made without blocking has not finished: wait as its
// dj_db_pending says, then continue it (db_common.h, 1.3).
#define D_DB_WAIT_V              (-6)


//==============================================================================
// 2.  dj_db_wait
//==============================================================================
// dj_db_wait's values (db_common.h, 1.3.2).

// 2.1
// D_DB_WAIT_READ_V
//   value: the socket readable.
#define D_DB_WAIT_READ_V     1

// 2.2
// D_DB_WAIT_WRITE_V
//   value: the socket writable.
#define D_DB_WAIT_WRITE_V    2

// 2.3
// D_DB_WAIT_TIMEOUT_V
//   value: a deadline the client keeps, or the layer for it: continue the call
// when it passes, ready or not.
#define D_DB_WAIT_TIMEOUT_V  4


#endif  // DJINTERP_C_DB_COMMON_CODES_H
