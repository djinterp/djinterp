/*******************************************************************************
* djinterp [re_std]                                                      gcd.hpp
*
* gcd(_a, _b) returns the greatest common divisor of |_a| and |_b|.
*
* return type:
*   common_type<M, N>::type — the wider of the two integral types.
*   The result is always non-negative.
*
* preconditions (per the standard):
*   - both M and N are integer types other than bool.
*   - the absolute values of _a and _b must be representable in the
*     common type.
*
* implementation strategy:
*   - convert each input to its corresponding unsigned type via the
*     "unsigned-cast of negation when negative" trick, which avoids
*     UB on INT_MIN.
*   - apply the Euclidean algorithm in unsigned space.
*   - cast back to common_type.
*
* added in std C++17; constexpr from inception.
*
* HOW TO USE
* ----------
*   Include this header for re_std::gcd, part of re_std's <numeric>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/numeric/gcd.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_NUMERIC_GCD_HPP
#define RE_STD_NUMERIC_GCD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/common_type.hpp"    // common_type
    #include "../type_traits/is_integral.hpp"    // is_integral
    #include "../type_traits/is_same.hpp"        // is_same
    #include "../type_traits/make_unsigned.hpp"  // make_unsigned
    #include "../type_traits/remove_cv.hpp"      // remove_cv


namespace re_std
{
namespace internal
{

    /**
     * @brief Returns the magnitude of _v as an unsigned value, the type's
     *        minimum included, where -_v would overflow.
     *
     * @param[in] _v  the value.
     * @return |_v|, unsigned; _v itself for an unsigned T.
     */
    template<typename T>
    constexpr
    typename re_std::make_unsigned<T>::type
    gcd_abs_signed(
        T _v
    ) RE_STD_NOEXCEPT
    {
        return _v < 0
            ? static_cast<typename re_std::make_unsigned<T>::type>(0)
              - static_cast<typename re_std::make_unsigned<T>::type>(_v)
            : static_cast<typename re_std::make_unsigned<T>::type>(_v);
    }

    /**
     * @brief Runs Euclid's algorithm on two unsigned values, so no step can go
     *        negative.
     *
     * @param[in] _a  the first value.
     * @param[in] _b  the second value.
     * @return their greatest common divisor.
     */
    template<typename U>
    RE_STD_CONSTEXPR_CPP14
    U
    gcd_kernel(
        U _a,
        U _b
    ) RE_STD_NOEXCEPT
    {
        while (_b != 0)
        {
            U t = _b;
            _b = _a % _b;
            _a = t;
        }

        return _a;
    }

}  // internal
/**
 * @brief Returns the greatest common divisor of |_a| and |_b|.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @pre    M and N are integral and not bool, checked at compile time.
 * @return the divisor in the common type; 0 when both are 0.
 */
template<typename M,
         typename N>
RE_STD_CONSTEXPR_CPP14
typename re_std::common_type<M, N>::type
gcd(
    M _a,
    N _b
) RE_STD_NOEXCEPT
{
    static_assert( ( (re_std::is_integral<M>::value) &&
                     (re_std::is_integral<N>::value) ),
                  "re_std::gcd requires integer arguments");
    static_assert(!re_std::is_same<
                      typename re_std::remove_cv<M>::type, bool>::value,
                  "re_std::gcd does not accept bool");
    static_assert(!re_std::is_same<
                      typename re_std::remove_cv<N>::type, bool>::value,
                  "re_std::gcd does not accept bool");

    typedef typename re_std::common_type<M, N>::type          result_type;
    typedef typename re_std::make_unsigned<result_type>::type unsigned_result;

    const unsigned_result au =
        static_cast<unsigned_result>(internal::gcd_abs_signed(_a));
    const unsigned_result bu =
        static_cast<unsigned_result>(internal::gcd_abs_signed(_b));

    return static_cast<result_type>(internal::gcd_kernel(au,
                                                         bu));
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_GCD_HPP
