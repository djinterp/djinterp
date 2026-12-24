/*******************************************************************************
* djinterp [re_std]                                                   values.hpp
*
* The parts and the values of a complex number:
*   real and imag, the parts; abs, arg and norm, the modulus, the angle and the
* squared modulus; conj, the conjugate; proj, the projection onto the Riemann
* sphere; and polar, a number from its modulus and angle.
*
*   A REAL ARGUMENT IS A COMPLEX NUMBER WITH A 0: arg, conj, imag, norm, proj
* and real take one too, C++11's. An integer counts as a double. conj and proj
* then return a complex number.
*
*   abs AND arg ARE <cmath>'S hypot AND atan2, so abs neither overflows nor
* underflows on its way, and an infinite part makes it infinite though the other
* be a NaN.
*
*   constexpr: real, imag, conj and norm of a complex number from C++11, the
* rest from C++14. std asks real, imag, conj and norm from C++20 and the rest
* from C++26.
*
* HOW TO USE
* ----------
*   Include this header for re_std::real, imag, abs, arg, norm, conj, proj and
* polar, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/values.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REAL ARGUMENTS
    --------------
2.  THE PARTS
    ---------
3.  THE MODULUS AND THE ANGLE
    -------------------------
4.  RELATED NUMBERS
    ---------------
*/

#ifndef RE_STD_COMPLEX_VALUES_HPP
#define RE_STD_COMPLEX_VALUES_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./complex.hpp"                     // complex
#include "../cmath/hypot.hpp"                // hypot
#include "../cmath/trigonometric.hpp"        // atan2, cos, sin
#include "../cmath/classification.hpp"       // isinf, signbit
#include "../type_traits/is_arithmetic.hpp"  // is_arithmetic


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  REAL ARGUMENTS
//==============================================================================

    // complex_real
    //   trait: the type a real argument is taken in, double for an integer;
    // without a type for one that is no arithmetic type.
    template<typename Number,
             bool     Arithmetic = is_arithmetic<Number>::value>
    struct complex_real
    {};

    // complex_real<Number, true>
    //   trait: as <cmath> promotes it.
    template<typename Number>
    struct complex_real<Number, true>
        : promoted<Number>
    {};

}  // internal


//==============================================================================
// 2.  THE PARTS
//==============================================================================

/**
 * @brief Returns the real part.
 *
 * @param[in] _z  the number.
 * @return _z.real().
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
Type
real(
    const complex<Type>& _z
)
{
    return _z.real();
}

/**
 * @brief Returns the real part of a real number.
 *
 * @param[in] _value  a real number.
 * @return _value, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::complex_real<Number>::type
real(
    Number _value
)
{
    return static_cast<
        typename internal::complex_real<Number>::type>(_value);
}

/**
 * @brief Returns the imaginary part.
 *
 * @param[in] _z  the number.
 * @return _z.imag().
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
Type
imag(
    const complex<Type>& _z
)
{
    return _z.imag();
}

/**
 * @brief Returns the imaginary part of a real number.
 *
 * @param[in] _value  a real number.
 * @return 0.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::complex_real<Number>::type
imag(
    Number
)
{
    return static_cast<
        typename internal::complex_real<Number>::type>(0);
}


//==============================================================================
// 3.  THE MODULUS AND THE ANGLE
//==============================================================================

/**
 * @brief Returns the modulus.
 *
 * @param[in] _z  the number.
 * @return the distance from 0, infinite where a part is.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
Type
abs(
    const complex<Type>& _z
)
{
    return static_cast<Type>(re_std::hypot(_z.real(), _z.imag()));
}

/**
 * @brief Returns the angle.
 *
 * @param[in] _z  the number.
 * @return the angle in radians, from -pi to pi, cut along the negative real
 *         axis.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
Type
arg(
    const complex<Type>& _z
)
{
    return static_cast<Type>(re_std::atan2(_z.imag(), _z.real()));
}

/**
 * @brief Returns the angle of a real number.
 *
 * @param[in] _value  a real number.
 * @return 0, or pi for a negative number and for -0.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::complex_real<Number>::type
arg(
    Number _value
)
{
    typedef typename internal::complex_real<Number>::type float_type;

    return re_std::atan2(static_cast<float_type>(0),
                         static_cast<float_type>(_value));
}

/**
 * @brief Returns the squared modulus.
 *
 * @note    Unlike abs squared, it overflows where a square does.
 *
 * @param[in] _z  the number.
 * @return the sum of the parts' squares.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
Type
norm(
    const complex<Type>& _z
)
{
    return (_z.real() * _z.real()) + (_z.imag() * _z.imag());
}

/**
 * @brief Returns the squared modulus of a real number.
 *
 * @param[in] _value  a real number.
 * @return _value squared.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::complex_real<Number>::type
norm(
    Number _value
)
{
    return static_cast<
               typename internal::complex_real<Number>::type>(_value) *
           static_cast<
               typename internal::complex_real<Number>::type>(_value);
}


//==============================================================================
// 4.  RELATED NUMBERS
//==============================================================================

/**
 * @brief Returns the conjugate.
 *
 * @param[in] _z  the number.
 * @return _z with its imaginary part negated.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
conj(
    const complex<Type>& _z
)
{
    return complex<Type>(_z.real(), -_z.imag());
}

/**
 * @brief Returns the conjugate of a real number.
 *
 * @param[in] _value  a real number.
 * @return _value - 0i.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<
    typename internal::complex_real<Number>::type>
conj(
    Number _value
)
{
    typedef typename internal::complex_real<Number>::type float_type;

    return complex<float_type>(static_cast<float_type>(_value),
                               -static_cast<float_type>(0));
}

/**
 * @brief Projects a number onto the Riemann sphere, which has one infinity.
 *
 * @param[in] _z  the number.
 * @return _z, or for an infinite one +infinity with a 0 of the imaginary part's
 *         sign.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
proj(
    const complex<Type>& _z
)
{
    if ( (re_std::isinf(_z.real())) ||
         (re_std::isinf(_z.imag())) )
    {
        return complex<Type>(
            numeric_limits<Type>::infinity(),
            re_std::signbit(_z.imag()) ? -static_cast<Type>(0)
                                       : static_cast<Type>(0));
    }

    return _z;
}

/**
 * @brief Projects a real number onto the Riemann sphere.
 *
 * @param[in] _value  a real number.
 * @return _value, or +infinity for either infinity.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<
    typename internal::complex_real<Number>::type>
proj(
    Number _value
)
{
    typedef typename internal::complex_real<Number>::type float_type;

    return re_std::proj(
        complex<float_type>(static_cast<float_type>(_value)));
}

/**
 * @brief Makes a number of its modulus and its angle.
 *
 * @param[in] _modulus  the modulus.
 * @param[in] _angle    the angle in radians.
 * @pre    _modulus is not negative and not a NaN, and _angle is finite.
 * @return the number _modulus from 0 in the direction _angle.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
polar(
    const Type& _modulus,
    const Type& _angle = Type()
)
{
    // on the real axis, where an infinite modulus times sin 0 would be a NaN
    if (_angle == Type())
    {
        return complex<Type>(_modulus, _angle);
    }

    return complex<Type>(
        static_cast<Type>(_modulus * re_std::cos(_angle)),
        static_cast<Type>(_modulus * re_std::sin(_angle)));
}

}  // re_std


#endif  // RE_STD_COMPLEX_VALUES_HPP
