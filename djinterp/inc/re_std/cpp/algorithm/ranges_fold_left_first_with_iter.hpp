/*******************************************************************************
* djinterp [re_std]                         ranges_fold_left_first_with_iter.hpp
*
* ranges::fold_left_first_with_iter:
*   Calls a function with the first element and the second, then with what it
* gave and the next one, and so on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::fold_left_first_with_iter, part of
* re_std's <algorithm>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/algorithm/ranges_fold_left_first_with_iter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FOLD_LEFT_FIRST_WITH_ITER_HPP
#define RE_STD_ALGORITHM_RANGES_FOLD_LEFT_FIRST_WITH_ITER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../optional/optional.hpp"        // optional
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/range_value_t.hpp"     // range_value_t
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_value_result.hpp"           // in_value_result
#include "./ranges_folding.hpp"            // fold_step, is_folded
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_fold_left_first_with_iter_fn
    //   struct: ranges::fold_left_first_with_iter.
    struct ranges_fold_left_first_with_iter_fn
    {
        /**
         * @brief Calls a function with the first element and the second, then
         *        with what it gave and the next one, and so on.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _func   the function, called by invoke with what it gave
         *                    before and the next element.
         * @return the end, and what it gave last, the element where there is
         *         one, or nothing where there is none.
         */
        template<typename Iter,
                 typename Sent,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_first_folded<Func, Iter>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_value_result<
            Iter,
            optional<typename fold_step<Func, iter_value_t<Iter>, Iter>::type> >
        operator()(
            Iter _first,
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
         * @param[in] _func   the function, called by invoke with what it gave
         *                    before and the next element.
         * @return the end, and what it gave last, the element where there is
         *         one, or nothing where there is none.
         */
        template<typename Range,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_first_folded<Func,
                                         ranges::iterator_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_value_result<
            ranges::borrowed_iterator_t<Range>,
            optional<
                typename fold_step<Func,
                                   ranges::range_value_t<Range>,
                                   ranges::iterator_t<Range> >::type> >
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
         * @param[in] _func   the function, called by invoke with what it gave
         *                    before and the next element.
         * @return the end, and what it gave last, the element where there is
         *         one, or nothing where there is none.
         */
        template<typename Iter,
                 typename Sent,
                 typename Func>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_value_result<
            Iter,
            optional<typename fold_step<Func, iter_value_t<Iter>, Iter>::type> >
        run(
            Iter  _first,
            Sent  _last,
            Func& _func
        )
        {
            typedef typename fold_step<Func, iter_value_t<Iter>, Iter>::type
                result_type;

            optional<result_type> value;
            if (_first != _last)
            {
                value.emplace(*_first);
                for (++_first; _first != _last; ++_first)
                {
                    *value =
                        re_std::invoke(_func, re_std::move(*value), *_first);
                }
            }

            return { re_std::move(_first), re_std::move(value) };
        }
    };

}  // internal

namespace ranges
{

// fold_left_first_with_iter_result
//   type: what ranges::fold_left_first_with_iter gives.
template<typename Iter,
         typename Type>
using fold_left_first_with_iter_result = in_value_result<Iter, Type>;

// fold_left_first_with_iter
//   object: calls a function with the first element and the second, then with
// what it gave and the next one, and so on.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_fold_left_first_with_iter_fn
    fold_left_first_with_iter{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FOLD_LEFT_FIRST_WITH_ITER_HPP
