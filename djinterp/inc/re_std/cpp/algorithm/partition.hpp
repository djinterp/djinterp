/*******************************************************************************
* djinterp [re_std]                                                partition.hpp
*
* partition algorithm header:
*   Rearranges the elements of [_first, _last) so that every element
* for which _pred returns true precedes every element for which it
* returns false. Returns the iterator to the first false-element (the
* partition point). Order within each half is not preserved (see
* stable_partition for that contract).
*
*   ALGORITHM:
*   With bidirectional iterators a front cursor looks for falses and a back
* cursor for trues; the pair is exchanged when both are found, which takes half
* as many swaps as there are elements at most. With forward iterators each true
* that comes after a false changes places with the first of them. Either way
* _pred is asked once of each element.
*
*   PORTABILITY:
*   - std::partition is C++98, for bidirectional iterators; it takes forward
*     ones from C++11 on, and re_std's at every level.
*   - constexpr in std from C++26; re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partition, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/partition.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL
    --------
2.  PARTITION
    ---------
*/

#ifndef RE_STD_ALGORITHM_PARTITION_HPP
#define RE_STD_ALGORITHM_PARTITION_HPP 1

// re_std
#include "../../config.hpp"                            // RE_STD_* configuration
#include "../iterator/bidirectional_iterator_tag.hpp"  // the tag
#include "../iterator/forward_iterator_tag.hpp"        // the tag
#include "../iterator/iterator_traits.hpp"             // iterator_traits
#include "./iter_swap.hpp"                             // iter_swap


namespace re_std
{


//==============================================================================
// 1.  INTERNAL
//==============================================================================

namespace internal
{

    /**
     * @brief partition of a range that can only be gone through forward.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   one past the last element.
     * @param[in] _pred   the predicate.
     * @return the first element for which it does not hold; _last when it holds
     *         for all.
     */
    template<typename ForwardIt,
             typename Pred>
    RE_STD_CONSTEXPR_CPP14
    ForwardIt
    partition_by(
        ForwardIt _first,
        ForwardIt _last,
        Pred&     _pred,
        forward_iterator_tag
    )
    {
        while ( (_first != _last) &&
                (_pred(*_first)) )
        {
            ++_first;
        }
        if (_first == _last)
        {
            return _first;
        }

        // _first is the first false-element from here on
        ForwardIt found = _first;
        for (++found; found != _last; ++found)
        {
            if (_pred(*found))
            {
                re_std::iter_swap(_first, found);
                ++_first;
            }
        }

        return _first;
    }

    /**
     * @brief partition of a range that can be gone through from both ends.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   one past the last element.
     * @param[in] _pred   the predicate.
     * @return the first element for which it does not hold; _last when it holds
     *         for all.
     */
    template<typename BidirIt,
             typename Pred>
    RE_STD_CONSTEXPR_CPP14
    BidirIt
    partition_by(
        BidirIt _first,
        BidirIt _last,
        Pred&   _pred,
        bidirectional_iterator_tag
    )
    {
        while (true)
        {
            // advance _first to the first false-element
            while ( (_first != _last) &&
                    (_pred(*_first)) )
            {
                ++_first;
            }
            if (_first == _last)
            {
                return _first;
            }

            // retreat _last to the last true-element (one past it stays as
            // _last for the swap target)
            do
            {
                --_last;
                if (_first == _last)
                {
                    return _first;
                }
            }
            while (!_pred(*_last));

            re_std::iter_swap(_first, _last);
            ++_first;
        }
    }

}  // internal


//==============================================================================
// 2.  PARTITION
//==============================================================================

/**
 * @brief Moves the elements for which _pred holds before the others; unstable.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return the first element for which it does not hold; _last when it holds for
 *         all.
 */
template<typename ForwardIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
partition(
    ForwardIt _first,
    ForwardIt _last,
    Pred      _pred
)
{
    return internal::partition_by(
        _first,
        _last,
        _pred,
        typename iterator_traits<ForwardIt>::iterator_category());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTITION_HPP
