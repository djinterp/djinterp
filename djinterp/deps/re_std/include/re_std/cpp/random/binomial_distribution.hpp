/*******************************************************************************
* re_std [random]                                      binomial_distribution.hpp
*
* The class template binomial_distribution:
*   How many of t trials succeed, each with probability p. Where t p or t (1 -
* p) is below 10 the trials between successes are counted; else W. Hoermann's
* transformed rejection (BTRS, 1993) takes about as long for any t.
*
* HOW TO USE
* ----------
*   Include this header for re_std::binomial_distribution, part of re_std's
* <random>.
*
*     re_std::binomial_distribution<int> heads(100, 0.5);
*
*     heads(engine);    // near 50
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
* path:      /include/re_std/cpp/random/binomial_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_BINOMIAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_BINOMIAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../cmath/absolute_value.hpp"   // fabs
#include "../cmath/exponential.hpp"      // log
#include "../cmath/nearest_integer.hpp"  // floor
#include "../cmath/power.hpp"            // sqrt
#include "./distribution_internal.hpp"   // random_distribution


namespace re_std
{

// binomial_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class binomial_distribution;

namespace internal
{

    // binomial_parameters
    //   class: binomial_distribution's parameters.
    template<typename IntType>
    class binomial_parameters
        : public random_pair<binomial_parameters<IntType>, IntType, double>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<binomial_parameters<IntType>, IntType, double>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef binomial_distribution<IntType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        binomial_parameters()
            : base_type(1, 0.5)
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _t  the number of trials; 0 or more.
         * @param[in] _p  the probability of a success; from 0 to 1.
         */
        explicit RE_STD_CONSTEXPR
        binomial_parameters(
            IntType _t,
            double  _p = 0.5
        )
            : base_type(_t, _p)
        {}

        /**
         * @brief Gets the number of trials.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        IntType
        t() const
        {
            return this->m_first;
        }

        /**
         * @brief Gets the probability of a success.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        double
        p() const
        {
            return this->m_second;
        }
    };

}  // internal

// binomial_distribution
//   class: the successes of t trials.
template<typename IntType>
class binomial_distribution
    : public internal::random_distribution<
          binomial_distribution<IntType>,
          internal::binomial_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        binomial_distribution<IntType>,
        internal::binomial_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::binomial_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    binomial_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _t  the number of trials; 0 or more.
     * @param[in] _p  the probability of a success; from 0 to 1.
     */
    explicit RE_STD_CONSTEXPR
    binomial_distribution(
        IntType _t,
        double  _p = 0.5
    )
        : base_type(param_type(_t, _p))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    binomial_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the number of trials.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    IntType
    t() const
    {
        return this->m_parameters.t();
    }

    /**
     * @brief Gets the probability of a success.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    double
    p() const
    {
        return this->m_parameters.p();
    }

    /**
     * @brief Finds the least number a draw gives.
     *
     * @return 0.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (min)() const
    {
        return static_cast<result_type>(0);
    }

    /**
     * @brief Finds the largest number a draw gives.
     *
     * @return the number of trials.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (max)() const
    {
        return t();
    }

    /**
     * @brief Draws a number with other parameters.
     *
     * @param[in,out] _generator   the generator.
     * @param[in]     _parameters  the parameters.
     * @return the number.
     */
    template<typename Generator>
    RE_STD_CONSTEXPR_CPP14
    result_type
    operator()(
        Generator&        _generator,
        const param_type& _parameters
    )
    {
        // the likelier outcome is counted off from the other
        const bool   turned = (_parameters.p() > 0.5);
        const double p      = turned ? (1.0 - _parameters.p())
                                     : _parameters.p();
        const double trials = static_cast<double>(_parameters.t());
        const result_type count = ((trials * p) < 10.0)
            ? few(_generator, _parameters.t(), p)
            : many(_generator, trials, p);

        return turned ? static_cast<result_type>(_parameters.t() - count)
                      : count;
    }

private:
    /**
     * @brief Counts successes one after another, by the failures between them.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _trials     the number of trials.
     * @param[in]     _p          the probability of a success; at most 1/2.
     * @return the successes.
     */
    template<typename Generator>
    static RE_STD_CONSTEXPR_CPP14
    result_type
    few(
        Generator&  _generator,
        result_type _trials,
        double      _p
    )
    {
        result_type count = 0;

        if (_p <= 0.0)
        {
            return count;
        }

        {
            const double log_failure = internal::random_log1p(-_p);
            const double trials      = static_cast<double>(_trials);
            double       used        = 0.0;

            for (;;)
            {
                used += re_std::floor(
                    re_std::log(1.0 -
                                internal::random_unit<double>(_generator)) /
                    log_failure) + 1.0;

                if (used > trials)
                {
                    return count;
                }

                ++count;
            }
        }
    }

    /**
     * @brief Counts successes by rejection from a hat over them all.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _trials     the number of trials.
     * @param[in]     _p          the probability of a success; at most 1/2, and
     *                            10 successes or more to be expected.
     * @return the successes.
     */
    template<typename Generator>
    static RE_STD_CONSTEXPR_CPP14
    result_type
    many(
        Generator& _generator,
        double     _trials,
        double     _p
    )
    {
        // Hoermann's names: the hat's shape, and where it is squeezed
        const double spread = re_std::sqrt((_trials * _p) * (1.0 - _p));
        const double b      = 1.15 + (2.53 * spread);
        const double a      = (-0.0873 + (0.0248 * b)) + (0.01 * _p);
        const double c      = (_trials * _p) + 0.5;
        const double quick  = 0.92 - (4.2 / b);
        const double alpha  = (2.83 + (5.1 / b)) * spread;
        const double odds   = _p / (1.0 - _p);
        // the likeliest count
        const double m      = re_std::floor((_trials + 1.0) * _p);

        for (;;)
        {
            const double u    = internal::random_unit<double>(_generator) - 0.5;
            const double v    = 1.0 - internal::random_unit<double>(_generator);
            const double edge = 0.5 - re_std::fabs(u);
            double       k    = 0.0;

            // u at its least: the hat's end, where there is no number
            if (edge <= 0.0)
            {
                continue;
            }

            k = re_std::floor(((((2.0 * a) / edge) + b) * u) + c);

            if ( (k < 0.0) ||
                 (k > _trials) )
            {
                continue;
            }

            // under the hat's squeeze, or the logarithm of k's probability over
            // m's by Stirling's formula
            if ( ( (edge >= 0.07) &&
                   (v <= quick) ) ||
                 (re_std::log((v * alpha) / ((a / (edge * edge)) + b)) <=
                  ratio(_trials, odds, m, k)) )
            {
                return static_cast<result_type>(k);
            }
        }
    }

    /**
     * @brief Computes the logarithm of one count's probability over another's.
     *
     * @param[in] _trials  the number of trials.
     * @param[in] _odds    p over 1 - p.
     * @param[in] _m       the count compared with.
     * @param[in] _k       the count.
     * @return the logarithm.
     */
    static RE_STD_CONSTEXPR_CPP14
    double
    ratio(
        double _trials,
        double _odds,
        double _m,
        double _k
    )
    {
        const double left_m = (_trials - _m) + 1.0;
        const double left_k = (_trials - _k) + 1.0;

        return (((_m + 0.5) * re_std::log((_m + 1.0) / (_odds * left_m))) +
                ((_trials + 1.0) * re_std::log(left_m / left_k)) +
                ((_k + 0.5) * re_std::log((_odds * left_k) / (_k + 1.0)))) +
               ((internal::random_factorial_tail(_m) +
                 internal::random_factorial_tail(_trials - _m)) -
                (internal::random_factorial_tail(_k) +
                 internal::random_factorial_tail(_trials - _k)));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_BINOMIAL_DISTRIBUTION_HPP
