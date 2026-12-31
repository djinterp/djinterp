/*******************************************************************************
* re_std [random]                                           weights_internal.hpp
*
* Weighted choice, for discrete_distribution and the two piecewise ones:
*   Weights scaled to a sum of 1 and their running sums, in which a number in
* [0, 1) finds its place by bisection.
*
*   A CHOICE OF WEIGHT 0 IS NEVER MADE, not even through rounding: the running
* sum is set to 1 at the last weight that is not 0.
*
* HOW TO USE
* ----------
*   Not included by a program: the three distributions' headers include it.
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
* path:      /include/re_std/cpp/random/weights_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_RANDOM_WEIGHTS_INTERNAL_HPP
#define RE_STD_RANDOM_WEIGHTS_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"      // RE_STD_* configuration
#include "../vector/vector.hpp"  // vector
// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{

    // random_weights
    //   class: shares that sum to 1, and what they sum to one after another.
    template<typename RealType>
    class random_weights
    {
        vector<RealType> m_shares;
        vector<RealType> m_sums;

    public:
        /**
         * @brief Makes one choice, always made.
         */
        random_weights()
            : m_shares(1u, static_cast<RealType>(1)),
              m_sums(1u, static_cast<RealType>(1))
        {}

        /**
         * @brief Takes weights and scales them.
         *
         * @param[in] _weights  the weights: 0 or more, not all 0; none gives
         *                      the one choice of weight 1.
         * @return what they summed to.
         */
        RealType
        scale(
            const vector<RealType>& _weights
        )
        {
            RealType sum = static_cast<RealType>(0);

            for (std::size_t i = 0u; i < _weights.size(); ++i)
            {
                sum += _weights[i];
            }

            if (_weights.empty())
            {
                m_shares.assign(1u, static_cast<RealType>(1));
                sum = static_cast<RealType>(1);
            }
            else
            {
                m_shares = _weights;

                for (std::size_t i = 0u; i < m_shares.size(); ++i)
                {
                    m_shares[i] /= sum;
                }
            }

            add_up();

            return sum;
        }

        /**
         * @brief Takes shares as they are.
         *
         * @param[in] _shares  the shares, of which there is one or more.
         */
        void
        assign(
            const vector<RealType>& _shares
        )
        {
            m_shares = _shares;
            add_up();

            return;
        }

        /**
         * @brief Gets the shares.
         *
         * @return them.
         */
        RE_STD_NODISCARD
        const vector<RealType>&
        shares() const RE_STD_NOEXCEPT
        {
            return m_shares;
        }

        /**
         * @brief Finds the choice a number falls to.
         *
         * @param[in] _unit  the number, in [0, 1).
         * @return the first whose running sum is above it.
         */
        RE_STD_NODISCARD
        std::size_t
        pick(
            RealType _unit
        ) const
        {
            std::size_t low  = 0u;
            std::size_t high = m_sums.size() - 1u;

            while (low < high)
            {
                const std::size_t middle = low + ((high - low) / 2u);

                if (_unit < m_sums[middle])
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1u;
                }
            }

            return low;
        }

    private:
        /**
         * @brief Makes the running sums.
         */
        void
        add_up()
        {
            RealType    sum   = static_cast<RealType>(0);
            std::size_t after = m_shares.size();

            m_sums.resize(m_shares.size());

            for (std::size_t i = 0u; i < m_shares.size(); ++i)
            {
                sum       += m_shares[i];
                m_sums[i]  = sum;
            }

            // 1 from the last choice that can be made
            while (after > 1u)
            {
                --after;
                m_sums[after] = static_cast<RealType>(1);

                if (m_shares[after] > static_cast<RealType>(0))
                {
                    return;
                }
            }

            m_sums[0] = static_cast<RealType>(1);

            return;
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_RANDOM_WEIGHTS_INTERNAL_HPP
