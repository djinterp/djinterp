/*******************************************************************************
* re_std [random]                                     bernoulli_distribution.hpp
*
* The class bernoulli_distribution:
*   true with probability p, else false: a coin, fair or not. p is met to 2^-53;
* 0 is never and 1 always.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bernoulli_distribution, part of re_std's
* <random>.
*
*     re_std::bernoulli_distribution rain(0.3);
*
*     rain(engine);    // true three times in ten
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
* path:      /include/re_std/cpp/random/bernoulli_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_BERNOULLI_DISTRIBUTION_HPP
#define RE_STD_RANDOM_BERNOULLI_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "./distribution_internal.hpp"  // random_distribution


namespace re_std
{

// bernoulli_distribution
//   class: defined below; named by its parameters.
class bernoulli_distribution;

namespace internal
{

    // bernoulli_parameters
    //   class: bernoulli_distribution's parameters.
    class bernoulli_parameters
        : public random_single<bernoulli_parameters, double>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_single<bernoulli_parameters, double>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef bernoulli_distribution distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        bernoulli_parameters()
            : base_type(0.5)
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _p  the probability of true; from 0 to 1.
         */
        explicit RE_STD_CONSTEXPR
        bernoulli_parameters(
            double _p
        )
            : base_type(_p)
        {}

        /**
         * @brief Gets the probability of true.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        double
        p() const
        {
            return this->m_first;
        }
    };

}  // internal

// bernoulli_distribution
//   class: true with probability p.
class bernoulli_distribution
    : public internal::random_distribution<
          bernoulli_distribution,
          internal::bernoulli_parameters,
          bool>
{
    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        bernoulli_distribution,
        internal::bernoulli_parameters,
        bool> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef bool result_type;

    // param_type
    //   type: the parameters.
    typedef internal::bernoulli_parameters param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    bernoulli_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _p  the probability of true; from 0 to 1.
     */
    explicit RE_STD_CONSTEXPR
    bernoulli_distribution(
        double _p
    )
        : base_type(param_type(_p))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    bernoulli_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the probability of true.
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
     * @return false.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (min)() const
    {
        return false;
    }

    /**
     * @brief Finds the largest number a draw gives.
     *
     * @return true.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (max)() const
    {
        return true;
    }

    /**
     * @brief Draws a number with other parameters.
     *
     * @param[in,out] _generator   the generator.
     * @param[in]     _parameters  the parameters.
     * @return true or false.
     */
    template<typename Generator>
    RE_STD_CONSTEXPR_CPP14
    result_type
    operator()(
        Generator&        _generator,
        const param_type& _parameters
    )
    {
        return (internal::random_unit<double>(_generator) < _parameters.p());
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_BERNOULLI_DISTRIBUTION_HPP
