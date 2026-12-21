/*******************************************************************************
* djinterp [utility]                                            selection_sort.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/sort/selection_sort.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/selection_sort.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // dj_sort_status
#include "../../../../../inc/djinterp/c/util/sort/selection_sort_common.h"  // d_selection_pass


/*
d_selection_sort
  A single sweep is the whole sort, so like the insertion driver and unlike the
bubble one there is no loop here: d_selection_pass leaves [0, count) ordered
when it returns.

  Nothing is allocated. A malformed request leaves the range untouched, so a
caller may correct it and retry against unmodified input.
*/
enum dj_sort_status
d_selection_sort(
    void*                            _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    enum dj_sort_status status = d_sort_verify(_base,
                                               _count,
                                               _elem_size,
                                               _comparator);

    // a malformed request leaves the range untouched
    if (status != D_SORT_STATUS_OK)
    {
        return status;
    }

    // one sweep over the whole range is the entire algorithm
    d_selection_pass(_base,
                     0,
                     _count,
                     _elem_size,
                     _comparator,
                     _order);

    return D_SORT_STATUS_OK;
}
