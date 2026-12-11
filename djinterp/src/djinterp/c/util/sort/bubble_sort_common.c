/*******************************************************************************
* djinterp [utility]                                        bubble_sort_common.c
*
* TBA
*
*
* path:      /src/djinterp/c/util/sort/bubble_sort_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.09.20
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/bubble_sort_common.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // dj_sort_comparator


/*
d_bubble_pass
  That report is what makes the family adaptive. Nothing at or after the last
exchange moved during the sweep, so every element from there on is already at
least as large as everything before it and will not move again - a sequential
driver can take the returned index as its next bound rather than stepping down
by one. A sweep that exchanged nothing returns 0, which ends the driver's loop
without needing a separate flag: the two mechanisms are the same mechanism.

  The caller is responsible for the range. A pass does not verify it, because it
is called once per pass by a driver that verified it once per sort, and paying
for the check on every pass would be paying for the same answer n times.
*/
size_t
d_bubble_pass(
    void*                            _base,
    size_t                           _begin,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    size_t last_exchange;
    size_t index;
    void*  earlier;
    void*  later;

    // an empty or degenerate run has no pairs to sweep
    if ( (_begin == 0) ||
         (_end <= _begin) )
    {
        return 0;
    }

    last_exchange = 0;
    earlier       = NULL;
    later         = NULL;

    // walk the run, carrying each out-of-order element one place to the right
    for (index = _begin; index < _end; ++index)
    {
        earlier = d_sort_at(_base,
                            index - 1,
                            _elem_size);
        later   = d_sort_at(_base,
                            index,
                            _elem_size);

        if (d_bubble_compare_exchange(earlier,
                                      later,
                                      _elem_size,
                                      _comparator,
                                      _order))
        {
            last_exchange = index;
        }
    }

    return last_exchange;
}
