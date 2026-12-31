/*******************************************************************************
* re_std [random]                                      fisher_f_distribution.hpp
*
* The class template fisher_f_distribution:
*   R. A. Fisher's F: the ratio of two chi-squared numbers, each over its
* degrees of freedom, as two estimates of one variance have.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fisher_f_distribution, part of re_std's
* <random>.
*
*     re_std::fisher_f_distribution<double> ratio(5.0, 10.0);
*
*     ratio(engine);    // 1.25 on average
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
* path:      /include/re_std/cpp/random/fisher_f_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_FISHER_F_DISTRIBUTION_HPP
#define RE_STD_RANDOM_FISHER_F_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// fisher_f_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class fisher_f_distribution;

namespace internal
{

    // fisher_f_parameters
    //   class: fisher_f_distribution's parameters.
    template<typename RealType>
    class fisher_f_parameters
        : public random_pair<fisher_f_parameters<RealType>, RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<fisher_f_parameters<RealType>, RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef fisher_f_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        fisher_f_parameters()
            : base_type(static_cast<RealType>(1), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _m  the degrees of freedom above; above 0.
         * @param[in] _n  the degrees of freedom below; above 0.
         */
        explicit RE_STD_CONSTEXPR
        fisher_f_parameters(
            RealType _m,
            RealType _n = static_cast<RealType>(1)
        )
            : base_type(_m, _n)
        {}

        /**
         * @brief Gets the degrees of freedom above.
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
         * @brief Gets the degrees of freedom below.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        n() const
        {
            return this->m_second;
        }
    };

}  // internal

// fisher_f_distribution
//   class: the ratio of two mean squares.
template<typename RealType>
class fisher_f_distribution
    : public internal::random_distribution<
          fisher_f_distribution<RealType>,
          internal::fisher_f_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        fisher_f_distribution<RealType>,
        internal::fisher_f_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::fisher_f_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    fisher_f_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _m  the degrees of freedom above; above 0.
     * @param[in] _n  the degrees of freedom below; above 0.
     */
    explicit RE_STD_CONSTEXPR
    fisher_f_distribution(
        RealType _m,
        RealType _n = static_cast<RealType>(1)
    )
        : base_type(param_type(_m, _n))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    fisher_f_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the degrees of freedom above.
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
     * @brief Gets the degrees of freedom below.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    n() const
    {
        return this->m_parameters.n();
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
        const result_type two   = static_cast<result_type>(2);
        const result_type above = internal::random_gamma<result_type>(
            _generator, _parameters.m() / two);
        const result_type below = internal::random_gamma<result_type>(
            _generator, _parameters.n() / two);

        return (above / _parameters.m()) / (below / _parameters.n());
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_FISHER_F_DISTRIBUTION_HPP
