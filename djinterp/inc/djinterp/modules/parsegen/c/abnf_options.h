/*******************************************************************************
* djinterp [parsegen]                                             abnf_options.h
*
* The ABNF frontend's options: how specs are read.
*   A dj_parsegen_abnf_options says whether a spec's numeric values are bytes
* or code points, whether a later spec may add to a rule, and whether the core
* rules are predefined, and caps a grammar's rules and a rule name's length.
* A zeroed struct reads code points, closed rules, with the core rules and
* the default caps. The readers in abnf.h, which includes this header, take
* it.
*
* HOW TO USE
* ----------
*   Zero a dj_parsegen_abnf_options, set what differs, and pass it to a reader
* of specs:
*         struct dj_parsegen_abnf_options options;
*         memset(&options, 0, sizeof(options));
*         options.flags = D_PARSEGEN_ABNF_OPEN;
*
* OPTIONS
* -------
*   dj_parsegen_abnf_options: the flags D_PARSEGEN_ABNF_BYTES,
* D_PARSEGEN_ABNF_OPEN and D_PARSEGEN_ABNF_NO_CORE; max_rules and max_name,
* 0 for the default.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_ABNF_DEFAULT_RULES and D_PARSEGEN_ABNF_DEFAULT_NAME are the caps
* a zero selects, each overridable before this header is included.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/abnf_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FRONTEND
    ------------
    1.  Options
         1.  Reading flags
              1.  D_PARSEGEN_ABNF_BYTES
              2.  D_PARSEGEN_ABNF_OPEN
              3.  D_PARSEGEN_ABNF_NO_CORE
         2.  dj_parsegen_abnf_options
         3.  Default caps
              1.  D_PARSEGEN_ABNF_DEFAULT_RULES
              2.  D_PARSEGEN_ABNF_DEFAULT_NAME
*/

#ifndef DJINTERP_C_PARSEGEN_ABNF_OPTIONS_H
#define DJINTERP_C_PARSEGEN_ABNF_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE FRONTEND
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// Reading flags
//   flag: what an options struct's `flags` may hold.

// 1.1.1.1
// D_PARSEGEN_ABNF_BYTES
//   flag: numeric values are bytes, at most 0xFF, rather than code points.
#define D_PARSEGEN_ABNF_BYTES           0x0001u

// 1.1.1.2
// D_PARSEGEN_ABNF_OPEN
//   flag: the rules a spec defines are open: a later spec may add to them
// with `=/`. Without it, only the spec that defined a rule may.
#define D_PARSEGEN_ABNF_OPEN            0x0002u

// 1.1.1.3
// D_PARSEGEN_ABNF_NO_CORE
//   flag: the core rules are not predefined.
#define D_PARSEGEN_ABNF_NO_CORE         0x0004u

// 1.1.2
// dj_parsegen_abnf_options
//   struct: how specs are read; a zeroed struct reads code points, closed
// rules, with the core rules and the default caps. Each cap is a parameter:
// the rules a grammar may have, and a rule name's length.
struct dj_parsegen_abnf_options
{
    uint32_t flags;
    uint32_t max_rules;
    uint32_t max_name;
    uint32_t reserved;
};

// 1.1.3
// Default caps
//   constant: the caps a zero selects, each overridable before this header is
// included.

// 1.1.3.1
// D_PARSEGEN_ABNF_DEFAULT_RULES
//   constant: the most rules a grammar read from specs may have.
#ifndef D_PARSEGEN_ABNF_DEFAULT_RULES
#   define D_PARSEGEN_ABNF_DEFAULT_RULES        65536u
#endif  // D_PARSEGEN_ABNF_DEFAULT_RULES

// 1.1.3.2
// D_PARSEGEN_ABNF_DEFAULT_NAME
//   constant: the longest a rule's name may be, in bytes.
#ifndef D_PARSEGEN_ABNF_DEFAULT_NAME
#   define D_PARSEGEN_ABNF_DEFAULT_NAME         256u
#endif  // D_PARSEGEN_ABNF_DEFAULT_NAME


#endif  // DJINTERP_C_PARSEGEN_ABNF_OPTIONS_H
