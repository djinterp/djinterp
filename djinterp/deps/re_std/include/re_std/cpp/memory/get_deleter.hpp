/*******************************************************************************
* re_std [memory]                                                get_deleter.hpp
*
* extract a typed pointer to a shared_ptr's stored deleter:
*   D* d = re_std::get_deleter<D>(_sp);
*
* returns a non-null pointer when:
*   - _sp owns an object via a control block that stores a deleter
*     (i.e. NOT make_shared / allocate_shared, which use type-erased
*     in-place storage with no separate deleter)
*   - the stored deleter's type is exactly D (typeid match — bases /
*     derived deleters do not match)
*
* otherwise returns null. Never throws.
*
*
* requires:
*   <typeinfo> support (RE_STD_HAS_RTTI). If absent, this
*   header is empty — there's no way to compare deleter types without
*   typeid.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /include/re_std/cpp/memory/get_deleter.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_GET_DELETER_HPP
#define RE_STD_MEMORY_GET_DELETER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER && RE_STD_HAS_RTTI

    // std
    #include <typeinfo>  // typeid

    #include "./shared_ptr.hpp"  // shared_ptr


namespace re_std
{

/**
 * @brief Returns the deleter of _p's control block, if it is a D.
 *
 * @param[in] _p  the shared_ptr.
 * @return a pointer to the deleter; null when it is not a D.
 */
template<typename D,
         typename T>
D*
get_deleter(
    const shared_ptr<T>& _p
) RE_STD_NOEXCEPT
{
    return static_cast<D*>(_p._sp_internal_get_deleter(typeid(D)));
}

}  // re_std
#endif  // C++11+ && typeinfo


#endif  // RE_STD_MEMORY_GET_DELETER_HPP
