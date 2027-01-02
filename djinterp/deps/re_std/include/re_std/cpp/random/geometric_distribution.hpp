/*******************************************************************************
* re_std [random]                                     geometric_distribution.hpp
*
* The class template geometric_distribution:
*   How many trials fail before the first that succeeds, each succeeding with
* probability p. One logarithm gives it, however many they are.
*
* HOW TO USE
* ----------
*   Include this header for re_std::geometric_distribution, part of re_std's
* <random>.
*
*     re_std::geometric_distribution<int> misses(0.25);
*
*     misses(engine);    // 3 on average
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
* path:      /include/re_std/cpp/random/geometric_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_GEOMETRIC_DISTRIBUTION_HPP
#define RE_STD_RANDOM_GEOMETRIC_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../cmath/exponential.hpp"      // log
#include "../cmath/nearest_integer.hpp"  // floor
#include "./distribution_internal.hpp"   // random_distribution


namespace re_std
{

// geometric_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class geometric_distribution;

namespace internal
{

    // geometric_parameters
    //   class: geometric_distribution's parameters.
    template<typename IntType>
    class geometric_parameters
        : public random_single<geometric_parameters<IntType>, double>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_single<geometric_parameters<IntType>, double>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef geometric_distribution<IntType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        geometric_parameters()
            : base_type(0.5)
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _p  the probability of a success; above 0 and below 1.
         */
        explicit RE_STD_CONSTEXPR
        geometric_parameters(
            double _p
        )
            : base_type(_p)
        {}

        /**
         * @brief Gets the probability of a success.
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

// geometric_distribution
//   class: the failures before the first success.
template<typename IntType>
class geometric_distribution
    : public internal::random_distribution<
          geometric_distribution<IntType>,
          internal::geometric_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        geometric_distribution<IntType>,
        internal::geometric_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::geometric_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    geometric_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _p  the probability of a success; above 0 and below 1.
     */
    explicit RE_STD_CONSTEXPR
    geometric_distribution(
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
    geometric_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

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
        const double log_failure = internal::random_log1p(-_parameters.p());

        for (;;)
        {
            const double count = re_std::floor(
                re_std::log(1.0 - internal::random_unit<double>(_generator)) /
                log_failure);

            // what the type cannot hold is drawn again
            if (internal::random_fits<result_type>(count))
            {
                return static_cast<result_type>(count);
            }
        }
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_GEOMETRIC_DISTRIBUTION_HPP
