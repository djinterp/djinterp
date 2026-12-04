/*******************************************************************************
* djinterp [c][test]                                           cfg_test_parity.h
*
*   Build-time configuration for the parity oracle: what may appear in a parity
* record, and the sizes the kernel would otherwise hard-code.
*
*   targets:  the parity oracle's kernel, not yet in the tree:
*             test_parity_common.h, test_parity.h and test_parity.hpp
*             -> D_INTERNAL_TEST_PARITY_*
*   requires: cfg_common.h (helpers, D_CFG_TESTING)
*
*   Most of these knobs narrow what may be recorded, and that is the unusual
* thing about this file. Configuration normally adds capability; here the
* valuable direction is subtraction, because a parity record is only as useful
* as its determinism. A record that varies between two correct runs produces
* failures that are not bugs, the suite gets muted, and a muted oracle catches
* nothing for the rest of the project. Every knob below that turns something
* off exists so a project can reach a green, meaningful diff sooner rather
* than living with an amber one.
*   The grammar knobs (delimiter, escape, version) are here because they are a
* wire format. Two streams compared by `diff` must have been produced by builds
* that agree about all three, so they belong somewhere a build can pin them
* rather than in a header a reader might casually edit.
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
*   D_CFG_TEST_PARITY (on under D_CFG_TESTING), its record switches
* D_CFG_TEST_PARITY_RECORD_FLOAT, _SIZE_WIDTH, _LAYOUT and _BYTES (1 each),
* D_CFG_TEST_PARITY_PATH_MAX (256), D_CFG_TEST_PARITY_DELIM ('|'),
* D_CFG_TEST_PARITY_ESCAPE ('\\'), D_CFG_TEST_PARITY_VERSION (1) and
* D_CFG_TEST_PARITY_STRICT (1).
*
*
* path:      /inc/djinterp/modules/test/config/c/cfg_test_parity.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARITY ORACLE CONFIGURATION
    ---------------------------
    1.  Master switch
    2.  What may be recorded
    3.  Sizes
    4.  The wire grammar
    5.  Strictness
    6.  Validation of the knobs
    7.  Derived values
*/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_PARITY_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_PARITY_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_TESTING, D_CFG_IS_BOOL,
                                            // D_CFG_NORM


//==============================================================================
// 1.  PARITY ORACLE CONFIGURATION
//==============================================================================


// 1.1    Master switch
//------------------------------------------------------------------------------
// D_CFG_TEST_PARITY
//   knob: compile the parity oracle at all. Defaults to D_CFG_TESTING, so a
// release build carries none of it and a test build carries all of it.
//   Set 1 explicitly to ship the oracle in a release build, which is
// reasonable, since the record is also a diagnostic: a bug report that
// includes a parity dump says what the reporter's build actually computed.
#ifndef D_CFG_TEST_PARITY
    #define D_CFG_TEST_PARITY D_CFG_TESTING
#endif  // D_CFG_TEST_PARITY


// 1.2    What may be recorded
//------------------------------------------------------------------------------
// each of these gates one observation kind. Turning one off does not remove
// the rows: it replaces them with `absent`, so both faces still emit the same
// row set and only the values differ. That distinction is what keeps a
// narrowed suite comparable to a full one.

// D_CFG_TEST_PARITY_RECORD_FLOAT
//   knob: record floating-point observations (1, the default).
//   Set 0 while the framework's float-parity question is open.
// `framework_goals` §13 does not yet settle whether the two faces must
// produce bit-identical floats, and until it does, a suite that records them
// is asserting an answer nobody has agreed to. The oracle writes floats in
// hexadecimal (`%a`) so that a failure means the arithmetic differed and
// never that the printing did, which makes the question answerable, not
// answered.
//   With this off, float observations become `absent` rows carrying the
// reason, so the suite stays green and the gap stays visible.
#ifndef D_CFG_TEST_PARITY_RECORD_FLOAT
    #define D_CFG_TEST_PARITY_RECORD_FLOAT 1
#endif  // D_CFG_TEST_PARITY_RECORD_FLOAT

// D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH
//   knob: record the width of size_t alongside each size value (1, the
// default).
//   On is what lets one record be compared across data models: without the
// width, an LP64 and an ILP32 run differ at every large number for a reason
// that is not a bug, or, worse, agree at every small one while the type
// underneath silently differs. Turn it off only when both faces are known to
// share a data model and the extra column is noise.
#ifndef D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH
    #define D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH 1
#endif  // D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH

// D_CFG_TEST_PARITY_RECORD_LAYOUT
//   knob: record sizeof, alignof and offsetof observations (1, the default).
//   These are the layout law mechanised: asserting size and offset separately
// in each dialect proves each side self-consistent, and only a recorded
// comparison proves they agree. Turn it off for a suite that compares two
// builds of the same language, where layout cannot differ and the rows are
// noise.
#ifndef D_CFG_TEST_PARITY_RECORD_LAYOUT
    #define D_CFG_TEST_PARITY_RECORD_LAYOUT 1
#endif  // D_CFG_TEST_PARITY_RECORD_LAYOUT

// D_CFG_TEST_PARITY_RECORD_BYTES
//   knob: record byte-buffer observations as hex (1, the default).
//   These are the largest rows in a record by a wide margin: a 4 KiB buffer
// becomes an 8 KiB line. Turn it off for a smoke suite that wants shapes and
// statuses rather than payloads; the byte rows become `absent` and the row
// set is unchanged.
#ifndef D_CFG_TEST_PARITY_RECORD_BYTES
    #define D_CFG_TEST_PARITY_RECORD_BYTES 1
#endif  // D_CFG_TEST_PARITY_RECORD_BYTES


// 1.3    Sizes
//------------------------------------------------------------------------------
// D_CFG_TEST_PARITY_PATH_MAX
//   knob: the longest fully-qualified observation path a recorder will build,
// in bytes. Default 256.
//   Fixed rather than grown, because the oracle allocates nothing. A path that
// overflows is truncated and marked rather than silently shortened, so
// raising this is a response to seeing the mark, not a precaution against it.
#ifndef D_CFG_TEST_PARITY_PATH_MAX
    #define D_CFG_TEST_PARITY_PATH_MAX 256
#endif  // D_CFG_TEST_PARITY_PATH_MAX


// 1.4    The wire grammar
//------------------------------------------------------------------------------
// two streams compared by `diff` must agree about all three of these. They are
// configurable because a project embedding the record in another format may
// need a different delimiter, not because they are a matter of taste.

// D_CFG_TEST_PARITY_DELIM
//   knob: the field delimiter, as a character literal. Default '|'.
//   It must be a byte the escape rule can quote, and it must not be a decimal
// digit, a hex digit, or '-', all of which appear unescaped inside encoded
// values.
#ifndef D_CFG_TEST_PARITY_DELIM
    #define D_CFG_TEST_PARITY_DELIM '|'
#endif  // D_CFG_TEST_PARITY_DELIM

// D_CFG_TEST_PARITY_ESCAPE
//   knob: the escape byte, as a character literal. Default '\\'.
//   Exactly three sequences exist (the delimiter, a newline, and the escape
// itself), so the encoding is total and its inverse is obvious even though
// nothing in the framework computes it.
#ifndef D_CFG_TEST_PARITY_ESCAPE
    #define D_CFG_TEST_PARITY_ESCAPE '\\'
#endif  // D_CFG_TEST_PARITY_ESCAPE

// D_CFG_TEST_PARITY_VERSION
//   knob: the grammar version, emitted as the first row of every stream.
// Default 1.
//   Two streams with different versions are not comparable, and emitting it
// first means `diff` says so on line 1 rather than producing a screenful of
// spurious differences. Bump it when the grammar changes, never for a content
// change.
#ifndef D_CFG_TEST_PARITY_VERSION
    #define D_CFG_TEST_PARITY_VERSION 1
#endif  // D_CFG_TEST_PARITY_VERSION


// 1.5    Strictness
//------------------------------------------------------------------------------
// D_CFG_TEST_PARITY_STRICT
//   knob: treat a truncated path or a refused sink as a hard failure of the
// run (1, the default) rather than a marked row (0).
//   On is right for CI: a record that silently lost rows compares equal to
// another record that lost the same rows, so a truncation that affects both
// faces is invisible to `diff`. The recorder's own failure flag is what
// catches it, and strictness is what makes that flag fail the build.
//   Off is for interactive use, where a partial record is more useful than no
// record.
#ifndef D_CFG_TEST_PARITY_STRICT
    #define D_CFG_TEST_PARITY_STRICT 1
#endif  // D_CFG_TEST_PARITY_STRICT


// 1.6    Validation of the knobs
//------------------------------------------------------------------------------
#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY)
    #error "D_CFG_TEST_PARITY must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY_RECORD_FLOAT)
    #error "D_CFG_TEST_PARITY_RECORD_FLOAT must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH)
    #error "D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY_RECORD_LAYOUT)
    #error "D_CFG_TEST_PARITY_RECORD_LAYOUT must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY_RECORD_BYTES)
    #error "D_CFG_TEST_PARITY_RECORD_BYTES must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_TEST_PARITY_STRICT)
    #error "D_CFG_TEST_PARITY_STRICT must be 0 or 1"
#endif

#if ( D_CFG_NORM(D_CFG_TEST_PARITY_PATH_MAX) < 64 )
    #error "D_CFG_TEST_PARITY_PATH_MAX must be at least 64 bytes"
#endif

#if ( D_CFG_NORM(D_CFG_TEST_PARITY_VERSION) < 1 )
    #error "D_CFG_TEST_PARITY_VERSION must be at least 1"
#endif


// 1.7    Derived values
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_PARITY
//   internal: 1 when the oracle is compiled. Everything else in this file is
// meaningless when it is 0, and the kernel's declarations are gated on it.
#if D_CFG_IS_ON(D_CFG_TEST_PARITY)
    #define D_INTERNAL_TEST_PARITY 1
#else
    #define D_INTERNAL_TEST_PARITY 0
#endif

// D_INTERNAL_TEST_PARITY_FLOAT
//   internal: the float recording gate, a strict 0/1 for use in `#if`, and
// ANDed with the master switch so a module tests one symbol.
#if ( D_INTERNAL_TEST_PARITY &&                                                \
      D_CFG_IS_ON(D_CFG_TEST_PARITY_RECORD_FLOAT) )
    #define D_INTERNAL_TEST_PARITY_FLOAT 1
#else
    #define D_INTERNAL_TEST_PARITY_FLOAT 0
#endif

// D_INTERNAL_TEST_PARITY_SIZE_WIDTH
//   internal: the size-width recording gate, as D_INTERNAL_TEST_PARITY_FLOAT.
#if ( D_INTERNAL_TEST_PARITY &&                                                \
      D_CFG_IS_ON(D_CFG_TEST_PARITY_RECORD_SIZE_WIDTH) )
    #define D_INTERNAL_TEST_PARITY_SIZE_WIDTH 1
#else
    #define D_INTERNAL_TEST_PARITY_SIZE_WIDTH 0
#endif

// D_INTERNAL_TEST_PARITY_LAYOUT
//   internal: the layout recording gate, as D_INTERNAL_TEST_PARITY_FLOAT.
#if ( D_INTERNAL_TEST_PARITY &&                                                \
      D_CFG_IS_ON(D_CFG_TEST_PARITY_RECORD_LAYOUT) )
    #define D_INTERNAL_TEST_PARITY_LAYOUT 1
#else
    #define D_INTERNAL_TEST_PARITY_LAYOUT 0
#endif

// D_INTERNAL_TEST_PARITY_BYTES
//   internal: the byte-buffer recording gate, as D_INTERNAL_TEST_PARITY_FLOAT.
#if ( D_INTERNAL_TEST_PARITY &&                                                \
      D_CFG_IS_ON(D_CFG_TEST_PARITY_RECORD_BYTES) )
    #define D_INTERNAL_TEST_PARITY_BYTES 1
#else
    #define D_INTERNAL_TEST_PARITY_BYTES 0
#endif

// D_INTERNAL_TEST_PARITY_STRICT
//   internal: D_CFG_TEST_PARITY_STRICT as a strict 0/1: 1 fails the run on a
// truncated path or a refused sink, 0 marks the row and goes on. Unlike the
// recording gates it is not ANDed with the master switch.
#if D_CFG_IS_ON(D_CFG_TEST_PARITY_STRICT)
    #define D_INTERNAL_TEST_PARITY_STRICT 1
#else
    #define D_INTERNAL_TEST_PARITY_STRICT 0
#endif

// D_INTERNAL_TEST_PARITY_PATH_MAX
//   internal: D_CFG_TEST_PARITY_PATH_MAX, passed through after validation so
// the kernel reads one name and carries no default of its own.
#define D_INTERNAL_TEST_PARITY_PATH_MAX D_CFG_TEST_PARITY_PATH_MAX

// D_INTERNAL_TEST_PARITY_DELIM
//   internal: D_CFG_TEST_PARITY_DELIM, passed through after validation.
#define D_INTERNAL_TEST_PARITY_DELIM D_CFG_TEST_PARITY_DELIM

// D_INTERNAL_TEST_PARITY_ESCAPE
//   internal: D_CFG_TEST_PARITY_ESCAPE, passed through after validation.
#define D_INTERNAL_TEST_PARITY_ESCAPE D_CFG_TEST_PARITY_ESCAPE

// D_INTERNAL_TEST_PARITY_VERSION
//   internal: D_CFG_TEST_PARITY_VERSION, passed through after validation.
#define D_INTERNAL_TEST_PARITY_VERSION D_CFG_TEST_PARITY_VERSION


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_PARITY_H
