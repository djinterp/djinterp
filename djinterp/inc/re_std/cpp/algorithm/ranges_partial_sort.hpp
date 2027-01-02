/*******************************************************************************
* djinterp [re_std]                                      ranges_partial_sort.hpp
*
* ranges::partial_sort:
*   Puts as many elements as go before a place in order there, the first of
* all.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::partial_sort, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_partial_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_PARTIAL_SORT_HPP
#define RE_STD_ALGORITHM_RANGES_PARTIAL_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_asking.hpp"               // holds, relates
#include "./ranges_heap.hpp"                 // the steps of a heap
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_partial_sort_fn
    //   struct: ranges::partial_sort.
    struct ranges_partial_sort_fn
    {
        /**
         * @brief Puts as many elements as go before a place in order there, the
         *        first of all.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the place.
         * @param[in] _last    the end.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj    what is asked of each element, or given of it, by
         *                     invoke.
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
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter _first,
            Iter _middle,
            Sent _last,
            Comp _comp = Comp(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_middle),
                re_std::move(_last),
                _comp,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range   the range.
         * @param[in] _middle  the place.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj    what is asked of each element, or given of it, by
         *                     invoke.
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
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&                   _range,
            ranges::iterator_t<Range> _middle,
            Comp                      _comp = Comp(),
            Proj                      _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                re_std::move(_middle),
                ranges::end(_range),
                _comp,
                _proj);
        }

    private:
        /**
         * @brief Keeps the least of those seen in a heap.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the place.
         * @param[in] _last    the end.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj    what is asked of each element, or given of it, by
         *                     invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter  _first,
            Iter  _middle,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const iter_difference_t<Iter> count = _middle - _first;

            if (count == 0)
            {
                return ranges::next(re_std::move(_middle), re_std::move(_last));
            }

            heap_made(_first, count, _comp, _proj);
            Iter at = _middle;
            for (; at != _last; ++at)
            {
                if (relates(_comp, _proj, at, _proj, _first))
                {
                    iter_value_t<Iter> value = ranges::iter_move(at);

                    *at = ranges::iter_move(_first);
                    heap_down(_first,
                              count,
                              iter_difference_t<Iter>(0),
                              value,
                              _comp,
                              _proj);
                }
            }
            heap_sorted(_first, count, _comp, _proj);

            return at;
        }
    };

}  // internal

namespace ranges
{

// partial_sort
//   object: puts as many elements as go before a place in order there, the
// first of all.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_partial_sort_fn partial_sort{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_PARTIAL_SORT_HPP
