/*******************************************************************************
* djinterp [re_std]                                              shift_right.hpp
*
* shift_right algorithm header:
*   Shifts the elements of [_first, _last) rightward by _n positions.
* The last _n positions are overwritten; the result is the original
* prefix [_first, _last - _n) packed at the end. Returns the iterator
* to the new beginning of the valid range — i.e. _first + _n, or _last
* if _n >= the range length.
*
*   ALGORITHM:
*   With bidirectional iterators the last element that stays goes first. With
* forward iterators the first _n places keep what is about to be written over,
* and change it for the next _n elements until the range ends.
*
*   PORTABILITY:
*   - std::shift_right is C++20; re_std's takes forward iterators at every
*     level, as std's does.
*   - C++11+ uses move assignment; C++98 uses copy
*     (gated on RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - constexpr in std from C++20; re_std lifts to C++14.
*   - Non-positive _n is a no-op that returns _first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::shift_right, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/shift_right.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL
    --------
2.  SHIFT_RIGHT
    -----------
*/

#ifndef RE_STD_ALGORITHM_SHIFT_RIGHT_HPP
#define RE_STD_ALGORITHM_SHIFT_RIGHT_HPP 1

// re_std
#include "../../config.hpp"                            // RE_STD_* configuration
#include "../iterator/bidirectional_iterator_tag.hpp"  // the tag
#include "../iterator/forward_iterator_tag.hpp"        // the tag
#include "../iterator/iterator_traits.hpp"             // iterator_traits
#include "../utility/moved.hpp"                        // moved
#include "./iter_swap.hpp"                             // iter_swap


namespace re_std
{


//==============================================================================
// 1.  INTERNAL
//==============================================================================

namespace internal
{

    /**
     * @brief shift_right of a range that can only be gone through forward.
     *
     * @param[in] _first  the first element.
     * @param[in] _found  where it is to go; an element.
     * @param[in] _last   one past the last element.
     */
    template<typename ForwardIt>
    RE_STD_CONSTEXPR_CPP14
    void
    shift_right_by(
        ForwardIt _first,
        ForwardIt _found,
        ForwardIt _last,
        forward_iterator_tag
    )
    {
        // head is where the next element goes, once the places before _found
        // are full; tail is as far from it as _found from _first
        ForwardIt head = _first;
        ForwardIt tail = _found;

        while (head != _found)
        {
            if (tail == _last)
            {
                // no more elements stay than there are places before _found
                for (; _first != head; ++_first, (void)++_found)
                {
                    *_found = re_std::internal::moved(*_first);
                }

                return;
            }
            ++head;
            ++tail;
        }

        while (true)
        {
            for (ForwardIt kept = _first; kept != _found; ++kept)
            {
                if (tail == _last)
                {
                    // the rest of what is kept goes before what was exchanged
                    // already
                    for (ForwardIt i = kept; i != _found; ++i, (void)++head)
                    {
                        *head = re_std::internal::moved(*i);
                    }
                    for (ForwardIt i = _first; i != kept; ++i, (void)++head)
                    {
                        *head = re_std::internal::moved(*i);
                    }

                    return;
                }
                re_std::iter_swap(kept, head);
                ++head;
                ++tail;
            }
        }
    }

    /**
     * @brief shift_right of a range that can be gone through from its end.
     *
     * @param[in] _first  the first element.
     * @param[in] _found  where it is to go; an element.
     * @param[in] _last   one past the last element.
     */
    template<typename BidirIt>
    RE_STD_CONSTEXPR_CPP14
    void
    shift_right_by(
        BidirIt _first,
        BidirIt _found,
        BidirIt _last,
        bidirectional_iterator_tag
    )
    {
        // one past the last element that stays
        BidirIt from = _last;
        for (BidirIt i = _first; i != _found; ++i)
        {
            --from;
        }

        while (from != _first)
        {
            --from;
            --_last;
            *_last = re_std::internal::moved(*from);
        }

        return;
    }

}  // internal


//==============================================================================
// 2.  SHIFT_RIGHT
//==============================================================================

/**
 * @brief Moves the elements _n places toward the back (C++20).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _n      the distance.
 * @return the new first element; _first for _n of 0 or less, _last for _n at
 *         least the length.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
shift_right(
    ForwardIt                                            _first,
    ForwardIt                                            _last,
    typename iterator_traits<ForwardIt>::difference_type _n
)
{
    ForwardIt found = _first;
    for (; (_n > 0) && (found != _last); --_n)
    {
        ++found;
    }

    if ( (found != _first) &&
         (found != _last) )
    {
        internal::shift_right_by(
            _first,
            found,
            _last,
            typename iterator_traits<ForwardIt>::iterator_category());
    }

    return found;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SHIFT_RIGHT_HPP
