/*******************************************************************************
* re_std [random]                                        normal_distribution.hpp
*
* The class template normal_distribution:
*   The bell curve: numbers about a mean, two in three of them within one
* standard deviation of it.
*
*   NOTHING IS KEPT BETWEEN DRAWS. Other libraries make two numbers at a time
* and keep the second, so that what a draw gives depends on the one before; here
* reset() has nothing to do.
*
* HOW TO USE
* ----------
*   Include this header for re_std::normal_distribution, part of re_std's
* <random>.
*
*     re_std::normal_distribution<double> height(175.0, 7.0);
*
*     height(engine);    // 168 to 182, two times in three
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
* path:      /include/re_std/cpp/random/normal_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_NORMAL_DISTRIBUTION_HPP
#define RE_STD_RANDOM_NORMAL_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./distribution_internal.hpp"           // random_distribution


namespace re_std
{

// normal_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class normal_distribution;

namespace internal
{

    // normal_parameters
    //   class: normal_distribution's parameters.
    template<typename RealType>
    class normal_parameters
        : public random_pair<normal_parameters<RealType>, RealType, RealType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<normal_parameters<RealType>, RealType, RealType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef normal_distribution<RealType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        normal_parameters()
            : base_type(static_cast<RealType>(0), static_cast<RealType>(1))
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _mean    the mean.
         * @param[in] _stddev  the standard deviation; above 0.
         */
        explicit RE_STD_CONSTEXPR
        normal_parameters(
            RealType _mean,
            RealType _stddev = static_cast<RealType>(1)
        )
            : base_type(_mean, _stddev)
        {}

        /**
         * @brief Gets the mean.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        mean() const
        {
            return this->m_first;
        }

        /**
         * @brief Gets the standard deviation.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        RealType
        stddev() const
        {
            return this->m_second;
        }
    };

}  // internal

// normal_distribution
//   class: numbers about a mean, as errors are.
template<typename RealType>
class normal_distribution
    : public internal::random_distribution<
          normal_distribution<RealType>,
          internal::normal_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        normal_distribution<RealType>,
        internal::normal_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::normal_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    normal_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _mean    the mean.
     * @param[in] _stddev  the standard deviation; above 0.
     */
    explicit RE_STD_CONSTEXPR
    normal_distribution(
        RealType _mean,
        RealType _stddev = static_cast<RealType>(1)
    )
        : base_type(param_type(_mean, _stddev))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    normal_distribution(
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
    RealType
    mean() const
    {
        return this->m_parameters.mean();
    }

    /**
     * @brief Gets the standard deviation.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    RealType
    stddev() const
    {
        return this->m_parameters.stddev();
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
        return _parameters.mean() +
               (_parameters.stddev() *
                internal::random_normal<result_type>(_generator));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_NORMAL_DISTRIBUTION_HPP
