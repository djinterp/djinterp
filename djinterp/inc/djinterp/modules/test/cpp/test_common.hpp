/*******************************************************************************
* djinterp [test]                                                test_common.hpp
*
* The vocabulary every DTest C++ header shares.
*   This header gives the types the rest of DTest's C++ face is written in: a
* test's type id and callable id, the default node metadata container, a
* test's status, the event a handler hears, and the constexpr macros a test
* body is written with.
*
*   Test type identification. Every DTestObject carries a DTestTypeId, a signed
* 32-bit integer naming the kind of test it is. Alone (with no DTestKind set),
* the id is a rank: a child's id must be at most its parent's. When a tree
* holds a DTestKind set, an id it lists resolves to that DTestKind, which
* gives the rank, whether the node is a leaf, and the default options.
*
*   Constexpr evaluation. A test object is evaluated at compile time or at run
* time. D_TEST_CONSTEXPR is D_CONSTEXPR where the language allows relaxed
* constexpr (C++14 and later), so a test's logic can be checked at compile
* time; event dispatch is run time only.
*
*   C++11 or later; below it this header is empty.
*
* HOW TO USE
* ----------
*   Include it for the vocabulary every DTest header shares: DTestStatus,
* DTestTypeId, the metadata container (DBasicMetadata, DTestMetadata) and
* DTestEvent.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.14
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IDENTIFIERS
    -----------
    1.  DTestTypeId
    2.  DTestCallableId
2.  NODE METADATA
    -------------
    1.  DTestMetadata
3.  STATUS
    ------
    1.  DTestStatus
    2.  test_status_skips
    3.  test_status_passes
4.  EVENTS
    ------
    1.  DTestEventId
    2.  DTestEvent
5.  CONSTEXPR SUPPORT
    -----------------
    1.  D_TEST_CONSTEXPR
    2.  D_TEST_STATIC_CONSTEXPR
*/

#ifndef DJINTERP_TEST_COMMON_HPP
#define DJINTERP_TEST_COMMON_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"      // framework root
#include "../../../cpp/meta/kv_pair.hpp"  // DKvPair, the metadata row
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t,
                                                       //   re_std::uint32_t


NS_DJINTERP
NS_TEST

// forward declarations
// DBasicMetadata: the default key and value metadata a node carries, completed
// in test_object.hpp. Declared in this header, which both test_object.hpp and
// test_event.hpp include, so both can name the default instantiation without
// either including the other. Key is the key type and Value the mapped value
// (std::string each, by default); Container holds the DKvPair<Key, Value> rows
// (a std::vector of them, by default). The default arguments live on this
// declaration alone: a class template's default arguments may appear on only
// one declaration, and the definition in test_object.hpp leaves them out.
// Having them here is what lets test_event.hpp spell DTestMetadata for its
// DBasicTest alias while it sits below test_object.hpp in the include chain.
template<typename Key       = std::string,
         typename Value     = std::string,
         typename Container = std::vector< ::djinterp::DKvPair<Key, Value> > >
class DBasicMetadata;


//==============================================================================
// 1.  IDENTIFIERS
//==============================================================================

// 1.1    DTestTypeId
//------------------------------------------------------------------------------
// DTestTypeId
//   type: the signed 32-bit id of the kind of test a DTestObject is.
//
//   Alone (with no DTestKind set) the id is a rank: a child's id must be at
// most its parent's. When a DTestKind set is attached to the tree, an id it
// lists resolves to that DTestKind, which gives the rank, whether the node is
// a leaf, and the default options; test_kind.hpp has the free functions that
// ask it.
//
//   It names the node's kind, not the node: a node carries neither a unique id
// nor a depth, as both come from its position, which the owning tree gives it
// during the walk (see test_object.hpp).
typedef re_std::int32_t DTestTypeId;

// 1.2    DTestCallableId
//------------------------------------------------------------------------------
// DTestCallableId
//   type: a handle into a DTestCallableTable, owning nothing.
//
//   A DTestObject names a deferred callable (a closure or a function) by it
// instead of holding the callable, which keeps DTestObject trivially copyable
// and constexpr-friendly while a leaf still carries run-time work for the
// handler to call during the walk.
//
//   0 means no callable (k_no_callable): a node with it is already evaluated,
// and the value in its m_result and m_status stands. A node with any other id
// is deferred: the handler calls the callable from the bound table just
// before it fires the test's events. A 32-bit id holds about 4 billion
// callables a table, which no real suite comes near.
typedef re_std::uint32_t DTestCallableId;

// k_no_callable
//   constant: the id that means no deferred callable is bound to the node; 0,
// spelled so a call site says what it means.
D_STATIC D_CONSTEXPR DTestCallableId k_no_callable =
    static_cast<DTestCallableId>(0);


//==============================================================================
// 2.  NODE METADATA
//==============================================================================

// 2.1    DTestMetadata
//------------------------------------------------------------------------------
// DTestMetadata
//   type: the default metadata container, DBasicMetadata with every argument
// defaulted (std::string keys and values in a std::vector of rows). It is not
// a template, so every use spells DTestMetadata alone; it is the default
// MetadataContainer of DTestObject, and so of DBasicTest.
using DTestMetadata = DBasicMetadata<>;


//==============================================================================
// 3.  STATUS
//==============================================================================

// 3.1    DTestStatus
//------------------------------------------------------------------------------
// DTestStatus
//   enum: where a test object's evaluation stands. A test object goes from
// `pending` to `passed` or `failed` when it is evaluated; `skipped` means it
// was left out on purpose, and `error` that its evaluation could not finish.
//   The five after them say how a test a run ran came out where `passed`,
// `failed` and `skipped` alone do not: `xfail`, a failure that was expected;
// `xpass`, a pass that was not, which the run lets through; `flaky`, a pass
// after a failed attempt, which the run lets through; `quarantined`, a failure
// in quarantine; and `unresolved`, a test whose fixture could not be up. The
// C face says the same five by its outcomes (D_TEST_OUTCOME_XFAIL and the
// rest). An xfail, a quarantined and an unresolved test count as skipped, an
// xpass and a flaky one as passed (test_status_skips, test_status_passes);
// one the run does not let through is `failed`.
enum class DTestStatus
{
    passed      = 0,
    failed      = 1,
    skipped     = 2,
    pending     = 3,
    error       = 4,
    xfail       = 5,
    xpass       = 6,
    flaky       = 7,
    quarantined = 8,
    unresolved  = 9
};

// 3.2    test_status_skips
//------------------------------------------------------------------------------
/**
 * @brief Says whether a status counts as skipped: neither passed nor failed.
 *
 * @param[in] _status  the status.
 * @return `true` for skipped, xfail, quarantined and unresolved.
 */
D_CONSTEXPR
inline
bool
test_status_skips(
    DTestStatus _status
) D_NOEXCEPT
{
    return ( (_status == DTestStatus::skipped)      ||
             (_status == DTestStatus::xfail)        ||
             (_status == DTestStatus::quarantined)  ||
             (_status == DTestStatus::unresolved) );
}

// 3.3    test_status_passes
//------------------------------------------------------------------------------
/**
 * @brief Says whether a status counts as passed.
 *
 * @param[in] _status  the status.
 * @return `true` for passed, xpass and flaky.
 */
D_CONSTEXPR
inline
bool
test_status_passes(
    DTestStatus _status
) D_NOEXCEPT
{
    return ( (_status == DTestStatus::passed)  ||
             (_status == DTestStatus::xpass)   ||
             (_status == DTestStatus::flaky) );
}


//==============================================================================
// 4.  EVENTS
//==============================================================================

// 4.1    DTestEventId
//------------------------------------------------------------------------------
// DTestEventId
//   type: the numeric id of a test lifecycle event.
typedef std::size_t DTestEventId;

// 4.2    DTestEvent
//------------------------------------------------------------------------------
// DTestEvent
//   struct: one test event: its id, the status when it fired, and a message
// for a reader, which may be absent.
struct DTestEvent
{
    /**
     * @brief Makes an event.
     *
     * @param[in] _event    the event's id.
     * @param[in] _status   the status when it fired.
     * @param[in] _message  a message for a reader, or nullptr for none; it
     *                      must outlive the event.
     */
    D_CONSTEXPR
    DTestEvent(
        DTestEventId _event,
        DTestStatus  _status,
        const char*  _message = nullptr
    ) D_NOEXCEPT
        : event(_event),
          status(_status),
          message(_message)
    {}

    DTestEventId event;    // the event's id
    DTestStatus  status;   // the status when it fired
    const char*  message;  // for a reader; nullptr for none
};


//==============================================================================
// 5.  CONSTEXPR SUPPORT
//==============================================================================

// 5.1    D_TEST_CONSTEXPR
//------------------------------------------------------------------------------
// D_TEST_CONSTEXPR
//   macro: D_CONSTEXPR from C++14, where relaxed constexpr allows local
// variables, loops and assignments in a constexpr function; nothing in C++11,
// whose single-return constexpr is too narrow for most test bodies.
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    #define D_TEST_CONSTEXPR D_CONSTEXPR
#else
    #define D_TEST_CONSTEXPR
#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

// 5.2    D_TEST_STATIC_CONSTEXPR
//------------------------------------------------------------------------------
// D_TEST_STATIC_CONSTEXPR
//   macro: D_STATIC with D_TEST_CONSTEXPR.
#define D_TEST_STATIC_CONSTEXPR D_STATIC D_TEST_CONSTEXPR

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_COMMON_HPP
