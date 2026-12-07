/*******************************************************************************
* djinterp [cpp][defaults]                                      dtest_defaults.h
*
* DTest's defaults, kept for a configuration not yet written.
*   An empty shell for now: it holds nothing under its 64-bit floor, and no
* file includes it. It was to hold the defaults of a standalone test framework
* with a simple tree of tests and assertions, nested blocks, output from
* templates, and a runner that chains modules; test_defaults.hpp holds those
* now.
*
* HOW TO USE
* ----------
*   Nothing yet: the header is an empty shell under its 64-bit floor.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/config/cpp/defaults/dtest_defaults.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.08
*                                                            revised: 2026.12.07
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H
#define DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H 1

// std
#include <stddef.h>  // unused here
#include <stdio.h>   // unused here
#include <stdlib.h>  // unused here
// djinterp
#include "../../../../../c/djinterp.h"         // framework root
#include "../../../../../c/memory/dmemory.h"   // unused here
#include "../../../../../c/filesys/dfile.h"    // unused here
#include "../../../../../c/dstring.h"          // unused here
#include "../../../../../c/dtime.h"            // unused here
#include "../../../c/test_common.h"            // unused here
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64


// the 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it (ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS)
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round
// 3's question 1, (a)).
#if RE_STD_HAS_INT64

// nothing yet

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H
