/*******************************************************************************
* djinterp [test]                                               cfg_test_event.h
*
*   Configuration for the DTest event module.
*
*   targets:  modules/test/c/test_event.h
*   requires: cfg_common.h
*
*   Granularity is the module, and after rev13 that is what the file set
* actually is: cfg_test.h had grown to serve four modules at once, which made
* it the thing the rule forbids at a larger scale than the sibling it was
* written to prevent. There is deliberately no copy for the C++ face: a knob's
* value must be identical in both faces (dconfig 6.2), and two files, one per
* face, would be that rule broken by directory structure rather than by
* anyone's decision.
*   The file declares knobs, not types. D_CFG_* originates here with a default
* and a validation block; the typedef that turns it into a type lives at the
* top of the module header that owns the type, where a reader looking for
* dj_test_event_id finds it in the file that uses it. A config header that
* also typedefs is a second place to look for one answer.
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file. Define a knob before that,
* or pass it with -D, to change its default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_EVENT_ID_TYPE (uint64_t; uint32_t in a unit with no 64-bit
* integer) and D_CFG_TEST_EVENT_MAX_LISTENERS (64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/c/cfg_test_event.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  USER KNOBS
    ----------
2.  VALIDATION
    ----------
3.  RESOLVED
    --------
*/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_EVENT_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_EVENT_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_NORM


//==============================================================================
// 1.  USER KNOBS
//==============================================================================

// D_CFG_TEST_EVENT_ID_TYPE
//   knob: type of dj_test_event_id. Must be an unsigned integral type.
//   The default is uint64_t, and that is a deliberate change. The type was
// size_t, so its width followed the data model: 8 bytes on LP64, 4 on ILP32.
// That is the platform-varying layout 6.2 forbids, inside a struct two faces
// must agree on byte for byte. uint64_t keeps the common case identical and
// makes the 32-bit case a stated choice rather than a compiler property.
//   On a 32-bit target this widens the type; set uint32_t for the old size.
//   A unit with no 64-bit integer (ISO strict C++98 on MinGW-w64, where
// RE_STD_HAS_INT64 is 0) has no uint64_t, so there the default is uint32_t:
// D_INTERNAL_TEST_EVENT_ID_DEFAULT, which test_event.h settles once it knows
// the unit's integers. Every unit of one program must agree on the width, so
// a program that mixes such units with others sets this knob to uint32_t in
// all of them.
#ifndef D_CFG_TEST_EVENT_ID_TYPE
    #define D_CFG_TEST_EVENT_ID_TYPE D_INTERNAL_TEST_EVENT_ID_DEFAULT
#endif  // D_CFG_TEST_EVENT_ID_TYPE

//   D_CFG_TEST_EVENT_VALIDATE_PAYLOAD is gone, deleted rather than left. It
// gated a fire-site check that a payload's slots matched the signature table.
// rev14 replaced the slots with an opaque context, so there is no shape left
// to disagree with, and the branch it guarded no longer exists. A knob
// normalised into an internal symbol that nothing reads compiles clean in
// every setting and reads as supported, which is what rev08 found for
// D_CFG_EVENT_TABLE_ORDERED_ITERATION and rev11 for
// D_CFG_TEST_EVENT_STABLE_ORDER. Two deletions on that argument make it the
// convention rather than a one-off, so this one went with the branch instead
// of outliving it by a revision.

// D_CFG_TEST_EVENT_MAX_LISTENERS
//   knob: the advisory ceiling on one dispatch table's listener count. The
// table's real bound is the capacity the caller binds; this is the number a
// caller sizing an array with no better information should use, and it is
// recorded so that two faces configured differently are visibly different
// rather than silently so.
//   It is advisory, like D_CFG_TEST_METADATA_MAX, so the kernel reading it
// nowhere is the design rather than a defect: it is a number for callers. A
// C suite sizes its listener slots by it. That is the one distinction
// inert_knobs.py cannot draw on its own, and it is why the knob below went and
// this one stayed.
#ifndef D_CFG_TEST_EVENT_MAX_LISTENERS
    #define D_CFG_TEST_EVENT_MAX_LISTENERS 64
#endif  // D_CFG_TEST_EVENT_MAX_LISTENERS

//   D_CFG_TEST_EVENT_STABLE_ORDER is gone, deleted rather than wired. It
// promised that listeners for one kind fire in bind order, was validated, and
// was normalised into D_INTERNAL_TEST_EVENT_STABLE_ORDER, which the kernel
// never read. So the off path compiled clean under -Werror, produced
// byte-identical object code, and reported as supported.
//   The operation it offered to switch off is unconditional and load-bearing:
// test_event.h's banner states bind order as a contract, on the grounds that
// an event stream is comparable across faces only if its order is a function
// of its inputs. A knob offering to disable the thing the parity law rests on
// is worth less than no knob, and the danger is a future session wiring it as
// a tidy-up. This is rev08's finding for D_CFG_EVENT_TABLE_ORDERED_ITERATION,
// the same shape.
//   Deleting it changed no behaviour, because it never had any: a build
// setting it to 0 was already being ignored.


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if ( D_CFG_NORM(D_CFG_TEST_EVENT_MAX_LISTENERS) < 1 )
    #error "D_CFG_TEST_EVENT_MAX_LISTENERS must be at least 1"
#endif


//==============================================================================
// 3.  RESOLVED
//==============================================================================
// what the module reads. Nothing is forced on under D_CFG_TESTING here,
// because there is nothing left to force: the testing preset used to override
// VALIDATE_PAYLOAD, on the grounds that the oracle's job is to catch what a
// knob would hide, and with the check gone the preset has no opinion about
// this module.

// D_INTERNAL_TEST_EVENT_MAX_LISTENERS
//   internal: D_CFG_TEST_EVENT_MAX_LISTENERS, passed through after validation.
#define D_INTERNAL_TEST_EVENT_MAX_LISTENERS D_CFG_TEST_EVENT_MAX_LISTENERS


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_EVENT_H
