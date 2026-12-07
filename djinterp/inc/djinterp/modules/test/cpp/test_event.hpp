/*******************************************************************************
* djinterp [cpp][test]                                            test_event.hpp
*
* DTest's event alphabet: the event tags the framework dispatches over.
*   They are declared against the event subsystem (event.hpp), where an event
* is a type, not an instance: a tag with a nested `payload_type` (a std::tuple
* of value domains) and a `name()`. The type is the registration, so there is
* no enrolment step, and the alphabet is open: a new event is a new tag.
*
*   This header gives two things: the built-in lifecycle tags, in
* `djinterp::test`, that test_handler.hpp and test_builder.hpp fire as they
* walk a tree (session, module, test, status and diagnostic events);
* and the D_TEST_EVENT macros, with which a user declares a test event of
* their own, carrying the node as the built-ins do, in one line, and binds
* and fires it through the same handler.
*
*   Beside test_common.hpp. test_common.hpp has a small record of its own,
* DTestEvent (an id, a status and a message) with DTestEventId: the
* framework's light observation record, which needs no event subsystem and is
* not these tags. The two live side by side; this header declares no
* DTestEvent.
*
*   The payload. Every node event carries one `const DBasicTest*`, the node
* visited, from which a handler reads its status, its type id and its
* metadata (name and message). As the payload is a pointer, this header only
* declares DBasicTest, without including test_object.hpp: it sits below
* test_object.hpp in the include chain (test_handler.hpp and test_builder.hpp
* include it first), which keeps the alphabet a light leaf. test_object.hpp
* completes the type.
*
*   Handlers give a verdict. A handler is any callable that takes the payload
* and returns `void` (always a pass) or a `verdict`; it changes no context,
* and the event subsystem checks it fits when it is bound. A tag has no say
* in this: it is only an identity and a payload shape.
*
*   C++11 or later; below it this header is empty. The tags are plain types,
* and event.hpp's event_traits checks them with concepts from C++20 and with
* static_assert below, with no change here.
*
* HOW TO USE
* ----------
*     handler.on<DOnTestFailed>([](const DBasicTest* _node) D_NOEXCEPT
*     {
*         std::fprintf(stderr,
*                      "FAIL: %s\n",
*                      _node->metadata().get("name"));
*     });
*
*     namespace myproj
*     {
*         D_TEST_EVENT(DOnFlakyRetry,
*                      "myproj.flaky_retry");
*     }
*
*     handler.fire<myproj::DOnFlakyRetry>(&node);
*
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
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE NODE
    --------
    1.  DTestObject
    2.  DBasicTest
2.  THE BUILT-IN ALPHABET
    ---------------------
    1.  The session
    2.  Modules
    3.  Tests
    4.  A test's status
    5.  Diagnostics
3.  EVENTS OF YOUR OWN
    ------------------
    1.  D_TEST_EVENT
    2.  D_TEST_EVENT_MSG
    3.  D_TEST_EVENT_X
*/

#ifndef DJINTERP_TEST_EVENT_HPP
#define DJINTERP_TEST_EVENT_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <tuple>    // unused here
// djinterp
#include "../../../cpp/djinterp.hpp"            // framework root
#include "../../../cpp/event/event_common.hpp"  // verdict, D_EVENT
#include "./test_common.hpp"                    // DTestStatus, DTestMetadata
#include "../c/test_event_names.h"              // the twelve names
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE NODE
//==============================================================================
//   the node every lifecycle tag carries, declared and not defined. Its
// default metadata, DTestMetadata (DBasicMetadata<>), is not declared here: it
// comes as an alias from test_common.hpp, where DBasicMetadata and its
// default arguments are declared, and is named below only to spell
// DBasicTest's arguments, for which an incomplete DBasicMetadata<> is enough.


// 1.1    DTestObject
//------------------------------------------------------------------------------
// DTestObject
//   struct: the node template, declared here and completed in test_object.hpp.
// It is declared without default arguments, which test_object.hpp gives; the
// payloads below name only a pointer to it, for which an incomplete type is
// enough. The parameters are the primary template's in test_object.hpp.
template<typename    StatusType,
         typename    MetadataContainer,
         typename... Options>
struct DTestObject;

// 1.2    DBasicTest
//------------------------------------------------------------------------------
// DBasicTest
//   type: the default node (DTestObject<>), which every lifecycle tag carries
// as a `const DBasicTest*`. Its arguments are spelled out, so it resolves
// before test_object.hpp's defaults are seen; test_object.hpp aliases the
// same type again, which is a legal redeclaration.
using DBasicTest = DTestObject<re_std::uint8_t, DTestMetadata>;


//==============================================================================
// 2.  THE BUILT-IN ALPHABET
//==============================================================================
//   the lifecycle tags the framework's walkers (test_handler.hpp and
// test_builder.hpp) fire. Each is declared with event.hpp's D_EVENT or
// D_EVENT_EMPTY, so it has a `payload_type` tuple and a `name()`, and each
// payload is what the framework fires it with. A listener binds to a tag with
// `handler.on<TAG>(callable)`.
//
//   Each tag's name comes from test_event_names.h, the table C's alphabet
// reads too, so C and C++ print, bind and hash one name ("test.test_failed").


// 2.1    The session
//------------------------------------------------------------------------------
// DOnSessionStart
//   event: the run is beginning, and the counters have just been reset. No
// payload.
D_EVENT_EMPTY(DOnSessionStart,
              D_TEST_EVENT_NAME_SESSION_START);

// DOnSessionEnd
//   event: the run has finished. Payload: the counts passed and failed.
D_EVENT(DOnSessionEnd,
        D_TEST_EVENT_NAME_SESSION_END,
        std::size_t,
        std::size_t);

// 2.2    Modules
//------------------------------------------------------------------------------
// DOnModuleStart
//   event: an interior node (a module, a block or a group of tests) is being
// entered. Payload: the node.
D_EVENT(DOnModuleStart,
        D_TEST_EVENT_NAME_MODULE_START,
        const DBasicTest*);

// DOnModuleEnd
//   event: an interior node has been visited whole. Payload: the node.
D_EVENT(DOnModuleEnd,
        D_TEST_EVENT_NAME_MODULE_END,
        const DBasicTest*);

// 2.3    Tests
//------------------------------------------------------------------------------
// DOnTestStart
//   event: a leaf (an assertion or a test function) is being entered, before
// its status's event. Payload: the node.
D_EVENT(DOnTestStart,
        D_TEST_EVENT_NAME_TEST_START,
        const DBasicTest*);

// DOnTestEnd
//   event: a leaf has been visited whole, after its status's event. Payload:
// the node.
D_EVENT(DOnTestEnd,
        D_TEST_EVENT_NAME_TEST_END,
        const DBasicTest*);

// 2.4    A test's status
//------------------------------------------------------------------------------
// DOnTestPassed
//   event: a leaf came to DTestStatus::passed. Payload: the node.
D_EVENT(DOnTestPassed,
        D_TEST_EVENT_NAME_TEST_PASSED,
        const DBasicTest*);

// DOnTestFailed
//   event: a leaf came to DTestStatus::failed. Payload: the node.
D_EVENT(DOnTestFailed,
        D_TEST_EVENT_NAME_TEST_FAILED,
        const DBasicTest*);

// DOnTestSkipped
//   event: a leaf came to DTestStatus::skipped. Payload: the node.
D_EVENT(DOnTestSkipped,
        D_TEST_EVENT_NAME_TEST_SKIPPED,
        const DBasicTest*);

// DOnTestError
//   event: a leaf came to DTestStatus::error. Payload: the node and a
// diagnostic message, which may be null.
D_EVENT(DOnTestError,
        D_TEST_EVENT_NAME_TEST_ERROR,
        const DBasicTest*,
        const char*);

// DOnStatusChange
//   event: a leaf's status changed during evaluation (a deferred leaf ran,
// say). Payload: the node, the status before, and the status after.
D_EVENT(DOnStatusChange,
        D_TEST_EVENT_NAME_STATUS_CHANGE,
        const DBasicTest*,
        DTestStatus,
        DTestStatus);

// 2.5    Diagnostics
//------------------------------------------------------------------------------
// DOnListenerThrew
//   event: a bound listener let an exception out during dispatch; the
// framework caught it and reports it here instead of ending the run. Payload:
// the event's name and the exception's what(), both C strings. A handler for
// it must not throw.
D_EVENT(DOnListenerThrew,
        D_TEST_EVENT_NAME_LISTENER_THREW,
        const char*,
        const char*);

// DOnCheckFailed
//   event: a check failed in a test. Payload: the node, the check's text, its
// message, its file and its line; the message and the file may be null. The
// C face's suite fires it to its listeners; the C++ face's walkers report a
// tree already run, whose checks are gone, and do not fire it.
D_EVENT(DOnCheckFailed,
        D_TEST_EVENT_NAME_CHECK_FAILED,
        const DBasicTest*,
        const char*,
        const char*,
        const char*,
        int);


NS_END  // test
NS_END  // djinterp


//==============================================================================
// 3.  EVENTS OF YOUR OWN
//==============================================================================
//   a user declares a test event of their own with these macros, or, for any
// other payload, with event.hpp's D_EVENT or D_EVENT_EMPTY. The type is the
// registration: there is no enrolment call, and the new tag binds and fires
// through the same handler as the built-ins.
//
//   The macros declare a tag in the scope they are used in, and name the node
// by its full name, so a tag may live in the user's own namespace or in
// djinterp::test beside the built-ins. Each expands to a struct, so
// the caller gives the semicolon after it.
//
//   Each takes the event's name after its type, as D_EVENT does: a string
// literal of dotted lower-case words ("myproj.flaky_retry"). The name is the
// event's identity and the source of its key, so renaming the type keeps the
// event.


// 3.1    D_TEST_EVENT
//------------------------------------------------------------------------------
// D_TEST_EVENT
//   macro: declares a test event of your own carrying the node, as the
// built-in lifecycle tags do. Payload: the node, a `const DBasicTest*`.
//
//     D_TEST_EVENT(DOnFlakyRetry,
//                  "myproj.flaky_retry");
#define D_TEST_EVENT(_type, _name)                                            \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*)

// 3.2    D_TEST_EVENT_MSG
//------------------------------------------------------------------------------
// D_TEST_EVENT_MSG
//   macro: declares a test event of your own carrying the node and a message,
// as DOnTestError does. Payload: a `const DBasicTest*` and a `const char*`.
//
//     D_TEST_EVENT_MSG(DOnSoftWarning,
//                      "myproj.soft_warning");
#define D_TEST_EVENT_MSG(_type, _name)                                        \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*, const char*)

// 3.3    D_TEST_EVENT_X
//------------------------------------------------------------------------------
// D_TEST_EVENT_X
//   macro: declares a test event of your own carrying the node and then the
// value domains the caller gives. Payload: a `const DBasicTest*`, then the
// rest.
//
//     D_TEST_EVENT_X(DOnRetry,
//                    "myproj.retry",
//                    int);
//
//   It is this header's own variadic macro, so the warning a strict build
// gives for its definition is quieted here, and only here.
D_ENV_PP_VARIADIC_QUIET_BEGIN
#define D_TEST_EVENT_X(_type, _name, ...)                                     \
    D_EVENT(_type, _name, const ::djinterp::test::DBasicTest*, __VA_ARGS__)
D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_EVENT_HPP
