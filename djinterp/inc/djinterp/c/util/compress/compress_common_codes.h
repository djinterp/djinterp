/*******************************************************************************
* djinterp [utility]                                     compress_common_codes.h
*
* The values of compress_common.h's enum, as #defines: dj_pack_status. Each
* value is defined and commented here and nowhere else: compress_common.h's enum
* takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/util/compress/compress_common_codes.h"
*
*     if (status == D_PACK_STATUS_UNAVAILABLE_V)
*     {
*         ...
*     }
*
*   or include compress_common.h, which includes this file.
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
* path:      /inc/djinterp/c/util/compress/compress_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_pack_status
    --------------
    1.  D_PACK_STATUS_OK_V
    2.  D_PACK_STATUS_UNAVAILABLE_V
    3.  D_PACK_STATUS_UNSUPPORTED_V
    4.  D_PACK_STATUS_INVALID_ARGUMENT_V
    5.  D_PACK_STATUS_CORRUPT_INPUT_V
    6.  D_PACK_STATUS_TRUNCATED_INPUT_V
    7.  D_PACK_STATUS_WRONG_PASSWORD_V
    8.  D_PACK_STATUS_BUFFER_TOO_SMALL_V
    9.  D_PACK_STATUS_NO_MEMORY_V
    10. D_PACK_STATUS_SINK_ERROR_V
    11. D_PACK_STATUS_BACKEND_ERROR_V
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_COMMON_CODES_H
#define DJINTERP_C_UTIL_COMPRESS_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_pack_status
//==============================================================================
// dj_pack_status's values (compress_common.h, 1.1.1). A formal status, where
// the operation is not defined, sits below 0x100; a mechanical one, where the
// machinery ran short, at or above it.

// 1.1
// D_PACK_STATUS_OK_V
//   value: the operation completed.
#define D_PACK_STATUS_OK_V                0

// 1.2
// D_PACK_STATUS_UNAVAILABLE_V
//   value: formal: this build was compiled without that codec or format.
#define D_PACK_STATUS_UNAVAILABLE_V       0x001

// 1.3
// D_PACK_STATUS_UNSUPPORTED_V
//   value: formal: the codec or format is present but cannot do that.
#define D_PACK_STATUS_UNSUPPORTED_V       0x002

// 1.4
// D_PACK_STATUS_INVALID_ARGUMENT_V
//   value: formal: the request is malformed.
#define D_PACK_STATUS_INVALID_ARGUMENT_V  0x003

// 1.5
// D_PACK_STATUS_CORRUPT_INPUT_V
//   value: formal: the input is not a valid stream of that kind.
#define D_PACK_STATUS_CORRUPT_INPUT_V     0x004

// 1.6
// D_PACK_STATUS_TRUNCATED_INPUT_V
//   value: formal: the input ends before the stream does.
#define D_PACK_STATUS_TRUNCATED_INPUT_V   0x005

// 1.7
// D_PACK_STATUS_WRONG_PASSWORD_V
//   value: formal: the passphrase does not decrypt this container.
#define D_PACK_STATUS_WRONG_PASSWORD_V    0x006

// 1.8
// D_PACK_STATUS_BUFFER_TOO_SMALL_V
//   value: mechanical: the output buffer is smaller than the result.
#define D_PACK_STATUS_BUFFER_TOO_SMALL_V  0x100

// 1.9
// D_PACK_STATUS_NO_MEMORY_V
//   value: mechanical: a backend could not allocate.
#define D_PACK_STATUS_NO_MEMORY_V         0x101

// 1.10
// D_PACK_STATUS_SINK_ERROR_V
//   value: mechanical: the sink refused bytes.
#define D_PACK_STATUS_SINK_ERROR_V        0x102

// 1.11
// D_PACK_STATUS_BACKEND_ERROR_V
//   value: mechanical: the backend reported an internal failure.
#define D_PACK_STATUS_BACKEND_ERROR_V     0x103


#endif  // DJINTERP_C_UTIL_COMPRESS_COMMON_CODES_H
