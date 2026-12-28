/*******************************************************************************
* djinterp [re_std]                                                      lcm.hpp
*
* lcm algorithm header:
* lcm(_a, _b) returns the least common multiple of |_a| and |_b|.
*
* return type: common_type<M, N>::type. Always non-negative.
*
* identity:  lcm(0, k) == 0  for any k (including k = 0).
*
* implementation:  |a / gcd(a, b)| * |b|, with the division done first
* to reduce intermediate overflow. UB if the result is not
* representable in the common type — std requires the same.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <numeric> at once: it
* includes each header of its folder, numeric/.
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
* path:      /inc/re_std/cpp/numeric/lcm.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_NUMERIC_LCM_HPP
#define RE_STD_NUMERIC_LCM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/common_type.hpp"    // common_type
    #include "../type_traits/is_integral.hpp"    // is_integral
    #include "../type_traits/is_same.hpp"        // is_same
    #include "../type_traits/make_unsigned.hpp"  // make_unsigned
    #include "../type_traits/remove_cv.hpp"      // remove_cv

    #include "./gcd.hpp"  // gcd_abs_signed, gcd_kernel


namespace re_std
{

/**
 * @brief Returns the least common multiple of |_a| and |_b|.
 *
 * @note    It divides by the divisor before it multiplies, to keep the product
 *          small.
 * @warning std leaves a result that does not fit the common type undefined;
 *          here the product wraps as an unsigned value and converts back.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @pre    M and N are integral and not bool, checked at compile time.
 * @return the multiple in the common type; 0 when either is 0.
 */
template<typename M,
         typename N>
RE_STD_CONSTEXPR_CPP14
typename re_std::common_type<M, N>::type
lcm(
    M _a,
    N _b
) RE_STD_NOEXCEPT
{
    static_assert( ( (re_std::is_integral<M>::value) &&
                     (re_std::is_integral<N>::value) ),
                  "re_std::lcm requires integer arguments");
    static_assert(!re_std::is_same<
                      typename re_std::remove_cv<M>::type, bool>::value,
                  "re_std::lcm does not accept bool");
    static_assert(!re_std::is_same<
                      typename re_std::remove_cv<N>::type, bool>::value,
                  "re_std::lcm does not accept bool");

    typedef typename re_std::common_type<M, N>::type          result_type;
    typedef typename re_std::make_unsigned<result_type>::type unsigned_result;

    if (_a == 0 || _b == 0)
    {
        return 0;
    }

    const unsigned_result au =
        static_cast<unsigned_result>(internal::gcd_abs_signed(_a));
    const unsigned_result bu =
        static_cast<unsigned_result>(internal::gcd_abs_signed(_b));

    // divide first to limit overflow of the intermediate product.
    return static_cast<result_type>((au / internal::gcd_kernel(au,
                                                               bu)) * bu);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_LCM_HPP
