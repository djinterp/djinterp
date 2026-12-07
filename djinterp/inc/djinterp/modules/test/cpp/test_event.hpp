/*******************************************************************************
* djinterp [cpp][test]                                            test_event.hpp
*
*   The DTest event alphabet - the set of event tags the test framework
* dispatches over, declared against the formal event subsystem (event.hpp).
* In that subsystem an event is not a class instance but a type: a tag with a
* nested `payload_type` (a std::tuple of value domains) and a `name()`.  The
* type is the registration, so there is no enrolment step and the alphabet is
* open - new summands are added simply by declaring new tags.
*
*   This header supplies two things:
*     1. the built-in lifecycle tags, in the `djinterp::test::events`
*        sub-namespace, that test_handler.hpp and test_builder.hpp fire as
*        they walk a tree (session, module, test, status, and diagnostic
*        events); and
*     2. the D_TEST_EVENT family of macros, so a user can declare a custom
*        test event - one carrying the same node payload as the built-ins -
*        in a single line, and bind / fire it through exactly the same
*        handler API.
*
*   Relation to test_common.hpp:
*   test_common.hpp carries a small, self-contained `DTestEvent` struct (an
* {id, status, message} record) plus `DTestEventId`; that is the framework's
* lightweight, event-subsystem-free observation record and is unrelated to the
* tags here.  This header instead names the formal event alphabet; the two
* coexist (there is no `DTestEvent` type declared in this file).
*
* PAYLOAD CONVENTION
* ------------------
*   Every node-scoped tag carries a single `const DBasicTest*` - the visited
* node, from which a handler reads status, type id, and metadata (name /
* message).  A pointer payload is why this header only forward-declares
* DBasicTest rather than including test_object.hpp: it deliberately sits below
* test_object.hpp in the include chain (both test_handler.hpp and
* test_builder.hpp include this header first), keeping the alphabet a light
* leaf of the dependency graph.  test_object.hpp completes the type.
*
* HANDLERS RETURN A VERDICT
* -------------------------
*   In the refactored event subsystem a handler is any callable accepting the
* payload and returning `void` (always-pass) or a `verdict`; it does not
* mutate a context.  Compatibility is checked at bind time.  These tags carry
* no opinion about that - a tag is only an identity and a payload shape.
*
*   Usage - binding a built-in lifecycle listener:
*     handler.on<DOnTestFailed>(
*         [](const DBasicTest* _n) D_NOEXCEPT
*         {
*             std::fprintf(stderr, "FAIL: %s\n",
*                          _n->metadata().get("name"));
*         });
*
*   Usage - declaring and firing a custom test event:
*     namespace myproj { D_TEST_EVENT(DOnFlakyRetry); }   // node payload
*     handler.on<myproj::DOnFlakyRetry>(
*         [](const DBasicTest*) { ... });
*     handler.fire<myproj::DOnFlakyRetry>(&node);
*
* PORTABLE ACROSS
* ---------------
*   C++11, C++14, C++17, C++20, C++23, C++26.  The tags are plain types; the
* event_traits / concept machinery they plug into degrades from concepts
* (C++20+) to static_assert (C++11) inside event.hpp with no change here.
*
* HOW TO USE
* ----------
*   Bind handlers to the lifecycle tags on a DTestHandler's dispatcher, or
* declare a tag of your own with D_TEST_EVENT and fire it through the same
* dispatcher.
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
* path:      /inc/djinterp/modules/test/cpp/test_event.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.17
*                                                            revised: 2026.12.03
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NODE FORWARD DECLARATIONS
    -------------------------
2.  BUILT-IN EVENT ALPHABET     (djinterp::test::events)
    ----------------------------------------------------
3.  CUSTOM EVENT DECLARATION    (D_TEST_EVENT family)
    -------------------------------------------------
*/

#ifndef DJINTERP_TEST_EVENT_HPP
#define DJINTERP_TEST_EVENT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <tuple>    // unused here
// djinterp
#include "../../../cpp/djinterp.hpp"                   // framework root
#include "../../../cpp/event/event_common.hpp"         // verdict, event_traits,
                                                       // D_EVENT[_EMPTY]
#include "./test_common.hpp"                           // DTestStatus
                                                       // (status-change
                                                       // payload),
                                                       // DTestMetadata alias
                                                       // (DBasicTest below)
#include "../c/test_event_names.h"                     // the twelve names
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  NODE FORWARD DECLARATIONS
//==============================================================================

// DTestMetadata
//   the default per-node metadata container (DBasicMetadata<>) is NOT
// forward-declared here: it arrives as an alias from test_common.hpp (included
// above), which is where DBasicMetadata and its default template arguments are
// declared.  Named below only to spell the default argument of the DBasicTest
// alias, for which the incomplete DBasicMetadata<> suffices (pointer payload).

// DTestObject
//   forward declaration: the node template, completed in test_object.hpp.
// Declared WITHOUT default arguments (test_object.hpp specifies them); the
// node payloads below name only a pointer to a specialization, for which an
// incomplete type suffices.  The parameter list mirrors the primary template
// in test_object.hpp.
template<typename    StatusType,
         typename    MetadataContainer,
         typename... Options>
struct DTestObject;

// DBasicTest
//   type: the default node instantiation (DTestObject<>), the element every
// lifecycle tag carries by `const DBasicTest*`.  Spelled with explicit
// arguments so it resolves before test_object.hpp's defaults are visible;
// test_object.hpp re-aliases the same type, which is a legal redeclaration.
using DBasicTest = DTestObject<re_std::uint8_t, DTestMetadata>;


//==============================================================================
// 2.  BUILT-IN EVENT ALPHABET
//==============================================================================
//
//   The lifecycle tags fired by the framework's walkers (test_handler.hpp,
// test_builder.hpp).  Each is declared with D_EVENT / D_EVENT_EMPTY from
// event.hpp, so it carries a `payload_type` tuple and a `name()`; the payload
// shapes below match the framework's fire sites exactly.  Listeners bind to a
// tag with `handler.on<TAG>(callable)` and the framework dispatches
// with the corresponding payload.
//
//   Each tag's name comes from test_event_names.h, the table C's alphabet
// reads too, so C and C++ print, bind and hash one name ("test.test_failed").

// ---- session lifecycle ----

// DOnSessionStart
//   the run is beginning; counters have just been reset.  Empty payload.
D_EVENT_EMPTY(DOnSessionStart, D_TEST_EVENT_NAME_SESSION_START);

// DOnSessionEnd
//   the run has finished.  Payload: (passed_count, failed_count).
D_EVENT(DOnSessionEnd, D_TEST_EVENT_NAME_SESSION_END,
        std::size_t, std::size_t);


// ---- module (interior node) lifecycle ----

// DOnModuleStart
//   an interior node (module / block / test group) is being entered.
// Payload: the node.
D_EVENT(DOnModuleStart, D_TEST_EVENT_NAME_MODULE_START, const DBasicTest*);

// DOnModuleEnd
//   an interior node has been fully visited.  Payload: the node.
D_EVENT(DOnModuleEnd, D_TEST_EVENT_NAME_MODULE_END, const DBasicTest*);


// ---- test (leaf node) lifecycle ----

// DOnTestStart
//   a leaf (assertion / test function) is being entered, before its
// status-specific event.  Payload: the node.
D_EVENT(DOnTestStart, D_TEST_EVENT_NAME_TEST_START, const DBasicTest*);

// DOnTestEnd
//   a leaf has been fully visited, after its status-specific event.
// Payload: the node.
D_EVENT(DOnTestEnd, D_TEST_EVENT_NAME_TEST_END, const DBasicTest*);


// ---- terminal status (leaf node) ----

// DOnTestPassed
//   a leaf resolved to DTestStatus::passed.  Payload: the node.
D_EVENT(DOnTestPassed, D_TEST_EVENT_NAME_TEST_PASSED, const DBasicTest*);

// DOnTestFailed
//   a leaf resolved to DTestStatus::failed.  Payload: the node.
D_EVENT(DOnTestFailed, D_TEST_EVENT_NAME_TEST_FAILED, const DBasicTest*);

// DOnTestSkipped
//   a leaf resolved to DTestStatus::skipped.  Payload: the node.
D_EVENT(DOnTestSkipped, D_TEST_EVENT_NAME_TEST_SKIPPED,
        const DBasicTest*);

// DOnTestError
//   a leaf resolved to DTestStatus::error.  Payload: (node, message),
// where the message is an optional diagnostic string (may be null).
D_EVENT(DOnTestError, D_TEST_EVENT_NAME_TEST_ERROR,
        const DBasicTest*, const char*);

// DOnStatusChange
//   a leaf's status changed during evaluation (e.g. a deferred leaf was
// run).  Payload: (node, before, after).
D_EVENT(DOnStatusChange, D_TEST_EVENT_NAME_STATUS_CHANGE,
        const DBasicTest*, DTestStatus, DTestStatus);


// ---- diagnostics ----

// DOnListenerThrew
//   a bound listener escaped with an exception during dispatch; the
// framework caught it and re-reported it here rather than aborting the
// run.  Payload: (event_name, what), both C-strings.  A handler for this
// event must not itself throw.
D_EVENT(DOnListenerThrew, D_TEST_EVENT_NAME_LISTENER_THREW,
        const char*, const char*);

// DOnCheckFailed
//   a check failed in a test.  Payload: (node, text, message, file, line);
// the message and the file may be null.  The C face's suite fires it to its
// listeners; the C++ face's walkers report a tree already run, whose checks
// are gone, and do not fire it.
D_EVENT(DOnCheckFailed, D_TEST_EVENT_NAME_CHECK_FAILED,
        const DBasicTest*, const char*, const char*, const char*, int);



NS_END  // test
NS_END  // djinterp


//==============================================================================
// 3.  CUSTOM EVENT DECLARATION
//==============================================================================
//
//   Future users declare custom test events with the macros below (or, for a
// fully arbitrary payload, with D_EVENT / D_EVENT_EMPTY from event.hpp
// directly).  The type IS the registration: no enrolment call is needed, and
// the new tag binds and fires through the same handler API as the built-ins.
//
//   These macros are namespace-agnostic - they declare a tag in the current
// scope and refer to the node type by its fully-qualified name - so a custom
// event may live in the user's own namespace, or in djinterp::test::events
// alongside the built-ins.  Each expands to a struct, so a trailing semicolon
// is supplied by the caller.
//
//   Each takes the event's name after its type, as D_EVENT does: a string
// literal in dotted lower-case words ("myproj.flaky_retry").  The name is the
// event's identity and the source of its key, so renaming the type keeps
// the event.

// D_TEST_EVENT
//   declares a custom test event carrying the visited node, matching the
// built-in lifecycle shape.  Payload: (const DBasicTest*).
// Usage:
//   D_TEST_EVENT(DOnFlakyRetry, "myproj.flaky_retry");
#define D_TEST_EVENT(_type, _name)                                            \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*)

// D_TEST_EVENT_MSG
//   declares a custom test event carrying the node plus a C-string message,
// matching the DOnTestError shape.  Payload: (const DBasicTest*, const char*).
// Usage:
//   D_TEST_EVENT_MSG(DOnSoftWarning, "myproj.soft_warning");
#define D_TEST_EVENT_MSG(_type, _name)                                        \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*, const char*)

// D_TEST_EVENT_X
//   declares a custom test event carrying the node followed by caller-
//   specified extra payload domains.  Payload: (const DBasicTest*, ...).
// Usage:
//   D_TEST_EVENT_X(DOnRetry, "myproj.retry", int /*attempt*/);
//   The definition is this header's own variadic macro, so the warning a
// strict build gives for it is quieted here, and only here.
D_ENV_PP_VARIADIC_QUIET_BEGIN
#define D_TEST_EVENT_X(_type, _name, ...)                                     \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*, __VA_ARGS__)
D_ENV_PP_VARIADIC_QUIET_END

#endif  // floor, for now


#endif  // DJINTERP_TEST_EVENT_HPP
