/*******************************************************************************
* djinterp [re_std]                                               comparison.hpp
*
* The comparison of complex numbers:
*   == and !=, part by part, of two complex numbers or of a complex and a real
* one. A NaN part equals nothing and -0 equals 0. Complex numbers have no order,
* so there is no < and no <=>.
*
*   != IS DECLARED AT EVERY LEVEL. From C++20 the language would write it from
* ==, and std no longer has it; the result is the same.
*
* HOW TO USE
* ----------
*   Include this header for the operators == and !=, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/comparison.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COMPLEX_COMPARISON_HPP
#define RE_STD_COMPLEX_COMPARISON_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./complex.hpp"     // complex


namespace re_std
{

/**
 * @brief Tells whether two complex numbers are equal.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return true if both parts are.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator==(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    return ( (_lhs.real() == _rhs.real()) &&
             (_lhs.imag() == _rhs.imag()) );
}

/**
 * @brief Tells whether a complex and a real number are equal.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return true if both parts are.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator==(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return ( (_lhs.real() == _rhs) &&
             (_lhs.imag() == Type()) );
}

/**
 * @brief Tells whether a real and a complex number are equal.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return true if both parts are.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator==(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    return ( (_lhs == _rhs.real()) &&
             (_rhs.imag() == Type()) );
}

/**
 * @brief Tells whether two complex numbers differ.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return !(_lhs == _rhs).
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator!=(
    const complex<Type>& _lhs,
    const complex<Type>& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tells whether a complex and a real number differ.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return !(_lhs == _rhs).
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator!=(
    const complex<Type>& _lhs,
    const Type&          _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tells whether a real and a complex number differ.
 *
 * @param[in] _lhs  the left operand.
 * @param[in] _rhs  the right operand.
 * @return !(_lhs == _rhs).
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
bool
operator!=(
    const Type&          _lhs,
    const complex<Type>& _rhs
)
{
    return !(_lhs == _rhs);
}

}  // re_std


#endif  // RE_STD_COMPLEX_COMPARISON_HPP
