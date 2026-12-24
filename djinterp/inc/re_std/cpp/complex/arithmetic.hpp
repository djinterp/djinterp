/*******************************************************************************
* djinterp [re_std]                                               arithmetic.hpp
*
* The arithmetic of complex numbers:
*   The signs + and -, and + - * / of two complex numbers or of a complex and a
* real one. A real operand is taken as itself and not as a complex number with a
* 0, which is what keeps an infinite number times 2 an infinity.
*
*   BOTH OPERANDS HAVE ONE Type, as in std: z * 2 does not compile for a
* complex<double>, and z * 2.0 does. The compound operators, which are members,
* convert.
*
*   WHAT A PRODUCT AND A QUOTIENT PROMISE is in complex_internal.hpp: the
* textbook formulas, C's Annex G at the infinities, and a quotient that neither
* overflows nor underflows on its way.
*
*   constexpr: sums and differences from C++11, products and quotients from
* C++14. std asks all of it from C++20.
*
* HOW TO USE
* ----------
*   Include this header for the operators + - * /, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/arithmetic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SIGNS
    -----
2.  SUMS
    ----
3.  PRODUCTS
    --------
*/

#ifndef RE_STD_COMPLEX_ARITHMETIC_HPP
#define RE_STD_COMPLEX_ARITHMETIC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./complex.hpp"     // complex


namespace re_std
{


//==============================================================================
// 1.  SIGNS
//==============================================================================

/**
 * @brief Returns a number as it is.
 *
 * @param[in] _z  the number.
 * @return _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator+(
    const complex<Type>& _z
)
{
    return _z;
}

/**
 * @brief Negates a number.
 *
 * @param[in] _z  the number.
 * @return _z with both parts negated.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator-(
    const complex<Type>& _z
)
{
    return complex<Type>(-_z.real(), -_z.imag());
}


//==============================================================================
// 2.  SUMS
//==============================================================================

/**
 * @brief Adds two complex numbers.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the sum.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator+(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    return complex<Type>(_lhs.real() + _rhs.real(),
                         _lhs.imag() + _rhs.imag());
}

/**
 * @brief Adds a complex and a real number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the sum.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator+(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return complex<Type>(_lhs.real() + _rhs, _lhs.imag());
}

/**
 * @brief Adds a real and a complex number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the sum.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator+(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    return complex<Type>(_lhs + _rhs.real(), _rhs.imag());
}

/**
 * @brief Subtracts two complex numbers.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs - _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator-(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    return complex<Type>(_lhs.real() - _rhs.real(),
                         _lhs.imag() - _rhs.imag());
}

/**
 * @brief Subtracts a complex and a real number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs - _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator-(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return complex<Type>(_lhs.real() - _rhs, _lhs.imag());
}

/**
 * @brief Subtracts a real and a complex number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs - _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
complex<Type>
operator-(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    return complex<Type>(_lhs - _rhs.real(), -_rhs.imag());
}


//==============================================================================
// 3.  PRODUCTS
//==============================================================================

/**
 * @brief Multiplies two complex numbers.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the product.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator*(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    complex<Type> result(_lhs);

    result *= _rhs;

    return result;
}

/**
 * @brief Multiplies a complex and a real number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the product.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator*(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return complex<Type>(_lhs.real() * _rhs, _lhs.imag() * _rhs);
}

/**
 * @brief Multiplies a real and a complex number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return the product.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator*(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    return complex<Type>(_lhs * _rhs.real(), _lhs * _rhs.imag());
}

/**
 * @brief Divides two complex numbers.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs / _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator/(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    complex<Type> result(_lhs);

    result /= _rhs;

    return result;
}

/**
 * @brief Divides a complex and a real number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs / _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator/(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return complex<Type>(_lhs.real() / _rhs, _lhs.imag() / _rhs);
}

/**
 * @brief Divides a real and a complex number.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return _lhs / _rhs.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
operator/(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    complex<Type> result(_lhs);

    result /= _rhs;

    return result;
}

}  // re_std


#endif  // RE_STD_COMPLEX_ARITHMETIC_HPP
