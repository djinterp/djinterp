/*******************************************************************************
* djinterp [re_std]                                         stable_partition.hpp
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
*     1. Skip leading trues.
*     2. Split the range at its midpoint.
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
*   - constexpr in std from C++26 (P2562); re_std lifts to C++14.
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
* path:      /inc/re_std/cpp/algorithm/stable_partition.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: RECURSIVE BODY
    ------------------------
2.  STABLE_PARTITION
    ----------------
*/

#ifndef RE_STD_ALGORITHM_STABLE_PARTITION_HPP
#define RE_STD_ALGORITHM_STABLE_PARTITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./rotate.hpp"                     // rotate
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/distance.hpp"         // distance
#include "../iterator/advance.hpp"          // advance


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: RECURSIVE BODY
//==============================================================================

/**
 * @brief Does it with the one half and with the other, and turns what is
 *        between: those of the first half for which _pred is false, and those
 *        of the second for which it is true.
 *
 * @param[in] _first     the first element.
 * @param[in] _last      one past the last element.
 * @param[in] _length    how many there are, one at least.
 * @param[in] _pred      the predicate.
 * @param[in] _is_known  whether it is known to be false of the first one.
 * @return where those begin for which it is false.
 */
template<typename BidirIt,
         typename Distance,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
BidirIt
_stable_partition_halves_(
    BidirIt  _first,
    BidirIt  _last,
    Distance _length,
    Pred&    _pred,
    bool     _is_known
)
{
    if (_length == 1)
    {
        return ( ( (!_is_known) &&
                   _pred(*_first) )
                 ? _last
                 : _first );
    }

    const Distance half   = static_cast<Distance>(_length / 2);
    BidirIt        middle = _first;

    re_std::advance(middle, half);

    const BidirIt left  = _stable_partition_halves_(_first,
                                                    middle,
                                                    half,
                                                    _pred,
                                                    _is_known);
    const BidirIt right = _stable_partition_halves_(
        middle,
        _last,
        static_cast<Distance>(_length - half),
        _pred,
        false);

    return re_std::rotate(left, middle, right);
}


//==============================================================================
// 2.  STABLE_PARTITION
//==============================================================================

/**
 * @brief Puts the elements for which _pred is true before the others, both in
 *        the order that they had; _pred is called once for each.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return where those begin for which it is false.
 */
template<typename BidirIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
BidirIt
stable_partition(
    BidirIt _first,
    BidirIt _last,
    Pred    _pred
)
{
    typedef typename iterator_traits<BidirIt>::difference_type difference_type;

    // those that are at the front already stay there
    while ( (_first != _last) &&
            _pred(*_first) )
    {
        ++_first;
    }
    if (_first == _last)
    {
        return _first;
    }

    const difference_type length = re_std::distance(_first, _last);

    return _stable_partition_halves_(_first, _last, length, _pred, true);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_STABLE_PARTITION_HPP
