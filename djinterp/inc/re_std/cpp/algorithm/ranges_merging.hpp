/*******************************************************************************
* djinterp [re_std]                                           ranges_merging.hpp
*
* The steps of a merge in its place:
*   With room for the shorter of the two parts each element is moved once or
* twice. With less, the parts are cut and turned until they are short enough,
* as K. Dudziński and A. Dydek (1981) do it.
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
* path:      /inc/re_std/cpp/algorithm/ranges_merging.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_MERGING_HPP
#define RE_STD_ALGORITHM_RANGES_MERGING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iter_value_t.hpp"       // iter_value_t
#include "../iterator/range_operations.hpp"   // ranges::next, distance
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/move.hpp"                // move
#include "./ranges_asking.hpp"                // relates
#include "./ranges_rotate.hpp"                // ranges::rotate
#include "./sort_buffer.hpp"                  // sort_buffer


namespace re_std
{

namespace internal
{

    /**
     * @brief Merges two parts that follow one another, the first of which is
     *        set aside.
     *
     * @param[in]     _first   where the first part was.
     * @param[in]     _middle  where the second begins.
     * @param[in]     _last    where it ends.
     * @param[in,out] _buffer  the first part.
     * @param[in]     _comp    whether one element comes before another, called
     *                         by invoke: < where none is given.
     * @param[in]     _proj    what is asked of each element, or given of it, by
     *                         invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP20
    void
    merge_forward(
        Iter                              _first,
        Iter                              _middle,
        Iter                              _last,
        sort_buffer<iter_value_t<Iter> >& _buffer,
        Comp&                             _comp,
        Proj&                             _proj
    )
    {
        iter_value_t<Iter>*       aside = _buffer.begin();
        iter_value_t<Iter>* const end   = _buffer.end();

        while ( (aside != end) &&
                (_middle != _last) )
        {
            if (relates(_comp, _proj, _middle, _proj, aside))
            {
                *_first = ranges::iter_move(_middle);
                ++_middle;
            }
            else
            {
                *_first = re_std::move(*aside);
                ++aside;
            }
            ++_first;
        }
        for (; aside != end; ++aside)
        {
            *_first = re_std::move(*aside);
            ++_first;
        }

        return;
    }

    /**
     * @brief Merges two parts that follow one another, the second of which is
     *        set aside, from the end.
     *
     * @param[in]     _first   where the first part begins.
     * @param[in]     _middle  where the second was.
     * @param[in]     _last    where it ended.
     * @param[in,out] _buffer  the second part.
     * @param[in]     _comp    whether one element comes before another, called
     *                         by invoke: < where none is given.
     * @param[in]     _proj    what is asked of each element, or given of it, by
     *                         invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP20
    void
    merge_backward(
        Iter                              _first,
        Iter                              _middle,
        Iter                              _last,
        sort_buffer<iter_value_t<Iter> >& _buffer,
        Comp&                             _comp,
        Proj&                             _proj
    )
    {
        iter_value_t<Iter>* const begin = _buffer.begin();
        iter_value_t<Iter>*       aside = _buffer.end();

        while ( (aside != begin) &&
                (_middle != _first) )
        {
            Iter before = _middle;

            --before;
            --_last;
            if (relates(_comp, _proj, aside - 1, _proj, before))
            {
                *_last  = ranges::iter_move(before);
                _middle = before;
            }
            else
            {
                --aside;
                *_last = re_std::move(*aside);
            }
        }
        while (aside != begin)
        {
            --aside;
            --_last;
            *_last = re_std::move(*aside);
        }

        return;
    }

    /**
     * @brief Finds the first element that does not come before a value, or the
     *        first that the value comes before.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
     * @param[in] _value  an iterator at the value.
     * @param[in] _comp   whether one element comes before another, called by
     *                    invoke: < where none is given.
     * @param[in] _proj   what is asked of each element, or given of it, by
     *                    invoke.
     * @return an iterator at it.
     */
    template<bool     AfterEqual,
             typename Iter,
             typename At,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP14
    Iter
    merge_place(
        Iter                    _first,
        iter_difference_t<Iter> _count,
        const At&               _value,
        Comp&                   _comp,
        Proj&                   _proj,
        integral_constant<bool, AfterEqual>
    )
    {
        while (_count > 0)
        {
            const iter_difference_t<Iter> half = _count / 2;
            const Iter                    at   = ranges::next(_first, half);

            if ( AfterEqual
                 ? (!relates(_comp, _proj, _value, _proj, at))
                 : relates(_comp, _proj, at, _proj, _value) )
            {
                _first = ranges::next(at);
                _count -= half + 1;
            }
            else
            {
                _count = half;
            }
        }

        return _first;
    }

    /**
     * @brief Merges two parts that follow one another. What is equal stays in
     *        its order.
     *
     * @param[in]     _first   where the first part begins.
     * @param[in]     _middle  where the second does.
     * @param[in]     _last    where that ends.
     * @param[in]     _count1  how many the first part has.
     * @param[in]     _count2  how many the second has.
     * @param[in,out] _buffer  room for elements.
     * @param[in]     _comp    whether one element comes before another, called
     *                         by invoke: < where none is given.
     * @param[in]     _proj    what is asked of each element, or given of it, by
     *                         invoke.
     */
    template<typename Iter,
             typename Comp,
             typename Proj>
    RE_STD_CONSTEXPR_CPP20
    void
    merge_parts(
        Iter                              _first,
        Iter                              _middle,
        Iter                              _last,
        iter_difference_t<Iter>           _count1,
        iter_difference_t<Iter>           _count2,
        sort_buffer<iter_value_t<Iter> >& _buffer,
        Comp&                             _comp,
        Proj&                             _proj
    )
    {
        while ( (_count1 != 0) &&
                (_count2 != 0) )
        {
            const std::size_t room = _buffer.size();

            if ( (_count1 <= _count2) &&
                 (static_cast<std::size_t>(_count1) <= room) )
            {
                for (Iter at = _first; at != _middle; ++at)
                {
                    _buffer.push(at);
                }
                merge_forward(_first, _middle, _last, _buffer, _comp, _proj);
                _buffer.clear();

                return;
            }
            if (static_cast<std::size_t>(_count2) <= room)
            {
                for (Iter at = _middle; at != _last; ++at)
                {
                    _buffer.push(at);
                }
                merge_backward(_first, _middle, _last, _buffer, _comp, _proj);
                _buffer.clear();

                return;
            }
            if ( (_count1 == 1) &&
                 (_count2 == 1) )
            {
                if (relates(_comp, _proj, _middle, _proj, _first))
                {
                    ranges::iter_swap(_first, _middle);
                }

                return;
            }

            // the longer part is halved, and the other one cut where the half
            // would go; the two pieces between the cuts change places
            Iter cut1 = _first;
            Iter cut2 = _middle;
            iter_difference_t<Iter> part1 = 0;
            iter_difference_t<Iter> part2 = 0;
            if (_count1 > _count2)
            {
                part1 = _count1 / 2;
                cut1  = ranges::next(_first, part1);
                cut2  = merge_place(_middle,
                                    _count2,
                                    cut1,
                                    _comp,
                                    _proj,
                                    false_type());
                part2 = ranges::distance(_middle, cut2);
            }
            else
            {
                part2 = _count2 / 2;
                cut2  = ranges::next(_middle, part2);
                cut1  = merge_place(_first,
                                    _count1,
                                    cut2,
                                    _comp,
                                    _proj,
                                    true_type());
                part1 = ranges::distance(_first, cut1);
            }

            const Iter cut = ranges::rotate(cut1, _middle, cut2).begin();
            merge_parts(_first, cut1, cut, part1, part2, _buffer, _comp, _proj);
            _first  = cut;
            _middle = cut2;
            _count1 -= part1;
            _count2 -= part2;
        }

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_MERGING_HPP
