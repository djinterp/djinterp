/*******************************************************************************
* re_std [array]                                               array_compare.hpp
*
* array comparison operators header:
*   Provides the six legacy relational operators for array<Type, Size>:
*   operator== (element-wise equality), operator!= (defined as !(==)),
*   operator< (lexicographic less-than), and operator<=, operator>,
*   operator>= (defined via the canonical reflection through op<).
*
*   In C++20, operator!= and the three ordering operators are
* synthesised from operator<=> per [array.syn] — std no longer ships
* explicit overloads. re_std ships explicit overloads on every tier
* for portability: on C++11–C++17 they are the only way to compare
* arrays; on C++20+ they coexist with the three-way overload (in
* array_compare_three_way.hpp).
*
*   CONSTEXPR:
*   - C++98/03: not constexpr (no constexpr keyword).
*   - C++11:    not constexpr (loops disallowed in constexpr function
*     bodies; would need recursion which is awkward across all six).
*   - C++14+:   constexpr — re_std is ahead of std (std waited for
*     C++20 / P1614). The relaxed-constexpr rules from C++14 permit
*     for-loops directly.
*
*   ELEMENT-TYPE REQUIREMENTS:
*   Type must be EqualityComparable for op== / op!=, and
* LessThanComparable for op< and friends. Mismatches produce
* compile errors at the instantiation site of the relevant operator.
* No SFINAE constraint — matches std and avoids dragging in the
* has_op_eq / has_op_lt trait infrastructure.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <array> at once: it
* includes each header of its folder, array/.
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
* path:      /include/re_std/cpp/array/array_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATOR== / OPERATOR!=
    -----------------------
2.  OPERATOR< / OPERATOR<= / OPERATOR> / OPERATOR>=
    -----------------------------------------------
*/

#ifndef RE_STD_ARRAY_COMPARE_HPP
#define RE_STD_ARRAY_COMPARE_HPP 1

// FROM C++98: re_std::array is C++98's now (array.hpp), and its
// comparisons with it; the three-way comparison stays C++20's.
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t
// re_std
#include "./array.hpp"  // array


namespace re_std
{


//==============================================================================
// 1.  OPERATOR== / OPERATOR!=
//==============================================================================

/**
 * @brief Tests whether two arrays hold equal elements at every index.
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when every pair of corresponding elements compares equal; always
 *         true for zero-size arrays.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator==(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    for (std::size_t i = 0; i < Size; ++i)
    {
        if (!(_lhs[i] == _rhs[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Tests whether two arrays differ at some index: !(_lhs == _rhs).
 *
 * @note    C++20 would synthesize it from <=>; re_std keeps it so code at C++11
 *          to C++17 has it.
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when some pair of corresponding elements compares unequal.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator!=(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    return !(_lhs == _rhs);
}


//==============================================================================
// 2.  OPERATOR< / OPERATOR<= / OPERATOR> / OPERATOR>=
//==============================================================================

/**
 * @brief Compares two arrays lexicographically by operator<.
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when the first unequal pair has _lhs's element less; false for
 *         zero-size arrays.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator<(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    for (std::size_t i = 0; i < Size; ++i)
    {
        if (_lhs[i] < _rhs[i])
        {
            return true;
        }

        if (_rhs[i] < _lhs[i])
        {
            return false;
        }
    }

    return false;
}

/**
 * @brief Compares two arrays lexicographically: !(_rhs < _lhs).
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator<=(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Compares two arrays lexicographically: _rhs < _lhs.
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when _lhs is greater than _rhs.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator>(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    return _rhs < _lhs;
}

/**
 * @brief Compares two arrays lexicographically: !(_lhs < _rhs).
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return true when _lhs is not less than _rhs.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
bool
operator>=(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    return !(_lhs < _rhs);
}

}  // re_std


#endif  // RE_STD_ARRAY_COMPARE_HPP
