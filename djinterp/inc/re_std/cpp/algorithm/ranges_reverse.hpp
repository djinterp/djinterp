/*******************************************************************************
* djinterp [re_std]                                           ranges_reverse.hpp
*
* ranges::reverse:
*   Turns the elements round, so that the last one is the first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::reverse, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_reverse.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REVERSE_HPP
#define RE_STD_ALGORITHM_RANGES_REVERSE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_reverse_fn
    //   struct: ranges::reverse.
    struct ranges_reverse_fn
    {
        /**
         * @brief Turns the elements round, so that the last one is the first.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_run<Iter, Sent>,
                         is_permutable<Iter>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter _first,
            Sent _last
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last));
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @return the end.
         */
        template<typename Range,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&& _range
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter _first,
            Sent _last
        )
        {
            const Iter end  = ranges::next(_first, re_std::move(_last));
            Iter       last = end;

            while ( (_first != last) &&
                    (_first != --last) )
            {
                ranges::iter_swap(_first, last);
                ++_first;
            }

            return end;
        }
    };

}  // internal

namespace ranges
{

// reverse
//   object: turns the elements round, so that the last one is the first.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_reverse_fn reverse{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REVERSE_HPP
