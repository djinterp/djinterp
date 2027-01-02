/*******************************************************************************
* re_std [memory]                    uninitialized_construct_using_allocator.hpp
*
* an object that has an allocator, made in room that is there:
*   uninitialized_construct_using_allocator(p, allocator, args...) is
* construct_at(p, args...) with the allocator among the arguments, if the type
* takes one; a pair's members get it, too. It is what polymorphic_allocator does
* for an element of a container.
*
*   std has it from C++20, and re_std from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::uninitialized_construct_using_allocator,
* part of re_std's <memory>.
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
* path:      /include/re_std/cpp/memory/uninitialized_construct_using_allocator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_CONSTRUCT_USING_ALLOCATOR_HPP
#define RE_STD_MEMORY_UNINITIALIZED_CONSTRUCT_USING_ALLOCATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../tuple/apply.hpp"                      // apply
    #include "../utility/forward.hpp"                  // forward
    #include "./construct_at.hpp"                      // construct_at
    #include "./uses_allocator_construction_args.hpp"  // the function


namespace re_std
{

namespace internal
{

    // construct_there
    //   struct: makes a Type of what it is called with, in one place.
    template<typename Type>
    struct construct_there
    {
        // place
        //   member: where.
        Type* place;

        /**
         * @brief Makes it.
         *
         * @param[in] _args  the arguments, forwarded.
         * @return a pointer to it.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        Type*
        operator()(
            Args&&... _args
        ) const
        {
            return re_std::construct_at(place,
                                        re_std::forward<Args>(_args)...);
        }
    };

}  // internal

/**
 * @brief Makes a Type of _args at _place, with an allocator if it takes one
 *        (C++20).
 *
 * @param[in] _place      where, in room that has none there.
 * @param[in] _allocator  the allocator.
 * @param[in] _args       the arguments, forwarded.
 * @return a pointer to the object.
 */
template<typename    Type,
         typename    Allocator,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
Type*
uninitialized_construct_using_allocator(
    Type*            _place,
    const Allocator& _allocator,
    Args&&...        _args
)
{
    return re_std::apply(
        internal::construct_there<Type>{ _place },
        re_std::uses_allocator_construction_args<Type>(
            _allocator,
            re_std::forward<Args>(_args)...));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNINITIALIZED_CONSTRUCT_USING_ALLOCATOR_HPP
