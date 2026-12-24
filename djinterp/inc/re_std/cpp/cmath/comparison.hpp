/*******************************************************************************
* djinterp [re_std]                                               comparison.hpp
*
* the quiet floating-point comparisons:
*   isgreater, isgreaterequal, isless, islessequal, islessgreater and
* isunordered.
*
*   WHAT THEY ADD TO > AND <: an ordered comparison with a NaN raises the
* invalid-operation flag, and these do not. The answers are the same. A program
* that never reads the floating-point flags gains nothing by them but
* isunordered, which has no operator.
*
*   BACK-PORT: std has them as functions from C++11 and constexpr from C++23.
* re_std has them from C++98, and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::isgreater, isgreaterequal, isless,
* islessequal, islessgreater and isunordered, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/comparison.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  COMPARISON
    ----------
*/

#ifndef RE_STD_CMATH_COMPARISON_HPP
#define RE_STD_CMATH_COMPARISON_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm

#if RE_STD_HAS_C99_MATH


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Tells whether _first is greater than _second, in a constant
     *        expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so; false when either is a NaN.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isgreater(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return _first > _second;
    }

    /**
     * @brief Tells whether _first is greater than _second or equal to it, in a
     *        constant expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so; false when either is a NaN.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isgreaterequal(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return _first >= _second;
    }

    /**
     * @brief Tells whether _first is less than _second, in a constant
     *        expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so; false when either is a NaN.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isless(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return _first < _second;
    }

    /**
     * @brief Tells whether _first is less than _second or equal to it, in a
     *        constant expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so; false when either is a NaN.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_islessequal(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return _first <= _second;
    }

    /**
     * @brief Tells whether _first is less or greater than _second, in a
     *        constant expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so; false when either is a NaN.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_islessgreater(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return ( (_first < _second) ||
                 (_first > _second) );
    }

    /**
     * @brief Tells whether either is a NaN, so that no order holds, in a
     *        constant expression.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return true if so.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isunordered(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return ( (_first != _first) ||
                 (_second != _second) );
    }

}  // internal


//==============================================================================
// 2.  COMPARISON
//==============================================================================

/**
 * @brief Tells whether _first is greater than _second, without raising
 *        FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so; false when either is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
isgreater(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isgreater(static_cast<float_type>(_first),
                                       static_cast<float_type>(_second))
        : internal::libm::isgreater(static_cast<float_type>(_first),
                                    static_cast<float_type>(_second));
}

/**
 * @brief Tells whether _first is greater than _second or equal to it, without
 *        raising FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so; false when either is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
isgreaterequal(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isgreaterequal(static_cast<float_type>(_first),
                                            static_cast<float_type>(_second))
        : internal::libm::isgreaterequal(static_cast<float_type>(_first),
                                         static_cast<float_type>(_second));
}

/**
 * @brief Tells whether _first is less than _second, without raising FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so; false when either is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
isless(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isless(static_cast<float_type>(_first),
                                    static_cast<float_type>(_second))
        : internal::libm::isless(static_cast<float_type>(_first),
                                 static_cast<float_type>(_second));
}

/**
 * @brief Tells whether _first is less than _second or equal to it, without
 *        raising FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so; false when either is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
islessequal(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_islessequal(static_cast<float_type>(_first),
                                         static_cast<float_type>(_second))
        : internal::libm::islessequal(static_cast<float_type>(_first),
                                      static_cast<float_type>(_second));
}

/**
 * @brief Tells whether _first is less or greater than _second, without raising
 *        FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so; false when either is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
islessgreater(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_islessgreater(static_cast<float_type>(_first),
                                           static_cast<float_type>(_second))
        : internal::libm::islessgreater(static_cast<float_type>(_first),
                                        static_cast<float_type>(_second));
}

/**
 * @brief Tells whether either is a NaN, so that no order holds, without raising
 *        FE_INVALID.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return true if so.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, First, Second>::type
isunordered(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isunordered(static_cast<float_type>(_first),
                                         static_cast<float_type>(_second))
        : internal::libm::isunordered(static_cast<float_type>(_first),
                                      static_cast<float_type>(_second));
}

}  // re_std

#endif  // RE_STD_HAS_C99_MATH


#endif  // RE_STD_CMATH_COMPARISON_HPP
