/*******************************************************************************
* re_std [memory]                              uninitialized_value_construct.hpp
*
* uninitialized_value_construct function header:
* value-initialise each element in [_first, _last) — i.e. construct
* each as if by:  ::new (p) value_type();  (with parens)
*
* value-initialisation:
*   - for class types with a user-provided default ctor: runs it
*   - for class types without one: zero-initialises non-static data
*     members and bases, then runs the implicit default ctor
*   - for trivial types: zero-initialises (this is the key difference
*     from default-init)
*
* see uninitialized_default_construct.hpp for the contrast.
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
* path:      /include/re_std/cpp/memory/uninitialized_value_construct.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_VALUE_CONSTRUCT_HPP
#define RE_STD_MEMORY_UNINITIALIZED_VALUE_CONSTRUCT_HPP 1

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
 * @brief Value-initializes objects in the uninitialized storage [_first,
 *        _last).
 *
 * @note    If a constructor throws, the elements already built are destroyed,
 *          in order, and the exception goes on.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
template<typename ForwardIt>
void
uninitialized_value_construct(
    ForwardIt _first,
    ForwardIt _last
)
{
    typedef typename internal::iter_value<ForwardIt>::type value_type;

    ForwardIt current = _first;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            for (; current != _last; ++current)
            {
                // parens after value_type: value-initialisation.
                ::new (static_cast<void*>(re_std::addressof(*current)))
                    value_type();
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
                value_type();
        }
    #endif

    return;
}

}  // re_std
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // floor, for now


#endif  // RE_STD_MEMORY_UNINITIALIZED_VALUE_CONSTRUCT_HPP
