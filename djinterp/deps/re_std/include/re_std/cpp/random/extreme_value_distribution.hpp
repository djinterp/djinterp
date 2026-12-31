/*******************************************************************************
* re_std [random]                                 extreme_value_distribution.hpp
*
* The class template extreme_value_distribution:
*   The largest of very many numbers: a year's highest flood, a day's slowest
* reply. E. J. Gumbel's, about a, with b its scale.
*
* HOW TO USE
* ----------
*   Include this header for re_std::extreme_value_distribution, part of re_std's
* <random>.
*
*     re_std::extreme_value_distribution<double> flood(3.0, 0.5);
*
*     flood(engine);    // 3.29 on average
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
* path:      /include/re_std/cpp/random/extreme_value_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_EXTREME_VALUE_DISTRIBUTION_HPP
#define RE_STD_RANDOM_EXTREME_VALUE_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../cmath/exponential.hpp"              // log
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// extreme_value_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class extreme_value_distribution;

namespace internal
{

    // extreme_value_parameters
    //   class: extreme_value_distribution's parameters.
    template<typename RealType>
    class extreme_value_parameters
        : public random_pair<
              extreme_value_parameters<RealType>,
              RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<
            extreme_value_parameters<RealType>,
            RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef extreme_value_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        extreme_value_parameters()
            : base_type(static_cast<RealType>(0), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _a  the likeliest number.
         * @param[in] _b  the scale; above 0.
         */
        explicit RE_STD_CONSTEXPR
        extreme_value_parameters(
            RealType _a,
            RealType _b = static_cast<RealType>(1)
        )
            : base_type(_a, _b)
        {}

        /**
         * @brief Gets the likeliest number.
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

// extreme_value_distribution
//   class: the largest of many, about a.
template<typename RealType>
class extreme_value_distribution
    : public internal::random_distribution<
          extreme_value_distribution<RealType>,
          internal::extreme_value_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        extreme_value_distribution<RealType>,
        internal::extreme_value_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::extreme_value_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    extreme_value_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _a  the likeliest number.
     * @param[in] _b  the scale; above 0.
     */
    explicit RE_STD_CONSTEXPR
    extreme_value_distribution(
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
    extreme_value_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the likeliest number.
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
     * @return the type's lowest.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (min)() const
    {
        return -(numeric_limits<result_type>::max)();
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
        result_type wait = static_cast<result_type>(0);

        // of an exponential number, not 0
        while (!(wait > static_cast<result_type>(0)))
        {
            wait = internal::random_exponential<result_type>(_generator);
        }

        return _parameters.a() - (_parameters.b() * re_std::log(wait));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_EXTREME_VALUE_DISTRIBUTION_HPP
