/*******************************************************************************
* djinterp [re_std]                                         complex_internal.hpp
*
* Internals of <complex>, not part of its interface:
*   complex_multiply and complex_divide are what operator* and operator/
* compute, on a number's two parts. They are the textbook formulas, as every
* std's are, with the recovery of C's Annex G (G.5.1): where the formula gives
* two NaNs though an operand is infinite, the infinity or the zero the
* mathematics has.
*
*   A QUOTIENT KEEPS BOTH ITS PARTS. Operands of moderate size take the formula
* as it stands. For any other the parts' exponents are taken off first and put
* back once at the end, so nothing overflows or underflows on the way: the
* greatest finite number over itself is 1, and a part a thousand binades below
* the other is still right. A float's quotient is computed in double, whose
* range and digits hold every product exactly.
*
*   THE SAME BITS IN BOTH HALVES. A constant expression and a program compute
* the same formula in the same order, so a table made at compile time agrees
* with one made at run time. The exception is a target that fuses a multiply and
* an add, where GCC does so by default: run time then rounds once where the
* constant rounds twice.
*
*   THE COMMON CASE IS INLINE and the rest is not: a product is four
* multiplications, two additions and a test, as a compiler's own _Complex is.
*
*   complex_arithmetic picks between those and, for a complex<Type> of some
* other number type, which std leaves unspecified, the formulas in Type's own
* operators.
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
* path:      /inc/re_std/cpp/complex/complex_internal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRODUCTS AND SUMS
    -----------------
2.  THE PRODUCT
    -----------
3.  THE QUOTIENT
    ------------
4.  BY THE NUMBER TYPE
    ------------------
5.  A FUNCTION'S TWO HALVES
    -----------------------
*/

#ifndef RE_STD_COMPLEX_INTERNAL_HPP
#define RE_STD_COMPLEX_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./kernel_parts.hpp"                        // complex_parts, make
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../type_traits/is_floating_point.hpp"      // is_floating_point


namespace re_std
{

// complex
//   class: a complex number; complex.hpp defines it.
template<typename Type>
class complex;

namespace internal
{


//==============================================================================
// 1.  PRODUCTS AND SUMS
//==============================================================================

    /**
     * @brief Multiplies two values, an infinity by a zero among them.
     *
     * @note    No compiler takes an operation that makes a NaN for a constant
     *          expression, nor Clang one that is given a NaN, so the NaN is
     *          returned and not computed.
     *
     * @param[in] _a  the first factor.
     * @param[in] _b  the second factor.
     * @return _a * _b.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    complex_times(
        Float _a,
        Float _b
    )
    {
        // a NaN, or an infinity and a zero
        if ( (_a != _a)                         ||
             (_b != _b)                         ||
             ( (complex_kernel::is_inf(_a)) &&
               (_b == static_cast<Float>(0)) )  ||
             ( (complex_kernel::is_inf(_b)) &&
               (_a == static_cast<Float>(0)) ) )
        {
            return numeric_limits<Float>::quiet_NaN();
        }

        return _a * _b;
    }

    /**
     * @brief Adds two values, opposite infinities among them.
     *
     * @param[in] _a  the first term.
     * @param[in] _b  the second term.
     * @return _a + _b.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    complex_plus(
        Float _a,
        Float _b
    )
    {
        if ( (_a != _a)  ||
             (_b != _b)  ||
             ( (complex_kernel::is_inf(_a))  &&
               (complex_kernel::is_inf(_b))  &&
               (_a != _b) ) )
        {
            return numeric_limits<Float>::quiet_NaN();
        }

        return _a + _b;
    }

    /**
     * @brief Adds two products.
     *
     * @param[in] _a  the first product's first factor.
     * @param[in] _b  its second.
     * @param[in] _c  the second product's first factor.
     * @param[in] _d  its second.
     * @return _a * _b + _c * _d.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    complex_dot(
        Float _a,
        Float _b,
        Float _c,
        Float _d
    )
    {
        return re_std::is_constant_evaluated()
            ? internal::complex_plus(internal::complex_times(_a, _b),
                                     internal::complex_times(_c, _d))
            : (_a * _b) + (_c * _d);
    }


//==============================================================================
// 2.  THE PRODUCT
//==============================================================================

    /**
     * @brief Finds the product whose formula gave two NaNs.
     *
     * @param[in] _z  the first factor.
     * @param[in] _w  the second factor.
     * @return the infinity Annex G recovers (G.5.1, its first example), or
     *         NaNs.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Float>
    complex_recovered_product(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        const Float inf = numeric_limits<Float>::infinity();
        const Float nan = numeric_limits<Float>::quiet_NaN();
        const bool  z_inf = ( (complex_kernel::is_inf(_z.part[0])) ||
                              (complex_kernel::is_inf(_z.part[1])) );
        const bool  w_inf = ( (complex_kernel::is_inf(_w.part[0])) ||
                              (complex_kernel::is_inf(_w.part[1])) );
        // the operands finite, their products past the range
        const bool  past =
            ( (complex_kernel::is_inf(
                   internal::complex_times(_z.part[0], _w.part[0])))  ||
              (complex_kernel::is_inf(
                   internal::complex_times(_z.part[1], _w.part[1])))  ||
              (complex_kernel::is_inf(
                   internal::complex_times(_z.part[0], _w.part[1])))  ||
              (complex_kernel::is_inf(
                   internal::complex_times(_z.part[1], _w.part[0]))) );

        if ( (!z_inf)  &&
             (!w_inf)  &&
             (!past) )
        {
            return complex_kernel::make<Float>(nan, nan);
        }

        {
            // an infinite operand's parts as 1s and 0s, a NaN beside it as a 0
            const Float a = z_inf ? complex_kernel::unit_or_zero(_z.part[0])
                                  : complex_kernel::zero_if_nan(_z.part[0]);
            const Float b = z_inf ? complex_kernel::unit_or_zero(_z.part[1])
                                  : complex_kernel::zero_if_nan(_z.part[1]);
            const Float c = w_inf ? complex_kernel::unit_or_zero(_w.part[0])
                                  : complex_kernel::zero_if_nan(_w.part[0]);
            const Float d = w_inf ? complex_kernel::unit_or_zero(_w.part[1])
                                  : complex_kernel::zero_if_nan(_w.part[1]);

            return complex_kernel::make<Float>(
                internal::complex_times(inf,
                                        internal::complex_dot(a, c, -b, d)),
                internal::complex_times(inf,
                                        internal::complex_dot(a, d, b, c)));
        }
    }

    /**
     * @brief Multiplies two complex numbers.
     *
     * @param[in] _z  the first factor.
     * @param[in] _w  the second factor.
     * @return _z * _w, infinite where an operand is and neither is 0.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    complex_kernel::complex_parts<Float>
    complex_multiply(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        const Float x = internal::complex_dot(_z.part[0], _w.part[0],
                                              -_z.part[1], _w.part[1]);
        const Float y = internal::complex_dot(_z.part[0], _w.part[1],
                                              _z.part[1], _w.part[0]);

        if ( (x != x) &&
             (y != y) )
        {
            return internal::complex_recovered_product(_z, _w);
        }

        return complex_kernel::make<Float>(x, y);
    }


//==============================================================================
// 3.  THE QUOTIENT
//==============================================================================

    /**
     * @brief Finds the larger part's magnitude, a NaN passed over.
     *
     * @param[in] _z  the number.
     * @return the larger of the two magnitudes; a NaN if both are.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    complex_larger(
        complex_kernel::complex_parts<Float> _z
    )
    {
        const Float a = complex_kernel::abs(_z.part[0]);
        const Float b = complex_kernel::abs(_z.part[1]);

        return ( (a > b) ||
                 (b != b) ) ? a : b;
    }

    /**
     * @brief Finds a value's binary exponent.
     *
     * @param[in] _value  a finite value.
     * @return E, where 2 to the E <= |_value| < 2 to the E + 1; for 0 an
     *         exponent below that of any product.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    int
    complex_binade(
        Float _value
    )
    {
        if (_value == static_cast<Float>(0))
        {
            return -8 * numeric_limits<Float>::max_exponent;
        }

        return re_std::is_constant_evaluated()
            ? complex_kernel::exponent<Float>(_value)
            : internal::libm::ilogb(_value);
    }

    /**
     * @brief Multiplies a direction by a size, a part that is 0 staying 0.
     *
     * @param[in] _direction  a number of modulus 1, its zeros exact.
     * @param[in] _size       the factor, which may be infinite.
     * @return _direction * _size.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Float>
    complex_stretched(
        complex_kernel::complex_parts<Float> _direction,
        Float                                _size
    )
    {
        const Float x = _direction.part[0];
        const Float y = _direction.part[1];

        return complex_kernel::make<Float>(
            (x == static_cast<Float>(0)) ? x
                                         : internal::complex_times(x, _size),
            (y == static_cast<Float>(0)) ? y
                                         : internal::complex_times(y, _size));
    }

    /**
     * @brief Adds two products of finite values of any size.
     *
     * @param[in]  _a         the first product's first factor.
     * @param[in]  _b         its second.
     * @param[in]  _c         the second product's first factor.
     * @param[in]  _d         its second.
     * @param[out] _exponent  the power of 2 taken off the result.
     * @return the sum over 2 to the _exponent, of magnitude below 8.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    complex_scaled_dot(
        Float _a,
        Float _b,
        Float _c,
        Float _d,
        int&  _exponent
    )
    {
        const int   a      = internal::complex_binade(_a);
        const int   b      = internal::complex_binade(_b);
        const int   c      = internal::complex_binade(_c);
        const int   d      = internal::complex_binade(_d);
        const Float first  = complex_kernel::scale(_a, -a) *
                             complex_kernel::scale(_b, -b);
        const Float second = complex_kernel::scale(_c, -c) *
                             complex_kernel::scale(_d, -d);

        _exponent = ((a + b) > (c + d)) ? (a + b) : (c + d);

        return complex_kernel::scale(first, (a + b) - _exponent) +
               complex_kernel::scale(second, (c + d) - _exponent);
    }

    /**
     * @brief Tells whether a part is of a size whose products and squares stay
     *        in the normal range.
     *
     * @param[in] _value  the part.
     * @return true for 0, and from epsilon to the 4th power to its reciprocal.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    complex_is_moderate(
        Float _value
    )
    {
        const Float epsilon = numeric_limits<Float>::epsilon();
        const Float lowest  = (epsilon * epsilon) * (epsilon * epsilon);
        const Float a       = complex_kernel::abs(_value);

        return ( (a == static_cast<Float>(0)) ||
                 ( (a >= lowest) &&
                   (a <= (static_cast<Float>(1) / lowest)) ) );
    }

    /**
     * @brief Finds the quotient of operands not both finite, or over 0.
     *
     * @param[in] _z  the dividend.
     * @param[in] _w  the divisor.
     * @return the infinity or the zero Annex G gives (G.5.1, its second
     *         example), or NaNs.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Float>
    complex_recovered_quotient(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        const Float inf    = numeric_limits<Float>::infinity();
        const Float nan    = numeric_limits<Float>::quiet_NaN();
        const Float zero   = static_cast<Float>(0);
        const bool  w_zero = ( (_w.part[0] == zero) &&
                               (_w.part[1] == zero) );

        // over 0: an infinity by each part that is not 0, unless _z is all NaN
        if ( (w_zero) &&
             ( (_z.part[0] == _z.part[0]) ||
               (_z.part[1] == _z.part[1]) ) )
        {
            // divided, so that it is no constant expression
            const Float side = static_cast<Float>(1) / _w.part[0];

            return complex_kernel::make<Float>(
                internal::complex_times(side, _z.part[0]),
                internal::complex_times(side, _z.part[1]));
        }

        // an infinite _z over a finite _w: an infinity
        if ( ( (complex_kernel::is_inf(_z.part[0])) ||
               (complex_kernel::is_inf(_z.part[1])) )  &&
             (complex_kernel::finite(_w)) )
        {
            const Float a = complex_kernel::unit_or_zero(_z.part[0]);
            const Float b = complex_kernel::unit_or_zero(_z.part[1]);

            return complex_kernel::make<Float>(
                internal::complex_times(
                    inf,
                    internal::complex_dot(a, _w.part[0], b, _w.part[1])),
                internal::complex_times(
                    inf,
                    internal::complex_dot(b, _w.part[0], -a, _w.part[1])));
        }

        // a finite _z over an infinite _w: a zero
        if ( ( (complex_kernel::is_inf(_w.part[0])) ||
               (complex_kernel::is_inf(_w.part[1])) )  &&
             (complex_kernel::finite(_z)) )
        {
            const Float c = complex_kernel::unit_or_zero(_w.part[0]);
            const Float d = complex_kernel::unit_or_zero(_w.part[1]);

            return complex_kernel::make<Float>(
                zero * internal::complex_dot(_z.part[0], c, _z.part[1], d),
                zero * internal::complex_dot(_z.part[1], c, -_z.part[0], d));
        }

        return complex_kernel::make<Float>(nan, nan);
    }

    /**
     * @brief Divides two finite numbers of any size.
     *
     * @param[in] _z  the dividend, finite.
     * @param[in] _w  the divisor, finite and not 0.
     * @return _z / _w.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Float>
    complex_scaled_quotient(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        int         size = 0;
        int         up   = 0;
        int         side = 0;
        const Float n    = internal::complex_scaled_dot(
            _w.part[0], _w.part[0], _w.part[1], _w.part[1], size);
        const Float x    = internal::complex_scaled_dot(
            _z.part[0], _w.part[0], _z.part[1], _w.part[1], up);
        const Float y    = internal::complex_scaled_dot(
            _z.part[1], _w.part[0], -_z.part[0], _w.part[1], side);

        return complex_kernel::make<Float>(
            complex_kernel::scale(x / n, up - size),
            complex_kernel::scale(y / n, side - size));
    }

    // quotient_real
    //   trait: the type a quotient is computed in: its own.
    template<typename Float>
    struct quotient_real
    {
        // type
        //   type: Float.
        typedef Float type;
    };

    // quotient_real<float>
    //   trait: a float's is double.
    template<>
    struct quotient_real<float>
    {
        // type
        //   type: double.
        typedef double type;
    };

    /**
     * @brief Converts a number's parts to another type.
     *
     * @param[in] _z  the parts.
     * @return the parts, each rounded once.
     */
    template<typename To,
             typename From>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<To>
    parts_in(
        complex_kernel::complex_parts<From> _z
    )
    {
        return complex_kernel::make<To>(static_cast<To>(_z.part[0]),
                                        static_cast<To>(_z.part[1]));
    }

    /**
     * @brief Rounds a part of a quotient to its own type.
     *
     * @note    Past the range it is no constant expression, by constant_result:
     *          Clang would take the infinity for one.
     *
     * @param[in] _part  the part, of finite operands.
     * @return _part, rounded once.
     */
    template<typename To,
             typename From>
    RE_STD_CONSTEXPR_CPP14
    To
    quotient_part(
        From _part
    )
    {
        const To part = static_cast<To>(_part);
        const To zero = static_cast<To>(0);

        return re_std::is_constant_evaluated()
            ? internal::constant_result(part, zero, zero)
            : part;
    }

    /**
     * @brief Divides where a part is of no moderate size, or the divisor is 0.
     *
     * @param[in] _z  the dividend.
     * @param[in] _w  the divisor.
     * @return _z / _w.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Float>
    complex_unusual_quotient(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        typedef typename quotient_real<Float>::type wide_type;

        if ( (!complex_kernel::finite(_z))  ||
             (!complex_kernel::finite(_w))  ||
             ( (_w.part[0] == static_cast<Float>(0)) &&
               (_w.part[1] == static_cast<Float>(0)) ) )
        {
            return internal::complex_recovered_quotient(_z, _w);
        }

        {
            const complex_kernel::complex_parts<wide_type> quotient =
                internal::complex_scaled_quotient(
                    internal::parts_in<wide_type>(_z),
                    internal::parts_in<wide_type>(_w));

            return complex_kernel::make<Float>(
                internal::quotient_part<Float>(quotient.part[0]),
                internal::quotient_part<Float>(quotient.part[1]));
        }
    }

    /**
     * @brief Divides two complex numbers.
     *
     * @param[in] _z  the dividend.
     * @param[in] _w  the divisor.
     * @return _z / _w: infinite where _z alone is, or _w alone is 0; 0 where _w
     *         alone is infinite.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    complex_kernel::complex_parts<Float>
    complex_divide(
        complex_kernel::complex_parts<Float> _z,
        complex_kernel::complex_parts<Float> _w
    )
    {
        typedef typename quotient_real<Float>::type wide_type;

        const wide_type a = static_cast<wide_type>(_z.part[0]);
        const wide_type b = static_cast<wide_type>(_z.part[1]);
        const wide_type c = static_cast<wide_type>(_w.part[0]);
        const wide_type d = static_cast<wide_type>(_w.part[1]);

        // moderate operands, _w not 0: the formula as it stands
        if ( (internal::complex_is_moderate(a))  &&
             (internal::complex_is_moderate(b))  &&
             (internal::complex_is_moderate(c))  &&
             (internal::complex_is_moderate(d))  &&
             ( (c != static_cast<wide_type>(0)) ||
               (d != static_cast<wide_type>(0)) ) )
        {
            const wide_type n = internal::complex_dot(c, c, d, d);

            return complex_kernel::make<Float>(
                internal::quotient_part<Float>(
                    internal::complex_dot(a, c, b, d) / n),
                internal::quotient_part<Float>(
                    internal::complex_dot(b, c, -a, d) / n));
        }

        return internal::complex_unusual_quotient(_z, _w);
    }


//==============================================================================
// 4.  BY THE NUMBER TYPE
//==============================================================================

    // complex_arithmetic
    //   struct: the product and the quotient for a Type std leaves
    // unspecified, in Type's own operators.
    template<typename Type,
             bool     Floating = is_floating_point<Type>::value>
    struct complex_arithmetic
    {
        /**
         * @brief Multiplies by the textbook formula.
         *
         * @param[in] _z  the first factor.
         * @param[in] _w  the second factor.
         * @return _z * _w.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::complex_parts<Type>
        multiply(
            const complex_kernel::complex_parts<Type>& _z,
            const complex_kernel::complex_parts<Type>& _w
        )
        {
            return complex_kernel::make<Type>(
                (_z.part[0] * _w.part[0]) - (_z.part[1] * _w.part[1]),
                (_z.part[0] * _w.part[1]) + (_z.part[1] * _w.part[0]));
        }

        /**
         * @brief Divides by the textbook formula.
         *
         * @param[in] _z  the dividend.
         * @param[in] _w  the divisor.
         * @return _z / _w.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::complex_parts<Type>
        divide(
            const complex_kernel::complex_parts<Type>& _z,
            const complex_kernel::complex_parts<Type>& _w
        )
        {
            const Type n =
                (_w.part[0] * _w.part[0]) + (_w.part[1] * _w.part[1]);

            return complex_kernel::make<Type>(
                ((_z.part[0] * _w.part[0]) + (_z.part[1] * _w.part[1])) / n,
                ((_z.part[1] * _w.part[0]) - (_z.part[0] * _w.part[1])) / n);
        }
    };

    // complex_arithmetic<Type, true>
    //   struct: the product and the quotient for a floating-point type.
    template<typename Type>
    struct complex_arithmetic<Type, true>
    {
        /**
         * @brief Multiplies as Annex G has it.
         *
         * @param[in] _z  the first factor.
         * @param[in] _w  the second factor.
         * @return _z * _w.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::complex_parts<Type>
        multiply(
            const complex_kernel::complex_parts<Type>& _z,
            const complex_kernel::complex_parts<Type>& _w
        )
        {
            return internal::complex_multiply<Type>(_z, _w);
        }

        /**
         * @brief Divides as Annex G has it.
         *
         * @param[in] _z  the dividend.
         * @param[in] _w  the divisor.
         * @return _z / _w.
         */
        RE_STD_CONSTEXPR_CPP14
        static complex_kernel::complex_parts<Type>
        divide(
            const complex_kernel::complex_parts<Type>& _z,
            const complex_kernel::complex_parts<Type>& _w
        )
        {
            return internal::complex_divide<Type>(_z, _w);
        }
    };


//==============================================================================
// 5.  A FUNCTION'S TWO HALVES
//==============================================================================

    /**
     * @brief Gives a number to the kernels.
     *
     * @param[in] _z  the number.
     * @return its two parts.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::complex_parts<Type>
    parts_of(
        const complex<Type>& _z
    )
    {
        return complex_kernel::make<Type>(_z.real(), _z.imag());
    }

    /**
     * @brief Gives a number to a constant expression's kernels.
     *
     * @param[in] _z  the number.
     * @return its two parts, exactly.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    complex_kernel::long_parts
    long_parts_of(
        const complex<Type>& _z
    )
    {
        return complex_kernel::make<long double>(
            static_cast<long double>(_z.real()),
            static_cast<long double>(_z.imag()));
    }

    /**
     * @brief Makes a number of a kernel's result.
     *
     * @param[in] _parts  the two parts.
     * @return the number.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    complex<Type>
    complex_of(
        const complex_kernel::complex_parts<Type>& _parts
    )
    {
        return complex<Type>(_parts.part[0], _parts.part[1]);
    }

    /**
     * @brief Rounds one part of a constant expression's result.
     *
     * @note    A finite argument that gives an infinity or a NaN is an error
     *          std reports, a pole or an overflow, and no constant expression,
     *          as in <cmath>. What an infinite or a NaN argument gives is the
     *          function's value there.
     *
     * @param[in] _part    the part.
     * @param[in] _finite  whether every argument of the function was finite.
     * @return _part, rounded once.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    Type
    constant_part(
        long double _part,
        bool        _finite
    )
    {
        const Type part = static_cast<Type>(_part);
        const Type zero = static_cast<Type>(0);

        return _finite ? internal::constant_result(part, zero, zero)
                       : part;
    }

    /**
     * @brief Makes a number of a constant expression's kernel's result.
     *
     * @param[in] _parts   the kernel's result.
     * @param[in] _finite  whether every argument of the function was finite.
     * @return the number, each part rounded once.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    complex<Type>
    constant_complex(
        const complex_kernel::long_parts& _parts,
        bool                              _finite
    )
    {
        return complex<Type>(
            internal::constant_part<Type>(_parts.part[0], _finite),
            internal::constant_part<Type>(_parts.part[1], _finite));
    }

    /**
     * @brief Tells whether both parts of a number are finite.
     *
     * @param[in] _z  the number.
     * @return true if neither is an infinity or a NaN.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_finite_complex(
        const complex<Type>& _z
    )
    {
        return complex_kernel::finite<Type>(internal::parts_of(_z));
    }

}  // internal

}  // re_std


#endif  // RE_STD_COMPLEX_INTERNAL_HPP
