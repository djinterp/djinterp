/*******************************************************************************
* re_std [random]                                       weibull_distribution.hpp
*
* The class template weibull_distribution:
*   How long a part lasts whose chance of failing grows or falls with its age as
* a power: a is that power plus 1, so 1 is no ageing, the exponential
* distribution; b is the scale.
*
* HOW TO USE
* ----------
*   Include this header for re_std::weibull_distribution, part of re_std's
* <random>.
*
*     re_std::weibull_distribution<double> life(2.0, 1000.0);
*
*     life(engine);    // 886 on average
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
* path:      /include/re_std/cpp/random/weibull_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_WEIBULL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_WEIBULL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../cmath/power.hpp"                    // pow
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// weibull_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class weibull_distribution;

namespace internal
{

    // weibull_parameters
    //   class: weibull_distribution's parameters.
    template<typename RealType>
    class weibull_parameters
        : public random_pair<weibull_parameters<RealType>, RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<weibull_parameters<RealType>, RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef weibull_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        weibull_parameters()
            : base_type(static_cast<RealType>(1), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _a  the shape; above 0.
         * @param[in] _b  the scale; above 0.
         */
        explicit RE_STD_CONSTEXPR
        weibull_parameters(
            RealType _a,
            RealType _b = static_cast<RealType>(1)
        )
            : base_type(_a, _b)
        {}

        /**
         * @brief Gets the shape.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        a() const
        {
            return this->m_first;
        }

        /**
         * @brief Gets the scale.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        b() const
        {
            return this->m_second;
        }
    };

}  // internal

// weibull_distribution
//   class: how long a part lasts.
template<typename RealType>
class weibull_distribution
    : public internal::random_distribution<
          weibull_distribution<RealType>,
          internal::weibull_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        weibull_distribution<RealType>,
        internal::weibull_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::weibull_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    weibull_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _a  the shape; above 0.
     * @param[in] _b  the scale; above 0.
     */
    explicit RE_STD_CONSTEXPR
    weibull_distribution(
        RealType _a,
        RealType _b = static_cast<RealType>(1)
    )
        : base_type(param_type(_a, _b))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    weibull_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the shape.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    a() const
    {
        return this->m_parameters.a();
    }

    /**
     * @brief Gets the scale.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    b() const
    {
        return this->m_parameters.b();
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
        const result_type wait =
            internal::random_exponential<result_type>(_generator);

        return _parameters.b() *
               re_std::pow(wait,
                           static_cast<result_type>(1) / _parameters.a());
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_WEIBULL_DISTRIBUTION_HPP
