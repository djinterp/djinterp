/*******************************************************************************
* djinterp [c][test]                                         cfg_test_metadata.h
*
*   Configuration for the DTest metadata module.
*
*   targets:  c/test/test_metadata.h
*   requires: cfg_common.h
*
* ONE FILE, ONE MODULE, BOTH FORKS
* --------------------------------
*   Granularity is the module, and after rev13 that is what the file set
* actually is: cfg_test.h had grown to serve four modules at once, which made it
* the thing the rule forbids at a larger scale than the sibling it was written
* to prevent.  There is deliberately no copy under config/test/ for the C++ fork
* - a knob's value must be identical in both forks (dconfig 6.2), and two
* files, one per fork, would be that rule broken by directory structure rather
* than by anyone's decision.
*
* THIS FILE DECLARES KNOBS
* ------------------------
*   It does not declare types.  D_CFG_* originates here with a default and a
* validation block; the typedef that turns it into a type lives at the top of
* the module header that owns the type, where a reader looking for
* dj_test_key_id finds it in the file that uses it.  A config header that also
* typedefs is a second place to look for one answer.
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file. Define a knob before that, or
* pass it with -D, to change its default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_METADATA (1), D_CFG_TEST_METADATA_REPLACE (1),
* D_CFG_TEST_METADATA_MAX (8) and D_CFG_TEST_KEY_ID_TYPE (uint32_t).
*
*
* path:      /inc/djinterp/modules/test/config/c/cfg_test_metadata.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.11
*                                                            revised: 2026.10.31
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

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_METADATA_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_METADATA_H 1

// djinterp
#include "../../../../config/cfg_common.h" // D_CFG_IS_BOOL, D_CFG_NORM, D_CFG_IS_ON


//==============================================================================
// 1.  USER KNOBS
//==============================================================================

// D_CFG_TEST_KEY_ID_TYPE
//   knob: type of dj_test_key_id, the metadata key. Must be UNSIGNED integral.
//
//   THE KEY IS AN INTERNED ID, NOT A STRING.  It was const char* and compared
// with strcmp; it is now a number compared with ==. Lookup stops depending on
// string content, so a key cannot be misspelled at a call site and silently
// miss, and the container no longer borrows key storage it does not own.
//   Zero is reserved as D_TEST_NO_KEY, the same convention D_TEST_NO_CALLABLE
// already uses for the other handle in this tier.
#ifndef D_CFG_TEST_KEY_ID_TYPE
#   define D_CFG_TEST_KEY_ID_TYPE uint32_t
#endif

// D_CFG_TEST_METADATA
//   brief: whether the metadata module is compiled at all.  On by default.
//   NEW IN THIS PASS, and the node's member is a pointer that may be null
// (revision.md §6), so a build with this off simply never points it anywhere.
// This gate is C-ONLY. In C++ metadata is mandatory: DTestObject<> holds its
// container BY VALUE as a default template argument, which must name a complete
// type, so test_object.hpp includes test_metadata.hpp unconditionally. Making
// it conditional would change what basic_test IS under a knob - the one-layout
// hazard reappearing as template identity.
//   UNCOVERED. No gate in this package exercises the off path; see the log.
#ifndef D_CFG_TEST_METADATA
#   define D_CFG_TEST_METADATA 1
#endif

// D_CFG_TEST_METADATA_REPLACE
//   brief: set() on an existing key replaces the row in place.  On by
// default.  Off appends, which makes lookup depend on scan direction - so
// off is a compatibility escape hatch and not a supported configuration for a
// build the oracle runs against.
//   It grades one condition, the key already existing (content.exists): on,
// set() notes it and returns D_TEST_OBJECT_REPLACED; off, set() absorbs it and
// returns D_TEST_OBJECT_OK.  REPLACED is that noted outcome, not a plain kind
// of success (decided 2026.10.31).
//   UNCOVERED. The differential harness runs with this ON only; whether the off
// path is supported or vestigial is still unrecorded.
#ifndef D_CFG_TEST_METADATA_REPLACE
#   define D_CFG_TEST_METADATA_REPLACE 1
#endif

// D_CFG_TEST_METADATA_MAX
//   brief: the advisory row count for a caller sizing an array with no better
// information.  The real bound is the capacity the caller binds.
#ifndef D_CFG_TEST_METADATA_MAX
#   define D_CFG_TEST_METADATA_MAX 8
#endif


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if !D_CFG_IS_BOOL(D_CFG_TEST_METADATA)
#   error "D_CFG_TEST_METADATA must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_TEST_METADATA_REPLACE)
#   error "D_CFG_TEST_METADATA_REPLACE must be 0 or 1"
#endif
#if ( D_CFG_NORM(D_CFG_TEST_METADATA_MAX) < 1 )
#   error "D_CFG_TEST_METADATA_MAX must be at least 1"
#endif

//==============================================================================
// 3.  RESOLVED
//==============================================================================
//   What the module reads.  A test build forces the checks ON regardless of the
// user knob, for the same reason cfg_test_counter.h forces its bounds check:
// the oracle's whole job is to catch the case the knob would hide.

// D_INTERNAL_TEST_METADATA_MAX
//   internal: D_CFG_TEST_METADATA_MAX, passed through after validation.
#define D_INTERNAL_TEST_METADATA_MAX    D_CFG_TEST_METADATA_MAX

// D_INTERNAL_TEST_METADATA / _REPLACE
//   internal: strict 0/1 gates: whether the metadata module is compiled, and
// whether set() replaces an existing key's row.  Each is on in a test build
// whatever its knob says.
#if ( D_CFG_IS_ON(D_CFG_TESTING) || D_CFG_IS_ON(D_CFG_TEST_METADATA) )
#   define D_INTERNAL_TEST_METADATA 1
#else
#   define D_INTERNAL_TEST_METADATA 0
#endif

#if ( D_CFG_IS_ON(D_CFG_TESTING) ||                                            \
      D_CFG_IS_ON(D_CFG_TEST_METADATA_REPLACE) )
#   define D_INTERNAL_TEST_METADATA_REPLACE 1
#else
#   define D_INTERNAL_TEST_METADATA_REPLACE 0
#endif

//   THE OFF PATH IS UNREACHABLE IN THE BUILD THAT MATTERS, and saying so is
// the point of this note.  D_INTERNAL_TEST_METADATA is (TESTING || METADATA),
// so under D_TESTING=1 the knob reads 0 and the module is still compiled in -
// knob_probe.c prints exactly that.  The forcing matches cfg_test_counter.h's
// convention and is intended; what was missing was anywhere that said so, and
// rev07 recorded the off path as tested when it had been tested in a build the
// oracle does not use.

#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_METADATA_H
