/*******************************************************************************
* djinterp [tools]                                         dninja_eval_options.h
*
* What a Ninja build's load takes as options.
*   The options of dninja_eval.h's loading, in a header of their own, so a
* unit that fills or reads them need not take the loader's whole interface:
* the directory ninja runs in, the version of ninja acted as, and whether
* paths and escaping are Windows'. dninja_eval.h includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/tools/dawk/ext/ninja/dninja_eval_options.h"
*     struct dj_ninja_options o = {0};
*     o.version = "1.12.1";
*   then hand them to d_ninja_load; a zeroed one loads from the process's
* directory, as D_NINJA_VERSION, its paths and escaping not Windows'.
*
* OPTIONS
* -------
*   dj_ninja_options: directory, version and win32. D_NINJA_VERSION is the
* version a load acts as when none is named.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/ninja/dninja_eval_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Constants
         1.  D_NINJA_VERSION
    2.  Options
         1.  dj_ninja_options
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_OPTIONS_H
#define DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_OPTIONS_H 1

// std
#include <stdbool.h>  // bool


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_NINJA_VERSION
//   constant: the ninja acted as when none is named: the newest, whose
//   reading the others' are measured against.
#define D_NINJA_VERSION "1.14.0"

// 1.2    Options
//------------------------------------------------------------------------------
// 1.2.1
// dj_ninja_options
//   struct: how a build is loaded: the directory ninja runs in, which the
//   paths of the manifest and of its includes are read from, NULL or "" for
//   the process's; the version of ninja acted as, NULL for D_NINJA_VERSION;
//   and whether paths and escaping are Windows'.
struct dj_ninja_options
{
    const char* directory;
    const char* version;
    bool        win32;
};


#endif  // DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_OPTIONS_H
