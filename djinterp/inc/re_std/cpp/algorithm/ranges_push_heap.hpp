/*******************************************************************************
* djinterp [re_std]                                         ranges_push_heap.hpp
*
* ranges::push_heap:
*   Puts the last element in its place in the heap that the others are.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::push_heap, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_push_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_PUSH_HEAP_HPP
#define RE_STD_ALGORITHM_RANGES_PUSH_HEAP_HPP 1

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
#include "./ranges_heap.hpp"                 // the steps of a heap
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_push_heap_fn
    //   struct: ranges::push_heap.
    struct ranges_push_heap_fn
    {
        /**
         * @brief Puts the last element in its place in the heap that the others
         *        are.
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
        RE_STD_CONSTEXPR_CPP14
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
        RE_STD_CONSTEXPR_CPP14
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
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const Iter end = ranges::next(_first, re_std::move(_last));

            const iter_difference_t<Iter> count = end - _first;

            if (count > 1)
            {
                iter_value_t<Iter> value = ranges::iter_move(end - 1);

                heap_up(_first,
                        count - 1,
                        iter_difference_t<Iter>(0),
                        value,
                        _comp,
                        _proj);
            }

            return end;
        }
    };

}  // internal

namespace ranges
{

// push_heap
//   object: puts the last element in its place in the heap that the others are.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_push_heap_fn push_heap{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_PUSH_HEAP_HPP
