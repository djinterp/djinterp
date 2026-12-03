/*******************************************************************************
* djinterp [cpp][defaults]                                      dtest_defaults.h
*
*   Standalone test framework with simple tree structure for tests and
* assertions. Supports nested test blocks/groups, template-based output,
* and unified test runner with chainable module execution.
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
*                                                            revised: 2026.10.23
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H
#define DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H 1

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../../../../c/djinterp.h"
#include "../../../../../c/memory/dmemory.h"
#include "../../../../../c/filesys/dfile.h"
#include "../../../../../c/dstring.h"
#include "../../../../../c/dtime.h"
#include "../../../c/test_common.h"
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h" // RE_STD_HAS_INT64: its
                                                    // floor

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64






#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_CONFIG_CPP_DEFAULTS_TEST_DTEST_DEFAULTS_H
