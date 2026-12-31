/*******************************************************************************
* re_std [random]                                   uniform_int_distribution.hpp
*
* The class template uniform_int_distribution:
*   Whole numbers from a to b, both among them, each exactly as likely as
* another, whatever range the generator has: a die.
*
*   THE SAME ENGINE GIVES THE SAME NUMBERS with every compiler and for every
* integer type that holds a and b, which the standard does not promise and its
* libraries do not do.
*
* HOW TO USE
* ----------
*   Include this header for re_std::uniform_int_distribution, part of re_std's
* <random>.
*
*     re_std::mt19937                       engine(42u);
*     re_std::uniform_int_distribution<int> die(1, 6);
*
*     die(engine);    // 1, 2, 3, 4, 5 or 6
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
* path:      /include/re_std/cpp/random/uniform_int_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_UNIFORM_INT_DISTRIBUTION_HPP
#define RE_STD_RANDOM_UNIFORM_INT_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "./distribution_internal.hpp"  // random_distribution


namespace re_std
{

// uniform_int_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class uniform_int_distribution;

namespace internal
{

    // uniform_int_parameters
    //   class: uniform_int_distribution's parameters.
    template<typename IntType>
    class uniform_int_parameters
        : public random_pair<uniform_int_parameters<IntType>, IntType, IntType>
    {
        // base_type
        //   type: the class that keeps them.
        typedef random_pair<uniform_int_parameters<IntType>, IntType, IntType>
            base_type;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef uniform_int_distribution<IntType> distribution_type;

        /**
         * @brief Takes the default parameters.
         */
        RE_STD_CONSTEXPR
        uniform_int_parameters()
            : base_type(0, internal::random_integer<IntType>::largest())
        {}

        /**
         * @brief Takes the parameters.
         *
         * @param[in] _a  the least number.
         * @param[in] _b  the largest number; no less than the least.
         */
        explicit RE_STD_CONSTEXPR
        uniform_int_parameters(
            IntType _a,
            IntType _b = internal::random_integer<IntType>::largest()
        )
            : base_type(_a, _b)
        {}

        /**
         * @brief Gets the least number.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        IntType
        a() const
        {
            return this->m_first;
        }

        /**
         * @brief Gets the largest number.
         *
         * @return it.
         */
        RE_STD_NODISCARD RE_STD_CONSTEXPR
        IntType
        b() const
        {
            return this->m_second;
        }
    };

}  // internal

// uniform_int_distribution
//   class: whole numbers from a to b, each as likely as another.
template<typename IntType>
class uniform_int_distribution
    : public internal::random_distribution<
          uniform_int_distribution<IntType>,
          internal::uniform_int_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        uniform_int_distribution<IntType>,
        internal::uniform_int_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::uniform_int_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of the default parameters.
     */
    RE_STD_CONSTEXPR
    uniform_int_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution.
     *
     * @param[in] _a  the least number.
     * @param[in] _b  the largest number; no less than the least.
     */
    explicit RE_STD_CONSTEXPR
    uniform_int_distribution(
        IntType _a,
        IntType _b = internal::random_integer<IntType>::largest()
    )
        : base_type(param_type(_a, _b))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit RE_STD_CONSTEXPR
    uniform_int_distribution(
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
    IntType
    a() const
    {
        return this->m_parameters.a();
    }

    /**
     * @brief Gets the largest number.
     *
     * @return it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    IntType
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
     * @return the largest.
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
        // the differences are taken as unsigned, where none overflows
        const internal::random_word least =
            static_cast<internal::random_word>(_parameters.a());
        const internal::random_word width =
            static_cast<internal::random_word>(_parameters.b()) - least;

        return static_cast<result_type>(
            least + internal::random_below(_generator, width));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_UNIFORM_INT_DISTRIBUTION_HPP
