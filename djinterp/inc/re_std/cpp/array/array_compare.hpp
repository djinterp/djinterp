/*******************************************************************************
* djinterp [re_std]                                            array_compare.hpp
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
* path:      /inc/re_std/cpp/array/array_compare.hpp
* link(s):   TBA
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

// operator==
//   function: true if every pair of corresponding elements compares
// equal. Zero-size arrays always compare equal.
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

// operator!=
//   function: defined as !(_lhs == _rhs). On C++20 the standard
// synthesises this from op<=>; re_std keeps it explicit so user
// code compiled at C++11–C++17 can still rely on it.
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

// operator<
//   function: lexicographic less-than. Element-wise comparison
// using operator<; returns the result of the first mismatched pair.
// note: zero-size arrays compare equal, so op< returns false.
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

// operator<=
//   function: defined as !(_rhs < _lhs).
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

// operator>
//   function: defined as _rhs < _lhs.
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

// operator>=
//   function: defined as !(_lhs < _rhs).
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
