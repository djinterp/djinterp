/*******************************************************************************
* re_std [functional]                          boyer_moore_horspool_searcher.hpp
*
* boyer_moore_horspool_searcher class header:
*   Boyer-Moore-Horspool: Boyer-Moore with the bad-character rule only.
*
*   THE TRADE AGAINST FULL BOYER-MOORE.
*   Horspool drops the good-suffix table entirely.  That costs worst-case
* guarantees - it degrades to O(n*m) on adversarial input where full
* Boyer-Moore stays O(n) - but it halves the preprocessing and, on ordinary
* text, is usually FASTER because the good-suffix rule rarely fires and the
* smaller table has better cache behaviour.  std ships both for exactly this
* reason; neither dominates.
*
*   THE SHIFT RULE.
*   Align the pattern at the window, compare from the RIGHT.  On a mismatch,
* look up the haystack character at the window's LAST position - not at the
* mismatch position, which is what plain Boyer-Moore uses - and shift so that
* character lines up with its last occurrence in the pattern.  Using the last
* window position is what makes Horspool's table independent of where the
* mismatch happened.
*
*   STD IS C++17; re_std IS C++11.  The floor is re_std::hash, needed by the
* general bad-character table; see searcher_detail.hpp.
*
* HOW TO USE
* ----------
*   Include this header for re_std::boyer_moore_horspool_searcher, part of
* re_std's <functional>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/functional/boyer_moore_horspool_searcher.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_BOYER_MOORE_HORSPOOL_SEARCHER_HPP
#define RE_STD_FUNCTIONAL_BOYER_MOORE_HORSPOOL_SEARCHER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // type_traits
#include "../utility/pair.hpp"              // pair, operator
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./hash.hpp"                       // hash
#include "./equal_to.hpp"                   // equal_to
#include "./searcher_detail.hpp"            // bad_char_table


namespace re_std
{

// boyer_moore_horspool_searcher
//   class: binds a pattern and searches using the bad-character rule.
template<typename RandomIt,
         typename Hash = hash< typename iterator_traits<RandomIt>::value_type>,
         typename Pred = equal_to<> >
class boyer_moore_horspool_searcher
{
    // value_type
    //   type: the type of an element of the pattern.
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    // table_type
    //   type: the bad-character table over the pattern's elements.
    typedef internal::bad_char_table<value_type, Hash, Pred> table_type;

    RandomIt   m_first;
    RandomIt   m_last;
    Pred       m_pred;
    ptrdiff_t  m_size;
    table_type m_bad;

public:
    /**
     * @brief Prepares a Boyer-Moore-Horspool search for the pattern: its
     *        bad-character table, every position but the last, whose entry
     *        would shift by zero.
     *
     * @note    The pattern is not copied: it must outlive the searcher.
     *
     * @param[in] _pat_first  the pattern's first element.
     * @param[in] _pat_last   one past its last.
     * @param[in] _h          the hash for the elements.
     * @param[in] _p          the equality predicate.
     */
    boyer_moore_horspool_searcher(
        RandomIt _pat_first,
        RandomIt _pat_last,
        Hash     _h = Hash(),
        Pred     _p = Pred()
    )
        : m_first(_pat_first),
          m_last(_pat_last),
          m_pred(_p),
          m_size(_pat_last - _pat_first),
          m_bad(static_cast<size_t>(_pat_last - _pat_first), _h, _p)
    {
        //   every position EXCEPT the last: the last character's own entry
        // would make the shift zero and the search would not advance.
        for (ptrdiff_t i = 0; i + 1 < m_size; ++i)
        {
            m_bad.set(m_first[i],
                      i);
        }

        return;
    }

    /**
     * @brief Finds the first match of the pattern in [_first, _last).
     *
     * @param[in] _first  the haystack's first element.
     * @param[in] _last   one past its last.
     * @return pair(start, end) of the match; pair(_last, _last) when there is
     *         none, pair(_first, _first) for an empty pattern.
     */
    template<typename RandomIt2>
    pair<RandomIt2, RandomIt2> operator()(
        RandomIt2 _first,
        RandomIt2 _last
    ) const
    {
        const ptrdiff_t n = _last - _first;
        const ptrdiff_t m = m_size;

        if (m == 0)
        {
            return pair<RandomIt2, RandomIt2>(_first,
                                              _first);
        }

        if (n < m)
        {
            return pair<RandomIt2, RandomIt2>(_last,
                                              _last);
        }

        ptrdiff_t pos = 0;
        while (pos <= n - m)
        {
            ptrdiff_t j = m - 1;
            while (j >= 0 && m_pred(_first[pos + j], m_first[j]))
            {
                --j;
            }
            if (j < 0)
            {
                return pair<RandomIt2, RandomIt2>(_first + pos,
                                                    _first + pos + m);
            }

            //   shift on the LAST window character, not the mismatch.
            const ptrdiff_t occ   = m_bad.get(_first[pos + m - 1]);
            const ptrdiff_t shift = m - 1 - occ;
            pos += (shift > 0 ? shift : 1);
        }

        return pair<RandomIt2, RandomIt2>(_last,
                                          _last);
    }
};

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_BOYER_MOORE_HORSPOOL_SEARCHER_HPP
