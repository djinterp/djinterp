/*******************************************************************************
* re_std [random]                                       poisson_distribution.hpp
*
* The class template poisson_distribution:
*   How many events fall in a time that has so many on average, each independent
* of the others: calls, decays, raindrops. Below a mean of 10 uniforms are
* multiplied; from there W. Hoermann's transformed rejection (PTRS, 1993) takes
* about as long for any mean.
*
* HOW TO USE
* ----------
*   Include this header for re_std::poisson_distribution, part of re_std's
* <random>.
*
*     re_std::poisson_distribution<int> calls(4.5);
*
*     calls(engine);    // 4.5 on average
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
* path:      /include/re_std/cpp/random/poisson_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_POISSON_DISTRIBUTION_HPP
#define RE_STD_RANDOM_POISSON_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "./distribution_internal.hpp"  // random_distribution


namespace re_std
{

// poisson_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class poisson_distribution;

namespace internal
{

    // poisson_parameters
    //   class: poisson_distribution's parameters.
    template<typename IntType>
    class poisson_parameters
        : public random_single<poisson_parameters<IntType>, double>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_single<poisson_parameters<IntType>, double>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef poisson_distribution<IntType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        poisson_parameters()
            : base_type(1.0)
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _mean  the mean; above 0.
         */
        explicit RE_STD_CONSTEXPR
        poisson_parameters(
            double _mean
        )
            : base_type(_mean)
        {}

        /**
         * @brief Gets the mean.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        double
        mean() const
        {
            return this->m_first;
        }
    };

}  // internal

// poisson_distribution
//   class: the events in a time that has mean of them.
template<typename IntType>
class poisson_distribution
    : public internal::random_distribution<
          poisson_distribution<IntType>,
          internal::poisson_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        poisson_distribution<IntType>,
        internal::poisson_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::poisson_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    poisson_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _mean  the mean; above 0.
     */
    explicit RE_STD_CONSTEXPR
    poisson_distribution(
        double _mean
    )
        : base_type(param_type(_mean))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    poisson_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the mean.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    double
    mean() const
    {
        return this->m_parameters.mean();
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
        return internal::random_poisson<result_type>(_generator,
                                                     _parameters.mean());
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_POISSON_DISTRIBUTION_HPP
