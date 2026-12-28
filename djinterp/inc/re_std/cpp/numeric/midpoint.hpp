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
*   midpoint(INT_MAX, INT_MIN) ==  0, and a constant expression
*
* For POINTER types into the same array, returns a pointer halfway
* between (rounds toward _a). Per the standard, _a and _b must point
* into the same array (or be one-past-the-end of it); other pointer
* relationships are UB.
*
*   The midpoint of two floating-point numbers, which rounds and overflows in
* its own way, is in midpoint_floating.hpp.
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
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_NUMERIC_MIDPOINT_HPP
#define RE_STD_NUMERIC_MIDPOINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/enable_if.hpp"      // enable_if
    #include "../type_traits/is_integral.hpp"    // is_integral
    #include "../type_traits/is_object.hpp"      // is_object
#include "../type_traits/is_same.hpp"            // is_same
    #include "../type_traits/make_unsigned.hpp"  // make_unsigned
    #include "../type_traits/remove_cv.hpp"      // remove_cv


namespace re_std
{

/**
 * @brief Returns the integer half way from _a to _b, rounded toward _a, by
 *        halving their distance as an unsigned value.
 *
 * @note The distance is taken between the two values as unsigned ones, where
 *       it cannot overflow: midpoint(INT_MAX, INT_MIN) is 0, and a constant
 *       expression. Half of it always fits T, so the last step does not
 *       overflow either.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return the midpoint.
 */
template<typename T>
constexpr
typename re_std::enable_if
<
re_std::is_integral<T>::value
&& !re_std::is_same<typename re_std::remove_cv<T>::type, bool>::value,
T
>::type
midpoint(
    T _a,
    T _b
) RE_STD_NOEXCEPT
{
    typedef typename re_std::make_unsigned<T>::type unsigned_type;

    return (_a > _b)
        ? static_cast<T>(_a - static_cast<T>(
              static_cast<unsigned_type>(static_cast<unsigned_type>(_a) -
                                         static_cast<unsigned_type>(_b)) /
              2u))
        : static_cast<T>(_a + static_cast<T>(
              static_cast<unsigned_type>(static_cast<unsigned_type>(_b) -
                                         static_cast<unsigned_type>(_a)) /
              2u));
}

/**
 * @brief Returns the pointer half way from _a to _b, rounded toward _a; to
 *        objects only, not to functions or void.
 *
 * @param[in] _a  the first pointer.
 * @param[in] _b  the second pointer.
 * @pre    _a and _b point into, or one past, the same array.
 * @return _a + (_b - _a) / 2.
 */
template<typename T,
         typename enable_if<is_object<T>::value, int>::type = 0>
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
