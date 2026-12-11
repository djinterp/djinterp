/*******************************************************************************
* djinterp [utility]                                       merge_sort_common.hpp
*
* The primitives every merge sort is built from.
*   A merge sort is a driver wrapped around two operations: merge two adjacent
* ordered runs into one, and sweep a whole range doing that at a fixed run
* width.
*
*   Bottom-up, not recursive. Runs start at width 1 - every single element is
* trivially ordered - and each pass doubles the width until one run covers the
* range. Same comparisons as the recursive formulation, and it buys two things:
* no call stack, and a shape that partitions. Within a pass the run pairs are
* disjoint, so any subset may be merged in parallel with any other, which is why
* a concurrent driver hands each worker a slice of the same pass rather than a
* branch of a recursion tree. It is also the formulation sort_monoid.hpp
* describes: mconcat over a foldable of singleton runs is this loop, and
* sorted_run's combine is merge_runs.
*
*   Source and destination are separate, and the driver swaps them. A merge
* cannot write into what it reads, so each pass reads one buffer and writes the
* other. The two are independent template parameters because the driver
* alternates their roles, and on the first pass they are genuinely different
* types: the caller's iterator and the buffer's.
*
*   Stability is one comparison's direction. The merge takes from the right run
* only when the right element strictly precedes the left; on equivalence it
* takes from the left, which holds the earlier elements. Reversing that test
* still merges correctly and destroys stability.
*
*   Already-ordered run pairs are copied, not merged. If the right run's first
* element does not precede the left run's last, every left element belongs first
* and the span is a single copy. One comparison replaces a whole span of them,
* so a range arriving ordered costs O(n) comparisons instead of O(n log n).
*
* HOW TO USE
* ----------
*   A caller sorting a range includes merge_sort.hpp instead; this header is for
* the drivers. merge_sort_traits holds the family's properties, and the
* primitives (merge_runs, merge_pass) are in internal::.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/sort/merge_sort_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALGORITHM TRAITS
    ----------------
2.  PRIMITIVES
    ----------
*/

#ifndef DJINTERP_UTIL_SORT_MERGE_SORT_COMMON_HPP
#define DJINTERP_UTIL_SORT_MERGE_SORT_COMMON_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  ALGORITHM TRAITS
//==============================================================================

// merge_sort_traits
//   struct: compile-time properties of the merge sort family, so a caller
// choosing between algorithms can branch on the property rather than the name.
// The C module publishes the same three as D_MERGE_SORT_IS_STABLE,
// _IS_IN_PLACE and _IS_ADAPTIVE.
//   - is_stable:   yes  (the merge takes from the right only on a strict
//                        precedence, so equal elements keep their order)
//   - is_in_place: no   (one element of scratch per element of the range)
//   - is_adaptive: yes  (in comparisons only: an ordered run pair is detected
//                        in one comparison and copied rather than merged)
struct merge_sort_traits
{
    static const bool is_stable   = true;
    static const bool is_in_place = false;
    static const bool is_adaptive = true;
};


//==============================================================================
// 2.  PRIMITIVES
//==============================================================================

NS_INTERNAL

    /**
     * @brief Merges the ordered runs [_begin, _mid) and [_mid, _end) of _src
     *        into [_begin, _end) of _dst.
     *
     * @note Taking from the right run only on a STRICT precedence is the whole
     *       of this family's stability: on equivalence the left element goes
     *       first, and the left run holds the earlier elements.
     *
     * @note Nothing is compared when a run is empty, and nothing is compared at
     *       all when the pair is already in order - one test settles that and
     *       the span becomes a straight copy.
     *
     * @note _src and _dst must not overlap over [_begin, _end).
     *
     * @tparam    SrcIterator  a random-access iterator over the source.
     * @tparam    DstIterator  a random-access iterator over the destination.
     * @tparam    Difference   the iterator's difference type.
     * @tparam    Comparator   a strict weak order on the elements.
     * @param[in] _src         the elements read.
     * @param[in] _dst         where the merge writes; must not overlap `_src`
     *                         over the span.
     * @param[in] _begin       the run's first index.
     * @param[in] _mid         where the right run begins.
     * @param[in] _end         one past the run's last index.
     * @param[in] _comparator  the comparison, a strict weak order.
     */
    template<typename SrcIterator,
             typename DstIterator,
             typename Difference,
             typename Comparator>
    void
    merge_runs(
        SrcIterator _src,
        DstIterator _dst,
        Difference  _begin,
        Difference  _mid,
        Difference  _end,
        Comparator  _comparator
    )
    {
        Difference left;
        Difference right;
        Difference out;

        // an empty span has nothing to merge
        if (_end <= _begin)
        {
            return;
        }

        // one run only, or a pair already in order: the span is a copy.  The
        // second test asks whether the right run's first element precedes the
        // left run's last; when it does not, every left element belongs first
        if ( (_mid <= _begin) ||
             (_mid >= _end)   ||
             (!_comparator(_src[_mid],
                           _src[_mid - 1])) )
        {
            for (out = _begin; out < _end; ++out)
            {
                _dst[out] = _src[out];
            }

            return;
        }

        left  = _begin;
        right = _mid;

        // interleave while both runs have elements left
        for (out = _begin; out < _end; ++out)
        {
            // the left run is spent, or the right element strictly precedes
            // - the strictness is what keeps equivalents in input order
            if ( (left >= _mid) ||
                 ( (right < _end) &&
                   (_comparator(_src[right],
                                _src[left])) ) )
            {
                _dst[out] = _src[right];

                ++right;
            }
            else
            {
                _dst[out] = _src[left];

                ++left;
            }
        }

        return;
    }

    /**
     * @brief Merges every adjacent pair of _width-element runs from _src into
     *        _dst, covering all _count elements.
     *
     * @note A range whose length is not a multiple of twice the width ends in a
     *       short run, or in a lone run with no partner. Both fall out of
     *       clamping the two bounds to the count: a lone run has an empty right
     *       side, which merge_runs copies through untouched.
     *
     * @note The run pairs are DISJOINT, which is the property a concurrent
     *       driver exploits: no two iterations below touch the same element.
     *
     * @tparam    SrcIterator  a random-access iterator over the source.
     * @tparam    DstIterator  a random-access iterator over the destination.
     * @tparam    Difference   the iterator's difference type.
     * @tparam    Comparator   a strict weak order on the elements.
     * @param[in] _src         the runs read.
     * @param[in] _dst         where the merged runs go; must not overlap
     *                         `_src`.
     * @param[in] _count       how many elements.
     * @param[in] _width       each run's length.
     * @param[in] _comparator  the comparison, a strict weak order.
     */
    template<typename SrcIterator,
             typename DstIterator,
             typename Difference,
             typename Comparator>
    void
    merge_pass(
        SrcIterator _src,
        DstIterator _dst,
        Difference  _count,
        Difference  _width,
        Comparator  _comparator
    )
    {
        Difference begin;
        Difference mid;
        Difference end;

        // a zero width would not advance, and an empty range has no runs
        if ( (_width < 1) ||
             (_count < 1) )
        {
            return;
        }

        // each iteration is independent of every other one
        for (begin = 0; begin < _count; begin += (2 * _width))
        {
            mid = begin + _width;
            end = begin + (2 * _width);

            // a short or absent partner run clamps to the end of the range
            if (mid > _count)
            {
                mid = _count;
            }

            if (end > _count)
            {
                end = _count;
            }

            merge_runs(_src,
                       _dst,
                       begin,
                       mid,
                       end,
                       _comparator);
        }

        return;
    }

NS_END  // internal

NS_END  // djinterp

#endif  // DJINTERP_UTIL_SORT_MERGE_SORT_COMMON_HPP
