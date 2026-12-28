/*******************************************************************************
* djinterp [re_std]                                         ranges_destroy_n.hpp
*
* ranges::destroy_n:
*   Ends the first so many objects, and leaves their memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::destroy_n, part of re_std's
* <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_destroy_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_DESTROY_N_HPP
#define RE_STD_MEMORY_RANGES_DESTROY_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./destroy_at.hpp"                // destroy_at
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard


namespace re_std
{

namespace internal
{

    // ranges_destroy_n_fn
    //   struct: ranges::destroy_n.
    struct ranges_destroy_n_fn
    {
        /**
         * @brief Ends the first so many objects.
         *
         * @param[in] _first  the first one.
         * @param[in] _count  how many.
         * @return where it stopped.
         */
        template<typename Iter,
                 typename enable_if<
                     conjunction<
                         is_raw_iterator<Iter>,
                         is_nothrow_destructible<iter_value_t<Iter> >>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count
        ) const RE_STD_NOEXCEPT
        {
            for (; _count > 0; --_count)
            {
                re_std::destroy_at(re_std::addressof(*_first));
                ++_first;
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// destroy_n
//   object: ends the first so many objects, and leaves their memory.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_destroy_n_fn destroy_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_DESTROY_N_HPP
