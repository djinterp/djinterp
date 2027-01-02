/*******************************************************************************
* re_std [expected]                                         expected_compare.hpp
*
* expected comparison header:
*   Provides operator== overloads for expected. Three flavours mirror
* the C++23 standard:
*
*     operator==(expected<T,E>, expected<U,G>)   - both expecteds
*     operator==(expected<T,E>, U)               - expected vs value
*     operator==(expected<T,E>, unexpected<G>)   - expected vs error
*
*   Plus the same three for expected<void, E>. Operator!= is
* synthesised in C++20 from op== but re_std ships it explicitly on
* every tier (gated out for C++20+ to avoid ambiguity with the
* compiler-synthesised version).
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <expected> at once: it
* includes each header of its folder, expected/.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/expected/expected_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATOR==(expected, expected)
    ------------------------------
2.  OPERATOR==(expected, value)
    ---------------------------
3.  OPERATOR==(expected, unexpected)
    --------------------------------
4.  OPERATOR!=  (C++11-C++17 only)
    ------------------------------
*/

#ifndef RE_STD_EXPECTED_COMPARE_HPP
#define RE_STD_EXPECTED_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "./expected.hpp"    // expected
#include "./unexpected.hpp"  // unexpected


namespace re_std
{


//==============================================================================
// 1.  OPERATOR==(expected, expected)
//==============================================================================

/**
 * @brief Tests two expecteds for equality: both values and equal, or both
 *        errors and equal.
 *
 * @param[in] _lhs  the left expected.
 * @param[in] _rhs  the right expected.
 * @return true when they are equal.
 */
template<typename T1,
         typename E1,
         typename T2,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    expected<T1, E1> const& _lhs,
    expected<T2, E2> const& _rhs
)
{
    return ( _lhs.has_value() == _rhs.has_value() )
        && ( _lhs.has_value()
                 ? (*_lhs == *_rhs)
                 : (_lhs.error() == _rhs.error()) );
}

/**
 * @brief Tests two expected<void, ...> for equality: both in success, or both
 *        errors and equal.
 *
 * @param[in] _lhs  the left expected.
 * @param[in] _rhs  the right expected.
 * @return true when they are equal.
 */
template<typename E1,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    expected<void, E1> const& _lhs,
    expected<void, E2> const& _rhs
)
{
    return ( _lhs.has_value() == _rhs.has_value() )
        && ( _lhs.has_value()
                 ? true
                 : (_lhs.error() == _rhs.error()) );
}


//==============================================================================
// 2.  OPERATOR==(expected, value)
//==============================================================================

/**
 * @brief Tests an expected against a bare value: it holds a value, and the
 *        value equals _rhs.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the value.
 * @return true when it does.
 */
template<typename T,
         typename E,
         typename U>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    expected<T, E> const& _lhs,
    U const&              _rhs
)
{
    return _lhs.has_value() && (*_lhs == _rhs);
}


//==============================================================================
// 3.  OPERATOR==(expected, unexpected)
//==============================================================================

/**
 * @brief Tests an expected against an unexpected: it holds an error, and the
 *        errors are equal.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the unexpected.
 * @return true when they are.
 */
template<typename T,
         typename E,
         typename G>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    expected<T, E> const& _lhs,
    unexpected<G> const&  _rhs
)
{
    return !_lhs.has_value() && (_lhs.error() == _rhs.error());
}

/**
 * @brief Tests an expected<void, E> against an unexpected: it holds an error,
 *        and the errors are equal.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the unexpected.
 * @return true when they are.
 */
template<typename E,
         typename G>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    expected<void, E> const& _lhs,
    unexpected<G> const&     _rhs
)
{
    return !_lhs.has_value() && (_lhs.error() == _rhs.error());
}


//==============================================================================
// 4.  OPERATOR!=  (C++11-C++17 only)
//==============================================================================
// C++20 synthesises these from op==; we provide them explicitly on
// earlier tiers and skip on C++20+ to avoid ambiguity.

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests two expecteds for inequality.
 *
 * @param[in] _lhs  the left expected.
 * @param[in] _rhs  the right expected.
 * @return !(_lhs == _rhs).
 */
template<typename T1,
         typename E1,
         typename T2,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    expected<T1, E1> const& _lhs,
    expected<T2, E2> const& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests two expected<void, ...> for inequality.
 *
 * @param[in] _lhs  the left expected.
 * @param[in] _rhs  the right expected.
 * @return !(_lhs == _rhs).
 */
template<typename E1,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    expected<void, E1> const& _lhs,
    expected<void, E2> const& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests an expected against a bare value for inequality.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the value.
 * @return !(_lhs == _rhs).
 */
template<typename T,
         typename E,
         typename U>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    expected<T, E> const& _lhs,
    U const&              _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests an expected against an unexpected for inequality.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the unexpected.
 * @return !(_lhs == _rhs).
 */
template<typename T,
         typename E,
         typename G>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    expected<T, E> const& _lhs,
    unexpected<G> const&  _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests an expected<void, E> against an unexpected for inequality.
 *
 * @param[in] _lhs  the expected.
 * @param[in] _rhs  the unexpected.
 * @return !(_lhs == _rhs).
 */
template<typename E,
         typename G>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    expected<void, E> const& _lhs,
    unexpected<G> const&     _rhs
)
{
    return !(_lhs == _rhs);
}

#endif  // !C++20


}  // re_std


#endif  // RE_STD_EXPECTED_COMPARE_HPP
