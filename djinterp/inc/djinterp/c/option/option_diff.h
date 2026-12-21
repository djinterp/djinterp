/*******************************************************************************
* djinterp [option]                                                option_diff.h
*
* The diff algebra's front door. Include this. See option.h for the umbrella
* pattern and for the note on the provisional dispatch spelling.
*
* No C face. Same reasoning as option_override.h: the diff functions take a
* destination and a capacity, and there is no C sugar over that shape worth a
* header. The C++ face keeps its compile-time half, which computes at
* translation time what the core computes at run time.
*
* HOW TO USE
* ----------
*   Include option_diff.h for the diff; it brings the typed sets and the
* override with it. Each enumeration follows the two-call protocol: call with no
* buffer for the count, then with one that holds it.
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
* path:      /inc/djinterp/c/option/option_diff.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_OPTION_DIFF_H
#define DJINTERP_C_OPTION_DIFF_H 1

// djinterp
#include "../djinterp.h"           // framework root
#include "./option_override.h"     // the typed sets and override
#include "./option_diff_common.h"  // the diff's C core
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

// the C++ face, from C++17, decision 3.6's floor for option; below it a C++
// caller has the C core
#if ( (D_ENV_LANG_USING_CPP) &&                                           \
      (D_ENV_LANG_IS_CPP17_OR_HIGHER) )
// C++ callers include option_diff.hpp themselves (no C header includes C++)
#endif  // C++17 and up

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_OPTION_DIFF_H
