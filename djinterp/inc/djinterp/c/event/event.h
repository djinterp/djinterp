/*******************************************************************************
* djinterp [event]                                                       event.h
*
*   The event subframework umbrella: one include for the whole module. Follows
* the shared-core convention set by c/meta/type_info.h - the umbrella pulls in
* the language-neutral `_common` headers and then dispatches to the face for the
* language actually compiling it. Nothing in this file declares a type or a
* function.
*
*   Layering:
*
*   event.h                        this umbrella
*     |
*     +-- event_common.h           tier 0: alphabet, key, verdict, payload
*     +-- event_handler_common.h   tier 0: the step and the seq/skip monoid
*     +-- event_table_common.h     tier 0: the erased store, mask, merge
*     +-- event_registry_common.h  tier 0: dispatch, run, the fused word
*     +-- event_dispatcher_common.h tier 0: the queue and the facade
*     |
*     +-- event_c.h                tier 1a: C ergonomics (C builds)
*     `-- event.hpp                tier 1b: the C++ face (C++ builds)
*
*   Tier 0 is one declaration of every layout, compiled by both languages and
* asserted in both, and tier 1a adds macros to it and nothing else. Tier 1b does
* not stand on it yet: event.hpp's handlers, table, registry and dispatcher are
* C++'s own, with their own verdict type and handler keys, and call nothing
* here. So the module is two implementations of one formal object, and what one
* does is put in the other by hand, with a test of each.
*
*   What moved, and why it matters: the pre-core C and C++ event modules
* implemented different formal objects, not one object in two notations. C bound
* at most one handler per event id and its callback returned nothing; C++ bound
* an ordered word of handlers, each returning a verdict, with a mask, a merge,
* and a staging operation. No amount of wrapping reconciles those, so the core
* is the C++ object - the one the note defines - lowered into C, and the C side
* gains the word, the verdict, the merge, and the fused path it did not have.
*
*   event_c.h section VI carries the symbol-by-symbol migration map.
*
*   Portable across: C99, C11, C17, C23  /  C++11, C++14, C++17, C++20, C++23,
* C++26
*
* HOW TO USE
* ----------
*   Include event.h for the whole event module: the shared core, then the face
* for the language compiling it. A caller declares its events (D_EVENT_DECLARE),
* binds handlers to a dispatcher, and fires or queues occurrences.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_event.h and the headers it includes, each described where
* it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_C_EVENT_H
#define DJINTERP_C_EVENT_H 1

// djinterp
// ---- tier -2: the environment the configuration detects on ----
//   these come first, ahead of config, and the order is load-bearing.
// cfg_event_common.h resolves two knobs by DETECTION - the iteration tier
// (probing dmacro's generated tables) and the C++ notation tier (probing the
// env's concepts feature) - and a detection that runs before the thing it
// detects on has been loaded always reports "absent". That is the quiet kind
// of wrong: the build still compiles, it just silently takes the fallback
// tier. Every individual module header already loads its prerequisites ahead
// of its own config; the umbrella has to do the same.
#include "../djinterp.h"  // framework root
#include "../dmacro.h"    // the macro machinery

#ifdef __cplusplus
    // djinterp
    #include "../djinterp_cpp.h"  // C++ face's root
#endif  // __cplusplus


// ---- tier -1: configuration, resolved before anything reads it ----
//   the umbrella is the one place the umbrella config belongs. A layer that
// needs one module's knobs includes that module's config; pulling this from
// event_table_common.h would load the queue's defaults for a caller who never
// included the queue, which is demand-loading running backwards.
#include "../../config/c/event/cfg_event.h"  // the knobs, resolved

// ---- tier 0: the shared core, in dependency order ----
#include "./event_common.h"             // keys, payloads
#include "./event_handler_common.h"     // handlers
#include "./event_table_common.h"       // the table
#include "./event_registry_common.h"    // the registry
#include "./event_dispatcher_common.h"  // the dispatcher
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

// ---- tier 1: the face for the language compiling this header ----
// from C++11, decision 3.6's floor for event; below it a C++ caller has the
// C core.
#if ( (D_ENV_LANG_USING_CPP) &&                                           \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )
    // C++ callers include event.hpp themselves (no C header includes C++)
#endif  // C++11 and up

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_H
