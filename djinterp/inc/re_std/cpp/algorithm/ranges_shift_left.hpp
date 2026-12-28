/*******************************************************************************
* djinterp [re_std]                                        ranges_shift_left.hpp
*
* ranges::shift_left:
*   Moves the elements towards the front by some places; the first ones are
* gone.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::shift_left, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_shift_left.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SHIFT_LEFT_HPP
#define RE_STD_ALGORITHM_RANGES_SHIFT_LEFT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_subrange_t.hpp"  // borrowed_subrange_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../ranges/subrange.hpp"            // subrange
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_shift_left_fn
    //   struct: ranges::shift_left.
    struct ranges_shift_left_fn
    {
        /**
         * @brief Moves the elements towards the front by some places; the first
         *        ones are gone.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Iter,
                 typename Sent,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_permutable<Iter>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        operator()(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last), _count);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Range,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&&                                      _range,
            iter_difference_t<ranges::iterator_t<Range>> _count
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range), _count);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count
        )
        {
            Iter from = _first;

            if (_count > 0)
            {
                if (ranges::advance(from, _count, _last) != 0)
                {
                    return ranges::subrange<Iter>(_first, _first);
                }
            }
            else
            {
                return ranges::subrange<Iter>(
                    _first,
                    ranges::next(_first, re_std::move(_last)));
            }

            Iter out = _first;
            for (; from != _last; ++from)
            {
                *out = ranges::iter_move(from);
                ++out;
            }

            return ranges::subrange<Iter>(re_std::move(_first),
                                          re_std::move(out));
        }
    };

}  // internal

namespace ranges
{

// shift_left
//   object: moves the elements towards the front by some places; the first ones
// are gone.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_shift_left_fn shift_left{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SHIFT_LEFT_HPP
