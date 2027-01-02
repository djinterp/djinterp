/*******************************************************************************
* djinterp [re_std]                                        ranges_destroy_at.hpp
*
* ranges::destroy_at:
*   Ends an object, and leaves its memory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::destroy_at, part of re_std's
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
* path:      /inc/re_std/cpp/memory/ranges_destroy_at.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_DESTROY_AT_HPP
#define RE_STD_MEMORY_RANGES_DESTROY_AT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "./destroy_at.hpp"                // destroy_at


namespace re_std
{

namespace internal
{

    // ranges_destroy_at_fn
    //   struct: ranges::destroy_at.
    struct ranges_destroy_at_fn
    {
        /**
         * @brief Ends an object; of an array, each of its elements.
         *
         * @param[in] _place  where it is.
         */
        template<typename Type,
                 typename enable_if<is_nothrow_destructible<Type>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR_CPP20
        void
        operator()(
            Type* _place
        ) const RE_STD_NOEXCEPT
        {
            re_std::destroy_at(_place);

            return;
        }
    };

}  // internal

namespace ranges
{

// destroy_at
//   object: ends an object, and leaves its memory.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_destroy_at_fn destroy_at{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_DESTROY_AT_HPP
