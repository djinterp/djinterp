/*******************************************************************************
* djinterp [re_std]                                           ranges_destroy.hpp
*
* ranges::destroy:
*   Ends each object of a range, and leaves its memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::destroy, part of re_std's <memory>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_destroy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_DESTROY_HPP
#define RE_STD_MEMORY_RANGES_DESTROY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../algorithm/ranges_requirements.hpp"  // is_input_run and its kin
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./destroy_at.hpp"                // destroy_at
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard


namespace re_std
{

namespace internal
{

    // ranges_destroy_fn
    //   struct: ranges::destroy.
    struct ranges_destroy_fn
    {
        /**
         * @brief Ends each object of a range.
         *
         * @param[in] _first  the first one.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename enable_if<
                     conjunction<
                         is_raw_run<Iter, Sent>,
                         is_nothrow_destructible<iter_value_t<Iter> >>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter _first,
            Sent _last
        ) const RE_STD_NOEXCEPT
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
                         is_raw_range<Range>,
                         is_nothrow_destructible<
                             ranges::range_value_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&& _range
        ) const RE_STD_NOEXCEPT
        {
            return run(ranges::begin(_range), ranges::end(_range));
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first one.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP20
        Iter
        run(
            Iter _first,
            Sent _last
        ) RE_STD_NOEXCEPT
        {
            for (; _first != _last; ++_first)
            {
                re_std::destroy_at(re_std::addressof(*_first));
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// destroy
//   object: ends each object of a range, and leaves its memory.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_destroy_fn destroy{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_DESTROY_HPP
