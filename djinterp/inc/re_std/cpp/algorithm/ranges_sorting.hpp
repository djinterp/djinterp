/*******************************************************************************
* djinterp [re_std]                                           ranges_sorting.hpp
*
* The steps of a sort:
*   Introsort, by D. R. Musser (1997): the elements are divided by the middle
* one of three, or of nine, until few are left, which are put in order one by
* one; a range that has been divided more often than twice the logarithm of
* its size is sorted by a heap, so that no order of the elements takes more
* than N log N steps.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/algorithm/ranges_sorting.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SORTING_HPP
#define RE_STD_ALGORITHM_RANGES_SORTING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iter_value_t.hpp"       // iter_value_t
#include "../iterator/range_operations.hpp"   // ranges::next
#include "../memory/addressof.hpp"            // addressof
#include "../utility/move.hpp"                // move
#include "./ranges_asking.hpp"                // relates
#include "./ranges_heap.hpp"                  // heap_made, heap_sorted


namespace re_std
{

namespace internal
{

    /**
     * @brief Puts each element where it belongs among those before it. What is
     *        equal stays in its order.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     * @param[in] _comp   whether one element comes before another, called by
     *                    invoke: < where none is given.
     * @param[in] _proj   what is asked of each element, or given of it, by
     *                    invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    void
    sort_by_insertion(
        Iter  _first,
        Iter  _last,
        Comp& _comp,
        Proj& _proj
    )
    {
        if (_first == _last)
        {
            return;
        }

        for (Iter next = ranges::next(_first); next != _last; ++next)
        {
            Iter before = next;

            --before;
            if (!relates(_comp, _proj, next, _proj, before))
            {
                continue;
            }

            iter_value_t<Iter> value = ranges::iter_move(next);
            Iter               hole  = next;
            do
            {
                *hole = ranges::iter_move(before);
                hole  = before;
                if (hole == _first)
                {
                    break;
                }
                --before;
            }
            while (
                relates(_comp, _proj, re_std::addressof(value), _proj, before));
            *hole = re_std::move(value);
        }

        return;
    }

    /**
     * @brief Finds the middle one of three elements.
     *
     * @param[in] _a     the one.
     * @param[in] _b     another.
     * @param[in] _c     the third.
     * @param[in] _comp  whether one element comes before another, called by
     *                   invoke: < where none is given.
     * @param[in] _proj  what is asked of each element, or given of it, by
     *                   invoke.
     * @return the iterator of the three that is at it.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    Iter
    sort_middle(
        Iter  _a,
        Iter  _b,
        Iter  _c,
        Comp& _comp,
        Proj& _proj
    )
    {
        if (relates(_comp, _proj, _a, _proj, _b))
        {
            return relates(_comp, _proj, _b, _proj, _c)
                   ? _b
                   : (relates(_comp, _proj, _a, _proj, _c) ? _c : _a);
        }

        return relates(_comp, _proj, _a, _proj, _c)
               ? _a
               : (relates(_comp, _proj, _b, _proj, _c) ? _c : _b);
    }

    /**
     * @brief Finds an element to divide the others by: the middle one of three,
     *        or, where there are many, of the middle ones of three times three.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     * @param[in] _comp   whether one element comes before another, called by
     *                    invoke: < where none is given.
     * @param[in] _proj   what is asked of each element, or given of it, by
     *                    invoke.
     * @return an iterator at it.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    Iter
    sort_pivot(
        Iter  _first,
        Iter  _last,
        Comp& _comp,
        Proj& _proj
    )
    {
        const iter_difference_t<Iter> length = _last - _first;
        const Iter                    middle = _first + (length / 2);
        const Iter                    end    = _last - 1;

        if (length <= 128)
        {
            return sort_middle(_first, middle, end, _comp, _proj);
        }

        const iter_difference_t<Iter> step = length / 8;

        return sort_middle(sort_middle(_first,
                                       _first + step,
                                       _first + (2 * step),
                                       _comp,
                                       _proj),
                           sort_middle(middle - step,
                                       middle,
                                       middle + step,
                                       _comp,
                                       _proj),
                           sort_middle(end - (2 * step),
                                       end - step,
                                       end,
                                       _comp,
                                       _proj),
                           _comp,
                           _proj);
    }

    /**
     * @brief Divides the elements, so that none after the cut comes before one
     *        that precedes it.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     * @param[in] _comp   whether one element comes before another, called by
     *                    invoke: < where none is given.
     * @param[in] _proj   what is asked of each element, or given of it, by
     *                    invoke.
     * @return the cut.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    Iter
    sort_cut(
        Iter  _first,
        Iter  _last,
        Comp& _comp,
        Proj& _proj
    )
    {
        Iter left  = _first + 1;
        Iter right = _last;

        ranges::iter_swap(_first, sort_pivot(left, _last, _comp, _proj));
        // of the three that it was the middle one of, one stops each of the two
        // before the end
        while (true)
        {
            while (relates(_comp, _proj, left, _proj, _first))
            {
                ++left;
            }
            --right;
            while (relates(_comp, _proj, _first, _proj, right))
            {
                --right;
            }
            if (!(left < right))
            {
                return left;
            }
            ranges::iter_swap(left, right);
            ++left;
        }
    }

    /**
     * @brief Says how often a range may be divided before it is taken for one
     *        that divides badly.
     *
     * @param[in] _count  how many elements it has.
     * @return twice the logarithm.
     */
    template<typename Iter>
    RE_STD_CONSTEXPR_CPP14
    iter_difference_t<Iter>
    sort_depth(
        iter_difference_t<Iter> _count
    )
    {
        iter_difference_t<Iter> depth = 0;

        for (; _count > 1; _count /= 2)
        {
            depth += 2;
        }

        return depth;
    }

    /**
     * @brief Sorts by dividing, the shorter part first, and by a heap where
     *        that does not get on.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     * @param[in] _depth  how often it may be divided yet.
     * @param[in] _comp   whether one element comes before another, called by
     *                    invoke: < where none is given.
     * @param[in] _proj   what is asked of each element, or given of it, by
     *                    invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    void
    sort_by_cuts(
        Iter                    _first,
        Iter                    _last,
        iter_difference_t<Iter> _depth,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        while ((_last - _first) > 16)
        {
            if (_depth == 0)
            {
                heap_made(_first, _last - _first, _comp, _proj);
                heap_sorted(_first, _last - _first, _comp, _proj);

                return;
            }
            --_depth;

            const Iter cut = sort_cut(_first, _last, _comp, _proj);
            if ((cut - _first) < (_last - cut))
            {
                sort_by_cuts(_first, cut, _depth, _comp, _proj);
                _first = cut;
            }
            else
            {
                sort_by_cuts(cut, _last, _depth, _comp, _proj);
                _last = cut;
            }
        }
        sort_by_insertion(_first, _last, _comp, _proj);

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SORTING_HPP
