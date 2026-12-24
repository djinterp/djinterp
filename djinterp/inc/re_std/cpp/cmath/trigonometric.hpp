/*******************************************************************************
* djinterp [re_std]                                            trigonometric.hpp
*
* the trigonometric functions:
*   acos, asin, atan, atan2, cos, sin and tan, in radians.
*
*   TWO HALVES. At run time each is the C library's function, whose last digit
* is the library's own business and differs between libraries. In a constant
* expression, where no library can be called, it is a kernel in pure arithmetic
* from djinterp's math module, correctly rounded but where the exact value lies
* within the kernel's error of a midpoint. So a constant and a run-time call can
* differ in the last place, as they do in any compiler that folds such calls.
*
*   constexpr FROM C++14, on every compiler that has is_constant_evaluated. std
* asks it from C++26. A result std would report an error for, a NaN from numbers
* or an overflow, is no constant expression.
*
*   EVERY FINITE ARGUMENT IS REDUCED EXACTLY in a constant expression, the
* largest too, with 2/pi to as many of its bits as the argument reaches.
*
*   sin(numbers::pi) IS NOT ZERO, and is right: the double nearest pi is not pi,
* and the result is how far off it is.
*
* HOW TO USE
* ----------
*   Include this header for re_std::acos, asin, atan, atan2, cos, sin and tan,
* part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/trigonometric.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CIRCULAR FUNCTIONS
    ------------------
2.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_TRIGONOMETRIC_HPP
#define RE_STD_CMATH_TRIGONOMETRIC_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_result
#include "./kernel_trigonometric.hpp"  // kernel::*


namespace re_std
{


//==============================================================================
// 1.  CIRCULAR FUNCTIONS
//==============================================================================

/**
 * @brief Takes the arc cosine.
 *
 * @param[in] _value  the cosine; from -1 to 1.
 * @return the angle, from 0 to pi.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
acos(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::acos<float_type>(value),
                                    value,
                                    value)
        : internal::libm::acos(value);
}

/**
 * @brief Takes the arc sine.
 *
 * @param[in] _value  the sine; from -1 to 1.
 * @return the angle, from -pi/2 to pi/2.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
asin(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::asin<float_type>(value),
                                    value,
                                    value)
        : internal::libm::asin(value);
}

/**
 * @brief Takes the arc tangent.
 *
 * @param[in] _value  the tangent.
 * @return the angle, from -pi/2 to pi/2.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
atan(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::atan<float_type>(value),
                                    value,
                                    value)
        : internal::libm::atan(value);
}

/**
 * @brief Gives a point's angle.
 *
 * @param[in] _y  the point's height.
 * @param[in] _x  the point's distance to the right.
 * @return the angle from the positive x axis, from -pi to pi; the signs of
 *         zeros choose the side.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
atan2(
    First  _y,
    Second _x
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    const float_type y = static_cast<float_type>(_y);
    const float_type x = static_cast<float_type>(_x);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(
              internal::kernel::atan2<float_type>(y,
                                                  x),
              y,
              x)
        : internal::libm::atan2(y,
                                x);
}

/**
 * @brief Takes the cosine.
 *
 * @param[in] _value  the angle; finite.
 * @return the cosine.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
cos(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::cos<float_type>(value),
                                    value,
                                    value)
        : internal::libm::cos(value);
}

/**
 * @brief Takes the sine.
 *
 * @param[in] _value  the angle; finite.
 * @return the sine.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
sin(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::sin<float_type>(value),
                                    value,
                                    value)
        : internal::libm::sin(value);
}

/**
 * @brief Takes the tangent.
 *
 * @param[in] _value  the angle; finite.
 * @return the tangent.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
tan(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::tan<float_type>(value),
                                    value,
                                    value)
        : internal::libm::tan(value);
}


//==============================================================================
// 2.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // acosf / acosl / asinf / asinl / atanf / atanl / atan2f / atan2l / cosf /
    // cosl / sinf / sinl / tanf / tanl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::acosf;
    using ::acosl;
    using ::asinf;
    using ::asinl;
    using ::atanf;
    using ::atanl;
    using ::atan2f;
    using ::atan2l;
    using ::cosf;
    using ::cosl;
    using ::sinf;
    using ::sinl;
    using ::tanf;
    using ::tanl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_TRIGONOMETRIC_HPP
