/*******************************************************************************
* djinterp [re_std]                                        ranges_generate_n.hpp
*
* ranges::generate_n:
*   Writes what a function gives, called so many times.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::generate_n, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_generate_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_GENERATE_N_HPP
#define RE_STD_ALGORITHM_RANGES_GENERATE_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"         // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"  // is_sized_sentinel_for
#include "../type_traits/type_traits.hpp"   // enable_if, invoke_result, is_...


namespace re_std
{

namespace internal
{

    // ranges_generate_n_fn
    //   struct: ranges::generate_n.
    struct ranges_generate_n_fn
    {
        /**
         * @brief Writes what a function gives, called so many times.
         *
         * @param[in] _first  the first element.
         * @param[in] _count  how many.
         * @param[in] _func   the function.
         * @return where it stopped.
         */
        template<typename Out,
                 typename Func,
                 typename enable_if<
                     conjunction<
                         is_any_iterator<Out>,
                         is_copy_constructible<Func>,
                         is_indirectly_writable<
                             Out,
                             typename invoke_result<Func&>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out                    _first,
            iter_difference_t<Out> _count,
            Func                   _func
        ) const
        {
            for (; _count > 0; --_count)
            {
                *_first = re_std::invoke(_func);
                ++_first;
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// generate_n
//   object: writes what a function gives, called so many times.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_generate_n_fn generate_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_GENERATE_N_HPP
