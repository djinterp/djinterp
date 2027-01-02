/*******************************************************************************
* djinterp [re_std]                                     dynamic_pointer_cast.hpp
*
* dynamic_pointer_cast:
*   dynamic_cast for shared_ptr: asks an object whether it is of a derived
* class, and owns it with the others where it is. It is not there without
* RTTI.
*
* HOW TO USE
* ----------
*   if (shared_ptr<derived> d = dynamic_pointer_cast<derived>(b)) *d is there.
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
* path:      /inc/re_std/cpp/memory/dynamic_pointer_cast.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP
#define RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/move.hpp"  // move
#include "./shared_ptr.hpp"     // shared_ptr


namespace re_std
{

#if RE_STD_HAS_RTTI
/**
 * @brief Owns the same as a pointer to a derived class, where the object is
 *        one.
 *
 * @param[in] _other  the other one.
 * @return one that owns the same, or nothing.
 */
template<typename Type,
         typename Given>
shared_ptr<Type>
dynamic_pointer_cast(
    const shared_ptr<Given>& _other
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type element_type;

    element_type* const pointer = dynamic_cast<element_type*>(_other.get());

    return (pointer != nullptr) ? shared_ptr<Type>(_other, pointer)
                                : shared_ptr<Type>();
}

/**
 * @brief The same, and takes the place of the other; where the object is no
 *        such one, that owns it still.
 *
 * @param[in,out] _other  the other one, which has nothing after that.
 * @return one that owns what that did, or nothing.
 */
template<typename Type,
         typename Given>
shared_ptr<Type>
dynamic_pointer_cast(
    shared_ptr<Given>&& _other
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<Type>::element_type element_type;

    element_type* const pointer = dynamic_cast<element_type*>(_other.get());

    return (pointer != nullptr)
           ? shared_ptr<Type>(re_std::move(_other), pointer)
           : shared_ptr<Type>();
}
#endif  // RE_STD_HAS_RTTI

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP
