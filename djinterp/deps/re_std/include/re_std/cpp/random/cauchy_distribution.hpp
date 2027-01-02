/*******************************************************************************
* re_std [random]                                        cauchy_distribution.hpp
*
* The class template cauchy_distribution:
*   Where a ray at an angle picked evenly meets a line: numbers about a, b wide,
* with tails so long that they have no mean.
*
* HOW TO USE
* ----------
*   Include this header for re_std::cauchy_distribution, part of re_std's
* <random>.
*
*     re_std::cauchy_distribution<double> hit(0.0, 1.0);
*
*     hit(engine);    // within 1 of 0, one time in two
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
* path:      /include/re_std/cpp/random/cauchy_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_CAUCHY_DISTRIBUTION_HPP
#define RE_STD_RANDOM_CAUCHY_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../cmath/trigonometric.hpp"            // tan
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// cauchy_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class cauchy_distribution;

namespace internal
{

    // cauchy_parameters
    //   class: cauchy_distribution's parameters.
    template<typename RealType>
    class cauchy_parameters
        : public random_pair<cauchy_parameters<RealType>, RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<cauchy_parameters<RealType>, RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef cauchy_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        cauchy_parameters()
            : base_type(static_cast<RealType>(0), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _a  the middle.
         * @param[in] _b  the width; above 0.
         */
        explicit RE_STD_CONSTEXPR
        cauchy_parameters(
            RealType _a,
            RealType _b = static_cast<RealType>(1)
        )
            : base_type(_a, _b)
        {}

        /**
         * @brief Gets the middle.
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
         * @brief Gets the width.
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

// cauchy_distribution
//   class: the ratio of two normals, about a.
template<typename RealType>
class cauchy_distribution
    : public internal::random_distribution<
          cauchy_distribution<RealType>,
          internal::cauchy_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        cauchy_distribution<RealType>,
        internal::cauchy_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::cauchy_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    cauchy_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _a  the middle.
     * @param[in] _b  the width; above 0.
     */
    explicit RE_STD_CONSTEXPR
    cauchy_distribution(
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
    cauchy_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the middle.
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
     * @brief Gets the width.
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
        const result_type half = static_cast<result_type>(0.5L);
        result_type       turn = static_cast<result_type>(0);

        // an angle in turns, not the one of a ray that meets no line
        while (!(turn > static_cast<result_type>(0)))
        {
            turn = internal::random_unit<result_type>(_generator);
        }

        return _parameters.a() +
               (_parameters.b() *
                re_std::tan(static_cast<result_type>(
                                3.141592653589793238462643383279502884L) *
                            (turn - half)));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_CAUCHY_DISTRIBUTION_HPP
