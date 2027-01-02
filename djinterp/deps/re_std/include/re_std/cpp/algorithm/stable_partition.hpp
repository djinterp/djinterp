/*******************************************************************************
* re_std [algorithm]                                        stable_partition.hpp
*
* stable_partition algorithm header:
*   Like partition, but preserves the relative order within each half:
* all elements satisfying _pred come first (in their original relative
* order), then all elements not satisfying _pred (also in their
* original relative order). Returns the iterator to the first
* false-element.
*
*   ALGORITHM:
*   Classical recursive divide-and-rotate, mirroring the in-place
* stable merge in stable_sort.hpp:
*     1. Skip leading trues; skip trailing falses (cheap base case).
*     2. Otherwise split the range at its midpoint.
*     3. Recursively stable_partition each half.
*     4. Rotate the inner segment [boundary_left, middle, boundary_right)
*        to bring the two trues blocks together.
*   Stack depth O(log N); each level does O(N) rotate work; total
*   O(N log N).
*
*   STABILITY:
*   The leaf case (range size 1) is trivially stable. The rotate of
* the inner [Lt | Lf | Rt | Rf] segment yields [Lt | Rt | Lf | Rf]:
* Lf and Rt are swapped block-wise, which is exactly the stability-
* preserving operation.
*
*   PORTABILITY:
*   - std::stable_partition is C++98 but typically uses get_temporary_buffer
*     for O(N) when allocation succeeds. re_std is allocator-free and
*     always runs the O(N log N) rotate-based path.
*   - constexpr in std from C++26; re_std does NOT add constexpr —
*     rotate's stack-recursion depth is data-dependent (matches std).
*   - Requires BidirectionalIterator.
*   - Recursive; stack depth O(log N).
*
* HOW TO USE
* ----------
*   Include this header for re_std::stable_partition, part of re_std's
* <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/stable_partition.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL
    --------
1.  STABLE_PARTITION
    ----------------
*/

#ifndef RE_STD_ALGORITHM_STABLE_PARTITION_HPP
#define RE_STD_ALGORITHM_STABLE_PARTITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./rotate.hpp"                     // rotate
#include "../iterator/iterator_traits.hpp"  // iterator_traits


namespace re_std
{


//==============================================================================
// 0.  INTERNAL
//==============================================================================

/**
 * @brief Partitions a range stably, recursively: each half, then a rotation
 *        joins them.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @param[in] _len    the range's length.
 * @pre    The range is not empty, and trimmed: it starts with an element _pred
 *         fails and ends with one it holds for; the public entry trims it.
 * @return the partition point.
 */
template<typename BidirIt,
         typename Pred,
         typename Distance>
BidirIt
_stable_partition_impl_(
    BidirIt  _first,
    BidirIt  _last,
    Pred     _pred,
    Distance _len
)
{
    // single element: it must be a false (the leading-trues trim
    // already stripped any leading trues); leave in place
    if (_len == 1)
    {
        return _first;
    }

    // split at the midpoint
    Distance half = _len / 2;
    BidirIt  mid  = _first;
    for (Distance i = 0; i < half; ++i)
    {
        ++mid;
    }

    // recurse on each half — but a half might be all-true or all-false
    // (no internal mixed elements); handle those without recursion
    BidirIt left_cut;
    {
        // left half: [_first, _mid)
        // skip leading trues
        BidirIt  lf = _first;
        Distance i  = 0;
        while ( (lf != mid) &&
                _pred(*lf) )
        {
            ++lf;
            ++i;
        }
        if (lf == mid)
        {
            // all true
            left_cut = mid;
        }
        else
        {
            // skip trailing falses in left half (walk back from _mid)
            BidirIt  ll     = mid;
            Distance ll_idx = half;
            while (true)
            {
                BidirIt prev = ll;
                --prev;
                if (_pred(*prev))
                {
                    break;
                }

                ll = prev;
                --ll_idx;
                if (ll == lf)
                {
                    break;
                }
            }
            if (ll == lf)
            {
                left_cut = lf;
            }
            else
            {
                left_cut = _stable_partition_impl_(lf, ll, _pred,
                                                   ll_idx - i);
            }
        }
    }

    BidirIt right_cut;
    {
        // right half: [_mid, _last), length _len - _half
        Distance right_len = _len - half;

        // skip leading trues
        BidirIt  rf = mid;
        Distance i  = 0;
        while ( (rf != _last) &&
                _pred(*rf) )
        {
            ++rf;
            ++i;
        }
        if (rf == _last)
        {
            right_cut = _last;
        }
        else
        {
            // skip trailing falses
            BidirIt  rl     = _last;
            Distance rl_idx = right_len;
            while (true)
            {
                BidirIt prev = rl;
                --prev;
                if (_pred(*prev))
                {
                    break;
                }

                rl = prev;
                --rl_idx;
                if (rl == rf)
                {
                    break;
                }
            }
            if (rl == rf)
            {
                right_cut = rf;
            }
            else
            {
                right_cut = _stable_partition_impl_(rf, rl, _pred,
                                                    rl_idx - i);
            }
        }
    }

    // rotate [_left_cut, _mid, _right_cut): brings the right-half
    // trues forward, the left-half falses backward. Returns the new
    // partition point.
    return re_std::rotate(left_cut,
                          mid,
                          right_cut);
}


//==============================================================================
// 1.  STABLE_PARTITION
//==============================================================================

/**
 * @brief Moves the elements for which _pred holds before the others, keeping
 *        each group's order, without a buffer.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return the first element for which it does not hold.
 */
template<typename BidirIt,
         typename Pred>
BidirIt
stable_partition(
    BidirIt _first,
    BidirIt _last,
    Pred    _pred
)
{
    typedef typename iterator_traits<BidirIt>::difference_type difference_type;

    // trim leading trues — these stay in place
    while ( (_first != _last) &&
            _pred(*_first) )
    {
        ++_first;
    }
    if (_first == _last)
    {
        return _first;
    }

    // trim trailing falses — these also stay in place
    while (true)
    {
        BidirIt prev = _last;
        --prev;
        if (_pred(*prev))
        {
            break;
        }

        _last = prev;
        if (_first == _last)
        {
            return _first;
        }
    }

    // measure the trimmed mid-segment
    difference_type len = 0;
    for (BidirIt it = _first; it != _last; ++it)
    {
        ++len;
    }

    return _stable_partition_impl_(_first,
                                   _last,
                                   _pred,
                                   len);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_STABLE_PARTITION_HPP
