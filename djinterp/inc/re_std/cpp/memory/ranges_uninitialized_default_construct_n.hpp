/*******************************************************************************
* djinterp [re_std]                 ranges_uninitialized_default_construct_n.hpp
*
* ranges::uninitialized_default_construct_n:
*   Makes an object in the first so many places of raw memory, without a value
* where its type has no constructor.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::uninitialized_default_construct_n,
* part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/ranges_uninitialized_default_construct_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
#define RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_value_t.hpp"    // iter_value_t
#include "../memory/addressof.hpp"         // addressof
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./ranges_raw_memory.hpp"         // is_raw_run, raw_memory_guard
#include "./raw_default.hpp"               // raw_default


namespace re_std
{

namespace internal
{

    // ranges_uninitialized_default_construct_n_fn
    //   struct: ranges::uninitialized_default_construct_n.
    struct ranges_uninitialized_default_construct_n_fn
    {
        /**
         * @brief Makes an object in the first so many places of raw memory,
         *        without a value where its type has no constructor.
         *
         * @param[in] _first  the first place.
         * @param[in] _count  how many.
         * @return where it stopped.
         */
        template<typename Iter,
                 typename enable_if<
                     conjunction<
                         is_raw_place<Iter>,
                         is_default_made<iter_value_t<Iter>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        Iter
        operator()(
            Iter                    _first,
            iter_difference_t<Iter> _count
        ) const
        {
            raw_memory_guard<Iter> guard(_first);

            for (; _count > 0; --_count)
            {
                raw_default(re_std::addressof(*_first));
                ++_first;
            }
            guard.done();

            return _first;
        }
    };

}  // internal

namespace ranges
{

// uninitialized_default_construct_n
//   object: makes an object in the first so many places of raw memory, without
// a value where its type has no constructor.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_uninitialized_default_construct_n_fn
    uninitialized_default_construct_n{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
