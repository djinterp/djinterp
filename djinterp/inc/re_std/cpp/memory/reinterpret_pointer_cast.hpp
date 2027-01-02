/*******************************************************************************
* djinterp [re_std]                                 reinterpret_pointer_cast.hpp
*
* reinterpret_pointer_cast:
*   reinterpret_cast for shared_ptr: owns the same object, and counts with the
* others. std has it from C++17.
*
* HOW TO USE
* ----------
*   shared_ptr<derived> d = reinterpret_pointer_cast<derived>(b);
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
* path:      /inc/re_std/cpp/memory/reinterpret_pointer_cast.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP
#define RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/move.hpp"  // move
#include "./shared_ptr.hpp"     // shared_ptr


namespace re_std
{

/**
 * @brief Owns the same as a pointer to another type, by a reinterpret_cast of
 *        where it points.
 *
 * @param[in] _other  the other one.
 * @return one that owns the same.
 */
template<typename Type,
         typename Given>
shared_ptr<Type>
reinterpret_pointer_cast(
    const shared_ptr<Given>& _other
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type element_type;

    element_type* const pointer = reinterpret_cast<element_type*>(_other.get());

    return shared_ptr<Type>(_other, pointer);
}

/**
 * @brief The same, and takes the place of the other.
 *
 * @param[in,out] _other  the other one, which has nothing after that.
 * @return one that owns what that did.
 */
template<typename Type,
         typename Given>
shared_ptr<Type>
reinterpret_pointer_cast(
    shared_ptr<Given>&& _other
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type element_type;

    element_type* const pointer = reinterpret_cast<element_type*>(_other.get());

    return shared_ptr<Type>(re_std::move(_other), pointer);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP
