/*******************************************************************************
* djinterp [test]                                                   test_event.h
*
*   The DTest event module: the observation record, the lifecycle alphabet,
* each summand's payload signature, and a dispatch table over both.  Compiled
* by both C and C++.
*
*   Two things in one file, and the seam is deliberate. This module is the merge
* of two files that shared a name and shared nothing else. Both halves are kept
* whole and the join is named rather than blended, because a reader who needs
* one of them should be able to see where the other begins:
*
*     The record (section 2) is `struct dj_test_event` - an {id, status,
*     message} observation, plain data, built by one constructor.  It was
*     extracted from test_common.h so that module could be event-agnostic,
*     then had no home for two revisions.  This is the home.
*
*     The alphabet (section 3 onward) is the thirteen lifecycle summands, their
*     payload signatures, and the dispatch table that fires them.  It was
*     test_event_common.h.
*
*   They do not refer to each other. The record does not know a kind exists;
* dispatch does not carry a record. The one thing they share is a rule - an
* out-of-range status is stored as `error` - and section 8.1 is where that is
* now stated once instead of twice.
*
*   What was coalesced, and what was deliberately not. test_event.hpp declares
* thirteen lifecycle tags through the D_EVENT family from
* core/event/event_common.hpp. In that subsystem an event is not an instance but
* a type - a tag carrying a nested `payload_type` (a std::tuple of value
* domains) and a `name()` - and, in its own words, "the type is the
* registration".
*
*   Two different things are wrapped up in that sentence and they coalesce
* differently:
*
*     The alphabet is data.  Thirteen summands, each with a name, an arity, and
*     an ordered list of payload domains.  That is a signature - the F of
*     F_test - and it is the thing every walker, handler and reporter in the
*     framework agrees about.  It lives here.
*
*     Tag-as-type is notation.  Registration by declaration, tuple payloads,
*     and bind-time compatibility checking are how C++ spells the alphabet;
*     they are not what the alphabet means.  Per goals §11 and the decision
*     log - "notation is not semantics", "C needs the object, not the
*     notation" - C gets the signature table and a switch, and the tags stay
*     in the C++ face, unchanged at every call site.
*
*   The open alphabet is open in both forks and checked in neither. A user tag
* declared with D_TEST_EVENT needs no enrolment call in C++; in C it takes a
* kind id at or above D_TEST_EVENT_KIND_COUNT and a context its listeners
* understand. An earlier revision claimed C recovered at runtime what C++
* rejects at bind time - "enforcement differs between the languages; behaviour
* does not" - via a signature table and a mismatch return. That was not true
* even then: a user tag had no way to add a table row, so its payload was
* validated against nothing and its arguments were silently discarded. The claim
* is withdrawn rather than restated. What C++ still has is each tag's tuple size
* asserted against section 5's arity macro at compile time; what C has is the
* contract in section 4.
*
*   There is no dependency on the event subframework.
* core/event/event_common.hpp is absent from the working set, and step C's
* handoff records event_dispatcher.hpp as absent too - while noting that
* test_counter and DTestTimer were both written to accept a bridge that nothing
* yet supplies.
*
*   This module is that bridge's kernel half, and it is written so that the
* absence stays a gap rather than becoming a guess.  Nothing here reconstructs
* D_EVENT, event_traits, or verdict.  When event_common.hpp surfaces, the C++
* face's thirteen tags re-derive from D_EVENT and gain a `kind` constant; every
* declaration in this file is untouched.  If instead the real subframework
* turns out to disagree with the signature table below, that is a divergence
* to report, and the parity body is what will find it.
*
*   The signature is claimed twice, on purpose. Every arity appears both as a
* macro (D_TEST_EVENT_ARITY_*, usable in #if and in a static assertion) and as a
* switch inside d_test_event_arity(). That is redundant and it is the point:
* roadmap §3's corollary is that wherever two mechanisms answer one question,
* their agreement is itself a parity property, and it is the one an author is
* most likely to assume. The .c ties them with D_STATIC_ASSERT; the parity body
* records both halves; and the C++ face additionally asserts each macro against
* std::tuple_size<payload_type>, so a tag whose tuple grows a domain without the
* table learning about it fails to compile.
*
*   Two mechanisms now, not three.  A tuple that disagrees with the table is a
* compile error and a table that disagrees with itself is a static assertion in
* the .c.  The third - a fire-site check that a payload's slots matched the
* signature - went with the slots, and section 4 says what that cost.
*
*   Storage is the caller's. The listener array is borrowed, never owned, never
* grown - the pattern step C made binding for this half of the relay, and which
* dj_pack_sink, d_archive_extract and counter.h's counters already use.
* d_test_dispatch_on returns full rather than reallocating. A suite's listener
* count is a property of the suite, which is written down, so the bound is
* knowable.
*
*   Dispatch order is bind order, and is recorded. Listeners for one kind fire
* in the order they were bound. This is a contract rather than an implementation
* detail: an event stream is only comparable across two forks if its order is a
* function of the inputs, and a handler that fired in table order would reorder
* the moment either fork's binding sequence changed. Each listener carries the
* sequence number it was issued, so the order is recoverable from the table
* alone and a parity body can record it directly rather than inferring it from
* side effects.
*
*   It is not configurable, and the knob that said it was is gone.
* D_CFG_TEST_EVENT_STABLE_ORDER was defined, validated and normalised into
* D_INTERNAL_TEST_EVENT_STABLE_ORDER, which nothing read - so the off path
* compiled clean, produced identical object code, and read as supported.  The
* operation it offered to switch off is the one the parity law rests on.  It
* was deleted rather than wired, on the same argument rev08 makes for
* D_CFG_EVENT_TABLE_ORDERED_ITERATION.  Deleting it changed no behaviour,
* because it never had any.
*
* HOW TO USE
* ----------
*   Initialize a dispatch over caller-provided listener storage, bind listeners
* per event kind, and fire:
*
*     struct dj_test_dispatch dispatch = D_TEST_DISPATCH_INIT;
*
*     d_test_dispatch_bind_listeners(&dispatch, storage, capacity);
*     d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_FAILED, fn, ctx);
*     d_test_dispatch_fire(&dispatch, &payload);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Set before dconfig.h is included, or with -D; each defaults in
* modules/test/config/c/cfg_test_event.h: D_CFG_TEST_EVENT_ID_TYPE and
* D_CFG_TEST_EVENT_MAX_LISTENERS.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_event.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.31
*                                                            revised: 2026.12.24
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TYPES FROM CONFIGURATION
    ------------------------
2.  THE OBSERVATION RECORD
    ----------------------
3.  THE ALPHABET
    ------------
4.  PAYLOAD
    -------
5.  THE SIGNATURE TABLE, CLAIMED AT COMPILE TIME
    --------------------------------------------
6.  DISPATCH
    --------
    1.  The verdict set
    2.  Listeners and the table
7.  LAYOUT ASSERTIONS
    -----------------
8.  OPERATIONS
    ----------
    1.  The record
    2.  The alphabet
    3.  Payload construction
    4.  Dispatch
*/

#ifndef DJINTERP_C_TEST_EVENT_H
#define DJINTERP_C_TEST_EVENT_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../../c/djinterp.h"         // framework root
#include "../config/c/cfg_test_event.h"  // D_CFG_TEST_EVENT_*
#include "./test_common.h"               // dj_test_status, is_valid
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, RE_STD_HAS_INT64


//   the framework root above is load-bearing, not conventional. This header
// used to open with
//
//     #if !defined(D_EXTERN_C_BEGIN)
//         #error "<this file> needs D_EXTERN_C_BEGIN; define it or set ..."
//     #endif
//
// and revision.md §8 removed it: the macro is assumed present-or-empty. That
// trades a compile-time diagnostic naming this file for a link error naming
// nothing, so djinterp.h must stay mandatory and first here. Moving it, or
// letting it become conditional, is how a caller ends up debugging a missing
// symbol three headers away from the cause.
//
//   One config, one module. This header includes cfg_test_event.h and not the
// cfg_test.h umbrella: the umbrella exists for consumers who want every DTest
// knob at once, and a module reaching for it would rebuild, one include at a
// time, the four-module config that rev13 split apart.

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES FROM CONFIGURATION
//==============================================================================
//   first in the file, and deliberately. A knob originates in cfg_test_event.h
// with a default and a validation block; the typedef that turns it into a type
// belongs in the module that owns the type, so a reader looking for
// dj_test_event_id finds it in the file that uses it rather than in a config
// header three directories away.
//
//   The D_TEST_EVENT_ID_TYPE roll-up alias that used to sit between these two
// is gone. It renamed one macro to another and put the answer in a third
// file; nothing read it except this typedef.

// D_INTERNAL_TEST_EVENT_ID_DEFAULT
//   macro: the knob's default, settled here, where the unit's integers are
// known: uint64_t, or uint32_t where the unit has no 64-bit integer.
#if RE_STD_HAS_INT64
    #define D_INTERNAL_TEST_EVENT_ID_DEFAULT uint64_t
#else
    #define D_INTERNAL_TEST_EVENT_ID_DEFAULT uint32_t
#endif  // RE_STD_HAS_INT64

// dj_test_event_id
//   type: a lightweight numeric identifier for a lifecycle event.
//
//   The width comes from the config. This was size_t, so it followed the data
// model: 8 bytes on LP64, 4 on ILP32. That is the platform-varying layout
// dconfig 6.2 forbids, inside a struct two forks must agree on byte for byte.
// It is now D_CFG_TEST_EVENT_ID_TYPE, defaulting to uint64_t: identical on the
// common target, a stated choice on the others. On a 32-bit target this widens
// the field; set uint32_t to keep the old size. A unit with no 64-bit integer
// defaults to uint32_t (D_INTERNAL_TEST_EVENT_ID_DEFAULT, above).
//
//   Code names dj_test_event_id, never the underlying type. Writing uint64_t
// where this is meant compiles today and breaks silently the moment the knob
// is changed, which is the one thing the mechanism exists to prevent.
typedef D_CFG_TEST_EVENT_ID_TYPE dj_test_event_id;

D_STATIC_ASSERT(((dj_test_event_id)-1) > 0,
                "dj_test_event_id: D_CFG_TEST_EVENT_ID_TYPE must name an "
                "unsigned integer type");
D_STATIC_ASSERT( ( (sizeof(dj_test_event_id) == 1)  ||
                   (sizeof(dj_test_event_id) == 2)  ||
                   (sizeof(dj_test_event_id) == 4)  ||
                   (sizeof(dj_test_event_id) == 8) ),
                "dj_test_event_id: width must be 1, 2, 4 or 8 bytes");


//==============================================================================
// 2.  THE OBSERVATION RECORD
//==============================================================================
//   independent of everything below it. A module that wants to record what
// happened to a node needs this and none of the alphabet; a module that
// dispatches needs the alphabet and none of this.

// dj_test_event
//   struct: what happened, in what state, with an optional message. Plain
// data, trivially copyable, identical under both languages.
//
//   Not to be confused with struct dj_test_event_payload (section 4). This is
// an observation: one id, one status, one message, recorded after the fact.
// That is a fired event's arguments. They share a prefix and nothing else,
// which is exactly why the two files that held them collided by name and not
// by content.
struct dj_test_event
{
    dj_test_event_id event;
    int32_t          status;   // a dj_test_status value
    const char*      message;  // borrowed; may be null
    const void*      context;  // borrowed; may be null; see below
};

// D_TEST_EVENT_INIT
//   macro: an empty event: id 0, pending, no message, no context.
#define D_TEST_EVENT_INIT                                                      \
{                                                                              \
    (dj_test_event_id)0, D_TEST_STATUS_PENDING,                                \
    (const char*)0, (const void*)0                                             \
}

//   `status` is int32_t rather than the enum, for the reason compress_common.h
// gives at length: a struct member declared with an enum type has an
// implementation-defined size, and C and C++ may resolve it differently for
// one declaration. Assigning `DTestStatus::passed` to it is an ordinary
// conversion, so no call site changes.
//
//   `context` is arbitrary, and its meaning comes from `event`. It carries
// whatever the producer wants a receiver to have and the other three fields
// cannot hold. There is no tag, no size, no descriptor: the receiver is
// expected to know the presence, absence, type, number and order of whatever
// is behind the pointer, from the event id alone. Section 4's payload carries
// the same contract, stated separately because the two structs are
// independent.
//
//   The cost, named here rather than discovered later. An address is on the
// parity kernel's closed list of unrecordable things, so a parity body cannot
// compare two forks' `context`, only whether one was present. Two forks
// differing only in what they hang here are, to the oracle, identical. That is
// fine for something that is the producer's private business; it is not fine
// for anything the differential is meant to catch, and putting the latter here
// hides it silently.
//
//   Borrowed, and const. The record does not own it, free it, dereference it,
// or write through it. Lifetime is the producer's problem, and a record
// outliving what its context points at is this field's one failure mode.
//
//   The `context` in struct dj_test_listener (section 6) is unrelated. That
// one is a listener's own mutable state, handed back to it at every call; this
// one is an event's arguments. Two different things share the word.
//
//   Why the message field stays a const char*. The archive layer uses
// dj_pack_text, pointer plus length, because a ZIP comment may contain a NUL.
// An event message may not: it is a literal or a static string, it is never
// sliced, and every one of the eleven consumers treats it as a C string today.
// Changing it would be a surface change with no failure mode behind it. The
// convention is not universal, and this is the place to say which side of it
// this module sits on.


//==============================================================================
// 3.  THE ALPHABET
//==============================================================================
//   the thirteen built-in lifecycle summands, in the order test_event.hpp
// declares them. Values are pinned: a kind is recorded in a parity stream and
// crosses the DTest bridge, so a renumbering is a wire change.
//
//   The enumerators below are the C spelling. Each summand's name is the one
// in test_event_names.h ("test.test_failed"): d_test_event_kind_name returns
// it, and the C++ tag's name() is the same literal, so the two languages
// print, bind and hash one name. Two spellings of one summand was a divergence
// waiting to happen; one table both faces read ends it, and the parity test
// holds it.

// dj_test_event_kind
//   enum: the built-in lifecycle summands; a user tag takes a kind at or above
// D_TEST_EVENT_KIND_COUNT.
enum dj_test_event_kind
{
    D_TEST_EVENT_SESSION_START  = 0,
    D_TEST_EVENT_SESSION_END    = 1,
    D_TEST_EVENT_MODULE_START   = 2,
    D_TEST_EVENT_MODULE_END     = 3,
    D_TEST_EVENT_TEST_START     = 4,
    D_TEST_EVENT_TEST_END       = 5,
    D_TEST_EVENT_TEST_PASSED    = 6,
    D_TEST_EVENT_TEST_FAILED    = 7,
    D_TEST_EVENT_TEST_SKIPPED   = 8,
    D_TEST_EVENT_TEST_ERROR     = 9,
    D_TEST_EVENT_STATUS_CHANGE  = 10,
    D_TEST_EVENT_LISTENER_THREW = 11,
    D_TEST_EVENT_CHECK_FAILED   = 12
};

//   what each kind's `context` points at. This table is the contract of
// section 4: a receiver knows a kind's arguments from the kind, and this is
// where it knows them from. Nothing enforces it (section 4 says why that is
// deliberate and what it costs), so it is the one comment in this header that
// must not be allowed to drift. `arity` is the count in the same row, and
// section 5's macro half is asserted against the C++ tuples, so the number is
// checked even though the types are not.
//
//     kind                 arity   context points at
//     -------------------  -----   -----------------------------------------
//     session_start         0     null
//     session_end           2     { size_t passed; size_t failed; }
//     module_start          1     the node, directly
//     module_end            1     the node, directly
//     test_start            1     the node, directly
//     test_end              1     the node, directly
//     test_passed           1     the node, directly
//     test_failed           1     the node, directly
//     test_skipped          1     the node, directly
//     test_error            2     { const void* node; const char* text; }
//     status_change         3     { const void* node; int32_t before, after; }
//     listener_threw        2     { const char* event_name; const char* what; }
//     check_failed          5     { const void* node; const char* text;
//                                   const char* message; const char* file;
//                                   int line; } (the C face's
//                                   dj_test_suite_event_check)
//
//   A `text` may be null; the alphabet says on_test_error's message is
// optional. The two status values in status_change are dj_test_status values
// and should be passed through d_test_status_or_error, which is the rule
// d_test_event_make applies and the reason it lives in test_common.h rather
// than in either caller.

// D_TEST_EVENT_KIND_COUNT
//   constant: the number of built-in summands. Also the first kind id
// available to a user tag: the alphabet is open, so this is a boundary rather
// than a maximum.
#define D_TEST_EVENT_KIND_COUNT 13

//   two summands are not node-scoped. DOnSessionStart and on_session_end
// bracket the run and carry no node, and DOnListenerThrew carries two strings
// and no node at all: it reports a failure in the dispatch machinery, so
// binding it to a node would suggest the node was at fault. A signature table
// that assumed "every event carries a node" would be wrong about three of
// thirteen, which is why the table is explicit.


//==============================================================================
// 4.  PAYLOAD
//==============================================================================

// dj_test_event_payload
//   struct: a fired event: its kind, and a pointer to its arguments.
// Trivially copyable and identical under both languages.
struct dj_test_event_payload
{
    int32_t     kind;     // an enum dj_test_event_kind value
    const void* context;  // borrowed; the kind says what is behind it
};

//   the receiver knows. There is no arity, no domain tag, no size, and no
// descriptor. `kind` names the summand; the presence, absence, type, number
// and order of whatever `context` points at follow from that and are the
// receiver's to know. A listener bound to DOnStatusChange is bound to it
// precisely because it knows what DOnStatusChange carries.
//
//   This replaced a three-slot tagged array, and the trade is worth stating
// because the thing removed looked like a safety net. The old payload was 104
// bytes: three 32-byte slots each holding a domain tag plus five members of
// which exactly one was ever live, and it was validated at every fire against
// a signature table. What that bought, measured rather than assumed:
//
//     The check was vacuous. Every constructor stamped its domains from the
//     table, and the validator compared them against the table, so the two
//     agreed by construction. It could only fail on a payload assembled by
//     hand, which was not an API path.
//
//     The constructors dropped arguments silently. Each stored a value only
//     `if` the slot's domain matched, so d_test_event_counts on a node-shaped
//     kind discarded both counts, returned a payload, and passed validation.
//     The machinery checked shape and never checked that anything was stored,
//     which is the mistake a caller actually makes.
//
//     The open alphabet did not work. A user tag was documented to "supply
//     its own signature row"; there was no API to supply one, the table was
//     static in the .c, and d_test_event_node on kind 12 returned arity 0 with
//     the pointer discarded, and passed validation.
//
//   So the slots were paying 104 bytes and a silent-discard bug for a check
// that could not catch the realistic error and a generality that was not
// implemented. A pointer the receiver understands is smaller, honest about
// having no runtime guarantee, and cannot drop what it is given.
//
//   What was genuinely lost, so it is not rediscovered as a surprise: a parity
// body could previously walk any payload generically ("kind 10, slot1
// STATUS=1, slot2 STATUS=4") without knowing the kind. It now needs a per-kind
// decoder. The twelve-way switch did not disappear; it moved out of the table
// (data, auditable) and into the recorder (code). The arity table in section 5
// survives partly to keep half of that claim checkable.
//
//   No argument structs are declared here, and that is the point of the
// contract. Four were, briefly, one per multi-argument shape, and they bought
// nothing the contract does not already give away. A struct with no tag, no
// size and nothing checking it is a comment that occupies a name: the compiler
// never compares a producer's struct to a consumer's cast, so the agreement was
// always by reading, and a declaration only made the reading feel enforced.
// Four names in a shared namespace, for that.
//
//   The shapes are written down in section 3 instead, in the alphabet's own
// comment column, beside the arity each already carried. One place says what a
// kind is, how many arguments it takes, and what they are, rather than a
// comment pointing at a struct in another section that a caller must then
// match by hand anyway.
//
//   A caller declares what it needs, at the fire site:
//
//       struct { const void* node; int32_t before; int32_t after; } a;
//       a.node   = node;
//       a.before = d_test_status_or_error(before);
//       a.after  = d_test_status_or_error(after);
//
//       struct dj_test_event_payload p =
//           d_test_event_payload_make(D_TEST_EVENT_STATUS_CHANGE, &a);
//       d_test_dispatch_fire(&dispatch, &p);
//
//   And the cost is real, so it is stated rather than left to be found. A
// producer and a consumer in different translation units now agree because
// both read section 3 correctly, not because both included one declaration.
// Reorder the members in one of them and it is undefined behaviour with
// nothing to catch it: no warning, no assertion, no mismatch. That is a
// further step down the same road this section already took, taken
// deliberately: the enforcement was already gone, and what is removed here is
// the appearance of it.
//
//   Eight of the twelve need nothing at all. The node-scoped kinds point
// `context` straight at the node, and DOnSessionStart carries null.


//==============================================================================
// 5.  THE SIGNATURE TABLE, CLAIMED AT COMPILE TIME
//==============================================================================
//   the macro half. Usable in #if, in a static assertion, and, in the C++ face,
// against std::tuple_size<payload_type>. d_test_event_arity is the runtime half
// of the same claim, and the two are tied in the .c.

// D_TEST_EVENT_ARITY_SESSION_START
//   constant: the arity of D_TEST_EVENT_SESSION_START: none.
#define D_TEST_EVENT_ARITY_SESSION_START  0

// D_TEST_EVENT_ARITY_SESSION_END
//   constant: the arity of D_TEST_EVENT_SESSION_END: the passed and failed
// counts.
#define D_TEST_EVENT_ARITY_SESSION_END    2

// D_TEST_EVENT_ARITY_MODULE_START
//   constant: the arity of D_TEST_EVENT_MODULE_START: the node.
#define D_TEST_EVENT_ARITY_MODULE_START   1

// D_TEST_EVENT_ARITY_MODULE_END
//   constant: the arity of D_TEST_EVENT_MODULE_END: the node.
#define D_TEST_EVENT_ARITY_MODULE_END     1

// D_TEST_EVENT_ARITY_TEST_START
//   constant: the arity of D_TEST_EVENT_TEST_START: the node.
#define D_TEST_EVENT_ARITY_TEST_START     1

// D_TEST_EVENT_ARITY_TEST_END
//   constant: the arity of D_TEST_EVENT_TEST_END: the node.
#define D_TEST_EVENT_ARITY_TEST_END       1

// D_TEST_EVENT_ARITY_TEST_PASSED
//   constant: the arity of D_TEST_EVENT_TEST_PASSED: the node.
#define D_TEST_EVENT_ARITY_TEST_PASSED    1

// D_TEST_EVENT_ARITY_TEST_FAILED
//   constant: the arity of D_TEST_EVENT_TEST_FAILED: the node.
#define D_TEST_EVENT_ARITY_TEST_FAILED    1

// D_TEST_EVENT_ARITY_TEST_SKIPPED
//   constant: the arity of D_TEST_EVENT_TEST_SKIPPED: the node.
#define D_TEST_EVENT_ARITY_TEST_SKIPPED   1

// D_TEST_EVENT_ARITY_TEST_ERROR
//   constant: the arity of D_TEST_EVENT_TEST_ERROR: the node and its text.
#define D_TEST_EVENT_ARITY_TEST_ERROR     2

// D_TEST_EVENT_ARITY_STATUS_CHANGE
//   constant: the arity of D_TEST_EVENT_STATUS_CHANGE: the node and the status
// before and after.
#define D_TEST_EVENT_ARITY_STATUS_CHANGE  3

// D_TEST_EVENT_ARITY_LISTENER_THREW
//   constant: the arity of D_TEST_EVENT_LISTENER_THREW: the event's name and
// what was thrown.
#define D_TEST_EVENT_ARITY_LISTENER_THREW 2

// D_TEST_EVENT_ARITY_CHECK_FAILED
//   constant: the arity of D_TEST_EVENT_CHECK_FAILED: the node, the check's
// text, its message, its file and its line.
#define D_TEST_EVENT_ARITY_CHECK_FAILED   5


//==============================================================================
// 6.  DISPATCH
//==============================================================================

// 6.1    The verdict set
//------------------------------------------------------------------------------
//   adopted from core/event/event_common.h rather than invented. That header
// declares `enum dj_verdict { D_VERDICT_PASS = 0, D_VERDICT_CONSUME = 1 }` and
// documents the law: "consume is the left zero". The values are adopted; the
// name is DTest's, and that is a rev13 change with a consequence worth stating.
//
//   It used to be `dj_verdict`, spelled identically to the subframework's,
// under an `#if !defined(D_VERDICT_PASS)` guard so that whichever header was
// included first won and there was never a second definition. With a distinct
// name there is nothing to collide with, so the guard would always be true and
// would document a hazard that no longer exists. It is gone and the enum is
// declared unconditionally.
//
//   And the guard never worked, which is why removing it costs nothing.
// D_VERDICT_PASS is an enumerator, not a macro, so
// `#if !defined(D_VERDICT_PASS)` was invisible to the preprocessor and always
// true: the enum was declared unconditionally the whole time, and had
// event_common.h ever been included the result would have been a redefinition
// error, not the orderly first-one-wins the banner described. An inert guard
// reading as protection, which is rev08's finding in a third shape.
//
//   No cross-check is wired here, and that is deliberate. Tying the two sets
// with a static assertion needs the preprocessor to know whether
// event_common.h was included, and an enumerator cannot tell it that. The
// mechanism would be that header's include guard or a macro it defines,
// neither knowable from here, and guessing one is how a check ends up
// asserting nothing. It is owed, not written; see the log.
//
//   The cost, stated: there are now two spellings of one two-point set when
// both headers are present. They are pinned equal, the listener returns plain
// `int`, and the conversion at the bridge is a cast that changes no bits.
//
//   This was step D's one wrong call, and it was mine. Step D ruled the verdict
// "a face concern" and gave the listener a void return. It is not a face
// concern: a two-point set with a left annihilator is a monoid, and dispatch
// is a fold over it, which is semantics, and belongs in the kernel by exactly
// the argument step D used to put the alphabet there. With a void return the
// dispatcher could not halt propagation at all, so `consume` was unreachable
// and the subsystem's central law was unimplementable.
//
//   It is the same error I caught in F's tree decision at step G: a monoid
// assumed away, and the collapsed form silently keeps only one branch. I made
// it two steps before I caught someone else making it.

// dj_test_verdict
//   enum: what a listener returns: pass lets dispatch go on, consume halts it.
enum dj_test_verdict
{
    D_TEST_VERDICT_PASS    = 0,
    D_TEST_VERDICT_CONSUME = 1
};

D_STATIC_ASSERT(D_TEST_VERDICT_PASS == 0,
                "dj_test_verdict: pass must be 0 - it is the fold's identity");
D_STATIC_ASSERT(D_TEST_VERDICT_CONSUME == 1,
                "dj_test_verdict: consume must be 1");

//   the values are pinned against the subframework's by documentation only,
// until the mechanism above exists. Both are 0 and 1; a renumbering on either
// side is currently a silent reinterpretation at the bridge.

// D_TEST_VERDICT_CONSUMED
//   macro: true if a verdict halts propagation. The C spelling of
// event_common.hpp's `consumed`, so a dispatch loop reads the same in both
// languages.
#define D_TEST_VERDICT_CONSUMED(_v) ((int)(_v) == (int)D_TEST_VERDICT_CONSUME)

// D_TEST_VERDICT_COMBINE
//   macro: the monoid operation. `consume` is the left zero, so once a listener
// consumes, nothing after it can restore propagation. Written out rather than
// inlined at the fold site because it is the law, and a law stated once is a
// law that can be recorded.
#define D_TEST_VERDICT_COMBINE(_acc, _next)                                    \
    (D_TEST_VERDICT_CONSUMED(_acc) ? (int)D_TEST_VERDICT_CONSUME : (int)(_next))

// 6.2    Listeners and the table
//------------------------------------------------------------------------------
// dj_test_listener_fn
//   function pointer: notified when a bound kind fires. Takes the payload by
// const pointer rather than by value: a listener has no reason to own a copy.
//
//   A listener returns a verdict. `pass` lets dispatch continue to the next
// bound listener; `consume` halts it. See section 6.1 for why this is not, as
// step D claimed, a face concern.
//
//   A listener that has no opinion returns D_TEST_VERDICT_PASS, which is the
// fold's identity, so the common case costs one `return 0`.
typedef int (*dj_test_listener_fn)(
    void*                               _context,
    const struct dj_test_event_payload* _payload
);

// dj_test_listener
//   struct: one binding. `order` is the sequence number issued at bind time
// and is what makes dispatch order recoverable from the table; see the
// banner.
struct dj_test_listener
{
    dj_test_listener_fn notify;
    void*               context;
    int32_t             kind;
    int32_t             order;
};

// dj_test_dispatch
//   struct: the listener table: borrowed storage, a bind counter, and the
// running totals a parity body reads.
struct dj_test_dispatch
{
    struct dj_test_listener* listeners;   // borrowed, never owned
    size_t                   count;
    size_t                   capacity;

    size_t                   fired;       // events accepted and dispatched
    size_t                   delivered;   // listener invocations
    size_t                   rejected;    // payloads refused: NULL, or a
                                          // negative kind
    size_t                   consumed;    // fires halted by a listener
    int32_t                  last_kind;   // -1 when nothing has fired
    int32_t                  next_order;
};

// dj_test_dispatch_result
//   enum: the outcome of a dispatch operation. Pinned; recorded by name.
enum dj_test_dispatch_result
{
    D_TEST_DISPATCH_OK      = 0,
    D_TEST_DISPATCH_FULL    = 1,  // no room in the caller's array
    D_TEST_DISPATCH_INVALID = 2   // null table, null callback, bad kind
};

// D_TEST_DISPATCH_RESULT_COUNT
//   constant: the number of enumerators in dj_test_dispatch_result.
#define D_TEST_DISPATCH_RESULT_COUNT 3

//   mismatch is gone, and so is D_CFG_TEST_EVENT_VALIDATE_PAYLOAD. It named
// "payload disagrees with the signature", which nothing can now determine: an
// opaque context has no shape to disagree with. Keeping the enumerator would
// have left a value no function returns, and keeping the knob would have left
// one gating a branch that no longer exists: an inert knob reading as
// supported, which is what rev08 and rev11 each deleted rather than kept.
//
//   What C gives up is named, not papered over. The header used to argue that
// C++ rejects a mismatched listener at bind time and C recovers it at runtime,
// so "enforcement differs between the languages; behaviour does not." That
// symmetry is now broken on purpose: C++ still asserts each tag's tuple size
// against section 5's arity macro at compile time, and C checks nothing about
// the context at all. A C fire site that hands DOnStatusChange a counts struct
// is undefined behaviour rather than a returned error. That is the price of
// the contract in section 4, and it is charged to the fire site, which is the
// only place with enough information to avoid it.

// D_TEST_DISPATCH_INIT
//   macro: an empty, unbound dispatch table, as a brace initialiser. Equal in
// every member to what d_test_dispatch_init produces; the parity body records
// both and compares them, because two ways of spelling "empty" that drift
// apart is a defect neither one can see alone.
#define D_TEST_DISPATCH_INIT                                                   \
{                                                                              \
    (struct dj_test_listener*)0, (size_t)0, (size_t)0,                         \
    (size_t)0, (size_t)0, (size_t)0, (size_t)0, -1, 0                          \
}


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================
//   fixed-width members are asserted exactly; everything pointer-bearing is
// asserted for order only, since where the padding lands is a data-model
// property and nothing here reads it.

//   the record. Its offsets are asserted against the id type, not against
// size_t. The assertion read `>= sizeof(size_t)` while the field was size_t;
// with the type configurable that form fails on a correct 32-bit-id build
// under LP64: the assertion wrong, not the struct.
D_STATIC_ASSERT(offsetof(struct dj_test_event, event) == 0,
                "dj_test_event: field drift at event");
D_STATIC_ASSERT(offsetof(struct dj_test_event, status) >=
                    sizeof(dj_test_event_id),
                "dj_test_event: status must follow event");
D_STATIC_ASSERT(sizeof(((struct dj_test_event*)0)->status) == 4,
                "dj_test_event: status must be exactly 32 bits");
D_STATIC_ASSERT(offsetof(struct dj_test_event, context) >
                offsetof(struct dj_test_event, message),
                "dj_test_event: context must follow message");

//   the alphabet. Nothing asserts the argument shapes, because there are no
// argument types to assert about: a caller's local struct is outside this
// header's reach. What was lost with the four structs was three layout
// assertions that only ever checked the four declarations against themselves.
D_STATIC_ASSERT(offsetof(struct dj_test_event_payload, kind) == 0,
                "dj_test_event_payload: field drift at kind");
D_STATIC_ASSERT(offsetof(struct dj_test_event_payload, context) >=
                sizeof(int32_t),
                "dj_test_event_payload: context must follow kind");
D_STATIC_ASSERT(offsetof(struct dj_test_listener, kind) >
                offsetof(struct dj_test_listener, context),
                "dj_test_listener: kind must follow the callback pair");
D_STATIC_ASSERT(offsetof(struct dj_test_dispatch, count) >
                offsetof(struct dj_test_dispatch, listeners),
                "dj_test_dispatch: count must follow listeners");


//==============================================================================
// 8.  OPERATIONS
//==============================================================================

// 8.1    The record
//------------------------------------------------------------------------------
//   d_test_event_make is out of line now, and that was the stated plan. It was
// D_STATIC_INLINE in the extracted record with the reason written down: "this
// function belongs to the event record and moves to DTestEvent when that
// module is done; it is here because that module is not." That module is this
// one, and it is done, so the interim ends: house style §10 restored, and it
// joins the other definitions in the .c instead of being the one that is not
// there.
//
//   The coercion rule is stated here once. A status a caller hands an event
// goes through d_test_status_or_error, and two records of "what happened to
// this node" that disagreed about what an out-of-range status means would be a
// divergence between two of DTest's own modules, which the oracle cannot see,
// because both are on the same side of it.
//
//   One module still disagrees, and it is not this one.
// d_test_object_set_status applies the rule only when
// D_CFG_TEST_OBJECT_VALIDATE_STATUS is 1, so at 0 a node stores 9999 while an
// event built from it stores `error`. That knob is out of this module's scope;
// see the log.

/**
 * @brief Builds an observation record.
 *
 * @note A status outside the dj_test_status set is stored as
 *       D_TEST_STATUS_ERROR, so a malformed event cannot later be mistaken for
 *       a passing one.
 *
 * @param[in] _event    the event's id.
 * @param[in] _status   its status, a dj_test_status value.
 * @param[in] _message  its message, borrowed; may be `NULL`.
 * @param[in] _context  its context, borrowed; may be `NULL`.
 * @return the record.
 */
struct dj_test_event
d_test_event_make(
    dj_test_event_id _event,
    int32_t          _status,
    const char*      _message,
    const void*      _context
);

// 8.2    The alphabet
//------------------------------------------------------------------------------
//   kind_name returns the summand's name from test_event_names.h, the one its
// C++ tag gives; a kind outside the built-in range returns "custom", because a
// user tag's name lives with the user tag and the kernel has nowhere to keep
// it.

/**
 * @brief Names an event kind.
 *
 * @param[in] _kind  the kind.
 * @return the built-in summand's name ("test.test_failed"), a static string,
 *         or "custom" for a kind outside the built-in range.
 */
const char*
d_test_event_kind_name(
    enum dj_test_event_kind _kind
);

/**
 * @brief Gives an event kind's arity, the runtime half of section 5.
 *
 * @param[in] _kind  the kind.
 * @return the number of arguments the kind's context carries, or -1 for a
 *         kind outside the built-in range.
 */
int
d_test_event_arity(
    enum dj_test_event_kind _kind
);

/**
 * @brief Says whether a kind is one of the built-in summands.
 *
 * @param[in] _kind  the kind, as a payload carries it.
 * @return 1 when 0 <= `_kind` < D_TEST_EVENT_KIND_COUNT, else 0.
 */
int
d_test_event_kind_is_builtin(
    int32_t _kind
);

// 8.3    Payload construction
//------------------------------------------------------------------------------
//   one constructor, because there is one shape. The six shape-specific
// constructors are gone with the slots they filled.
//
//   The caller owns the arguments. A payload borrows; it does not copy. Fire is
// synchronous, so a stack temporary in the calling frame is sufficient and is
// the expected form:
//
//       struct { const void* node; int32_t before; int32_t after; } a;
//
//       a.node   = node;
//       a.before = d_test_status_or_error(before);
//       a.after  = d_test_status_or_error(after);
//
//       struct dj_test_event_payload p =
//           d_test_event_payload_make(D_TEST_EVENT_STATUS_CHANGE, &a);
//       d_test_dispatch_fire(&dispatch, &p);
//
//   A listener that retains the payload past the fire retains a pointer into a
// frame that has returned. The old payload carried its scalars inline and so
// survived a copy; this one does not, and that is the one behavioural
// difference a caller can be bitten by.
//
//   Argument builders are present only where building the struct is not merely
// filling it in, which is nowhere now. The node-scoped kinds take the node
// pointer directly, and the other shapes are brace-initialised at the fire
// site.
//
//   d_test_event_status_change is gone. It built DOnStatusChange's arguments
// and applied the coercion rule to both status values, and it existed as a
// function rather than a brace initialiser so that the rule was written in one
// place. Its return type was one of the four structs, so it could not survive
// them.
//
//   The rule did survive, and moved somewhere better: d_test_status_or_error in
// test_common.h. A coercion policy for dj_test_status belongs in the module
// that owns dj_test_status, where all three modules that apply it can reach
// one definition, which is more than the old arrangement managed, since
// d_test_object_set_status never shared it.
//
//   It is the second time this function has been deleted, and the difference
// is the whole point: the first time, no log recorded it and its contents went
// with it, so a later session spent a revision working out what it had been.
// This time the deletion is logged, the reason is here, and the behaviour it
// carried is named and reachable.

/**
 * @brief Builds a payload for a kind and its arguments.
 *
 * @param[in] _kind     the kind.
 * @param[in] _context  its arguments, in the shape section 3 gives the kind;
 *                      borrowed, not copied; may be `NULL`.
 * @post The payload points at `_context`, so it is good only while the
 *       arguments are.
 * @return the payload.
 */
struct dj_test_event_payload
d_test_event_payload_make(
    enum dj_test_event_kind _kind,
    const void*             _context
);

// 8.4    Dispatch
//------------------------------------------------------------------------------
/**
 * @brief Empties a dispatch table and unbinds its storage.
 *
 * @param[out] _dispatch  the table.
 * @post Every member equals D_TEST_DISPATCH_INIT's.
 * @return D_TEST_DISPATCH_OK, or D_TEST_DISPATCH_INVALID when `_dispatch` is
 *         `NULL`.
 */
enum dj_test_dispatch_result
d_test_dispatch_init(
    struct dj_test_dispatch* _dispatch
);

/**
 * @brief Gives a dispatch table the caller's storage for its listeners.
 *
 * @param[in,out] _dispatch  the table.
 * @param[in]     _storage   the listeners' array, borrowed and never grown;
 *                           may be `NULL` only when `_capacity` is 0.
 * @param[in]     _capacity  how many listeners `_storage` holds.
 * @post The table has no listeners bound; its totals and bind counter are
 *       kept. `_storage` must outlive the table's use.
 * @return D_TEST_DISPATCH_OK, or D_TEST_DISPATCH_INVALID when `_dispatch` is
 *         `NULL` or `_storage` is `NULL` with a capacity.
 */
enum dj_test_dispatch_result
d_test_dispatch_bind_listeners(
    struct dj_test_dispatch* _dispatch,
    struct dj_test_listener* _storage,
    size_t                   _capacity
);

/**
 * @brief Binds a listener to a kind, after those already bound.
 *
 * @param[in,out] _dispatch  the table.
 * @param[in]     _kind      the kind to listen for; a user kind is allowed.
 * @param[in]     _notify    the listener.
 * @param[in]     _context   handed back to `_notify` at each call; may be
 *                           `NULL`.
 * @return D_TEST_DISPATCH_OK; D_TEST_DISPATCH_FULL when the storage is full;
 *         D_TEST_DISPATCH_INVALID when `_dispatch` or `_notify` is `NULL` or
 *         `_kind` is negative.
 */
enum dj_test_dispatch_result
d_test_dispatch_on(
    struct dj_test_dispatch* _dispatch,
    enum dj_test_event_kind  _kind,
    dj_test_listener_fn      _notify,
    void*                    _context
);

/**
 * @brief Fires an event: calls the listeners bound to its kind, in bind
 *        order, until one consumes it.
 *
 * @param[in,out] _dispatch  the table; its totals are updated.
 * @param[in]     _payload   the event.
 * @return D_TEST_DISPATCH_OK, or D_TEST_DISPATCH_INVALID when either argument
 *         is `NULL` or the payload's kind is negative; a table that refuses a
 *         payload counts it in `rejected`.
 */
enum dj_test_dispatch_result
d_test_dispatch_fire(
    struct dj_test_dispatch*            _dispatch,
    const struct dj_test_event_payload* _payload
);

/**
 * @brief Counts the listeners bound to a kind.
 *
 * @param[in] _dispatch  the table; may be `NULL`.
 * @param[in] _kind      the kind.
 * @return the count, or 0 when `_dispatch` is `NULL`.
 */
size_t
d_test_dispatch_count_for(
    const struct dj_test_dispatch* _dispatch,
    enum dj_test_event_kind        _kind
);

/**
 * @brief Names a dispatch result.
 *
 * @param[in] _r  the result.
 * @return "ok", "full" or "invalid", or "unknown" for any other value; a
 *         static string.
 */
const char*
d_test_dispatch_result_name(
    enum dj_test_dispatch_result _r
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_EVENT_H
