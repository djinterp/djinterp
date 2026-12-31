/*******************************************************************************
* re_std [memory]                                         uninitialized_move.hpp
*
* move elements from [_first, _last) into uninitialised storage at
* _d_first, constructing each destination via move-construction:
*   ::new (p) value_type(re_std::move(*src))
*
* exception safety:
*   strong w.r.t. the destination range — any throw destroys all
*   destination elements already constructed. NOTE: per the standard,
*   any source elements that were moved-from BEFORE the throw remain
*   moved-from. Recovery is the caller's responsibility.
*
* added in std C++17; re_std back-ports to C++11+ (move semantics
* required).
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
* path:      /include/re_std/cpp/memory/uninitialized_move.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_MOVE_HPP
#define RE_STD_MEMORY_UNINITIALIZED_MOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER && RE_STD_HAS_HEADER_NEW

    // std
    #include <new>  // placement new

    #include "./addressof.hpp"      // addressof
    #include "./destroy_at.hpp"     // destroy_at
    #include "./iter_value.hpp"     // iter_value
    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Move-constructs [_first, _last) into the uninitialized storage at
 *        _d_first.
 *
 * @note    If a constructor throws, the elements already built are destroyed,
 *          in order, and the exception goes on.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the storage.
 * @return one past the last element built.
 */
template<typename InputIt,
         typename ForwardIt>
ForwardIt
uninitialized_move(
    InputIt   _first,
    InputIt   _last,
    ForwardIt _d_first
)
{
    typedef typename internal::iter_value<ForwardIt>::type value_type;

    ForwardIt current = _d_first;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            for (; _first != _last; ++_first, (void)++current)
            {
                ::new (static_cast<void*>(re_std::addressof(*current)))
                    value_type(re_std::move(*_first));
            }

            return current;
        }
        catch (...)
        {
            for (; _d_first != current; ++_d_first)
            {
                re_std::destroy_at(re_std::addressof(*_d_first));
            }
            throw;
        }
    #else
        for (; _first != _last; ++_first, (void)++current)
        {
            ::new (static_cast<void*>(re_std::addressof(*current)))
                value_type(re_std::move(*_first));
        }

        return current;
    #endif
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER && RE_STD_HAS_HEADER_NEW


#endif  // RE_STD_MEMORY_UNINITIALIZED_MOVE_HPP
