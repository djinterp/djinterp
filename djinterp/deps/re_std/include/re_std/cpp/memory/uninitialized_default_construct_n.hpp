/*******************************************************************************
* re_std [memory]                          uninitialized_default_construct_n.hpp
*
* uninitialized_default_construct_n function header:
* sized variant of uninitialized_default_construct — default-initialise
* the first _n elements at _first.
*
* return value: past-the-end iterator.
*
* see uninitialized_default_construct.hpp for the semantic difference
* between default-init and value-init.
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
* path:      /include/re_std/cpp/memory/uninitialized_default_construct_n.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
#define RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP 1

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
 * @brief Default-initializes _n objects in the uninitialized storage at _first.
 *
 * @note    If a constructor throws, the elements already built are destroyed,
 *          in order, and the exception goes on.
 *
 * @param[in] _first  the storage.
 * @param[in] _n      how many.
 * @return one past the last object built.
 */
template<typename ForwardIt,
         typename Size>
ForwardIt
uninitialized_default_construct_n(
    ForwardIt _first,
    Size      _n
)
{
    typedef typename internal::iter_value<ForwardIt>::type value_type;

    ForwardIt current = _first;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            for (; _n > 0; ++current, --_n)
            {
                ::new (static_cast<void*>(re_std::addressof(*current)))
                    value_type;
            }

            return current;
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
        for (; _n > 0; ++current, --_n)
        {
            ::new (static_cast<void*>(re_std::addressof(*current))) value_type;
        }

        return current;
    #endif
}

}  // re_std
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // floor, for now


#endif  // RE_STD_MEMORY_UNINITIALIZED_DEFAULT_CONSTRUCT_N_HPP
