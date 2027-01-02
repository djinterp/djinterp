/*******************************************************************************
* re_std [random]                                      distribution_internal.hpp
*
* What <random>'s distributions are written with:
*   The parameters of one number and of two, the members every distribution has,
* and the draws several of them share: a number in [0, 1), an exponential, a
* normal, a gamma and a Poisson one.
*
*   A DISTRIBUTION HERE KEEPS NOTHING FROM ONE DRAW TO THE NEXT. The standard
* lets one do so, and reset() is for it: the usual normal_distribution makes two
* numbers at a time and keeps the second. Here each draw stands alone, so what
* it gives depends on its parameters and the generator only; reset() does
* nothing, and two distributions of the same parameters are equal.
*
*   THE ALGORITHMS ARE re_std's CHOICE, which the standard leaves to a library,
* and the same with every compiler: a program gets the same numbers everywhere,
* to the last digits of the C library's logarithm.
*
*   The normal is A. J. Kinderman and J. F. Monahan's ratio of uniforms with J.
* L. Leva's bounds (1992), which take a logarithm once in some eighty draws; the
* gamma G. Marsaglia and W. W. Tsang's (2000); the Poisson W. Hoermann's
* transformed rejection (1993), and below a mean of 10 a product of uniforms.
*
* HOW TO USE
* ----------
*   Not included by a program: the distributions' headers include it.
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
* path:      /include/re_std/cpp/random/distribution_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARAMETERS
    ----------
2.  WHAT EVERY DISTRIBUTION HAS
    ---------------------------
3.  DRAWS
    -----
*/

#ifndef RE_STD_RANDOM_DISTRIBUTION_INTERNAL_HPP
#define RE_STD_RANDOM_DISTRIBUTION_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../cmath/absolute_value.hpp"   // fabs
#include "../cmath/exponential.hpp"      // exp, log
#include "../cmath/nearest_integer.hpp"  // floor
#include "../cmath/power.hpp"            // pow, sqrt
#include "../limits/numeric_limits.hpp"  // numeric_limits
#include "./generate_canonical.hpp"      // generate_canonical
#include "./random_internal.hpp"         // random_object
// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  PARAMETERS
//==============================================================================

    // random_single
    //   class: the state of Parameters of one number.
    template<typename Parameters,
             typename Number>
    class random_single
        : public random_object<Parameters>
    {
        friend struct random_access;

    protected:
        Number m_first;

        /**
         * @brief Takes the number.
         *
         * @param[in] _first  the number.
         */
        explicit RE_STD_CONSTEXPR
        random_single(
            Number _first
        )
            : m_first(_first)
        {}

        /**
         * @brief Compares two of them.
         *
         * @param[in] _other  the other.
         * @return true if they are the same.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        same(
            const random_single& _other
        ) const
        {
            return (m_first == _other.m_first);
        }

        /**
         * @brief Writes the number.
         *
         * @param[in,out] _writer  where to.
         */
        template<typename Writer>
        void
        write(
            Writer& _writer
        ) const
        {
            _writer.put(m_first);

            return;
        }

        /**
         * @brief Reads the number.
         *
         * @param[in,out] _reader  where from.
         * @return true if it was there.
         */
        template<typename Reader>
        bool
        read(
            Reader& _reader
        )
        {
            return _reader.get(m_first);
        }
    };

    // random_pair
    //   class: the state of Parameters of two numbers.
    template<typename Parameters,
             typename First,
             typename Second>
    class random_pair
        : public random_object<Parameters>
    {
        friend struct random_access;

    protected:
        First  m_first;
        Second m_second;

        /**
         * @brief Takes the numbers.
         *
         * @param[in] _first   the first.
         * @param[in] _second  the second.
         */
        RE_STD_CONSTEXPR
        random_pair(
            First  _first,
            Second _second
        )
            : m_first(_first),
              m_second(_second)
        {}

        /**
         * @brief Compares two of them.
         *
         * @param[in] _other  the other.
         * @return true if they are the same.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        same(
            const random_pair& _other
        ) const
        {
            return ( (m_first == _other.m_first) &&
                     (m_second == _other.m_second) );
        }

        /**
         * @brief Writes the numbers.
         *
         * @param[in,out] _writer  where to.
         */
        template<typename Writer>
        void
        write(
            Writer& _writer
        ) const
        {
            _writer.put(m_first);
            _writer.put(m_second);

            return;
        }

        /**
         * @brief Reads the numbers.
         *
         * @param[in,out] _reader  where from.
         * @return true if they were there.
         */
        template<typename Reader>
        bool
        read(
            Reader& _reader
        )
        {
            return ( (_reader.get(m_first)) &&
                     (_reader.get(m_second)) );
        }
    };


//==============================================================================
// 2.  WHAT EVERY DISTRIBUTION HAS
//==============================================================================

    // random_distribution
    //   class: a Distribution's Parameters and the members about them; a draw
    // gives a Result.
    template<typename Distribution,
             typename Parameters,
             typename Result>
    class random_distribution
        : public random_object<Distribution>
    {
        friend struct random_access;

    public:
        /**
         * @brief Forgets what was kept from the last draw: nothing is.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        reset()
        {
            return;
        }

        /**
         * @brief Gets the parameters.
         *
         * @return a copy of them.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        Parameters
        param() const
        {
            return m_parameters;
        }

        /**
         * @brief Sets the parameters.
         *
         * @param[in] _parameters  the new ones.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        param(
            const Parameters& _parameters
        )
        {
            m_parameters = _parameters;

            return;
        }

        /**
         * @brief Draws a number.
         *
         * @param[in,out] _generator  the generator.
         * @return the number.
         */
        template<typename Generator>
        RE_STD_CONSTEXPR_CPP14
        Result
        operator()(
            Generator& _generator
        )
        {
            return static_cast<Distribution&>(*this)(_generator, m_parameters);
        }

    protected:
        Parameters m_parameters;

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _parameters  them.
         */
        explicit RE_STD_CONSTEXPR
        random_distribution(
            const Parameters& _parameters
        )
            : m_parameters(_parameters)
        {}

        /**
         * @brief Compares two distributions.
         *
         * @param[in] _other  the other.
         * @return true if their parameters are the same.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        same(
            const random_distribution& _other
        ) const
        {
            return (m_parameters == _other.m_parameters);
        }

        /**
         * @brief Writes the parameters.
         *
         * @param[in,out] _writer  where to.
         */
        template<typename Writer>
        void
        write(
            Writer& _writer
        ) const
        {
            random_access::write(_writer, m_parameters);

            return;
        }

        /**
         * @brief Reads the parameters.
         *
         * @param[in,out] _reader  where from.
         * @return true if they were there.
         */
        template<typename Reader>
        bool
        read(
            Reader& _reader
        )
        {
            return random_access::read(_reader, m_parameters);
        }
    };


//==============================================================================
// 3.  DRAWS
//==============================================================================

    /**
     * @brief Draws a number in [0, 1), of all the digits its type has.
     *
     * @param[in,out] _generator  the generator.
     * @return the number.
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_unit(
        Generator& _generator
    )
    {
        return re_std::generate_canonical<
            RealType,
            static_cast<std::size_t>(numeric_limits<RealType>::digits)>(
                _generator);
    }

    /**
     * @brief Draws from the exponential distribution of mean 1.
     *
     * @param[in,out] _generator  the generator.
     * @return the number: 0 or more.
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_exponential(
        Generator& _generator
    )
    {
        // 1 - u is exact, and never 0
        const RealType left =
            static_cast<RealType>(1) - random_unit<RealType>(_generator);

        // not the -0 the logarithm of 1 would give
        return static_cast<RealType>(0) - re_std::log(left);
    }

    /**
     * @brief Draws from the normal distribution of mean 0 and deviation 1.
     *
     * @note    v / u, for a point (u, v) even over the region where v^2 <= -4
     *          u^2 log u. The two quadratics lie just inside its edge and just
     *          outside, and leave few points for the logarithm.
     *
     * @param[in,out] _generator  the generator.
     * @return the number.
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_normal(
        Generator& _generator
    )
    {
        for (;;)
        {
            const RealType u =
                static_cast<RealType>(1) - random_unit<RealType>(_generator);
            const RealType v = static_cast<RealType>(1.7156L) *
                (random_unit<RealType>(_generator) -
                 static_cast<RealType>(0.5L));
            const RealType x = u - static_cast<RealType>(0.449871L);
            const RealType y =
                re_std::fabs(v) + static_cast<RealType>(0.386595L);
            const RealType q = (x * x) +
                (y * ((static_cast<RealType>(0.196L) * y) -
                      (static_cast<RealType>(0.25472L) * x)));

            if ( (q < static_cast<RealType>(0.27597L)) ||
                 ( (q <= static_cast<RealType>(0.27846L)) &&
                   ((v * v) <= ((static_cast<RealType>(-4) * re_std::log(u)) *
                                (u * u))) ) )
            {
                return v / u;
            }
        }
    }

    /**
     * @brief Draws from the gamma distribution of scale 1.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _shape      the shape; above 0.
     * @return the number.
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_gamma(
        Generator& _generator,
        RealType   _shape
    )
    {
        const RealType one = static_cast<RealType>(1);
        // a shape below 1 is taken one higher, and the number scaled for it
        const bool     low = (_shape < one);
        const RealType d   = (low ? (_shape + one) : _shape) -
                             (one / static_cast<RealType>(3));
        const RealType c   =
            one / re_std::sqrt(static_cast<RealType>(9) * d);

        for (;;)
        {
            const RealType x    = random_normal<RealType>(_generator);
            const RealType root = one + (c * x);

            if (root <= static_cast<RealType>(0))
            {
                continue;
            }

            {
                const RealType v = (root * root) * root;
                const RealType u =
                    one - random_unit<RealType>(_generator);
                const RealType square = x * x;

                // the first bound spares nearly every logarithm
                if ( (u < (one - (static_cast<RealType>(0.0331L) *
                                  (square * square)))) ||
                     (re_std::log(u) <
                      ((square / static_cast<RealType>(2)) +
                       (d * ((one - v) + re_std::log(v))))) )
                {
                    if (!low)
                    {
                        return d * v;
                    }

                    return (d * v) *
                           re_std::pow(one - random_unit<RealType>(_generator),
                                       one / _shape);
                }
            }
        }
    }

    /**
     * @brief Computes what Stirling's formula leaves of a factorial's
     *        logarithm.
     *
     * @param[in] _k  a whole number, 0 or more.
     * @return log k! less log(2 pi) / 2 + (k + 1/2) log(k + 1) - (k + 1).
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    double
    random_factorial_tail(
        double _k
    ) RE_STD_NOEXCEPT
    {
        const double few[10] = {
            0.081061466795327258220, 0.041340695955409294094,
            0.027677925684998339149, 0.020790672103765093112,
            0.016644691189821192163, 0.013876128823070747999,
            0.011896709945891770095, 0.010411265261972096497,
            0.0092554621827127329177, 0.0083305634333628712565 };

        if (_k < 10.0)
        {
            return few[static_cast<int>(_k)];
        }

        {
            const double n      = _k + 1.0;
            const double square = n * n;

            return ((1.0 / 12.0) -
                    (((1.0 / 360.0) - ((1.0 / 1260.0) / square)) / square)) / n;
        }
    }

    /**
     * @brief Tells if a whole number fits an integer type.
     *
     * @param[in] _value  the number, 0 or more.
     * @return true if it is no larger than the type's largest.
     */
    template<typename IntType>
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    bool
    random_fits(
        double _value
    ) RE_STD_NOEXCEPT
    {
        // twice half of 2^digits, which is a double where 2^digits - 1 is not
        return (_value <
                (2.0 * static_cast<double>(
                           (random_integer<IntType>::largest() / 2) + 1)));
    }

    /**
     * @brief Draws from the Poisson distribution.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _mean       the mean; 0 or more.
     * @return the number; one that IntType cannot hold is drawn again.
     */
    template<typename IntType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    IntType
    random_poisson(
        Generator& _generator,
        double     _mean
    )
    {
        if (_mean < 10.0)
        {
            // how many uniforms multiply to more than e^-mean
            const double least = re_std::exp(-_mean);

            for (;;)
            {
                double product = 1.0 - random_unit<double>(_generator);
                double count   = 0.0;

                while (product > least)
                {
                    product *= 1.0 - random_unit<double>(_generator);
                    count   += 1.0;
                }

                if (random_fits<IntType>(count))
                {
                    return static_cast<IntType>(count);
                }
            }
        }

        {
            // Hoermann's names: the hat's shape, and where it is squeezed
            const double b     = 0.931 + (2.53 * re_std::sqrt(_mean));
            const double a     = -0.059 + (0.02483 * b);
            const double alpha = 1.1239 + (1.1328 / (b - 3.4));
            const double quick = 0.9277 - (3.6224 / (b - 2.0));

            for (;;)
            {
                const double u    = random_unit<double>(_generator) - 0.5;
                const double v    = 1.0 - random_unit<double>(_generator);
                const double edge = 0.5 - re_std::fabs(u);
                double       k    = 0.0;

                // u at its least: the hat's end, where there is no number
                if (edge <= 0.0)
                {
                    continue;
                }

                k = re_std::floor(((((2.0 * a) / edge) + b) * u) + _mean +
                                  0.43);

                if ( (k < 0.0) ||
                     (!random_fits<IntType>(k)) )
                {
                    continue;
                }

                if ( (edge >= 0.07) &&
                     (v <= quick) )
                {
                    return static_cast<IntType>(k);
                }

                if ( (edge < 0.013) &&
                     (v > edge) )
                {
                    continue;
                }

                // the hat against the logarithm of e^-mean mean^k / k!
                if (re_std::log((v * alpha) / ((a / (edge * edge)) + b)) <=
                    ((((k * re_std::log(_mean / (k + 1.0))) +
                       ((k + 1.0) - _mean)) -
                      (0.5 * re_std::log(k + 1.0))) -
                     (0.91893853320467274178 + random_factorial_tail(k))))
                {
                    return static_cast<IntType>(k);
                }
            }
        }
    }

    /**
     * @brief Takes the logarithm of 1 + a number, without losing a small one.
     *
     * @param[in] _value  the number; above -1.
     * @return the logarithm.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    double
    random_log1p(
        double _value
    ) RE_STD_NOEXCEPT
    {
        const double sum = 1.0 + _value;

        // what 1 + x rounds off cancels between the two factors
        return (sum == 1.0) ? _value
                            : (re_std::log(sum) * (_value / (sum - 1.0)));
    }

}  // internal

}  // re_std


#endif  // RE_STD_RANDOM_DISTRIBUTION_INTERNAL_HPP
