/*******************************************************************************
* djinterp [re_std]                                            ranges_rotate.hpp
*
* ranges::rotate:
*   Puts the elements from one on before those that precede it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::rotate, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_rotate.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_ROTATE_HPP
#define RE_STD_ALGORITHM_RANGES_ROTATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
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

    // ranges_rotate_fn
    //   struct: ranges::rotate.
    struct ranges_rotate_fn
    {
        /**
         * @brief Puts the elements from one on before those that precede it.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the element that is to be the first.
         * @param[in] _last    the end.
         * @return the elements that were before that one, where they are now.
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
            Iter _first,
            Iter _middle,
            Sent _last
        ) const
        {
            return run(re_std::move(_first),
                       re_std::move(_middle),
                       re_std::move(_last));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range   the range.
         * @param[in] _middle  the element that is to be the first.
         * @return the elements that were before that one, where they are now.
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
            Range&&                   _range,
            ranges::iterator_t<Range> _middle
        ) const
        {
            return run(
                ranges::begin(_range),
                re_std::move(_middle),
                ranges::end(_range));
        }

    private:
        /**
         * @brief Exchanges the shorter part with as many elements of the
         *        longer, until none is left.
         *
         * @param[in] _first   the first element.
         * @param[in] _middle  the element that is to be the first.
         * @param[in] _last    the end.
         * @return the elements that were before that one, where they are now.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter _first,
            Iter _middle,
            Sent _last
        )
        {
            if (_first == _middle)
            {
                const Iter end = ranges::next(re_std::move(_middle),
                                              re_std::move(_last));

                return ranges::subrange<Iter>(end, end);
            }
            if (_middle == _last)
            {
                return ranges::subrange<Iter>(re_std::move(_first),
                                              re_std::move(_middle));
            }

            Iter at = _middle;
            do
            {
                ranges::iter_swap(_first, at);
                ++_first;
                ++at;
                if (_first == _middle)
                {
                    _middle = at;
                }
            }
            while (at != _last);

            const Iter end   = at;
            const Iter found = _first;
            for (at = _middle; at != _last;)
            {
                ranges::iter_swap(_first, at);
                ++_first;
                ++at;
                if (_first == _middle)
                {
                    _middle = at;
                }
                else if (at == _last)
                {
                    at = _middle;
                }
            }

            return ranges::subrange<Iter>(found, end);
        }
    };

}  // internal

namespace ranges
{

// rotate
//   object: puts the elements from one on before those that precede it.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_rotate_fn rotate{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_ROTATE_HPP
