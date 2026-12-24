/*******************************************************************************
* djinterp [re_std]                                             manipulation.hpp
*
* the manipulation functions:
*   copysign, nan, nextafter and nexttoward.
*
*   THREE ARE re_std's OWN, for constexpr: std has that from C++23, and re_std
* has copysign's from C++11 and the other two's from C++14. nan reads its
* argument at run time, and is std's from C++11.
*
*   nextafter MOVES BY ONE VALUE OF THE TYPE IT IS CALLED WITH. nextafter(1.0f,
* 2.0) computes in double, the wider of the two, and gives the double after 1,
* which is 1.0f again as a float. Give both arguments the type meant, or call
* nexttoward, whose first argument alone chooses.
*
*   TO THE NEXT VALUE PAST THE GREATEST IS AN OVERFLOW: an infinity at run time,
* and no constant expression.
*
* HOW TO USE
* ----------
*   Include this header for re_std::copysign, nan, nextafter and nexttoward,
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
* path:      /inc/re_std/cpp/cmath/manipulation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  MANIPULATION
    ------------
3.  NAN
    ---
4.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_MANIPULATION_HPP
#define RE_STD_CMATH_MANIPULATION_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_ldexp

#if RE_STD_HAS_C99_MATH


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Returns the next value of the type in a direction.
     *
     * @param[in] _value   the value; no NaN.
     * @param[in] _upward  true for the next above, false for the next below.
     * @return the neighbour; past the greatest value, an overflow the compiler
     *         reports.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_neighbour(
        Float _value,
        bool  _upward
    ) RE_STD_NOEXCEPT
    {
        const bool  negative  = internal::constant_signbit(_value);
        const bool  outward   = (_upward != negative);
        const Float magnitude = negative ? -_value : _value;
        const Float largest   = (numeric_limits<Float>::max)();
        const Float least     = numeric_limits<Float>::denorm_min();
        const int   lowest    = numeric_limits<Float>::min_exponent;
        const int   digits    = numeric_limits<Float>::digits;

        // either way from a zero lies the least subnormal
        if (magnitude == static_cast<Float>(0))
        {
            return _upward ? least : -least;
        }

        // the only way from an infinity is back
        if (magnitude > largest)
        {
            return negative ? -largest : largest;
        }

        int         exponent = 0;
        const Float fraction = internal::constant_frexp(magnitude, exponent);

        // the gap below a power of two is half the gap above, down to the least
        // normal value, below which every gap is the same
        if ( (!outward)                             &&
             (fraction == static_cast<Float>(0.5))  &&
             (exponent > lowest) )
        {
            exponent -= 1;
        }

        const int   place = ((exponent > lowest) ? exponent : lowest) - digits;
        const Float gap   = internal::constant_ldexp(static_cast<Float>(1),
                                                     static_cast<long>(place));
        const Float moved = outward ? (magnitude + gap) : (magnitude - gap);

        // past the greatest value: an infinity no constant expression may hold
        if (moved > largest)
        {
            return (negative ? -moved : moved) / (magnitude - magnitude);
        }

        return negative ? -moved : moved;
    }

    /**
     * @brief Gives a value another's sign.
     *
     * @param[in] _magnitude  the value to take the magnitude of.
     * @param[in] _sign       the value to take the sign of.
     * @return _magnitude, negated if the signs differ.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    constant_copysign(
        Float _magnitude,
        Float _sign
    ) RE_STD_NOEXCEPT
    {
        return ( internal::constant_signbit(_magnitude) ==
                     internal::constant_signbit(_sign) )
            ? _magnitude
            : -_magnitude;
    }

    /**
     * @brief Returns the next value of the type toward another value.
     *
     * @note    The two are compared in the wider type, Toward, which holds
     *          every Float.
     *
     * @param[in] _from    the value to start from.
     * @param[in] _toward  the value to go toward.
     * @return the neighbour, or _toward where the two are equal.
     */
    template<typename Float,
             typename Toward>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_nextafter(
        Float  _from,
        Toward _toward
    ) RE_STD_NOEXCEPT
    {
        // a NaN comes back as it is
        if (_from != _from)
        {
            return _from;
        }

        if ( (_toward != _toward) ||
             (static_cast<Toward>(_from) == _toward) )
        {
            return static_cast<Float>(_toward);
        }

        return internal::constant_neighbour(
            _from,
            (static_cast<Toward>(_from) < _toward));
    }

}  // internal


//==============================================================================
// 2.  MANIPULATION
//==============================================================================

/**
 * @brief Gives a value another's sign, from a zero or a NaN too.
 *
 * @param[in] _magnitude  the value to take the magnitude of.
 * @param[in] _sign       the value to take the sign of.
 * @return _magnitude with the sign of _sign.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<First, Second>::type
copysign(
    First  _magnitude,
    Second _sign
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_copysign(static_cast<float_type>(_magnitude),
                                      static_cast<float_type>(_sign))
        : internal::libm::copysign(static_cast<float_type>(_magnitude),
                                   static_cast<float_type>(_sign));
}

/**
 * @brief Returns the next value of the type toward another value.
 *
 * @note    The type is the promoted one of both arguments.
 *
 * @param[in] _from    the value to start from.
 * @param[in] _toward  the value to go toward.
 * @return the neighbour, or _toward where the two are equal.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
nextafter(
    First  _from,
    Second _toward
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_nextafter(static_cast<float_type>(_from),
                                       static_cast<float_type>(_toward))
        : internal::libm::nextafter(static_cast<float_type>(_from),
                                    static_cast<float_type>(_toward));
}

/**
 * @brief Returns the next value of the type toward a long double, which it need
 *        not be able to hold.
 *
 * @param[in] _from    the value to start from.
 * @param[in] _toward  the value to go toward.
 * @return the neighbour, or _toward converted where the two are equal.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
nexttoward(
    Number      _from,
    long double _toward
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_nextafter(static_cast<float_type>(_from),
                                       _toward)
        : internal::libm::nexttoward(static_cast<float_type>(_from),
                                     _toward);
}


//==============================================================================
// 3.  NAN
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // nan
    //   function: a quiet NaN with the payload a string names; std's own.
    using ::std::nan;

#else

/**
 * @brief Returns a quiet NaN with the payload a string names.
 *
 * @param[in] _payload  a number, or an empty string for the default.
 * @return the NaN.
 */
RE_STD_NODISCARD RE_STD_INLINE
double
nan(
    const char* _payload
) RE_STD_NOEXCEPT
{
    return __builtin_nan(_payload);
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 4.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // copysignf / copysignl / nanf / nanl / nextafterf / nextafterl /
    // nexttowardf / nexttowardl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::copysignf;
    using ::copysignl;
    using ::nanf;
    using ::nanl;
    using ::nextafterf;
    using ::nextafterl;
    using ::nexttowardf;
    using ::nexttowardl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std

#endif  // RE_STD_HAS_C99_MATH


#endif  // RE_STD_CMATH_MANIPULATION_HPP
