/*******************************************************************************
* djinterp [re_std]                                       ranges_rotate_copy.hpp
*
* ranges::rotate_copy:
*   Copies the elements from one on, and then those that precede it, to
* another place.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::rotate_copy, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_rotate_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_ROTATE_COPY_HPP
#define RE_STD_ALGORITHM_RANGES_ROTATE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_out_result.hpp"             // in_out_result
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_rotate_copy_fn
    //   struct: ranges::rotate_copy.
    struct ranges_rotate_copy_fn
    {
        /**
         * @brief Copies the elements from one on, and then those that precede
         *        it, to another place.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the element that is to be the first.
         * @param[in] _last    the end.
         * @param[in] _out     where to write.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<Iter, Out>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        operator()(
            Iter _first,
            Iter _middle,
            Sent _last,
            Out  _out
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_middle),
                re_std::move(_last),
                re_std::move(_out));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range   the range.
         * @param[in] _middle  the element that is to be the first.
         * @param[in] _out     where to write.
         * @return the end, and where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<ranges::borrowed_iterator_t<Range>, Out>
        operator()(
            Range&&                   _range,
            ranges::iterator_t<Range> _middle,
            Out                       _out
        ) const
        {
            return run(
                ranges::begin(_range),
                re_std::move(_middle),
                ranges::end(_range),
                re_std::move(_out));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the element that is to be the first.
         * @param[in] _last    the end.
         * @param[in] _out     where to write.
         * @return the end, and where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_out_result<Iter, Out>
        run(
            Iter _first,
            Iter _middle,
            Sent _last,
            Out  _out
        )
        {
            Iter at = _middle;

            for (; at != _last; ++at)
            {
                *_out = *at;
                ++_out;
            }
            for (; _first != _middle; ++_first)
            {
                *_out = *_first;
                ++_out;
            }

            return { re_std::move(at), re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// rotate_copy_result
//   type: what ranges::rotate_copy gives.
template<typename In,
         typename Out>
using rotate_copy_result = in_out_result<In, Out>;

// rotate_copy
//   object: copies the elements from one on, and then those that precede it, to
// another place.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_rotate_copy_fn rotate_copy{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_ROTATE_COPY_HPP
