/*******************************************************************************
* re_std [memory]                                       dynamic_pointer_cast.hpp
*
* dynamic_pointer_cast function header:
* shared_ptr cast that uses dynamic_cast on the underlying pointer.
* When the cast fails, the result is an empty shared_ptr.
*
* rvalue overload semantics ([util.smartptr.shared.cast]):
*   On success, ownership is transferred from `r` to the result. On
*   failure, `r` is LEFT UNCHANGED — only successful casts consume the
*   rvalue. This means we must check the cast first, then call the
*   rvalue aliasing ctor only if it succeeded.
*
*
* requires:
*   The pointee type must be polymorphic (have at least one virtual
*   function) for dynamic_cast to work. This is a runtime requirement
*   inherited from C++ itself, not specific to re_std.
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
* path:      /include/re_std/cpp/memory/dynamic_pointer_cast.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP
#define RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./shared_ptr.hpp"     // shared_ptr
    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Makes a shared_ptr<T> sharing _r's ownership, its pointer dynamic_cast
 *        from _r's.
 *
 * @param[in] _r  the shared_ptr to cast.
 * @return the new shared_ptr; empty when the cast fails.
 */
template<typename T,
         typename U>
shared_ptr<T>
dynamic_pointer_cast(
    const shared_ptr<U>& _r
) RE_STD_NOEXCEPT
{
    typedef typename shared_ptr<T>::element_type element_type;
    if (element_type* p = dynamic_cast<element_type*>(_r.get()))
    {
        return shared_ptr<T>(_r,
                             p);
    }

    return shared_ptr<T>();
}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes a shared_ptr<T> taking _r's ownership when the dynamic_cast
     *        succeeds (C++20's rvalue form).
     *
     * @param[in] _r  the shared_ptr to cast, moved from.
     * @return the new shared_ptr; empty, and _r untouched, when the cast fails.
     */
    template<typename T,
             typename U>
    shared_ptr<T>
    dynamic_pointer_cast(
        shared_ptr<U>&& _r
    ) RE_STD_NOEXCEPT
    {
        typedef typename shared_ptr<T>::element_type element_type;
        if (element_type* p = dynamic_cast<element_type*>(_r.get()))
        {
            return shared_ptr<T>(re_std::move(_r),
                                 p);
        }

        // failure: leave _r untouched, return empty.
        return shared_ptr<T>();
    }

#endif

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_DYNAMIC_POINTER_CAST_HPP
