/*******************************************************************************
* djinterp [re_std]                                        ranges_for_each_n.hpp
*
* ranges::for_each_n:
*   Calls a function with each of the first so many elements.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::for_each_n, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_for_each_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FOR_EACH_N_HPP
#define RE_STD_ALGORITHM_RANGES_FOR_EACH_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_fun_result.hpp"             // in_fun_result
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_for_each_n_fn
    //   struct: ranges::for_each_n.
    struct ranges_for_each_n_fn
    {
        /**
         * @brief Calls a function with each of the first so many elements.
         *
         * @param[in] _first  the first element.
         * @param[in] _count  how many.
         * @param[in] _func   the function, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return where it stopped, and the function.
         */
        template<typename Iter,
                 typename Func,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_iterator<Iter>,
                         is_called_by<Func, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_fun_result<Iter, Func>
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count,
            Func                    _func,
            Proj                    _proj = Proj()
        ) const
        {
            for (; _count > 0; --_count)
            {
                re_std::invoke(_func, re_std::invoke(_proj, *_first));
                ++_first;
            }

            return { re_std::move(_first), re_std::move(_func) };
        }
    };

}  // internal

namespace ranges
{

// for_each_n_result
//   type: what ranges::for_each_n gives.
template<typename Iter,
         typename Func>
using for_each_n_result = in_fun_result<Iter, Func>;

// for_each_n
//   object: calls a function with each of the first so many elements.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_for_each_n_fn for_each_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FOR_EACH_N_HPP
