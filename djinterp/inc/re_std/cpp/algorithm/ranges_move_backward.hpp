/*******************************************************************************
* djinterp [re_std]                                     ranges_move_backward.hpp
*
* ranges::move_backward:
*   Moves the elements to another place, the last one first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::move_backward, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_move_backward.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_MOVE_BACKWARD_HPP
#define RE_STD_ALGORITHM_RANGES_MOVE_BACKWARD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./in_out_result.hpp"               // in_out_result
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_move_backward_fn
    //   struct: ranges::move_backward.
    struct ranges_move_backward_fn
    {
        /**
         * @brief Moves the elements to another place, the last one first.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    the end of the place where to write.
         * @pre   The end of the place is not among the elements, nor their end.
         * @return the end, and where the first one was written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_run<Iter, Sent>,
                         is_bidirectional_iterator<Out>,
                         is_indirectly_movable<Iter, Out>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter _first,
            Sent _last,
            Out  _out
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                re_std::move(_out));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _out    the end of the place where to write.
         * @pre   The end of the place is not among the elements, nor their end.
         * @return the end, and where the first one was written.
         */
        template<typename Range,
                 typename Out,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_range<Range>,
                         is_bidirectional_iterator<Out>,
                         is_indirectly_movable<ranges::iterator_t<Range>,
                                               Out>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&& _range,
            Out     _out
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                re_std::move(_out));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _out    the end of the place where to write.
         * @return the end, and where the first one was written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter _first,
            Sent _last,
            Out  _out
        )
        {
            const Iter end = ranges::next(_first, re_std::move(_last));

            for (Iter at = end; at != _first;)
            {
                --at;
                --_out;
                *_out = ranges::iter_move(at);
            }

            return { end, re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// move_backward_result
//   type: what ranges::move_backward gives.
template<typename In,
         typename Out>
using move_backward_result = in_out_result<In, Out>;

// move_backward
//   object: moves the elements to another place, the last one first.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_move_backward_fn move_backward{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_MOVE_BACKWARD_HPP
