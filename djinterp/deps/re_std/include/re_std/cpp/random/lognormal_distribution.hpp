/*******************************************************************************
* re_std [random]                                     lognormal_distribution.hpp
*
* The class template lognormal_distribution:
*   Numbers whose logarithms are normal, of mean m and standard deviation s:
* what comes of many small factors, as incomes and sizes of files do.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lognormal_distribution, part of re_std's
* <random>.
*
*     re_std::lognormal_distribution<double> size(8.0, 1.5);
*
*     size(engine);    // as often below e^8 as above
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
* path:      /include/re_std/cpp/random/lognormal_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_LOGNORMAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_LOGNORMAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../cmath/exponential.hpp"              // exp
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// lognormal_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class lognormal_distribution;

namespace internal
{

    // lognormal_parameters
    //   class: lognormal_distribution's parameters.
    template<typename RealType>
    class lognormal_parameters
        : public random_pair<
              lognormal_parameters<RealType>,
              RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<
            lognormal_parameters<RealType>,
            RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef lognormal_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        lognormal_parameters()
            : base_type(static_cast<RealType>(0), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _m  the logarithms' mean.
         * @param[in] _s  the logarithms' standard deviation; above 0.
         */
        explicit RE_STD_CONSTEXPR
        lognormal_parameters(
            RealType _m,
            RealType _s = static_cast<RealType>(1)
        )
            : base_type(_m, _s)
        {}

        /**
         * @brief Gets the logarithms' mean.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        m() const
        {
            return this->m_first;
        }

        /**
         * @brief Gets the logarithms' standard deviation.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        s() const
        {
            return this->m_second;
        }
    };

}  // internal

// lognormal_distribution
//   class: numbers whose logarithms are normal.
template<typename RealType>
class lognormal_distribution
    : public internal::random_distribution<
          lognormal_distribution<RealType>,
          internal::lognormal_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        lognormal_distribution<RealType>,
        internal::lognormal_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::lognormal_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    lognormal_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _m  the logarithms' mean.
     * @param[in] _s  the logarithms' standard deviation; above 0.
     */
    explicit RE_STD_CONSTEXPR
    lognormal_distribution(
        RealType _m,
        RealType _s = static_cast<RealType>(1)
    )
        : base_type(param_type(_m, _s))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    lognormal_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the logarithms' mean.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    m() const
    {
        return this->m_parameters.m();
    }

    /**
     * @brief Gets the logarithms' standard deviation.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    s() const
    {
        return this->m_parameters.s();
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
        return re_std::exp(_parameters.m() +
                           (_parameters.s() *
                            internal::random_normal<result_type>(_generator)));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_LOGNORMAL_DISTRIBUTION_HPP
