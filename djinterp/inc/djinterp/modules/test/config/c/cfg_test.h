/*******************************************************************************
* djinterp [test]                                                     cfg_test.h
*
*   The DTest config umbrella. It includes the per-module config headers of
* the object, metadata and event modules, and declares nothing of its own.
*
*   targets:  nothing directly
*   requires: cfg_test_object.h, cfg_test_metadata.h, cfg_test_event.h
*
*   A module must not include this file. Each module includes the one config
* that owns its knobs: test_event.h includes cfg_test_event.h and nothing
* else. This umbrella exists for consumers: a build script, a preset, or a
* tool that wants every DTest knob resolved without naming three headers.
*   It used to be the opposite, which is why the warning is here rather than
* left implied. Until rev13 this file held every knob for four modules,
* having absorbed cfg_test_common.h and cfg_test_object.h at revision.md §8
* and cfg_test_event.h at rev11. Each absorption was argued from "one file,
* one module", and the accumulation ended somewhere that rule forbids, because
* a file serving four modules is the sibling problem at a larger scale. A
* module reaching for this umbrella instead of its own config would rebuild
* the same thing one include at a time.
*   The D_TEST_*_ID_TYPE roll-up aliases are gone. A knob still originates in a
* config header; the typedef that turns it into a type lives at the top of the
* module header that owns the type, so a reader looking for dj_test_event_id
* finds it in test_event.h. The alias layer only ever renamed one macro to
* another and put the answer in a third file.
*
* HOW TO USE
* ----------
*   Include it from a build script, a preset or a tool that wants every DTest
* knob resolved; a module never includes it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It includes cfg_test_object.h,
* cfg_test_metadata.h and cfg_test_event.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/c/cfg_test.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_* helpers, user overrides
#include "./cfg_test_object.h"              // D_CFG_TEST_STATUS_TYPE, ...
#include "./cfg_test_metadata.h"            // D_CFG_TEST_METADATA, ...
#include "./cfg_test_event.h"               // D_CFG_TEST_EVENT_ID_TYPE, ...


//   test_common has no knobs and no config file, so there is nothing here for
// it. Its only one, D_CFG_TEST_COMMON_SKIP_IS_FAILURE, was dropped in
// revision.md §3: the module became header-only, and a preprocessor-chosen
// rank table compiled per translation unit is a disagreement no linker can
// diagnose.


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_H
