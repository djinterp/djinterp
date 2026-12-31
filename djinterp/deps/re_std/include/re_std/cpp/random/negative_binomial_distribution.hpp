/*******************************************************************************
* re_std [random]                             negative_binomial_distribution.hpp
*
* The class template negative_binomial_distribution:
*   How many trials fail before the k-th that succeeds, each succeeding with
* probability p. It is a Poisson number whose mean is itself a gamma one, and is
* drawn so, which takes about as long for any k.
*
* HOW TO USE
* ----------
*   Include this header for re_std::negative_binomial_distribution, part of
* re_std's <random>.
*
*     re_std::negative_binomial_distribution<int> misses(5, 0.5);
*
*     misses(engine);    // 5 on average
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
* path:      /include/re_std/cpp/random/negative_binomial_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_NEGATIVE_BINOMIAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_NEGATIVE_BINOMIAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "./distribution_internal.hpp"  // random_distribution


namespace re_std
{

// negative_binomial_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class negative_binomial_distribution;

namespace internal
{

    // negative_binomial_parameters
    //   class: negative_binomial_distribution's parameters.
    template<typename IntType>
    class negative_binomial_parameters
        : public random_pair<
              negative_binomial_parameters<IntType>,
              IntType, double>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<
            negative_binomial_parameters<IntType>,
            IntType, double>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef negative_binomial_distribution<IntType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        negative_binomial_parameters()
            : base_type(1, 0.5)
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _k  the number of successes; above 0.
         * @param[in] _p  the probability of a success; above 0, at most 1.
         */
        explicit RE_STD_CONSTEXPR
        negative_binomial_parameters(
            IntType _k,
            double  _p = 0.5
        )
            : base_type(_k, _p)
        {}

        /**
         * @brief Gets the number of successes.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        IntType
        k() const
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

// negative_binomial_distribution
//   class: the failures before the k-th success.
template<typename IntType>
class negative_binomial_distribution
    : public internal::random_distribution<
          negative_binomial_distribution<IntType>,
          internal::negative_binomial_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        negative_binomial_distribution<IntType>,
        internal::negative_binomial_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::negative_binomial_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    negative_binomial_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _k  the number of successes; above 0.
     * @param[in] _p  the probability of a success; above 0, at most 1.
     */
    explicit RE_STD_CONSTEXPR
    negative_binomial_distribution(
        IntType _k,
        double  _p = 0.5
    )
        : base_type(param_type(_k, _p))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    negative_binomial_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the number of successes.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    IntType
    k() const
    {
        return this->m_parameters.k();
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
     * @return the type's largest.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (max)() const
    {
        return internal::random_integer<result_type>::largest();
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
        const double mean = internal::random_gamma<double>(
            _generator, static_cast<double>(_parameters.k()));

        return internal::random_poisson<result_type>(
            _generator,
            mean * ((1.0 - _parameters.p()) / _parameters.p()));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_NEGATIVE_BINOMIAL_DISTRIBUTION_HPP
