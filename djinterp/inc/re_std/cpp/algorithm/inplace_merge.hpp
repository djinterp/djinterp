/*******************************************************************************
* djinterp [re_std]                                            inplace_merge.hpp
*
* inplace_merge algorithm header:
*   Merges two consecutive sorted subranges [_first, _middle) and
* [_middle, _last) into a single sorted range [_first, _last), in
* place. Stable: equivalent elements from the left subrange precede
* equivalent elements from the right subrange.
*
*   ALGORITHM:
*   No-buffer divide-and-rotate (Knuth, TAOCP 5.2.4). Recursive; stack
* depth O(log N). The merge step:
*     1. If either half is empty, done. Single 1+1 case is one swap.
*     2. Otherwise split the LARGER half at its midpoint, binary-search
*        the mirror position in the other half (lower_bound or
*        upper_bound depending on which half was split — to preserve
*        stability), rotate the inner segment, recurse on the two
*        resulting halves.
*   The asymmetric binary-search choice (lower_bound when probing the
* right with a left-side element; upper_bound when probing the left
* with a right-side element) is what keeps the merge stable.
*
*   COMPLEXITY:
*   O((N1 + N2) * log(min(N1, N2))) — allocator-free. std's typical
* implementation uses get_temporary_buffer for O(N1 + N2) when
* allocation succeeds; re_std accepts the asymptotic loss for the
* allocator-free guarantee.
*
*   PORTABILITY:
*   - std::inplace_merge is C++98.
*   - constexpr in std from C++26 (P2562); re_std lifts to C++14.
*   - Requires BidirectionalIterator.
*   - Two overloads: default operator< and custom comparator.
*   - stable_sort merges by this one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::inplace_merge, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/inplace_merge.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: RECURSIVE BODY
    ------------------------
2.  INPLACE_MERGE (COMPARATOR FORM)
    -------------------------------
3.  INPLACE_MERGE (DEFAULT FORM)
    ----------------------------
*/

#ifndef RE_STD_ALGORITHM_INPLACE_MERGE_HPP
#define RE_STD_ALGORITHM_INPLACE_MERGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "./lower_bound.hpp"                // lower_bound
#include "./upper_bound.hpp"                // upper_bound
#include "./rotate.hpp"                     // rotate
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/distance.hpp"         // distance
#include "../iterator/advance.hpp"          // advance
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: RECURSIVE BODY
//==============================================================================

/**
 * @brief Merges the two parts by cutting the longer one in half and the other
 *        where the half would go, and turning what is between; stable.
 *
 * @param[in] _first   the first part's first element.
 * @param[in] _middle  the second part's first element.
 * @param[in] _last    one past the last element.
 * @param[in] _len1    how long the first part is.
 * @param[in] _len2    how long the second is.
 * @param[in] _comp    whether one comes before another.
 */
template<typename BidirIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_inplace_merge_recurse_(
    BidirIt  _first,
    BidirIt  _middle,
    BidirIt  _last,
    Distance _len1,
    Distance _len2,
    Compare& _comp
)
{
    while ( (_len1 != 0) &&
            (_len2 != 0) )
    {
        if ( (_len1 == 1) &&
             (_len2 == 1) )
        {
            if (_comp(*_middle, *_first))
            {
                re_std::iter_swap(_first, _middle);
            }

            return;
        }

        BidirIt  cut1  = _first;
        BidirIt  cut2  = _middle;
        Distance len11 = 0;
        Distance len22 = 0;
        if (_len1 > _len2)
        {
            len11 = static_cast<Distance>(_len1 / 2);
            re_std::advance(cut1, len11);
            cut2  = re_std::lower_bound(_middle, _last, *cut1, _comp);
            len22 = re_std::distance(_middle, cut2);
        }
        else
        {
            len22 = static_cast<Distance>(_len2 / 2);
            re_std::advance(cut2, len22);
            cut1  = re_std::upper_bound(_first, _middle, *cut2, _comp);
            len11 = re_std::distance(_first, cut1);
        }

        const BidirIt cut = re_std::rotate(cut1, _middle, cut2);
        _inplace_merge_recurse_(_first, cut1, cut, len11, len22, _comp);
        _first  = cut;
        _middle = cut2;
        _len1   = static_cast<Distance>(_len1 - len11);
        _len2   = static_cast<Distance>(_len2 - len22);
    }

    return;
}


//==============================================================================
// 2.  INPLACE_MERGE (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Merges two parts that follow one another, each sorted by _comp, stably
 *        and without memory.
 *
 * @param[in] _first   the first element.
 * @param[in] _middle  the second part's first element.
 * @param[in] _last    one past the last element.
 * @param[in] _comp    whether one comes before another.
 */
template<typename BidirIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
inplace_merge(
    BidirIt _first,
    BidirIt _middle,
    BidirIt _last,
    Compare _comp
)
{
    typedef typename iterator_traits<BidirIt>::difference_type difference_type;

    const difference_type len1 = re_std::distance(_first, _middle);
    const difference_type len2 = re_std::distance(_middle, _last);
    _inplace_merge_recurse_(_first, _middle, _last, len1, len2, _comp);

    return;
}


//==============================================================================
// 3.  INPLACE_MERGE (DEFAULT FORM)
//==============================================================================

/**
 * @brief Merges two parts that follow one another, each sorted by operator<,
 *        stably and without memory.
 *
 * @param[in] _first   the first element.
 * @param[in] _middle  the second part's first element.
 * @param[in] _last    one past the last element.
 */
template<typename BidirIt>
RE_STD_CONSTEXPR_CPP14
void
inplace_merge(
    BidirIt _first,
    BidirIt _middle,
    BidirIt _last
)
{
    typedef typename iterator_traits<BidirIt>::value_type value_type;

    re_std::inplace_merge(_first,
                          _middle,
                          _last,
                          re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_INPLACE_MERGE_HPP
