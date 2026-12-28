/*******************************************************************************
* djinterp [utility]                                     ostream_console_codes.h
*
* The values of ostream_console.h's enum, as #defines:
* dj_ostream_console_channel. Each value is defined and commented here and
* nowhere else: ostream_console.h's enum takes its values from these names. This
* file includes nothing and defines nothing but these names, each ending in _V,
* so a program can take every value without the module, and any value works in
* #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/util/ostream/ostream_console_codes.h"
*
*     if (channel == D_OSTREAM_CONSOLE_ERR_V)
*     {
*         ...
*     }
*
*   or include ostream_console.h, which includes this file.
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
* path:      /inc/djinterp/c/util/ostream/ostream_console_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ostream_console_channel
    --------------------------
    1.  D_OSTREAM_CONSOLE_OUT_V
    2.  D_OSTREAM_CONSOLE_ERR_V
*/

#ifndef DJINTERP_C_UTIL_OSTREAM_CONSOLE_CODES_H
#define DJINTERP_C_UTIL_OSTREAM_CONSOLE_CODES_H 1


//==============================================================================
// 1.  dj_ostream_console_channel
//==============================================================================
// dj_ostream_console_channel's values (ostream_console.h, 1.1.1). The standard
// channels' descriptors (POSIX, unistd.h).

// 1.1
// D_OSTREAM_CONSOLE_OUT_V
//   value: standard output, stdout: POSIX's STDOUT_FILENO.
#define D_OSTREAM_CONSOLE_OUT_V  1

// 1.2
// D_OSTREAM_CONSOLE_ERR_V
//   value: standard error, stderr: POSIX's STDERR_FILENO.
#define D_OSTREAM_CONSOLE_ERR_V  2


#endif  // DJINTERP_C_UTIL_OSTREAM_CONSOLE_CODES_H
