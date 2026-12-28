/*******************************************************************************
* djinterp [re_std]                                     ranges_inplace_merge.hpp
*
* ranges::inplace_merge:
*   Merges two parts that follow one another, each of them in order.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::inplace_merge, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_inplace_merge.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_INPLACE_MERGE_HPP
#define RE_STD_ALGORITHM_RANGES_INPLACE_MERGE_HPP 1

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
#include "./sort_buffer.hpp"                 // sort_buffer


namespace re_std
{

namespace internal
{

    // ranges_inplace_merge_fn
    //   struct: ranges::inplace_merge.
    struct ranges_inplace_merge_fn
    {
        /**
         * @brief Merges two parts that follow one another, each of them in
         *        order.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  where the second part begins.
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
                         is_bidirectional_run<Iter, Sent>,
                         is_sortable<Iter, Comp, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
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
         * @param[in] _middle  where the second part begins.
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
                         is_bidirectional_range<Range>,
                         is_sortable<ranges::iterator_t<Range>,
                                     Comp,
                                     Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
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
         * @brief Asks for room for the shorter part.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  where the second part begins.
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
        static RE_STD_CONSTEXPR_CPP20
        Iter
        run(
            Iter  _first,
            Iter  _middle,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const Iter end = ranges::next(_middle, re_std::move(_last));

            if ( (_first == _middle) ||
                 (_middle == end) )
            {
                return end;
            }

            const iter_difference_t<Iter>    count1 =
                ranges::distance(_first, _middle);
            const iter_difference_t<Iter>    count2 =
                ranges::distance(_middle, end);
            sort_buffer<iter_value_t<Iter> > buffer(
                static_cast<std::size_t>((count1 < count2) ? count1 : count2));

            merge_parts(_first,
                        _middle,
                        end,
                        count1,
                        count2,
                        buffer,
                        _comp,
                        _proj);

            return end;
        }
    };

}  // internal

namespace ranges
{

// inplace_merge
//   object: merges two parts that follow one another, each of them in order.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_inplace_merge_fn inplace_merge{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_INPLACE_MERGE_HPP
