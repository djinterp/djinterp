/*******************************************************************************
* re_std [functional]                                       default_searcher.hpp
*
* default_searcher class header:
*   default_searcher - the naive substring search, packaged as a searcher
* object for use with re_std::search(first, last, searcher).
*
*   STD IS C++17; re_std IS C++98 - a 19-year back-port.
*   Nothing here needs a language feature past C++98: the class stores two
* iterators and a predicate, and operator() is a pair of nested loops
* returning re_std::pair.  std introduced it in C++17 only because the
* SEARCHER PROTOCOL is a C++17 idea, not because the algorithm needed
* anything.
*
*   WHY IT EXISTS AT ALL, given search() already does this.
*   The point of a searcher is that the pattern is bound ONCE and the object
* reused across many haystacks.  For default_searcher there is no
* precomputation to amortise, so it is the baseline: it makes the searcher
* protocol usable without forcing a Boyer-Moore table on a caller whose
* pattern is three characters long, where building the table costs more than
* the search saves.
*
*   COMPLEXITY: O(n*m) worst case, and that is by design - the constant factor
* is tiny and no memory is allocated.
*
* HOW TO USE
* ----------
*   Include this header for re_std::default_searcher, part of re_std's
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
* path:      /include/re_std/cpp/functional/default_searcher.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_DEFAULT_SEARCHER_HPP
#define RE_STD_FUNCTIONAL_DEFAULT_SEARCHER_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "../utility/pair.hpp"             // pair, operator
#include "./equal_to.hpp"                  // equal_to


namespace re_std
{

// default_searcher
//   class: binds a pattern and searches for it naively.
template<typename ForwardIt,
         typename BinaryPred = equal_to<> >
class default_searcher
{
    ForwardIt  m_first;
    ForwardIt  m_last;
    BinaryPred m_pred;

public:
    /**
     * @brief Prepares a plain search for the pattern, compared by _pred.
     *
     * @note    The pattern is not copied: it must outlive the searcher.
     *
     * @param[in] _pat_first  the pattern's first element.
     * @param[in] _pat_last   one past its last.
     * @param[in] _pred       the equality predicate.
     */
    RE_STD_CONSTEXPR
    default_searcher(
        ForwardIt  _pat_first,
        ForwardIt  _pat_last,
        BinaryPred _pred = BinaryPred()
    )
        : m_first(_pat_first),
          m_last(_pat_last),
          m_pred(_pred)
    {}

    /**
     * @brief Finds the first match of the pattern in [_first, _last), position
     *        by position.
     *
     * @param[in] _first  the haystack's first element.
     * @param[in] _last   one past its last.
     * @return pair(start, end) of the match; pair(_last, _last) when there is
     *         none, and pair(_first, _first) for an empty pattern, as std says
     *         and callers rely on.
     */
    template<typename ForwardIt2>
    RE_STD_CONSTEXPR_CPP14
    pair<ForwardIt2, ForwardIt2> operator()(
        ForwardIt2 _first,
        ForwardIt2 _last
    ) const
    {
        for (;; ++_first)
        {
            ForwardIt2 hay = _first;
            ForwardIt  pat = m_first;
            for (;; ++hay, ++pat)
            {
                if (pat == m_last)
                {
                    return pair<ForwardIt2, ForwardIt2>(_first,
                                                        hay);
                }

                if (hay == _last)
                {
                    return pair<ForwardIt2, ForwardIt2>(_last,
                                                        _last);
                }

                if (!m_pred(*hay, *pat))
                {
                    break;
                }
            }
        }
    }
};

}

#endif  // floor, for now


#endif  // RE_STD_FUNCTIONAL_DEFAULT_SEARCHER_HPP
