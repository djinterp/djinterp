/*******************************************************************************
* djinterp [utility]                                     selection_sort_common.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/sort/selection_sort_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/sort/selection_sort_common.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/util/sort/sort_common.h"  // dj_sort_comparator
#include "../../../../../inc/djinterp/c/util/swap.h"  // d_memswap


/*
d_selection_min_index
  "Minimum" is with respect to the ordering AND the direction: under
D_SORT_ORDER_DESCENDING the element that belongs first is the largest, and the
scan finds it without a second code path, because direction is applied inside
d_sort_precedes.

  A candidate must STRICTLY precede the incumbent to displace it, so among equal
elements the earliest wins. That, together with the forward scan, is what pins
the arrangement this family produces - see the note in the header. The
comparison is also why the run cannot be cut short: nothing learned about the
first k elements says anything about the remaining ones, which is the whole of
why this algorithm is not adaptive.

  Published separately from the pass because it is the piece a concurrent driver
partitions: the search is a reduction, so workers can scan chunks and a single
comparison per chunk settles the winner.
*/
size_t
d_selection_min_index(
    const void*                      _base,
    size_t                           _begin,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    // an empty run has no minimum to report
    if (_end <= _begin)
    {
        return _begin;
    }

    size_t winner = _begin;

    // scan forward; only a STRICT precedence displaces the incumbent, so the
    // earliest of several equal elements is the one that wins
    for (size_t index = _begin + 1; index < _end; ++index)
    {
        const void* candidate = d_sort_at_const(_base,
                                                index,
                                                _elem_size);
        const void* incumbent = d_sort_at_const(_base,
                                                winner,
                                                _elem_size);

        if (d_sort_precedes(_comparator,
                            _order,
                            candidate,
                            incumbent))
        {
            winner = index;
        }
    }

    return winner;
}

/*
d_selection_pass
  The exchange is skipped when the winner is already in place. That is not only
an optimisation: it is what holds the exchange count to "at most n-1", which is
this algorithm's entire reason for existing, and a self-exchange on a large
element would spend real writes to accomplish nothing.

  The final position needs no pass of its own - once every other element has
been placed, the one remaining is the largest, and there is nothing left to
compare it against. So the loop stops one short of the end.

  The caller owns the range. A pass does not verify it, because it is called by
a driver that verified it once per sort.
*/
void
d_selection_pass(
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

    // the last position takes whatever is left, so it needs no scan
    for (size_t position = _begin; position < (_end - 1); ++position)
    {
        size_t winner = d_selection_min_index(_base,
                                              position,
                                              _end,
                                              _elem_size,
                                              _comparator,
                                              _order);

        // skipping a self-exchange is what keeps the count at n-1
        if (winner != position)
        {
            d_memswap(d_sort_at(_base,
                                position,
                                _elem_size),
                      d_sort_at(_base,
                                winner,
                                _elem_size),
                      _elem_size);
        }
    }

    return;
}
