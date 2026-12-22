/*******************************************************************************
* djinterp [re_std]                                                 midpoint.hpp
*
* midpoint algorithm header:
* midpoint(_a, _b) returns the average of _a and _b without overflow.
*
* For INTEGRAL types, the obvious (a + b) / 2 formula overflows when
* a + b exceeds the type's range. The standard mandates an overflow-
* free formulation that rounds toward _a:
*
*   midpoint(7, 10)        ==  8   (rounds toward a == 7)
*   midpoint(10, 7)        ==  9   (rounds toward a == 10)
*   midpoint(INT_MAX, 1)   ==  representable correctly
*
* For POINTER types into the same array, returns a pointer halfway
* between (rounds toward _a). Per the standard, _a and _b must point
* into the same array (or be one-past-the-end of it); other pointer
* relationships are UB.
*
* deferred (separate follow-up phase):
*   - floating-point midpoint(double, double) — has subtle rounding
*     and infinity/NaN requirements that benefit from focused testing.
*
* added in std C++20.
*
* HOW TO USE
* ----------
*   Include this header for re_std::midpoint, part of re_std's <numeric>; it
* needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/numeric/midpoint.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_MIDPOINT_HPP
#define RE_STD_NUMERIC_MIDPOINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>      // size_t
    #include <type_traits>  // enable_if, is_same


namespace re_std
{

/**
 * @brief Returns the integer half way from _a to _b, rounded toward _a, by
 *        halving their distance as an unsigned value.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return the midpoint.
 */
template<typename T>
constexpr
typename std::enable_if
<
std::is_integral<T>::value
&& !std::is_same<typename std::remove_cv<T>::type, bool>::value,
T
>::type
midpoint(
    T _a,
    T _b
) RE_STD_NOEXCEPT
{
    typedef typename std::make_unsigned<T>::type unsigned_type;

    return _a > _b
        ? static_cast<T>(_a - static_cast<T>(
              static_cast<unsigned_type>(_a - _b) / 2))
        : static_cast<T>(_a + static_cast<T>(
              static_cast<unsigned_type>(_b - _a) / 2));
}

/**
 * @brief Returns the pointer half way from _a to _b, rounded toward _a.
 *
 * @param[in] _a  the first pointer.
 * @param[in] _b  the second pointer.
 * @pre    _a and _b point into, or one past, the same array.
 * @return _a + (_b - _a) / 2.
 */
template<typename T>
constexpr
T*
midpoint(
    T* _a,
    T* _b
) RE_STD_NOEXCEPT
{
    return _a + (_b - _a) / 2;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_MIDPOINT_HPP
