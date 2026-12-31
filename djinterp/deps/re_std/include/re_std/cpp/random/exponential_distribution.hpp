/*******************************************************************************
* re_std [random]                                   exponential_distribution.hpp
*
* The class template exponential_distribution:
*   The time to the next event where lambda of them come in a unit of time on
* average, whenever the last one was.
*
* HOW TO USE
* ----------
*   Include this header for re_std::exponential_distribution, part of re_std's
* <random>.
*
*     re_std::exponential_distribution<double> wait(2.0);
*
*     wait(engine);    // 0.5 on average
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
* path:      /include/re_std/cpp/random/exponential_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_EXPONENTIAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_EXPONENTIAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// exponential_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class exponential_distribution;

namespace internal
{

    // exponential_parameters
    //   class: exponential_distribution's parameters.
    template<typename RealType>
    class exponential_parameters
        : public random_single<exponential_parameters<RealType>, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_single<exponential_parameters<RealType>, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef exponential_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        exponential_parameters()
            : base_type(static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _lambda  the events in a unit of time; above 0.
         */
        explicit RE_STD_CONSTEXPR
        exponential_parameters(
            RealType _lambda
        )
            : base_type(_lambda)
        {}

        /**
         * @brief Gets the events in a unit of time.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        lambda() const
        {
            return this->m_first;
        }
    };

}  // internal

// exponential_distribution
//   class: the time to the next event.
template<typename RealType>
class exponential_distribution
    : public internal::random_distribution<
          exponential_distribution<RealType>,
          internal::exponential_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        exponential_distribution<RealType>,
        internal::exponential_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::exponential_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    exponential_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _lambda  the events in a unit of time; above 0.
     */
    explicit RE_STD_CONSTEXPR
    exponential_distribution(
        RealType _lambda
    )
        : base_type(param_type(_lambda))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    exponential_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the events in a unit of time.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    lambda() const
    {
        return this->m_parameters.lambda();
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
        return (numeric_limits<result_type>::max)();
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
        return internal::random_exponential<result_type>(_generator) /
               _parameters.lambda();
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_EXPONENTIAL_DISTRIBUTION_HPP
