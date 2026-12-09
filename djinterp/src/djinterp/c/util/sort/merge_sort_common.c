/*******************************************************************************
* djinterp [c][utility]                                      merge_sort_common.c
*
* TBA
*
*
* path:      /src/djinterp/c/util/sort/merge_sort_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.09.20
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/merge_sort_common.h"  // corresponding header

// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // dj_sort_comparator


/**
 * @brief Copies `_count` elements from `_src` at `_from` to `_dst` at `_to`.
 *
 * @param[out] _dst        the destination range.
 * @param[in]  _to         the first index written in `_dst`.
 * @param[in]  _src        the source range.
 * @param[in]  _from       the first index read in `_src`.
 * @param[in]  _count      how many elements.
 * @param[in]  _elem_size  element width in bytes.
 *
 * The merge's one way of moving elements: one at a time while two runs
 * interleave, and a whole run at once when the rest is already in order.
 */
static
void
d_internal_merge_copy(
    void*       _dst,
    size_t      _to,
    const void* _src,
    size_t      _from,
    size_t      _count,
    size_t      _elem_size
)
{
    memcpy(d_sort_at(_dst,
                     _to,
                     _elem_size),
           d_sort_at_const(_src,
                           _from,
                           _elem_size),
           _count * _elem_size);

    return;
}

/*
d_merge_runs
  The two runs must each already be ordered; the caller guarantees that, since
in a bottom-up sweep they are the output of the previous pass.

  Taking from the right run only on a STRICT precedence is the whole of this
family's stability: on equivalence the left element goes first, and the left run
holds the earlier elements.

  Nothing is compared when one run is empty, and nothing is compared at all when
the pair is already in order - one test settles that, and the span becomes a
single block copy. That test is why a range arriving ordered costs O(n)
comparisons rather than O(n log n), which matters most here, where each
comparison is an indirect call.

  `_src` and `_dst` must not overlap over [`_begin`, `_end`).
*/
void
d_merge_runs(
    const void*                      _src,
    void*                            _dst,
    size_t                           _begin,
    size_t                           _mid,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    size_t left;
    size_t right;
    size_t out;

    // an empty span has nothing to merge
    if (_end <= _begin)
    {
        return;
    }

    // one run only, or a pair already in order: the span is a block copy.
    // The second test asks whether the right run's first element precedes the
    // left run's last; when it does not, every left element belongs first
    if ( (_mid <= _begin) ||
         (_mid >= _end)   ||
         (!d_sort_precedes(_comparator,
                           _order,
                           d_sort_at_const(_src,
                                           _mid,
                                           _elem_size),
                           d_sort_at_const(_src,
                                           _mid - 1,
                                           _elem_size))) )
    {
        d_internal_merge_copy(_dst,
                              _begin,
                              _src,
                              _begin,
                              _end - _begin,
                              _elem_size);

        return;
    }

    left  = _begin;
    right = _mid;
    out   = _begin;

    // interleave while both runs have elements left
    while ( (left < _mid) &&
            (right < _end) )
    {
        // take from the right only on a STRICT precedence, so equivalent
        // elements are taken from the left first and stability holds
        if (d_sort_precedes(_comparator,
                            _order,
                            d_sort_at_const(_src,
                                            right,
                                            _elem_size),
                            d_sort_at_const(_src,
                                            left,
                                            _elem_size)))
        {
            d_internal_merge_copy(_dst,
                                  out,
                                  _src,
                                  right,
                                  1u,
                                  _elem_size);

            ++right;
        }
        else
        {
            d_internal_merge_copy(_dst,
                                  out,
                                  _src,
                                  left,
                                  1u,
                                  _elem_size);

            ++left;
        }

        ++out;
    }

    // whichever run still has elements is already ordered: copy it whole
    if (left < _mid)
    {
        d_internal_merge_copy(_dst,
                              out,
                              _src,
                              left,
                              _mid - left,
                              _elem_size);
    }

    if (right < _end)
    {
        d_internal_merge_copy(_dst,
                              out,
                              _src,
                              right,
                              _end - right,
                              _elem_size);
    }

    return;
}

/*
d_merge_pass
  A range whose length is not a multiple of twice the width ends in a short run,
or in a lone run with no partner. Both fall out of clamping `_mid` and `_end` to
the count: a lone run has an empty right side, which d_merge_runs copies through
untouched.

  The run pairs are DISJOINT, which is the property a concurrent driver
exploits: any subset of the iterations below may be run in parallel with any
other, because no two of them read or write the same element.

  The caller owns the ranges. A pass does not verify them, because it is called
once per width by a driver that verified once per sort.
*/
void
d_merge_pass(
    const void*                      _src,
    void*                            _dst,
    size_t                           _count,
    size_t                           _width,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    size_t begin;
    size_t mid;
    size_t end;

    // a zero width would not advance, and an empty range has no runs
    if ( (_width == 0) ||
         (_count == 0) )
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

        d_merge_runs(_src,
                     _dst,
                     begin,
                     mid,
                     end,
                     _elem_size,
                     _comparator,
                     _order);
    }

    return;
}
