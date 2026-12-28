/*******************************************************************************
* djinterp [re_std]                                          shared_ptr_hash.hpp
*
* hash<shared_ptr<T>>:
*   The hash of where it points, so that a shared_ptr may be a key where a
* pointer may.
*
* HOW TO USE
* ----------
*   hash<shared_ptr<int> >()(p).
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
* path:      /inc/re_std/cpp/memory/shared_ptr_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SHARED_PTR_HASH_HPP
#define RE_STD_MEMORY_SHARED_PTR_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"  // hash
#include "./shared_ptr.hpp"        // shared_ptr


namespace re_std
{

// hash<shared_ptr<Type>>
//   struct: that of the pointer.
template<typename Type>
struct hash<shared_ptr<Type> >
{
    /**
     * @brief Hashes one.
     *
     * @param[in] _pointer  the pointer.
     * @return the hash of its pointer.
     */
    std::size_t
    operator()(
        const shared_ptr<Type>& _pointer
    ) const RE_STD_NOEXCEPT
    {
        typedef typename shared_ptr<Type>::element_type* pointer;

        return hash<pointer>()(_pointer.get());
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SHARED_PTR_HASH_HPP
