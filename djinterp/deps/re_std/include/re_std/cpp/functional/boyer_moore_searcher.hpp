/*******************************************************************************
* re_std [functional]                                   boyer_moore_searcher.hpp
*
* boyer_moore_searcher class header:
*   full Boyer-Moore: bad-character rule AND good-suffix rule.
*
*   THE GOOD-SUFFIX RULE IS WHAT BUYS THE WORST-CASE BOUND.
*   Horspool shifts only on the mismatched character and degrades to O(n*m) on
* adversarial input.  Adding the good-suffix rule - which shifts based on what
* ALREADY MATCHED before the mismatch - is what keeps the search sublinear in
* the bad cases.  The cost is a second preprocessing pass and a table the size
* of the pattern.
*
*   THE TABLE CONSTRUCTION IS THE SUBTLE PART, and it is subtle in a specific
* way worth spelling out.  It runs in two phases over an intermediate `suffix`
* array where suffix[i] is the length of the longest suffix of pat[0..i] that
* is also a suffix of the whole pattern:
*
*     phase 1  handles the case where a matched suffix reappears elsewhere in
*              the pattern - shift to that reappearance.
*     phase 2  handles the case where it does not, but a PREFIX of the pattern
*              matches a suffix of what matched - shift to align that prefix.
*
*   WHAT IS ACTUALLY LOAD-BEARING HERE was settled by mutation testing, not by
* reading, because an earlier draft of this comment asserted the opposite and
* was wrong.  Three targeted mutations, each run against the 12000-case fuzz:
*
*     drop phase 1 entirely           -> FAILS (4 cases).  Phase 1 is the
*                                        essential half; without it the table
*                                        over-shifts and silently SKIPS
*                                        matches, returning a well-formed
*                                        "not found".
*     swap the two phases             -> passes.  They are order-independent,
*                                        because phase 2 only writes entries
*                                        still holding the default.
*     drop phase 2's default guard    -> passes.  Redundant in this order,
*                                        since phase 1 runs after it and
*                                        writes unconditionally.  Kept anyway:
*                                        it is what makes the two phases
*                                        order-independent, and removing it
*                                        turns a safe reordering into a bug.
*
*   A fourth mutation - taking the SMALLER of the two shift rules instead of
* the larger - also passes, which is the expected result and confirms that
* each rule is independently safe: the smaller shift only costs speed, never
* correctness.
*
*   The silent-skip failure mode is why this module is fuzzed against a naive
* search rather than spot-checked.  A wrong table does not crash or hang.
*
*   This is the Charras-Lecroq formulation, chosen over the textbook
* double-loop because it is O(m) rather than O(m^2) in the preprocessing.
*
*   STD IS C++17; re_std IS C++11 (floor is re_std::hash - see
* searcher_detail.hpp).
*
* HOW TO USE
* ----------
*   Include this header for re_std::boyer_moore_searcher, part of re_std's
* <functional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/functional/boyer_moore_searcher.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_BOYER_MOORE_SEARCHER_HPP
#define RE_STD_FUNCTIONAL_BOYER_MOORE_SEARCHER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // type_traits
#include "../utility/pair.hpp"              // pair, operator
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./hash.hpp"                       // hash
#include "./equal_to.hpp"                   // equal_to
#include "./searcher_detail.hpp"            // bad_char_table, searcher_buffer


namespace re_std
{

// boyer_moore_searcher
//   class: binds a pattern and searches using both Boyer-Moore rules.
template<typename RandomIt,
         typename Hash = hash< typename iterator_traits<RandomIt>::value_type>,
         typename Pred = equal_to<> >
class boyer_moore_searcher
{
    // value_type
    //   type: the type of an element of the pattern.
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    // table_type
    //   type: the bad-character table over the pattern's elements.
    typedef internal::bad_char_table<value_type, Hash, Pred> table_type;

    RandomIt                             m_first;
    RandomIt                             m_last;
    Pred                                 m_pred;
    ptrdiff_t                            m_size;
    table_type                           m_bad;
    internal::searcher_buffer<ptrdiff_t> m_good;

    /**
     * @brief Fills the good-suffix table: the shift to make on a mismatch after
     *        the pattern's last m - 1 - j characters matched.
     */
    void m_build_good_suffix()
    {
        const ptrdiff_t m = m_size;
        if (m == 0)
        {
            return;
        }

        internal::searcher_buffer<ptrdiff_t> suffix(static_cast<size_t>(m),
                                                    0);

        // ---- intermediate: longest suffix of pat[0..i] that is also a
        //      suffix of the whole pattern
        suffix[static_cast<size_t>(m - 1)] = m;
        ptrdiff_t g = m - 1;
        ptrdiff_t f = m - 1;
        for (ptrdiff_t i = m - 2; i >= 0; --i)
        {
            if (i > g
                && suffix[static_cast<size_t>(i + m - 1 - f)] < i - g)
            {
                suffix[static_cast<size_t>(i)] =
                    suffix[static_cast<size_t>(i + m - 1 - f)];
            }
            else
            {
                if (i < g)
                {
                    g = i;
                }

                f = i;
                while (g >= 0
                       && m_pred(m_first[g], m_first[g + m - 1 - f]))
                {
                    --g;
                }
                suffix[static_cast<size_t>(i)] = f - g;
            }
        }

        for (ptrdiff_t i = 0; i < m; ++i)
        {
            m_good[static_cast<size_t>(i)] = m;
        }

        // ---- phase 2 first in index order, but it only writes entries still
        //      holding the default, so phase 1 below can overwrite freely
        ptrdiff_t j = 0;
        for (ptrdiff_t i = m - 1; i >= 0; --i)
        {
            if (suffix[static_cast<size_t>(i)] == i + 1)
            {
                for (; j < m - 1 - i; ++j)
                {
                    if (m_good[static_cast<size_t>(j)] == m)
                    {
                        m_good[static_cast<size_t>(j)] = m - 1 - i;
                    }
                }
            }
        }

        // ---- phase 1: a reappearance of the matched suffix elsewhere in the
        //      pattern gives a smaller, always-safe shift, so it wins
        for (ptrdiff_t i = 0; i <= m - 2; ++i)
        {
            m_good[static_cast<size_t>(
                m - 1 - suffix[static_cast<size_t>(i)])] = m - 1 - i;
        }

        return;
    }

public:
    /**
     * @brief Prepares a Boyer-Moore search for the pattern: its bad-character
     *        and good-suffix tables.
     *
     * @note    The pattern is not copied: it must outlive the searcher.
     *
     * @param[in] _pat_first  the pattern's first element.
     * @param[in] _pat_last   one past its last.
     * @param[in] _h          the hash for the elements.
     * @param[in] _p          the equality predicate.
     */
    boyer_moore_searcher(
        RandomIt _pat_first,
        RandomIt _pat_last,
        Hash     _h = Hash(),
        Pred     _p = Pred()
    )
        : m_first(_pat_first),
          m_last(_pat_last),
          m_pred(_p),
          m_size(_pat_last - _pat_first),
          m_bad(static_cast<size_t>(_pat_last - _pat_first), _h, _p),
          m_good(static_cast<size_t>(_pat_last - _pat_first), 0)
    {
        for (ptrdiff_t i = 0; i < m_size; ++i)
        {
            m_bad.set(m_first[i],
                      i);
        }
        m_build_good_suffix();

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

            //   take the LARGER of the two rules' shifts. Both are safe on
            // their own; the larger simply skips more.
            const ptrdiff_t bad_shift =
                j - m_bad.get(_first[pos + j]);
            const ptrdiff_t good_shift = m_good[static_cast<size_t>(j)];
            ptrdiff_t shift = bad_shift > good_shift ? bad_shift : good_shift;
            if (shift < 1)
            {
                shift = 1;
            }

            pos += shift;
        }

        return pair<RandomIt2, RandomIt2>(_last,
                                          _last);
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_BOYER_MOORE_SEARCHER_HPP
