/*******************************************************************************
* re_std [random]                                      discrete_distribution.hpp
*
* The class template discrete_distribution:
*   A choice among n, each with its own weight: 0, 1 and on to n - 1. The
* weights need not sum to 1; probabilities() gives them scaled so that they do.
* A choice of weight 0 is never made.
*
*   A DRAW TAKES ONE NUMBER and a search among the running sums, some log2(n)
* steps.
*
* HOW TO USE
* ----------
*   Include this header for re_std::discrete_distribution, part of re_std's
* <random>.
*
*     const double weights[3] = { 5.0, 3.0, 2.0 };
*
*     re_std::discrete_distribution<int> prize(weights, weights + 3);
*
*     prize(engine);    // 0 one time in two, 2 one time in five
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
* path:      /include/re_std/cpp/random/discrete_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_RANDOM_DISCRETE_DISTRIBUTION_HPP
#define RE_STD_RANDOM_DISCRETE_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../vector/vector.hpp"          // vector
#include "../vector/vector_compare.hpp"  // == of two vectors
#include "./distribution_internal.hpp"   // random_distribution
#include "./weights_internal.hpp"        // random_weights
// std
#include <cstddef>  // size_t
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{

// discrete_distribution
//   class: defined below; named by its parameters.
template<typename IntType = int>
class discrete_distribution;

namespace internal
{

    // discrete_parameters
    //   class: discrete_distribution's parameters.
    template<typename IntType>
    class discrete_parameters
        : public random_object<discrete_parameters<IntType> >
    {
        friend struct random_access;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef discrete_distribution<IntType> distribution_type;

        /**
         * @brief Takes one choice, 0, always made.
         */
        discrete_parameters()
            : m_weights()
        {}

        /**
         * @brief Takes a range's weights.
         *
         * @param[in] _first  the first; each is 0 or more, and not all 0.
         * @param[in] _last   one past the last; none gives the one choice.
         */
        template<typename InputIt>
        discrete_parameters(
            InputIt _first,
            InputIt _last
        )
            : m_weights()
        {
            m_weights.scale(vector<double>(_first, _last));
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes a list's weights.
         *
         * @param[in] _list  the weights, as above.
         */
        discrete_parameters(
            std::initializer_list<double> _list
        )
            : m_weights()
        {
            m_weights.scale(vector<double>(_list.begin(), _list.end()));
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes a function's values as weights.
         *
         * @param[in] _count     how many choices; 0 gives the one.
         * @param[in] _least     where the function's range begins.
         * @param[in] _most      where it ends; above _least.
         * @param[in] _function  the function, asked for the middle of each of
         *                       _count equal parts of the range.
         */
        template<typename Function>
        discrete_parameters(
            std::size_t _count,
            double      _least,
            double      _most,
            Function    _function
        )
            : m_weights()
        {
            const double        step = (_most - _least) /
                static_cast<double>((_count == 0u) ? 1u : _count);
            vector<double>      weights;

            weights.reserve(_count);

            for (std::size_t i = 0u; i < _count; ++i)
            {
                weights.push_back(static_cast<double>(
                    _function(_least + ((static_cast<double>(i) + 0.5) *
                                        step))));
            }

            m_weights.scale(weights);
        }

        /**
         * @brief Gets the probability of each choice.
         *
         * @return them, which sum to 1.
         */
        RE_STD_NODISCARD
        vector<double>
        probabilities() const
        {
            return m_weights.shares();
        }

        /**
         * @brief Finds the choice a number falls to.
         *
         * @param[in] _unit  the number, in [0, 1).
         * @return the choice.
         */
        RE_STD_NODISCARD
        std::size_t
        pick(
            double _unit
        ) const
        {
            return m_weights.pick(_unit);
        }

        /**
         * @brief Counts the choices.
         *
         * @return how many there are.
         */
        RE_STD_NODISCARD
        std::size_t
        count() const
        {
            return m_weights.shares().size();
        }

    private:
        random_weights<double> m_weights;

        /**
         * @brief Compares two of them.
         *
         * @param[in] _other  the other.
         * @return true if they are the same.
         */
        bool
        same(
            const discrete_parameters& _other
        ) const
        {
            return (m_weights.shares() == _other.m_weights.shares());
        }

        /**
         * @brief Writes how many there are and the probabilities.
         *
         * @param[in,out] _writer  where to.
         */
        template<typename Writer>
        void
        write(
            Writer& _writer
        ) const
        {
            const vector<double>& shares = m_weights.shares();

            _writer.put(shares.size());

            for (std::size_t i = 0u; i < shares.size(); ++i)
            {
                _writer.put(shares[i]);
            }

            return;
        }

        /**
         * @brief Reads them.
         *
         * @param[in,out] _reader  where from.
         * @return true if they were there.
         */
        template<typename Reader>
        bool
        read(
            Reader& _reader
        )
        {
            vector<double> shares;
            std::size_t    size = 0u;

            if (!_reader.get(size))
            {
                return false;
            }

            // no choice at all is no distribution
            if (size == 0u)
            {
                _reader.refuse();

                return false;
            }

            for (std::size_t i = 0u; i < size; ++i)
            {
                double share = 0.0;

                if (!_reader.get(share))
                {
                    return false;
                }

                shares.push_back(share);
            }

            m_weights.assign(shares);

            return true;
        }
    };

}  // internal

// discrete_distribution
//   class: one of n choices, by weight.
template<typename IntType>
class discrete_distribution
    : public internal::random_distribution<
          discrete_distribution<IntType>,
          internal::discrete_parameters<IntType>,
          IntType>
{
    RE_STD_STATIC_ASSERT(internal::random_integer<IntType>::value,
                         "the type is short, int, long or long long, or the "
                         "unsigned one of these");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        discrete_distribution<IntType>,
        internal::discrete_parameters<IntType>,
        IntType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef IntType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::discrete_parameters<IntType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of one choice, 0, always made.
     */
    discrete_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution of a range's weights.
     *
     * @param[in] _first  the first; each is 0 or more, and not all 0.
     * @param[in] _last   one past the last; none gives the one choice.
     */
    template<typename InputIt>
    discrete_distribution(
        InputIt _first,
        InputIt _last
    )
        : base_type(param_type(_first, _last))
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a distribution of a list's weights.
     *
     * @param[in] _list  the weights, as above.
     */
    discrete_distribution(
        std::initializer_list<double> _list
    )
        : base_type(param_type(_list))
    {}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a distribution of a function's values.
     *
     * @param[in] _count     how many choices; 0 gives the one.
     * @param[in] _least     where the function's range begins.
     * @param[in] _most      where it ends; above _least.
     * @param[in] _function  the function, asked for the middle of each of
     *                       _count equal parts of the range.
     */
    template<typename Function>
    discrete_distribution(
        std::size_t _count,
        double      _least,
        double      _most,
        Function    _function
    )
        : base_type(param_type(_count, _least, _most, _function))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit
    discrete_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the probability of each choice.
     *
     * @return them, which sum to 1.
     */
    RE_STD_NODISCARD
    vector<double>
    probabilities() const
    {
        return this->m_parameters.probabilities();
    }

    /**
     * @brief Finds the least number a draw gives.
     *
     * @return 0.
     */
    RE_STD_NODISCARD
    result_type
    (min)() const
    {
        return static_cast<result_type>(0);
    }

    /**
     * @brief Finds the largest number a draw gives.
     *
     * @return the number of choices less 1.
     */
    RE_STD_NODISCARD
    result_type
    (max)() const
    {
        return static_cast<result_type>(this->m_parameters.count() - 1u);
    }

    /**
     * @brief Draws a number with other parameters.
     *
     * @param[in,out] _generator   the generator.
     * @param[in]     _parameters  the parameters.
     * @return the number.
     */
    template<typename Generator>
    result_type
    operator()(
        Generator&        _generator,
        const param_type& _parameters
    )
    {
        return static_cast<result_type>(
            _parameters.pick(internal::random_unit<double>(_generator)));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_DISCRETE_DISTRIBUTION_HPP
