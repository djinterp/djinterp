/*******************************************************************************
* djinterp [re_std]                                          ranges_generate.hpp
*
* ranges::generate:
*   Writes what a function gives, called for each element.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::generate, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_generate.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_GENERATE_HPP
#define RE_STD_ALGORITHM_RANGES_GENERATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"         // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/range_checks.hpp"       // is_input_range and its kin
#include "../ranges/ranges_access.hpp"      // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...
#include "../utility/move.hpp"              // move


namespace re_std
{

namespace internal
{

    // ranges_generate_fn
    //   struct: ranges::generate.
    struct ranges_generate_fn
    {
        /**
         * @brief Writes what a function gives, called for each element.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _func   the function.
         * @return the end.
         */
        template<typename Out,
                 typename Sent,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_any_iterator<Out>,
                         is_sentinel_for<Sent, Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             typename invoke_result<Func&>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out  _first,
            Sent _last,
            Func _func
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last), _func);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _func   the function.
         * @return the end.
         */
        template<typename Range,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_copy_constructible<Func>,
                         is_output_range<Range,
                                         typename invoke_result<
                                             Func&>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&& _range,
            Func    _func
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range), _func);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _func   the function.
         * @return the end.
         */
        template<typename Out,
                 typename Sent,
                 typename Func>
        static RE_STD_CONSTEXPR_CPP14
        Out
        run(
            Out   _first,
            Sent  _last,
            Func& _func
        )
        {
            for (; _first != _last; ++_first)
            {
                *_first = re_std::invoke(_func);
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// generate
//   object: writes what a function gives, called for each element.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_generate_fn generate{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_GENERATE_HPP
