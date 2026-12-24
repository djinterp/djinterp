/*******************************************************************************
* djinterp [re_std]                                           real_functions.hpp
*
* Internals of <complex>, not part of its interface:
*   The real functions a complex function is made of, as the two halves have
* them. kernel_exponential.hpp and kernel_hyperbolic.hpp hold each complex
* function once, as a template whose first parameter, Real, is one of these two:
*
*     library_real   the C library's, for run time
*     constant_real  cmath's kernels, in pure arithmetic, for a constant
*                    expression
*
*   So the two halves of a function run the same algorithm and give the same
* special values, and differ in the last places alone.
*
* HOW TO USE
* ----------
*   Not included by a program: the module's headers include it.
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
* path:      /inc/re_std/cpp/complex/real_functions.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE C LIBRARY'S
    ---------------
2.  A CONSTANT EXPRESSION'S
    -----------------------
*/

#ifndef RE_STD_COMPLEX_REAL_FUNCTIONS_HPP
#define RE_STD_COMPLEX_REAL_FUNCTIONS_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../cmath/cmath_internal.hpp"        // libm
#include "../cmath/nearest_integer.hpp"       // constant_floor
#include "../cmath/kernel_exponential.hpp"    // kernel::exp, log, log1p
#include "../cmath/kernel_power.hpp"          // kernel::hypot, pow
#include "../cmath/kernel_trigonometric.hpp"  // kernel::sin, cos, atan2
#include "../cmath/kernel_hyperbolic.hpp"     // kernel::sinh, cosh, tanh


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE C LIBRARY'S
//==============================================================================

    // library_real
    //   struct: the C library's functions, for float, double and long double.
    struct library_real
    {
        /**
         * @brief Returns the arc cosine.
         *
         * @param[in] _x  the value.
         * @return the arc cosine.
         */
        template<typename Float>
        static Float
        acos(
            Float _x
        )
        {
            return internal::libm::acos(_x);
        }

        /**
         * @brief Returns the arc sine.
         *
         * @param[in] _x  the value.
         * @return the arc sine.
         */
        template<typename Float>
        static Float
        asin(
            Float _x
        )
        {
            return internal::libm::asin(_x);
        }

        /**
         * @brief Returns the arc tangent.
         *
         * @param[in] _x  the value.
         * @return the arc tangent.
         */
        template<typename Float>
        static Float
        atan(
            Float _x
        )
        {
            return internal::libm::atan(_x);
        }

        /**
         * @brief Returns the angle of a point.
         *
         * @param[in] _y  its ordinate.
         * @param[in] _x  its abscissa.
         * @return the angle of a point.
         */
        template<typename Float>
        static Float
        atan2(
            Float _y,
            Float _x
        )
        {
            return internal::libm::atan2(_y, _x);
        }

        /**
         * @brief Returns the inverse hyperbolic tangent.
         *
         * @param[in] _x  the value.
         * @return the inverse hyperbolic tangent.
         */
        template<typename Float>
        static Float
        atanh(
            Float _x
        )
        {
            return internal::libm::atanh(_x);
        }

        /**
         * @brief Returns the cosine.
         *
         * @param[in] _x  the value.
         * @return the cosine.
         */
        template<typename Float>
        static Float
        cos(
            Float _x
        )
        {
            return internal::libm::cos(_x);
        }

        /**
         * @brief Returns the hyperbolic cosine.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic cosine.
         */
        template<typename Float>
        static Float
        cosh(
            Float _x
        )
        {
            return internal::libm::cosh(_x);
        }

        /**
         * @brief Returns the exponential.
         *
         * @param[in] _x  the value.
         * @return the exponential.
         */
        template<typename Float>
        static Float
        exp(
            Float _x
        )
        {
            return internal::libm::exp(_x);
        }

        /**
         * @brief Returns the greatest integer not above it.
         *
         * @param[in] _x  the value.
         * @return the greatest integer not above it.
         */
        template<typename Float>
        static Float
        floor(
            Float _x
        )
        {
            return internal::libm::floor(_x);
        }

        /**
         * @brief Returns the length of a vector.
         *
         * @param[in] _x  its first side.
         * @param[in] _y  its second.
         * @return the length of a vector.
         */
        template<typename Float>
        static Float
        hypot(
            Float _x,
            Float _y
        )
        {
            return internal::libm::hypot(_x, _y);
        }

        /**
         * @brief Returns the natural logarithm.
         *
         * @param[in] _x  the value.
         * @return the natural logarithm.
         */
        template<typename Float>
        static Float
        log(
            Float _x
        )
        {
            return internal::libm::log(_x);
        }

        /**
         * @brief Returns the decimal logarithm.
         *
         * @param[in] _x  the value.
         * @return the decimal logarithm.
         */
        template<typename Float>
        static Float
        log10(
            Float _x
        )
        {
            return internal::libm::log10(_x);
        }

        /**
         * @brief Returns the natural logarithm of one more.
         *
         * @param[in] _x  the value.
         * @return the natural logarithm of one more.
         */
        template<typename Float>
        static Float
        log1p(
            Float _x
        )
        {
            return internal::libm::log1p(_x);
        }

        /**
         * @brief Returns the binary logarithm.
         *
         * @param[in] _x  the value.
         * @return the binary logarithm.
         */
        template<typename Float>
        static Float
        log2(
            Float _x
        )
        {
            return internal::libm::log2(_x);
        }

        /**
         * @brief Returns the power.
         *
         * @param[in] _x  the base.
         * @param[in] _y  the exponent.
         * @return the power.
         */
        template<typename Float>
        static Float
        pow(
            Float _x,
            Float _y
        )
        {
            return internal::libm::pow(_x, _y);
        }

        /**
         * @brief Returns the sine.
         *
         * @param[in] _x  the value.
         * @return the sine.
         */
        template<typename Float>
        static Float
        sin(
            Float _x
        )
        {
            return internal::libm::sin(_x);
        }

        /**
         * @brief Returns the hyperbolic sine.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic sine.
         */
        template<typename Float>
        static Float
        sinh(
            Float _x
        )
        {
            return internal::libm::sinh(_x);
        }

        /**
         * @brief Returns the square root.
         *
         * @param[in] _x  the value.
         * @return the square root.
         */
        template<typename Float>
        static Float
        sqrt(
            Float _x
        )
        {
            return internal::libm::sqrt(_x);
        }

        /**
         * @brief Returns the tangent.
         *
         * @param[in] _x  the value.
         * @return the tangent.
         */
        template<typename Float>
        static Float
        tan(
            Float _x
        )
        {
            return internal::libm::tan(_x);
        }

        /**
         * @brief Returns the hyperbolic tangent.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic tangent.
         */
        template<typename Float>
        static Float
        tanh(
            Float _x
        )
        {
            return internal::libm::tanh(_x);
        }
    };


//==============================================================================
// 2.  A CONSTANT EXPRESSION'S
//==============================================================================

    // constant_real
    //   struct: the kernels of cmath, which a constant expression can follow.
    struct constant_real
    {
        /**
         * @brief Returns the arc cosine.
         *
         * @param[in] _x  the value.
         * @return the arc cosine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        acos(
            Float _x
        )
        {
            return internal::kernel::acos<Float>(_x);
        }

        /**
         * @brief Returns the arc sine.
         *
         * @param[in] _x  the value.
         * @return the arc sine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        asin(
            Float _x
        )
        {
            return internal::kernel::asin<Float>(_x);
        }

        /**
         * @brief Returns the arc tangent.
         *
         * @param[in] _x  the value.
         * @return the arc tangent.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        atan(
            Float _x
        )
        {
            return internal::kernel::atan<Float>(_x);
        }

        /**
         * @brief Returns the angle of a point.
         *
         * @param[in] _y  its ordinate.
         * @param[in] _x  its abscissa.
         * @return the angle of a point.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        atan2(
            Float _y,
            Float _x
        )
        {
            return internal::kernel::atan2<Float>(_y, _x);
        }

        /**
         * @brief Returns the inverse hyperbolic tangent.
         *
         * @param[in] _x  the value.
         * @return the inverse hyperbolic tangent.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        atanh(
            Float _x
        )
        {
            return internal::kernel::atanh<Float>(_x);
        }

        /**
         * @brief Returns the cosine.
         *
         * @param[in] _x  the value.
         * @return the cosine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        cos(
            Float _x
        )
        {
            return internal::kernel::cos<Float>(_x);
        }

        /**
         * @brief Returns the hyperbolic cosine.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic cosine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        cosh(
            Float _x
        )
        {
            return internal::kernel::cosh<Float>(_x);
        }

        /**
         * @brief Returns the exponential.
         *
         * @param[in] _x  the value.
         * @return the exponential.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        exp(
            Float _x
        )
        {
            return internal::kernel::exp<Float>(_x);
        }

        /**
         * @brief Returns the greatest integer not above it.
         *
         * @param[in] _x  the value.
         * @return the greatest integer not above it.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        floor(
            Float _x
        )
        {
            return internal::constant_floor(_x);
        }

        /**
         * @brief Returns the length of a vector.
         *
         * @param[in] _x  its first side.
         * @param[in] _y  its second.
         * @return the length of a vector.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        hypot(
            Float _x,
            Float _y
        )
        {
            return internal::kernel::hypot<Float>(_x, _y);
        }

        /**
         * @brief Returns the natural logarithm.
         *
         * @param[in] _x  the value.
         * @return the natural logarithm.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        log(
            Float _x
        )
        {
            return internal::kernel::log<Float>(_x);
        }

        /**
         * @brief Returns the decimal logarithm.
         *
         * @param[in] _x  the value.
         * @return the decimal logarithm.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        log10(
            Float _x
        )
        {
            return internal::kernel::log10<Float>(_x);
        }

        /**
         * @brief Returns the natural logarithm of one more.
         *
         * @param[in] _x  the value.
         * @return the natural logarithm of one more.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        log1p(
            Float _x
        )
        {
            return internal::kernel::log1p<Float>(_x);
        }

        /**
         * @brief Returns the binary logarithm.
         *
         * @param[in] _x  the value.
         * @return the binary logarithm.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        log2(
            Float _x
        )
        {
            return internal::kernel::log2<Float>(_x);
        }

        /**
         * @brief Returns the power.
         *
         * @param[in] _x  the base.
         * @param[in] _y  the exponent.
         * @return the power.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        pow(
            Float _x,
            Float _y
        )
        {
            return internal::kernel::pow<Float>(_x, _y);
        }

        /**
         * @brief Returns the sine.
         *
         * @param[in] _x  the value.
         * @return the sine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        sin(
            Float _x
        )
        {
            return internal::kernel::sin<Float>(_x);
        }

        /**
         * @brief Returns the hyperbolic sine.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic sine.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        sinh(
            Float _x
        )
        {
            return internal::kernel::sinh<Float>(_x);
        }

        /**
         * @brief Returns the square root.
         *
         * @param[in] _x  the value.
         * @return the square root.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        sqrt(
            Float _x
        )
        {
            return internal::kernel::sqrt<Float>(_x);
        }

        /**
         * @brief Returns the tangent.
         *
         * @param[in] _x  the value.
         * @return the tangent.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        tan(
            Float _x
        )
        {
            return internal::kernel::tan<Float>(_x);
        }

        /**
         * @brief Returns the hyperbolic tangent.
         *
         * @param[in] _x  the value.
         * @return the hyperbolic tangent.
         */
        template<typename Float>
        RE_STD_CONSTEXPR_CPP14
        static Float
        tanh(
            Float _x
        )
        {
            return internal::kernel::tanh<Float>(_x);
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_COMPLEX_REAL_FUNCTIONS_HPP
