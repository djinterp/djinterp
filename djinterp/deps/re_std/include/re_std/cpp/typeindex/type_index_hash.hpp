/*******************************************************************************
* re_std [typeindex]                                         type_index_hash.hpp
*
* type_index_hash support header:
*   hash<type_index> specialisation.
*
*   Delegates straight to type_index::hash_code(), which forwards to
* type_info::hash_code() - the value the C++ ABI already computes and
* guarantees is equal for equal types.  Hashing anything else here (the name
* string, say) would be both slower and WRONG on implementations where two
* type_info objects for the same type can have distinct addresses across
* shared-library boundaries but still compare equal; hash_code() is the only
* thing specified to agree with operator==.
*
*   STD IS C++11; re_std IS C++11 - inherits type_index's own floor.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <typeindex>.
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
* path:      /include/re_std/cpp/typeindex/type_index_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_TYPEINDEX_TYPE_INDEX_HASH_HPP
#define RE_STD_TYPEINDEX_TYPE_INDEX_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// hash<type_index> exists where type_index does: C++11, with RTTI
#if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER) &&                                      \
      (RE_STD_HAS_RTTI) )

#include "../type_traits/type_traits.hpp"  // type_traits
#include "../functional/hash.hpp"          // hash
#include "./type_index.hpp"                // type_index


namespace re_std
{

// hash<type_index>
//   struct: hash support for type_index.
template<>
struct hash<type_index>
{
    // argument_type
    //   type: the type hashed (deprecated in C++17, removed in C++20 for std).
    typedef type_index argument_type;

    // result_type
    //   type: the type of a hash (deprecated in C++17, removed in C++20 for
    // std).
    typedef size_t result_type;

    /**
     * @brief Hashes a type_index.
     *
     * @param[in] _value  the type_index.
     * @return _value.hash_code().
     */
    size_t operator()(
        const type_index& _value
    ) const RE_STD_NOEXCEPT
    {
        return _value.hash_code();
    }
};

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPEINDEX_TYPE_INDEX_HASH_HPP
