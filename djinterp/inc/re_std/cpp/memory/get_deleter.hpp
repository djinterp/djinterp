/*******************************************************************************
* djinterp [re_std]                                              get_deleter.hpp
*
* get_deleter:
*   The deleter that a shared_ptr was made with, for who knows its type; null
* for any other type, and for a shared_ptr that was made without one. Without
* RTTI the types are told apart by the address of an object that each of them
* has.
*
* HOW TO USE
* ----------
*   if (my_deleter* d = get_deleter<my_deleter>(p)) d->count is there.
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
* path:      /inc/re_std/cpp/memory/get_deleter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_GET_DELETER_HPP
#define RE_STD_MEMORY_GET_DELETER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./shared_ptr.hpp"  // shared_ptr


namespace re_std
{

/**
 * @brief Gives the deleter of what a shared_ptr owns, where that is of a type.
 *
 * @param[in] _owner  the shared_ptr.
 * @return a pointer to it, as long as something is owned; or null.
 */
template<typename Deleter,
         typename Type>
Deleter*
get_deleter(
    const shared_ptr<Type>& _owner
) RE_STD_NOEXCEPT
{
    internal::sp_control_block_base* const control =
        internal::sp_access::control(_owner);

    return (control != nullptr)
           ? static_cast<Deleter*>(
                     control->get_deleter(internal::sp_type_id_of<Deleter>()))
           : nullptr;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_GET_DELETER_HPP
