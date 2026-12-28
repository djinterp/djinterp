/*******************************************************************************
* djinterp [re_std]                                       ranges_stable_sort.hpp
*
* ranges::stable_sort:
*   Puts the elements in order. What is equal stays in the order that it had.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::stable_sort, part of re_std's
* <algorithm>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/algorithm/ranges_stable_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_STABLE_SORT_HPP
#define RE_STD_ALGORITHM_RANGES_STABLE_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_merging.hpp"              // the steps of a merge
#include "./ranges_requirements.hpp"         // is_input_run and its kin
#include "./ranges_sorting.hpp"              // the steps of a sort
#include "./sort_buffer.hpp"                 // sort_buffer


namespace re_std
{

namespace internal
{

    // ranges_stable_sort_fn
    //   struct: ranges::stable_sort.
    struct ranges_stable_sort_fn
    {
        /**
         * @brief Puts the elements in order. What is equal stays in the order
         *        that it had.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_run<Iter, Sent>,
                         is_sortable<Iter, Comp, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter _first,
            Sent _last,
            Comp _comp = Comp(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _comp,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Range,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_range<Range>,
                         is_sortable<ranges::iterator_t<Range>,
                                     Comp,
                                     Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&& _range,
            Comp    _comp = Comp(),
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _comp,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP20
        Iter
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const Iter end = ranges::next(_first, re_std::move(_last));

            const iter_difference_t<Iter>    count = end - _first;
            sort_buffer<iter_value_t<Iter> > buffer(
                (count > 16) ? static_cast<std::size_t>((count + 1) / 2) : 0u);

            by_halves(_first, end, buffer, _comp, _proj);

            return end;
        }

        /**
         * @brief Sorts the one half and the other, and merges them.
         *
         * @param[in]     _first   the first element.
         * @param[in]     _last    the end.
         * @param[in,out] _buffer  room for elements.
         * @param[in]     _comp    whether one element comes before another,
         *                         called by invoke: < where none is given.
         * @param[in]     _proj    what is asked of each element, or given of
         *                         it, by invoke.
         */
        template<typename Iter,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP20
        void
        by_halves(
            Iter                              _first,
            Iter                              _last,
            sort_buffer<iter_value_t<Iter> >& _buffer,
            Comp&                             _comp,
            Proj&                             _proj
        )
        {
            const iter_difference_t<Iter> count = _last - _first;

            if (count <= 16)
            {
                sort_by_insertion(_first, _last, _comp, _proj);

                return;
            }

            const Iter middle = _first + (count / 2);
            by_halves(_first, middle, _buffer, _comp, _proj);
            by_halves(middle, _last, _buffer, _comp, _proj);
            merge_parts(_first,
                        middle,
                        _last,
                        middle - _first,
                        _last - middle,
                        _buffer,
                        _comp,
                        _proj);

            return;
        }
    };

}  // internal

namespace ranges
{

// stable_sort
//   object: puts the elements in order. What is equal stays in the order that
// it had.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_stable_sort_fn stable_sort{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_STABLE_SORT_HPP
