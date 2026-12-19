/*******************************************************************************
* djinterp [db]                                                   db_failure.hpp
*
* How core/db reports what fails: as a value, DFailure, which every member
* that can fail returns in a re_std::expected, DResult, and a guard for the
* rest.
*   A failure carries what a caller needs to act on it: its kind (the
* connection, a query, a transaction, or a value read as a type it does not
* convert to), the result of the layer call that failed - an SQLite result
* code, a MySQL client's error number, a PostgreSQL SQLSTATE packed as the
* layer packs it, or a negative D_DB_* (db_common.h) - and a message that
* says what failed and why, in the database's words where it gave some. A
* refusal of core/db's own carries the D_DB_* code that names it,
* D_DB_INVALID_ARGUMENT for an argument that cannot be right, or 0 where
* none does.
*   What is left is a precondition broken where no value can be handed back
* - an index past the columns, a cursor moved where its set cannot go, an
* operation started twice - and there core/db does what the standard library
* does: it throws the standard exception where exceptions are on, and ends
* the program where they are off, since nothing can be thrown and the call
* cannot return. The guard is defined in database.cpp, the one place core/db
* throws, so that no database header throws and each builds without
* exceptions.
*
* HOW TO USE
* ----------
*     db::DResult<std::int64_t> changed = conn.execute_update(sql);
*     if (!changed)
*     {
*         std::cerr << changed.error().m_message << '\n';
*     }
*
*   A DResult compares to a value as std::expected does: equal where it holds
* a value, and that value is equal (changed == 1).
*   A member returns internal::fail(kind, code, message) where it fails, and
* calls internal::broken_precondition(DPrecondition::out_of_range, "what")
* where its caller broke a precondition; the latter does not return.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_ENV_CPP98_HAS_EXCEPTION, which env sets from the compiler, chooses
* between throwing and ending the program as database.cpp is built. C++17,
* as database.hpp; below it the header compiles to nothing.
*
*
* path:      /inc/djinterp/modules/db/cpp/db_failure.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.18
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FAILURES
    --------
    1.  Kinds
         1.  DFailureKind
    2.  The value
         1.  DFailure
         2.  operator==, operator!=
         3.  DResult
    3.  Making one
         1.  internal::fail
2.  BROKEN PRECONDITIONS
    --------------------
    1.  The kinds
         1.  DPrecondition
    2.  The guard
         1.  internal::broken_precondition
*/

#ifndef DJINTERP_DB_FAILURE_HPP
#define DJINTERP_DB_FAILURE_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>     // std::string
#include <utility>    // std::move
// djinterp
#include "../../../cpp/djinterp.hpp"     // framework root
#include "db_common.hpp"                 // NS_DB
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
// re_std
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/expected_compare.hpp"  // operator==
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected


NS_DJINTERP
NS_DB


//==============================================================================
// 1.  FAILURES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// DFailureKind
//   enum: what failed. A failed call names its own kind, unless its result
// means the database dropped the connection, which is always `connection`.
enum class DFailureKind
{
    connection,   // opening, closing, settings, a connection dropped
    query,        // preparing, binding, running, reading
    transaction,  // transactions and savepoints
    conversion    // a value read as a type it neither is nor converts to
};

// old name, until 0.9.0-rc.1
using failure_kind = DFailureKind;

// 1.2    The value
//------------------------------------------------------------------------------
// 1.2.1
// DFailure
//   struct: one failure: its kind, the result of the call that failed (0 for
// none) and a message that says what failed, and why.
struct DFailure
{
    DFailureKind m_kind;
    int          m_code;
    std::string  m_message;
};

// 1.2.2
// operator==, operator!=
//   function: two failures are equal where their kinds, codes and messages
// are; so two DResults compare as std::expected's do.
inline bool
operator==(
    const DFailure& _lhs,
    const DFailure& _rhs
)
{
    return ( (_lhs.m_kind == _rhs.m_kind)  &&
             (_lhs.m_code == _rhs.m_code)  &&
             (_lhs.m_message == _rhs.m_message) );
}

inline bool
operator!=(
    const DFailure& _lhs,
    const DFailure& _rhs
)
{
    return !(_lhs == _rhs);
}

// 1.2.3
// DResult
//   alias template: what a member that can fail returns: its value, or the
// failure.
template<typename Type>
using DResult = re_std::expected<Type, DFailure>;

// 1.3    Making one
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.3.1
    // fail
    //   function: the failure, as the unexpected value an expected is made
    // from.
    inline re_std::unexpected<DFailure>
    fail(
        DFailureKind _kind,
        int          _code,
        std::string  _message
    )
    {
        return re_std::unexpected<DFailure>(
            DFailure{ _kind, _code, std::move(_message) });
    }

    inline re_std::unexpected<DFailure>
    fail(
        DFailure _failure
    )
    {
        return re_std::unexpected<DFailure>(std::move(_failure));
    }

NS_END  // internal


//==============================================================================
// 2.  BROKEN PRECONDITIONS
//==============================================================================

// 2.1    The kinds
//------------------------------------------------------------------------------
// 2.1.1
// DPrecondition
//   enum: what a broken precondition is, and so the standard exception it is
// where exceptions are on.
enum class DPrecondition
{
    out_of_range,     // std::out_of_range: past the rows, the columns, a set
    logic_error,      // std::logic_error: a call out of its order
    invalid_argument  // std::invalid_argument: an argument no call can take
};

// old name, until 0.9.0-rc.1
using precondition = DPrecondition;

// 2.2    The guard
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // broken_precondition
    //   function: throws the standard exception _kind names, made from
    // _what, where exceptions are on; ends the program where they are off.
    // Defined in database.cpp, once for each setting of
    // D_ENV_CPP98_HAS_EXCEPTION, so that no header throws.
    D_NORETURN void
    broken_precondition(
        DPrecondition       _kind,
        const std::string&  _what
    );

NS_END  // internal

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_DB_FAILURE_HPP
