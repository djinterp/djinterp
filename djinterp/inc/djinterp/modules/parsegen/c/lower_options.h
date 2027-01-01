/*******************************************************************************
* djinterp [parsegen]                                            lower_options.h
*
* The lowering pass's options: how a grammar becomes BNF.
*   A dj_parsegen_lower_options says how many optional copies a bounded
* repetition lists before it chains helpers, the largest repetition bound
* lowered, and how many rules the lowered grammar may have. A zeroed struct,
* or NULL, is the default configuration. lower.h, which includes this header,
* takes it, and so does the pass as a stage, as its context.
*
* HOW TO USE
* ----------
*   Zero a dj_parsegen_lower_options, set what differs, and pass it to
* d_parsegen_lower:
*         struct dj_parsegen_lower_options options;
*         memset(&options, 0, sizeof(options));
*         options.max_rules = 10000u;
*
* OPTIONS
* -------
*   dj_parsegen_lower_options: expand, how many optional copies a bounded
* repetition lists before it chains helpers; max_count, the largest repetition
* bound lowered; max_rules, a cap on the lowered grammar's rules. A zero selects
* each default, and NULL options all of them.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_LOWER_EXPAND and D_PARSEGEN_LOWER_MAX_COUNT are the defaults a
* zero selects, each overridable before this header is included. The header
* declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/lower_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Defaults
         1.  D_PARSEGEN_LOWER_EXPAND
         2.  D_PARSEGEN_LOWER_MAX_COUNT
    2.  dj_parsegen_lower_options
*/

#ifndef DJINTERP_C_PARSEGEN_LOWER_OPTIONS_H
#define DJINTERP_C_PARSEGEN_LOWER_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Defaults
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSEGEN_LOWER_EXPAND
//   constant: the default for how many optional copies a bounded repetition
// lists as productions before it chains helpers instead. `x{1,4}` lists four
// productions; `x{1,40}` chains, so the lowered grammar grows linearly in the
// bound rather than quadratically.
#ifndef D_PARSEGEN_LOWER_EXPAND
#   define D_PARSEGEN_LOWER_EXPAND      8u
#endif  // D_PARSEGEN_LOWER_EXPAND

// 1.1.2
// D_PARSEGEN_LOWER_MAX_COUNT
//   constant: the default cap on a repetition's bounds the pass will lower,
// since a count is copied into productions and a grammar may come from
// outside the program.
#ifndef D_PARSEGEN_LOWER_MAX_COUNT
#   define D_PARSEGEN_LOWER_MAX_COUNT   4096u
#endif  // D_PARSEGEN_LOWER_MAX_COUNT

// 1.2
// dj_parsegen_lower_options
//   struct: what a caller may set. A zero in any field selects its default,
// so a zeroed struct is the default configuration.
//   `expand` is D_PARSEGEN_LOWER_EXPAND's role; `max_count` caps repetition
// bounds; `max_rules` caps the rules the lowered grammar may have, helpers
// included (default: no cap but the arena's).
struct dj_parsegen_lower_options
{
    uint32_t expand;
    uint32_t max_count;
    uint32_t max_rules;
    uint32_t reserved;
};

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_LOWER_OPTIONS_H
