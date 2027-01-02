/*******************************************************************************
* djinterp [re_std]                                          ranges_for_each.hpp
*
* ranges::for_each:
*   Calls a function with each element, one after another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::for_each, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_for_each.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FOR_EACH_HPP
#define RE_STD_ALGORITHM_RANGES_FOR_EACH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_fun_result.hpp"             // in_fun_result
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_for_each_fn
    //   struct: ranges::for_each.
    struct ranges_for_each_fn
    {
        /**
         * @brief Calls a function with each element, one after another.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and the function.
         */
        template<typename Iter,
                 typename Sent,
                 typename Func,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_called_by<Func, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_fun_result<Iter, Func>
        operator()(
            Iter _first,
            Sent _last,
            Func _func,
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _func,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and the function.
         */
        template<typename Range,
                 typename Func,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_called_by<Func,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_fun_result<ranges::borrowed_iterator_t<Range>, Func>
        operator()(
            Range&& _range,
            Func    _func,
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _func,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and the function.
         */
        template<typename Iter,
                 typename Sent,
                 typename Func,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_fun_result<Iter, Func>
        run(
            Iter  _first,
            Sent  _last,
            Func& _func,
            Proj& _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                re_std::invoke(_func, re_std::invoke(_proj, *_first));
            }

            return { re_std::move(_first), re_std::move(_func) };
        }
    };

}  // internal

namespace ranges
{

// for_each_result
//   type: what ranges::for_each gives.
template<typename Iter,
         typename Func>
using for_each_result = in_fun_result<Iter, Func>;

// for_each
//   object: calls a function with each element, one after another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_for_each_fn for_each{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FOR_EACH_HPP
