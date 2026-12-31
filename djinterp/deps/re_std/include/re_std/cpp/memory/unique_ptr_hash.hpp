/*******************************************************************************
* re_std [memory]                                            unique_ptr_hash.hpp
*
* unique_ptr hash support header:
*   re_std::hash specialisation for unique_ptr.
*
*   hash<unique_ptr<T, D>>(p) equals hash<unique_ptr<T,D>::pointer>
* applied to p.get(). Note the key type: it is the DELETER'S pointer
* type, not T*. A deleter that defines a nested `pointer` typedef (a
* fancy pointer, an offset handle) changes what unique_ptr stores, and
* the hash has to follow it - which is why this specialisation names
* unique_ptr<Type, Deleter>::pointer rather than Type*.
*
*   In std this specialisation is CONDITIONALLY enabled - it exists
* only when hash<pointer> is itself enabled. re_std's hash primary
* template is empty rather than deleted, so an unusable pointer type
* already fails at the point of instantiation with a clear error, and
* the extra SFINAE layer would buy nothing here.
*
*   PORTABILITY:
*   std added this in C++11; re_std matches.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <memory>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/memory/unique_ptr_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HASH<UNIQUE_PTR>
    ----------------
*/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include <cstddef>                 // size_t
#include "./unique_ptr.hpp"        // unique_ptr
#include "../functional/hash.hpp"  // hash


namespace re_std
{


//==============================================================================
// 1.  HASH<UNIQUE_PTR>
//==============================================================================

// hash<unique_ptr<Type, Deleter>>
//   class: forwards to hash on the deleter-determined pointer type.
template<typename Type,
         typename Deleter>
struct hash< unique_ptr<Type, Deleter> >
{
    /**
     * @brief Hashes a unique_ptr by the pointer it owns.
     *
     * @param[in] _p  the unique_ptr.
     * @return hash<pointer>()(_p.get()).
     */
    std::size_t operator()(
        const unique_ptr<Type, Deleter>& _p
    ) const
    {
        typedef typename unique_ptr<Type, Deleter>::pointer pointer_type;

        return hash<pointer_type>()(_p.get());
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP
