/*******************************************************************************
* re_std [memory]                                         uninitialized_fill.hpp
*
* uninitialized_fill function header:
* fill the uninitialised range [_first, _last) by copy-constructing
* each element from _value.
*
* exception safety: strong. Any thrown ctor leads to all already-
* constructed elements being destroyed.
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
* path:      /include/re_std/cpp/memory/uninitialized_fill.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_FILL_HPP
#define RE_STD_MEMORY_UNINITIALIZED_FILL_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std

#if RE_STD_HAS_HEADER_NEW

    // std
    #include <new>  // placement new

    #include "./addressof.hpp"   // addressof
    #include "./destroy_at.hpp"  // destroy_at
    #include "./iter_value.hpp"  // iter_value


namespace re_std
{

/**
 * @brief Copy-constructs _value into each place of the uninitialized storage
 *        [_first, _last).
 *
 * @note    If a constructor throws, the elements already built are destroyed,
 *          in order, and the exception goes on.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 */
template<typename ForwardIt,
         typename T>
void
uninitialized_fill(
    ForwardIt _first,
    ForwardIt _last,
    const T&  _value
)
{
    typedef typename internal::iter_value<ForwardIt>::type element_type;

    ForwardIt current = _first;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            for (; current != _last; ++current)
            {
                ::new (static_cast<void*>(re_std::addressof(*current)))
                    element_type(_value);
            }
        }
        catch (...)
        {
            for (; _first != current; ++_first)
            {
                re_std::destroy_at(re_std::addressof(*_first));
            }
            throw;
        }
    #else
        for (; current != _last; ++current)
        {
            ::new (static_cast<void*>(re_std::addressof(*current)))
                element_type(_value);
        }
    #endif

    return;
}

}  // re_std
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // floor, for now


#endif  // RE_STD_MEMORY_UNINITIALIZED_FILL_HPP
