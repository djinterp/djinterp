/*******************************************************************************
* re_std [memory]                                   reinterpret_pointer_cast.hpp
*
* reinterpret_pointer_cast function header:
* shared_ptr cast that uses reinterpret_cast on the underlying pointer.
* Use this when you need to bit-pattern-reinterpret a pointer (e.g.
* round-trip through void*) while keeping shared ownership.
*
* in std this was added in C++17. re_std back-ports unconditionally to
* C++11+, since the underlying machinery (the aliasing ctor) is
* available on every C++11+ tier.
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
* path:      /include/re_std/cpp/memory/reinterpret_pointer_cast.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP
#define RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./shared_ptr.hpp"     // shared_ptr
    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Makes a shared_ptr<T> sharing _r's ownership, its pointer
 *        reinterpret_cast from _r's (C++17).
 *
 * @param[in] _r  the shared_ptr to cast.
 * @return the new shared_ptr.
 */
template<typename T,
         typename U>
shared_ptr<T>
reinterpret_pointer_cast(
    const shared_ptr<U>& _r
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<T>::element_type element_type;

    return shared_ptr<T>(_r,
                         reinterpret_cast<element_type*>(_r.get()));
}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes a shared_ptr<T> taking _r's ownership, its pointer
     *        reinterpret_cast from _r's (C++20's rvalue form).
     *
     * @param[in] _r  the shared_ptr to cast, moved from.
     * @return the new shared_ptr.
     */
    template<typename T,
             typename U>
    shared_ptr<T>
    reinterpret_pointer_cast(
        shared_ptr<U>&& _r
    ) RE_STD_NOEXCEPT
    {
        typedef typename shared_ptr<T>::element_type element_type;
        element_type* p = reinterpret_cast<element_type*>(_r.get());

        return shared_ptr<T>(re_std::move(_r),
                             p);
    }

#endif

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_REINTERPRET_POINTER_CAST_HPP
