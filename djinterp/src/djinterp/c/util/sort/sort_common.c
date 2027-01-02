/*******************************************************************************
* djinterp [utility]                                               sort_common.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/sort/sort_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


/*
d_sort_comparator_make
  A convenience over aggregate initialisation, and the place a future field
would be defaulted, so call sites do not have to be revisited when one is added.
*/
struct dj_sort_comparator
d_sort_comparator_make(
    fn_comparator_context _compare,
    void*                 _context
)
{
    struct dj_sort_comparator comparator = { .compare = _compare,
                                             .context = _context };

    return comparator;
}

/*
d_sort_verify
  Checks, in order: an ordering is present and callable; the element width is
non-zero; the range is present unless it is empty; and the range is addressable
end to end. The overflow test is last because it is the only one that can cost a
division, and it is reached only when a count or a width is large enough that
their product might not fit - which is to say, only when the caller has already
misdescribed one of them.
*/
enum dj_sort_status
d_sort_verify(
    const void*                      _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator
)
{
    // an ordering is the whole operation; there is nothing to fall back to,
    // and a zero width describes no element, so it describes no range
    if ( (!_comparator)           ||
         (!_comparator->compare)  ||
         (_elem_size == 0) )
    {
        return D_SORT_STATUS_INVALID_ARGUMENT;
    }

    // a null base is a range only when it is an empty one
    if ( (!_base) &&
         (_count != 0) )
    {
        return D_SORT_STATUS_INVALID_ARGUMENT;
    }

    // a count and a width that both fit in half a size_t cannot overflow when
    // multiplied, which is every range that exists
    if ( ((_count | _elem_size) >> (sizeof(size_t) * 4)) != 0 )
    {
        if (_count > (SIZE_MAX / _elem_size))
        {
            return D_SORT_STATUS_OVERFLOW;
        }
    }

    return D_SORT_STATUS_OK;
}

/*
d_sort_is_sorted
  Asks only whether any element strictly precedes the one before it, so a range
of equivalents is sorted and the answer agrees with what a stable algorithm
would have produced. The postcondition of every algorithm in the subsystem, and
cheap enough to assert in a debug build.
*/
bool
d_sort_is_sorted(
    const void*                      _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    // a range that cannot be sorted cannot be out of order either
    if (d_sort_verify(_base,
                      _count,
                      _elem_size,
                      _comparator)
            != D_SORT_STATUS_OK)
    {
        return true;
    }

    size_t index = 1;

    // walk the adjacent pairs, looking for one that is out of order
    for (; index < _count; ++index)
    {
        const void* earlier = d_sort_at_const(_base,
                                              index - 1,
                                              _elem_size);
        const void* later   = d_sort_at_const(_base,
                                              index,
                                              _elem_size);

        if (d_sort_precedes(_comparator,
                            _order,
                            later,
                            earlier))
        {
            return false;
        }
    }

    return true;
}
