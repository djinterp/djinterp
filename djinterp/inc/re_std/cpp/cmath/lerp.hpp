/*******************************************************************************
* djinterp [re_std]                                                     lerp.hpp
*
* lerp, linear interpolation:
*   lerp(a, b, t) IS a + t * (b - a), and no single formula gives what std asks
* of it: exactly a at 0 and b at 1; never turning back as t grows; and a itself
* for every t where a and b are equal. a + t * (b - a) can miss b at 1, and (1 -
* t) * a + t * b can turn back. This is the form of P0811R3, the proposal std
* took it from, which picks by the signs of the ends.
*
*   BACK-PORT: std has it from C++20. re_std has it from C++98, and constexpr
* from C++11: it is comparison and arithmetic alone.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lerp, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/lerp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CMATH_LERP_HPP
#define RE_STD_CMATH_LERP_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted


namespace re_std
{

namespace internal
{

    /**
     * @brief Keeps rounding from carrying an interpolated value past the end.
     *
     * @param[in] _point  the interpolated value.
     * @param[in] _end    the end to stay on the right side of.
     * @param[in] _above  true if the result may not be below _end.
     * @return _point, or _end where rounding had passed it.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    lerp_end(
        Float _point,
        Float _end,
        bool  _above
    ) RE_STD_NOEXCEPT
    {
        return _above
            ? ((_point < _end) ? _end : _point)
            : ((_point > _end) ? _end : _point);
    }

    /**
     * @brief Interpolates between two values of one type.
     *
     * @param[in] _a  the value at 0.
     * @param[in] _b  the value at 1.
     * @param[in] _t  how far to go.
     * @return _a + _t * (_b - _a).
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    lerp_between(
        Float _a,
        Float _b,
        Float _t
    ) RE_STD_NOEXCEPT
    {
        return ( ( (_a <= static_cast<Float>(0)) &&
                   (_b >= static_cast<Float>(0)) )  ||
                 ( (_a >= static_cast<Float>(0)) &&
                   (_b <= static_cast<Float>(0)) ) )
            // ends of opposite signs: neither product cancels the other
            ? ((_t * _b) + ((static_cast<Float>(1) - _t) * _a))
            : ( (_t == static_cast<Float>(1))
                  ? _b
                  : internal::lerp_end((_a + (_t * (_b - _a))),
                                       _b,
                                       ((_t > static_cast<Float>(1)) ==
                                            (_b > _a))) );
    }

}  // internal

/**
 * @brief Interpolates linearly between two values.
 *
 * @param[in] _a  the value at 0.
 * @param[in] _b  the value at 1.
 * @param[in] _t  how far to go; outside 0 to 1 it extrapolates.
 * @return _a + _t * (_b - _a), computed so that it is _a at 0 and _b at 1,
 *         exactly.
 */
template<typename First,
         typename Second,
         typename Third>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<First, Second, Third>::type
lerp(
    First  _a,
    Second _b,
    Third  _t
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second, Third>::type float_type;

    return internal::lerp_between(static_cast<float_type>(_a),
                                  static_cast<float_type>(_b),
                                  static_cast<float_type>(_t));
}

}  // re_std


#endif  // RE_STD_CMATH_LERP_HPP
