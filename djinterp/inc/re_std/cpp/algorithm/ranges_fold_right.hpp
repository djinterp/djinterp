/*******************************************************************************
* djinterp [re_std]                                        ranges_fold_right.hpp
*
* ranges::fold_right:
*   Calls a function with the last element and a value, then with the one
* before and what it gave, and so on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::fold_right, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_fold_right.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FOLD_RIGHT_HPP
#define RE_STD_ALGORITHM_RANGES_FOLD_RIGHT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"          // invoke
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_folding.hpp"              // fold_step, is_folded
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_fold_right_fn
    //   struct: ranges::fold_right.
    struct ranges_fold_right_fn
    {
        /**
         * @brief Calls a function with the last element and a value, then with
         *        the one before and what it gave, and so on.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _init   the value to begin with.
         * @param[in] _func   the function, called by invoke with the element
         *                    before and what it gave.
         * @return what it gave last; the value where there is no element.
         */
        template<typename Iter,
                 typename Sent,
                 typename Type = iter_value_t<Iter>,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_run<Iter, Sent>,
                         is_folded<flipped<Func>, Type, Iter>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        typename fold_step<flipped<Func>, Type, Iter>::type
        operator()(
            Iter _first,
            Sent _last,
            Type _init,
            Func _func
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _init,
                _func);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _init   the value to begin with.
         * @param[in] _func   the function, called by invoke with the element
         *                    before and what it gave.
         * @return what it gave last; the value where there is no element.
         */
        template<typename Range,
                 typename Type = iter_value_t<ranges::iterator_t<Range>>,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_range<Range>,
                         is_folded<flipped<Func>,
                                   Type,
                                   ranges::iterator_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        typename fold_step<flipped<Func>,
                           Type,
                           ranges::iterator_t<Range> >::type
        operator()(
            Range&& _range,
            Type    _init,
            Func    _func
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _init,
                _func);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _init   the value to begin with.
         * @param[in] _func   the function, called by invoke with the element
         *                    before and what it gave.
         * @return what it gave last; the value where there is no element.
         */
        template<typename Iter,
                 typename Sent,
                 typename Type,
                 typename Func>
        static RE_STD_CONSTEXPR_CPP14
        typename fold_step<flipped<Func>, Type, Iter>::type
        run(
            Iter  _first,
            Sent  _last,
            Type& _init,
            Func& _func
        )
        {
            typedef typename fold_step<flipped<Func>,
                                       Type,
                                       Iter>::type result_type;

            if (_first == _last)
            {
                return result_type(re_std::move(_init));
            }

            Iter at = ranges::next(_first, re_std::move(_last));
            --at;
            result_type value = re_std::invoke(_func, *at, re_std::move(_init));
            while (at != _first)
            {
                --at;
                value = re_std::invoke(_func, *at, re_std::move(value));
            }

            return value;
        }
    };

}  // internal

namespace ranges
{

// fold_right
//   object: calls a function with the last element and a value, then with the
// one before and what it gave, and so on.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_fold_right_fn fold_right{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FOLD_RIGHT_HPP
