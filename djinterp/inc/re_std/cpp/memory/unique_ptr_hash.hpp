/*******************************************************************************
* djinterp [re_std]                                          unique_ptr_hash.hpp
*
* hash<unique_ptr<T, D>>:
*   The hash of its pointer, so that a unique_ptr may be a key where a pointer
* may: it is there where that of the pointer is.
*
* HOW TO USE
* ----------
*   hash<unique_ptr<int> >()(p).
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
* path:      /inc/re_std/cpp/memory/unique_ptr_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"          // hash
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "./unique_ptr.hpp"                // unique_ptr


namespace re_std
{

namespace internal
{

    // owned_pointer_hash
    //   struct: hash of a unique_ptr whose pointer has none.
    template<typename Owner,
             typename = void>
    struct owned_pointer_hash
    {
        owned_pointer_hash() = delete;

        owned_pointer_hash(
            const owned_pointer_hash&
        ) = delete;

        owned_pointer_hash&
        operator=(
            const owned_pointer_hash&
        ) = delete;
    };

    // owned_pointer_hash<Owner, enable_if>
    //   struct: hash of one whose pointer has one.
    template<typename Owner>
    struct owned_pointer_hash<
        Owner,
        typename enable_if<is_default_constructible<
            hash<typename Owner::pointer> >::value>::type>
    {
        /**
         * @brief Hashes one.
         *
         * @param[in] _owner  the unique_ptr.
         * @return the hash of its pointer.
         */
        std::size_t
        operator()(
            const Owner& _owner
        ) const noexcept(
            noexcept(hash<typename Owner::pointer>()(_owner.get())))
        {
            return hash<typename Owner::pointer>()(_owner.get());
        }
    };

}  // internal

// hash<unique_ptr<Type, Deleter>>
//   struct: that of the pointer.
template<typename Type,
         typename Deleter>
struct hash<unique_ptr<Type, Deleter> >
    : internal::owned_pointer_hash<unique_ptr<Type, Deleter> >
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_HASH_HPP
