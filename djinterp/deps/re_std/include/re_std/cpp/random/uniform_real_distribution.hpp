/*******************************************************************************
* re_std [random]                                  uniform_real_distribution.hpp
*
* The class template uniform_real_distribution:
*   Numbers from a up to b, evenly spread: b itself is never given. a + (b - a)
* u can round up to b where the numbers near b are sparse, and a library that
* stops there gives it; here such a draw is made again.
*
* HOW TO USE
* ----------
*   Include this header for re_std::uniform_real_distribution, part of re_std's
* <random>.
*
*     re_std::uniform_real_distribution<double> angle(0.0, 360.0);
*
*     angle(engine);    // 0 or more, below 360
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
* path:      /include/re_std/cpp/random/uniform_real_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_UNIFORM_REAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_UNIFORM_REAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// uniform_real_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class uniform_real_distribution;

namespace internal
{

    // uniform_real_parameters
    //   class: uniform_real_distribution's parameters.
    template<typename RealType>
    class uniform_real_parameters
        : public random_pair<
              uniform_real_parameters<RealType>,
              RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<
            uniform_real_parameters<RealType>,
            RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef uniform_real_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        uniform_real_parameters()
            : base_type(static_cast<RealType>(0), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _a  the least number.
         * @param[in] _b  the bound; no less than the least, nor further from it
         *                than the type's largest.
         */
        explicit RE_STD_CONSTEXPR
        uniform_real_parameters(
            RealType _a,
            RealType _b = static_cast<RealType>(1)
        )
            : base_type(_a, _b)
        {}

        /**
         * @brief Gets the least number.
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
         * @brief Gets the bound.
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

// uniform_real_distribution
//   class: numbers in [a, b), evenly spread.
template<typename RealType>
class uniform_real_distribution
    : public internal::random_distribution<
          uniform_real_distribution<RealType>,
          internal::uniform_real_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        uniform_real_distribution<RealType>,
        internal::uniform_real_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::uniform_real_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    uniform_real_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _a  the least number.
     * @param[in] _b  the bound; no less than the least, nor further from it
     *                than the type's largest.
     */
    explicit RE_STD_CONSTEXPR
    uniform_real_distribution(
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
    uniform_real_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the least number.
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
     * @brief Gets the bound.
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
     * @return the least.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (min)() const
    {
        return a();
    }

    /**
     * @brief Finds the largest number a draw gives.
     *
     * @return the bound, which no draw reaches.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    result_type
    (max)() const
    {
        return b();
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
        for (;;)
        {
            const result_type value = _parameters.a() +
                ((_parameters.b() - _parameters.a()) *
                 internal::random_unit<result_type>(_generator));

            // no number lies between two equal bounds: that one is given
            if ( (value < _parameters.b()) ||
                 (!(_parameters.a() < _parameters.b())) )
            {
                return value;
            }
        }
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_UNIFORM_REAL_DISTRIBUTION_HPP
