/*******************************************************************************
* djinterp [re_std]                                         complex_literals.hpp
*
* The imaginary literals:
*   3.0i is a complex<double>, 3.0if a complex<float> and 3.0il a complex<long
* double>, each with a real part of 0; an integer works as well. So 1.0 + 2.0i
* is a number, after
*
*     using namespace re_std::complex_literals;
*
*   FROM C++14, as in std. re_std's other literals start at C++11, but there GCC
* and Clang take i for a suffix of their own, C's _Complex, or refuse it.
*
* HOW TO USE
* ----------
*   Include this header for re_std's complex_literals, part of re_std's
* <complex>.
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
* requires:  C++14 <--> C++26
* path:      /inc/re_std/cpp/complex/complex_literals.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COMPLEX_LITERALS_HPP
#define RE_STD_COMPLEX_LITERALS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

// re_std
#include "./complex.hpp"  // complex


namespace re_std
{

// inline, as std declares them, and as re_std's other literals declare the
// first: a namespace opened non-inline cannot be reopened inline
inline namespace literals
{
inline namespace complex_literals
{

// i, if and il lack the leading underscore user code needs: they are std's
// spellings. The warning is for user code.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wuser-defined-literals"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wliteral-suffix"
#endif

    /**
     * @brief Makes an imaginary number of a floating literal: 0 + _value i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<double>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<double>
    operator""i(
        long double _value
    )
    {
        return complex<double>(0.0, static_cast<double>(_value));
    }

    /**
     * @brief Makes an imaginary number of a integer literal: 0 + _value i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<double>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<double>
    operator""i(
        unsigned long long _value
    )
    {
        return complex<double>(0.0, static_cast<double>(_value));
    }

    /**
     * @brief Makes an imaginary float number of a floating literal: 0 + _value
     *        i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<float>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<float>
    operator""if(
        long double _value
    )
    {
        return complex<float>(0.0f, static_cast<float>(_value));
    }

    /**
     * @brief Makes an imaginary float number of a integer literal: 0 + _value
     *        i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<float>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<float>
    operator""if(
        unsigned long long _value
    )
    {
        return complex<float>(0.0f, static_cast<float>(_value));
    }

    /**
     * @brief Makes an imaginary long double number of a floating literal: 0 +
     *        _value i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<long double>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<long double>
    operator""il(
        long double _value
    )
    {
        return complex<long double>(0.0L, _value);
    }

    /**
     * @brief Makes an imaginary long double number of a integer literal: 0 +
     *        _value i.
     *
     * @param[in] _value  the literal's value.
     * @return complex<long double>(0, _value).
     */
    RE_STD_CONSTEXPR
    complex<long double>
    operator""il(
        unsigned long long _value
    )
    {
        return complex<long double>(0.0L, static_cast<long double>(_value));
    }

#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

}  // complex_literals
}  // literals

}  // re_std

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER


#endif  // RE_STD_COMPLEX_LITERALS_HPP
