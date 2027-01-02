/*******************************************************************************
* djinterp [re_std]                                              ranges_heap.hpp
*
* The steps of a heap:
*   An array in which no element comes before the two whose numbers are twice
* its own and one more or two. The algorithms of a heap are made of them, and
* so are partial_sort and the end of a sort that divides badly.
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
* path:      /inc/re_std/cpp/algorithm/ranges_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_HEAP_HPP
#define RE_STD_ALGORITHM_RANGES_HEAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_value_t.hpp"       // iter_value_t
#include "../memory/addressof.hpp"            // addressof
#include "../utility/move.hpp"                // move
#include "./ranges_asking.hpp"                // relates


namespace re_std
{

namespace internal
{

    /**
     * @brief Moves the elements above a hole down into it, as far as they come
     *        before a value, and puts that there.
     *
     * @param[in]     _first  the first element.
     * @param[in]     _hole   the place that is free.
     * @param[in]     _top    the place that nothing goes beyond.
     * @param[in,out] _value  the value.
     * @param[in]     _comp   whether one element comes before another, called
     *                        by invoke: < where none is given.
     * @param[in]     _proj   what is asked of each element, or given of it, by
     *                        invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    void
    heap_up(
        Iter                    _first,
        iter_difference_t<Iter> _hole,
        iter_difference_t<Iter> _top,
        iter_value_t<Iter>&     _value,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        while (_hole > _top)
        {
            const iter_difference_t<Iter> above = (_hole - 1) / 2;

            if (!relates(_comp,
                         _proj,
                         _first + above,
                         _proj,
                         re_std::addressof(_value)))
            {
                break;
            }
            *(_first + _hole) = ranges::iter_move(_first + above);
            _hole             = above;
        }
        *(_first + _hole) = re_std::move(_value);

        return;
    }

    /**
     * @brief Moves the greater ones of the elements below a hole up into it,
     *        and puts a value in the one that is free then.
     *
     * @param[in]     _first  the first element.
     * @param[in]     _count  how many elements the heap has.
     * @param[in]     _hole   the place that is free.
     * @param[in,out] _value  the value.
     * @param[in]     _comp   whether one element comes before another, called
     *                        by invoke: < where none is given.
     * @param[in]     _proj   what is asked of each element, or given of it, by
     *                        invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    void
    heap_down(
        Iter                    _first,
        iter_difference_t<Iter> _count,
        iter_difference_t<Iter> _hole,
        iter_value_t<Iter>&     _value,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        const iter_difference_t<Iter> top = _hole;

        // the hole goes down to the end without a look at the value, which
        // comes from there most of the time
        while (_hole < ((_count - 1) / 2))
        {
            iter_difference_t<Iter> below = (2 * _hole) + 2;

            if (relates(_comp,
                        _proj,
                        _first + below,
                        _proj,
                        _first + (below - 1)))
            {
                --below;
            }
            *(_first + _hole) = ranges::iter_move(_first + below);
            _hole             = below;
        }
        if ( ((_count % 2) == 0) &&
             (_hole == ((_count - 2) / 2)) )
        {
            *(_first + _hole) = ranges::iter_move(_first + ((2 * _hole) + 1));
            _hole             = (2 * _hole) + 1;
        }
        heap_up(_first, _hole, top, _value, _comp, _proj);

        return;
    }

    /**
     * @brief Makes a heap.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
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
    heap_made(
        Iter                    _first,
        iter_difference_t<Iter> _count,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        for (iter_difference_t<Iter> i = _count / 2; i > 0; --i)
        {
            iter_value_t<Iter> value = ranges::iter_move(_first + (i - 1));

            heap_down(_first, _count, i - 1, value, _comp, _proj);
        }

        return;
    }

    /**
     * @brief Puts the greatest element at the end, and leaves a heap of the
     *        others.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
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
    heap_popped(
        Iter                    _first,
        iter_difference_t<Iter> _count,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        if (_count > 1)
        {
            const Iter         last  = _first + (_count - 1);
            iter_value_t<Iter> value = ranges::iter_move(last);

            *last = ranges::iter_move(_first);
            heap_down(_first, _count - 1, 0, value, _comp, _proj);
        }

        return;
    }

    /**
     * @brief Sorts a heap.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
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
    heap_sorted(
        Iter                    _first,
        iter_difference_t<Iter> _count,
        Comp&                   _comp,
        Proj&                   _proj
    )
    {
        for (; _count > 1; --_count)
        {
            heap_popped(_first, _count, _comp, _proj);
        }

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_HEAP_HPP
