/*******************************************************************************
* re_std [memory]                                         uninitialized_copy.hpp
*
* uninitialized_copy function header:
* copy elements from [first, last) into raw uninitialized storage at
* d_first, constructing each destination element via copy-construction.
*
* exception safety:
*   strong guarantee. If any element's copy-construction throws, all
*   previously-constructed destination elements are destroyed before
*   the exception propagates.
*
* preconditions:
*   - [d_first, d_first + (last - first)) refers to UNINITIALISED memory
*     (not constructed objects). Calling this on already-constructed
*     storage leaks those objects.
*   - destination memory has appropriate alignment for the value type.
*
* return value:
*   iterator to the past-the-end position in the destination range.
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
* path:      /include/re_std/cpp/memory/uninitialized_copy.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_COPY_HPP
#define RE_STD_MEMORY_UNINITIALIZED_COPY_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std

#if RE_STD_HAS_HEADER_NEW

    // std
    #include <new>  // placement new

    #include "./addressof.hpp"                  // addressof
    #include "./destroy_at.hpp"                 // destroy_at
    #include "../iterator/iterator_traits.hpp"  // iterator_traits


namespace re_std
{

/**
 * @brief Copy-constructs [_first, _last) into the uninitialized storage at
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
uninitialized_copy(
    InputIt   _first,
    InputIt   _last,
    ForwardIt _d_first
)
{
    typedef typename iterator_traits<ForwardIt>::value_type value_type;

    ForwardIt current = _d_first;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            for (; _first != _last; ++_first, (void)++current)
            {
                ::new (static_cast<void*>(re_std::addressof(*current)))
                    value_type(*_first);
            }

            return current;
        }
        catch (...)
        {
            // roll back any constructions that already succeeded.
            for (; _d_first != current; ++_d_first)
            {
                re_std::destroy_at(re_std::addressof(*_d_first));
            }
            throw;
        }
    #else
        // no exception support: any throw from value_type's ctor terminates
        // the program. The loop body is the same.
        for (; _first != _last; ++_first, (void)++current)
        {
            ::new (static_cast<void*>(re_std::addressof(*current)))
                value_type(*_first);
        }

        return current;
    #endif
}

}  // re_std
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // floor, for now


#endif  // RE_STD_MEMORY_UNINITIALIZED_COPY_HPP
