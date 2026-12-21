/*******************************************************************************
* djinterp [utility]                                     insertion_sort_common.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/sort/insertion_sort_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/insertion_sort_common.h"  // corresponding header
// std
#include <string.h>  // memcpy, memmove
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/util/swap.h"              // d_memswap
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // d_sort_at


/**
 * @brief Moves the element at `_index` down to `_position`, sliding everything
 *        in [`_position`, `_index`) one place up to make room.
 *
 * @param[in,out] _base       the range; never NULL.
 * @param[in]     _position   destination index; must not exceed `_index`.
 * @param[in]     _index      index of the element to move.
 * @param[in]     _elem_size  element width in bytes.
 *
 * Two paths, one arrangement. When the element fits the stack block it is
 * lifted out once, the run is moved over it in a single memmove, and it is put
 * back - (index - position) + 2 element writes. When it does not fit there is
 * nowhere to lift it to, so a chain of exchanges walks it down instead, which
 * needs no storage and costs three times the writes. Neither path allocates,
 * and the two are indistinguishable from outside.
 */
D_STATIC_INLINE
void
d_internal_insertion_shift(
    void*  _base,
    size_t _position,
    size_t _index,
    size_t _elem_size
)
{
    // an element already at its destination has nowhere to go
    if (_position >= _index)
    {
        return;
    }

    // wide elements: no room to lift, so walk it down by exchanges
    if (_elem_size > D_INSERTION_HOLD_SIZE)
    {
        for (size_t index = _index; index > _position; --index)
        {
            d_memswap(d_sort_at(_base,
                                index - 1,
                                _elem_size),
                      d_sort_at(_base,
                                index,
                                _elem_size),
                      _elem_size);
        }

        return;
    }

    char hold[D_INSERTION_HOLD_SIZE];  // filled before it is read
    // lift, slide the run over the vacated slot, put the element back
    memcpy(hold,
           d_sort_at(_base,
                     _index,
                     _elem_size),
           _elem_size);

    memmove(d_sort_at(_base,
                      _position + 1,
                      _elem_size),
            d_sort_at(_base,
                      _position,
                      _elem_size),
            (_index - _position) * _elem_size);

    memcpy(d_sort_at(_base,
                     _position,
                     _elem_size),
           hold,
           _elem_size);

    return;
}

/*
d_insertion_place
  The scan walks back over every element the candidate strictly precedes and
stops at the first one it does not. Stopping on "does not strictly precede"
rather than "strictly follows" is what makes the family stable: an equivalent
element halts the scan, so the candidate settles after it rather than in front
of it.

  The candidate is read in place during the scan - nothing has moved yet - so no
element is lifted until a destination is known, and an element already in order
is never touched at all. That early test is what gives ordered input its O(n)
best case.
*/
size_t
d_insertion_place(
    void*                            _base,
    size_t                           _lower,
    size_t                           _index,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    // the run's first element has nothing behind it to be placed among
    if (_index <= _lower)
    {
        return _index;
    }

    void* candidate = d_sort_at(_base,
                                _index,
                                _elem_size);
    void* preceding = d_sort_at(_base,
                                _index - 1,
                                _elem_size);

    // already in order relative to its predecessor: the O(n) best case, and
    // the reason ordered input is never written to
    if (!d_sort_precedes(_comparator,
                         _order,
                         candidate,
                         preceding))
    {
        return _index;
    }

    size_t position = _index;

    // walk back over everything the candidate strictly precedes
    while (position > _lower)
    {
        preceding = d_sort_at(_base,
                              position - 1,
                              _elem_size);

        if (!d_sort_precedes(_comparator,
                             _order,
                             candidate,
                             preceding))
        {
            break;
        }

        --position;
    }

    d_internal_insertion_shift(_base,
                               position,
                               _index,
                               _elem_size);

    return position;
}

/*
d_insertion_pass
  One sweep is the whole sort. That is the difference between this family and
the bubble family: d_bubble_pass must be called until it reports no exchange,
where this is called once.

  The caller owns the range. A pass does not verify it, because it is called by
a driver that verified it once per sort.
*/
void
d_insertion_pass(
    void*                            _base,
    size_t                           _begin,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    // a run of 0 or 1 elements is already sorted
    if ( (_end <= _begin) ||
         ((_end - _begin) < 2) )
    {
        return;
    }

    // the run's first element is the ordered prefix; place each of the rest
    for (size_t index = _begin + 1; index < _end; ++index)
    {
        (void)d_insertion_place(_base,
                                _begin,
                                index,
                                _elem_size,
                                _comparator,
                                _order);
    }

    return;
}
