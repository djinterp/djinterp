/*******************************************************************************
* djinterp [re_std]                                                    power.hpp
*
* The power and the square root:
*   pow(z, w) and sqrt(z), a complex number to a complex or a real power, or a
* real one to a complex power.
*
*   THE ARGUMENTS MAY HAVE DIFFERENT TYPES, C++11's rule at every level: the
* result has the wider part type and an integer counts as a double, so a
* complex<float> to an int is a complex<double>. C++98's std has a
* complex<float> there.
*
*   A POWER'S ERROR GROWS WITH w log z, which e then raises: std's libraries
* lose up to three digits of a large power. Here the power is computed in the
* next wider type where the target's hardware has one, double for a float and an
* x87's long double for a double, and is then right to a place or so. Elsewhere
* it is e to the w log z in the type itself, as in std.
*
*   SOME POWERS HAVE A WAY OF THEIR OWN. A whole power up to 1024 is multiplied
* out, so that a small whole number's is exact. Of a real or an imaginary base,
* a real power is the real one turned by a multiple of pi, so that pow(-4, 0.5)
* is 2i with no stray real part.
*
*   THE BRANCH CUTS AND THE VALUES at the zeros, the infinities and the NaNs are
* those of C's Annex G, which std refers to: a -0 names the side of a cut it
* stands on.
*
*   TWO HALVES, ONE ALGORITHM. At run time the real functions inside are the C
* library's; in a constant expression, from C++14, they are <cmath>'s own
* kernels in long double, so that the result is right to the last place or
* nearly. std asks constexpr of these from C++26. Where finite parts give an
* infinity or a NaN, a pole or an overflow, the call is no constant expression.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pow and sqrt, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/power.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AT RUN TIME
    -----------
2.  IN A CONSTANT EXPRESSION
    ------------------------
3.  THE TWO TOGETHER
    ----------------
4.  THE FUNCTIONS
    -------------
*/

#ifndef RE_STD_COMPLEX_POWER_HPP
#define RE_STD_COMPLEX_POWER_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./complex.hpp"                             // complex
#include "./complex_internal.hpp"                    // parts_of, complex_of,
                                                     // constant_complex
#include "./real_functions.hpp"                      // library_real,
                                                     // constant_real
#include "./kernel_exponential.hpp"                  // complex_kernel::pow,
                                                     // sqrt
#include "./kernel_constant.hpp"                     // pow_general, pow_int
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../type_traits/is_arithmetic.hpp"          // is_arithmetic


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  AT RUN TIME
//==============================================================================

    // wider_real
    //   trait: the next wider type the target computes in at speed; the type
    // itself where there is none. An x87 long double, of 64 digits, is one; a
    // quad in software is not.
    template<typename Float,
             bool     Extended = (numeric_limits<long double>::digits == 64)>
    struct wider_real
    {
        // type
        //   type: Float: nothing wider.
        typedef Float type;
    };

    // wider_real<float>
    //   trait: a float's is double.
    template<bool Extended>
    struct wider_real<float, Extended>
    {
        // type
        //   type: double.
        typedef double type;
    };

    // wider_real<double, true>
    //   trait: a double's is an x87's long double.
    template<>
    struct wider_real<double, true>
    {
        // type
        //   type: long double.
        typedef long double type;
    };

    /**
     * @brief Multiplies out a small whole power.
     *
     * @param[in]  _base      the base, finite and not 0.
     * @param[in]  _exponent  the exponent.
     * @param[out] _result    the power.
     * @return false, and no result, for an exponent past 1024 or a power off
     *         the range on the way.
     */
    template<typename Float>
    bool
    library_whole_power(
        complex_kernel::complex_parts<Float>  _base,
        int                                   _exponent,
        complex_kernel::complex_parts<Float>& _result
    )
    {
        const unsigned count = (_exponent < 0)
                                   ? (0u - static_cast<unsigned>(_exponent))
                                   : static_cast<unsigned>(_exponent);
        const Float    one   = static_cast<Float>(1);
        const Float    zero  = static_cast<Float>(0);

        complex_kernel::complex_parts<Float> square = _base;
        complex_kernel::complex_parts<Float> power =
            complex_kernel::make<Float>(one, zero);
        bool started = false;

        if (count > 1024u)
        {
            return false;
        }

        // a factor for each bit of the exponent, the lowest first
        for (unsigned left = count; left != 0u; left /= 2u)
        {
            if ((left % 2u) != 0u)
            {
                power   = started ? internal::complex_multiply(power, square)
                                  : square;
                started = true;
            }

            if (left > 1u)
            {
                square = internal::complex_multiply(square, square);
            }
        }

        // past the range on the way, though the power itself may not be
        if ( (!complex_kernel::finite(power)) ||
             (internal::complex_larger(power) <
              (numeric_limits<Float>::min)()) )
        {
            return false;
        }

        _result = (_exponent < 0)
            ? internal::complex_divide(complex_kernel::make<Float>(one, zero),
                                       power)
            : power;

        return true;
    }

    /**
     * @brief Finds a whole power of a real or an imaginary number.
     *
     * @param[in] _base      the base, one part 0 and the other not.
     * @param[in] _exponent  the exponent.
     * @return the real power, turned by a whole number of quarters, so that the
     *         other part is 0 even where this one is infinite.
     */
    template<typename Float>
    complex_kernel::complex_parts<Float>
    library_axis_power(
        complex_kernel::complex_parts<Float> _base,
        int                                  _exponent
    )
    {
        const Float zero = static_cast<Float>(0);
        const bool  real = (_base.part[1] == zero);
        const Float size = internal::libm::pow(
            real ? _base.part[0] : _base.part[1],
            static_cast<Float>(_exponent));
        // the power of i, by the exponent's last two bits
        const unsigned turns = real ? 0u
                                    : (static_cast<unsigned>(_exponent) & 3u);

        if ((turns % 2u) == 0u)
        {
            return complex_kernel::make<Float>((turns == 0u) ? size : -size,
                                               zero);
        }

        return complex_kernel::make<Float>(zero,
                                           (turns == 1u) ? size : -size);
    }

    // library_power
    //   struct: library_real, and what complex_kernel::pow leaves to it.
    struct library_power
        : library_real
    {
        /**
         * @brief Finds a power by the logarithm and the exponential.
         *
         * @param[in] _base      the base.
         * @param[in] _exponent  the exponent.
         * @return e to the _exponent * log(_base).
         */
        template<typename Float>
        static complex_kernel::complex_parts<Float>
        pow_general(
            complex_kernel::complex_parts<Float> _base,
            complex_kernel::complex_parts<Float> _exponent
        )
        {
            typedef typename wider_real<Float>::type wide_type;

            return internal::parts_in<Float>(
                complex_kernel::exp<library_real>(
                    internal::complex_multiply(
                        internal::parts_in<wide_type>(_exponent),
                        complex_kernel::log<library_real>(
                            internal::parts_in<wide_type>(_base)))));
        }

        /**
         * @brief Finds a whole power.
         *
         * @param[in] _base      the base, finite and not 0.
         * @param[in] _exponent  the exponent, not 0.
         * @return _base to the _exponent.
         */
        template<typename Float>
        static complex_kernel::complex_parts<Float>
        pow_int(
            complex_kernel::complex_parts<Float> _base,
            int                                  _exponent
        )
        {
            typedef typename wider_real<Float>::type wide_type;

            complex_kernel::complex_parts<wide_type> power =
                internal::parts_in<wide_type>(_base);

            if (internal::library_whole_power(power, _exponent, power))
            {
                return internal::parts_in<Float>(power);
            }

            // a real or an imaginary base has a real power
            if ( (_base.part[0] == static_cast<Float>(0)) ||
                 (_base.part[1] == static_cast<Float>(0)) )
            {
                return internal::library_axis_power(_base, _exponent);
            }

            return library_power::pow_general(
                _base,
                complex_kernel::make<Float>(static_cast<Float>(_exponent),
                                            static_cast<Float>(0)));
        }
    };


//==============================================================================
// 2.  IN A CONSTANT EXPRESSION
//==============================================================================

    // constant_power
    //   struct: constant_real, and what complex_kernel::pow leaves to it.
    struct constant_power
        : constant_real
    {
        /**
         * @brief Finds a power with w log z carried as pairs.
         *
         * @param[in] _base      the base.
         * @param[in] _exponent  the exponent.
         * @return _base to the _exponent.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::long_parts
        pow_general(
            const complex_kernel::long_parts& _base,
            const complex_kernel::long_parts& _exponent
        )
        {
            return complex_kernel::pow_general(_base, _exponent);
        }

        /**
         * @brief Finds a whole power by repeated squaring in pairs.
         *
         * @param[in] _base      the base, finite and not 0.
         * @param[in] _exponent  the exponent, not 0.
         * @return _base to the _exponent.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::long_parts
        pow_int(
            const complex_kernel::long_parts& _base,
            int                               _exponent
        )
        {
            return complex_kernel::pow_int(_base, _exponent);
        }
    };


//==============================================================================
// 3.  THE TWO TOGETHER
//==============================================================================

    // complex_power
    //   trait: what pow of a complex and a real number returns; without a type
    // where Real, the one of the two that is no complex number, is not
    // arithmetic.
    template<typename First,
             typename Second,
             typename Real,
             bool     Arithmetic = is_arithmetic<Real>::value>
    struct complex_power
    {};

    // complex_power<First, Second, Real, true>
    //   trait: a complex number of the wider of the two types.
    template<typename First,
             typename Second,
             typename Real>
    struct complex_power<First, Second, Real, true>
    {
        // type
        //   type: complex, its parts as <cmath> promotes the two.
        typedef complex<typename promoted<First, Second>::type> type;
    };

    /**
     * @brief Raises a number to a power of the same type.
     *
     * @param[in] _base      the base.
     * @param[in] _exponent  the exponent.
     * @return the principal value.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    complex<Type>
    power_of(
        const complex<Type>& _base,
        const complex<Type>& _exponent
    )
    {
        return re_std::is_constant_evaluated()
            ? internal::constant_complex<Type>(
                  complex_kernel::pow<constant_power>(
                      internal::long_parts_of(_base),
                      internal::long_parts_of(_exponent)),
                  ( (internal::is_finite_complex(_base)) &&
                    (internal::is_finite_complex(_exponent)) ))
            : internal::complex_of(
                  complex_kernel::pow<library_power>(
                      internal::parts_of(_base),
                      internal::parts_of(_exponent)));
    }

}  // internal


//==============================================================================
// 4.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Raises a complex number to a complex power.
 *
 * @param[in] _base      the base.
 * @param[in] _exponent  the exponent.
 * @return the principal value: e to the _exponent * log(_base).
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<
    typename internal::promoted<First, Second>::type>
pow(
    const complex<First>&  _base,
    const complex<Second>& _exponent
)
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return internal::power_of(complex<float_type>(_base),
                              complex<float_type>(_exponent));
}

/**
 * @brief Raises a complex number to a real power.
 *
 * @param[in] _base      the base.
 * @param[in] _exponent  the exponent.
 * @return the principal value: e to the _exponent * log(_base).
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::complex_power<First, Second,
                                 Second>::type
pow(
    const complex<First>& _base,
    const Second&         _exponent
)
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return internal::power_of(
        complex<float_type>(_base),
        complex<float_type>(static_cast<float_type>(_exponent)));
}

/**
 * @brief Raises a real number to a complex power.
 *
 * @param[in] _base      the base.
 * @param[in] _exponent  the exponent.
 * @return the principal value: e to the _exponent * log(_base).
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::complex_power<First, Second,
                                 First>::type
pow(
    const First&           _base,
    const complex<Second>& _exponent
)
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return internal::power_of(
        complex<float_type>(static_cast<float_type>(_base)),
        complex<float_type>(_exponent));
}

/**
 * @brief Returns the square root.
 *
 * @param[in] _z  the number.
 * @return the root whose real part is not negative, cut along the negative real
 *         axis.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
sqrt(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::sqrt<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::sqrt<internal::library_real>(
                  internal::parts_of(_z)));
}

}  // re_std


#endif  // RE_STD_COMPLEX_POWER_HPP
