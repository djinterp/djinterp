/*******************************************************************************
* djinterp [re_std]                                      ranges_construct_at.hpp
*
* ranges::construct_at:
*   Makes an object of what is given, in memory that is there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::construct_at, part of re_std's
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
* path:      /inc/re_std/cpp/memory/ranges_construct_at.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_CONSTRUCT_AT_HPP
#define RE_STD_MEMORY_RANGES_CONSTRUCT_AT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/declval.hpp"  // declval
#include "../utility/forward.hpp"  // forward
#include "./construct_at.hpp"      // construct_at


namespace re_std
{

namespace internal
{

    // ranges_construct_at_fn
    //   struct: ranges::construct_at.
    struct ranges_construct_at_fn
    {
        /**
         * @brief Makes an object of what is given, in memory that is there.
         *
         * @param[in] _place  where.
         * @param[in] _args   what its constructor is given.
         * @return a pointer to it.
         */
        template<typename    Type,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        decltype(re_std::construct_at(re_std::declval<Type*>(),
                                     re_std::declval<Args>()...))
        operator()(
            Type*     _place,
            Args&&... _args
        ) const
        {
            return re_std::construct_at(_place,
                                        re_std::forward<Args>(_args)...);
        }
    };

}  // internal

namespace ranges
{

// construct_at
//   object: makes an object of what is given, in memory that is there.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_construct_at_fn construct_at{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_CONSTRUCT_AT_HPP
