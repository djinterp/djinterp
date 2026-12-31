/*******************************************************************************
* re_std [memory]                                   make_obj_using_allocator.hpp
*
* an object that has an allocator, made of any arguments:
*   make_obj_using_allocator<T>(allocator, args...) makes a T of args, and gives
* it the allocator if it takes one; a pair's members get it, too. So a function
* that is given an allocator can make what it needs without asking whether the
* type takes one, and where.
*
*   std has it from C++20, and re_std from C++11. Below C++17 the object is
* moved out of the function, and must be one that can be.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_obj_using_allocator, part of re_std's
* <memory>.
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
* path:      /include/re_std/cpp/memory/make_obj_using_allocator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_OBJ_USING_ALLOCATOR_HPP
#define RE_STD_MEMORY_MAKE_OBJ_USING_ALLOCATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../tuple/make_from_tuple.hpp"            // make_from_tuple
    #include "../utility/forward.hpp"                  // forward
    #include "./uses_allocator_construction_args.hpp"  // the function


namespace re_std
{

/**
 * @brief Makes a Type of _args, with an allocator if it takes one (C++20).
 *
 * @param[in] _allocator  the allocator.
 * @param[in] _args       the arguments, forwarded.
 * @return the object.
 */
template<typename    Type,
         typename    Allocator,
         typename... Args>
RE_STD_CONSTEXPR
Type
make_obj_using_allocator(
    const Allocator& _allocator,
    Args&&...        _args
)
{
    return re_std::make_from_tuple<Type>(
        re_std::uses_allocator_construction_args<Type>(
            _allocator,
            re_std::forward<Args>(_args)...));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_MAKE_OBJ_USING_ALLOCATOR_HPP
