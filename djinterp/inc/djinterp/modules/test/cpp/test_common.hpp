/*******************************************************************************
* djinterp [cpp][test]                                           test_common.hpp
*
*   DTest framework common definitions header.  Provides the foundational
* types, enumerations, and event infrastructure shared by all DTest modules:
*   - test type identification (DTestTypeId)
*   - the default node metadata container (DBasicMetadata / DTestMetadata)
*   - test status classification (passed, failed, skipped, pending, error)
*   - test event identifier type and event data structure
*   - event handler function pointer type for runtime event dispatch
*   - portable constexpr support macros for compile-time evaluation
*
* TEST TYPE IDENTIFICATION
* ------------------------
*   Every DTestObject carries a DTestTypeId - a signed 32-bit integer
* that identifies the kind of test it represents.  In isolation (no
* test_type registry), the id acts as a numeric rank: a child's id
* must be <= its parent's.  When a DTestTree holds a test_type
* registry, matching ids resolve to their DTestKind definition, which
* supplies rank, leaf/interior classification, and default options.
*
* CONSTEXPR EVALUATION
* --------------------
*   Test objects support dual-mode evaluation: constexpr (compile-time)
* and runtime.  The D_TEST_CONSTEXPR macro resolves to D_CONSTEXPR when
* the language standard permits relaxed constexpr (C++14+), enabling
* test logic to be verified at compile time.  Event dispatch is
* runtime-only.
*
* PORTABILITY
* -----------
*   This header uses env.h for C++ version detection and djinterp.hpp
* for namespace macros and constexpr support.  Minimum requirement is
* C++11.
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
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.14
*                                                            revised: 2026.10.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEST TYPE IDENTIFICATION
    ------------------------
2.  STATUS CLASSIFICATION
    ---------------------
3.  EVENT SYSTEM
    ------------
4.  CONSTEXPR SUPPORT MACROS
    ------------------------
*/

#ifndef DJINTERP_TEST_COMMON_HPP
#define DJINTERP_TEST_COMMON_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp" // framework root
#include "../../../cpp/meta/kv_pair.hpp" // DKvPair (the metadata row type)
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t,
                                                       // uint32_t


#ifndef D_KEYWORD_TESTING
    #define D_KEYWORD_TESTING   testing
#endif  // D_KEYWORD_TESTING

#ifndef NS_TESTING
    #define NS_TESTING          D_NAMESPACE(D_KEYWORD_TESTING)
#endif  // NS_TESTING


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  TEST TYPE IDENTIFICATION
//==============================================================================

// DTestTypeId
//   type: signed 32-bit identifier for the KIND of test a
// DTestObject represents.
//
//   In isolation (no DTestKind set) the id doubles as a
// numeric rank: a child's id must be <= its parent's.  When a
// DTestKind set is attached to the tree, a matching id resolves
// to its DTestKind definition, which supplies rank,
// leaf/interior classification, and default options.  See
// test_kind.hpp for the resolved-query free functions.
//
//   This is the node's structural type identity; it is NOT a
// per-instance unique id (a node carries neither a unique id
// nor a depth - both are facts of position the owning tree
// confers during the walk; see test_object.hpp).
typedef re_std::int32_t DTestTypeId;


// DTestCallableId
//   type: opaque non-owning handle into a DTestCallableTable.
//
//   Used by DTestObject to reference a deferred-evaluation
// callable (a closure or function) without storing the
// callable inline.  This keeps DTestObject trivially
// copyable and constexpr-friendly while still allowing
// individual leaves to carry runtime work that the handler
// invokes during the tree walk.
//
//   The value 0 is reserved as the "no callable" sentinel.
// Any node carrying id 0 is treated as fully-evaluated
// (the value already in the node's m_result / m_status is
// authoritative); any node carrying a non-zero id is
// treated as deferred (the handler invokes the callable
// from the bound table immediately before firing
// per-test events).
//
//   The choice of re_std::uint32_t allows up to ~4 billion
// distinct callables per table without wrap.  Test suites
// of any realistic size fit easily within this range.
typedef re_std::uint32_t DTestCallableId;


// k_no_callable
//   constant: the reserved zero-id meaning "no deferred
// callable is bound to this node".  Equivalent to writing
// 0 directly, but more self-documenting at call sites.
D_STATIC D_CONSTEXPR DTestCallableId k_no_callable =
    static_cast<DTestCallableId>(0);


// iii. default node metadata
//////////////////////////////////////////

// DBasicMetadata
//   forward declaration: the default per-node key/value metadata container,
// completed in test_object.hpp.  It is declared HERE - the shared floor both
// test_object.hpp and test_event.hpp include - so that both siblings can name
// the default instantiation without either including the other.
//
//   The default template arguments live on THIS declaration and nowhere else:
// a class template's default arguments may appear on only one declaration, and
// the definition in test_object.hpp deliberately omits them.  Placing them on
// the floor header is what lets test_event.hpp spell `DTestMetadata` (below)
// for its `DBasicTest` alias while sitting beneath test_object.hpp in the
// include chain.
//
// Template parameters:
//   Key        - the metadata key type.        Default: std::string.
//   Value      - the metadata mapped value.     Default: std::string.
//   Container - the backing storage, holding DKvPair<Key, Value> rows.
//                Default: std::vector<DKvPair<Key, Value>>.
template<typename Key        = std::string,
         typename Value      = std::string,
         typename Container = std::vector< ::djinterp::DKvPair<Key, Value> > >
class DBasicMetadata;

// DTestMetadata
//   type: the default metadata container - DBasicMetadata's all-defaulted
// instantiation (std::string keys / std::string values over a std::vector of
// rows).  A non-template alias, so every use site spells `DTestMetadata`
// unchanged; it is the default MetadataContainer for DTestObject (and thus
// for DBasicTest).
using DTestMetadata = DBasicMetadata<>;


//==============================================================================
// 2.  STATUS CLASSIFICATION
//==============================================================================

// DTestStatus
//   enum: classification of a test object's evaluation state.
// A test object transitions from `pending` to `passed` or
// `failed` upon evaluation.  `skipped` indicates intentional
// non-evaluation.  `error` indicates that evaluation itself
// could not complete.
enum class DTestStatus
{
    passed  = 0,
    failed  = 1,
    skipped = 2,
    pending = 3,
    error   = 4
};

//==============================================================================
// 3.  EVENT SYSTEM
//==============================================================================

// 3.1    event identifier
//------------------------------------------------------------------------------
//////////////////////////////////////////

// DTestEventId
//   type: lightweight numeric identifier for test lifecycle
// events.
typedef std::size_t DTestEventId;


// 3.2    event data
//------------------------------------------------------------------------------
//////////////////////////////////////////

// DTestEvent
//   struct: encapsulates the data associated with a single
// test event.  Carries the event identifier, the status at
// the time of the event, and an optional human-readable
// message.
struct DTestEvent
{
    DTestEventId event;
    DTestStatus   status;
    const char*   message;

    D_CONSTEXPR DTestEvent(
        DTestEventId _event,
        DTestStatus   _status,
        const char*   _message = nullptr
    ) D_NOEXCEPT
        : event(_event),
          status(_status),
          message(_message)
    {}
};

//==============================================================================
// 4.  CONSTEXPR SUPPORT MACROS
//==============================================================================

// D_TEST_CONSTEXPR
//   macro: resolves to D_CONSTEXPR on C++14 or later, where
// relaxed constexpr permits local variables, loops, and
// assignments within constexpr functions.  On C++11, resolves
// to nothing because single-return constexpr is too restrictive
// for most test evaluation bodies.
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    #define D_TEST_CONSTEXPR            D_CONSTEXPR
#else
    #define D_TEST_CONSTEXPR
#endif

// D_TEST_STATIC_CONSTEXPR
//   macro: compound qualifier composing D_STATIC and
// D_TEST_CONSTEXPR.
#define D_TEST_STATIC_CONSTEXPR         D_STATIC D_TEST_CONSTEXPR


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_COMMON_HPP
