/*******************************************************************************
* djinterp [re_std]                                           coroutine_hash.hpp
*
* hash<coroutine_handle<Promise>> header:
*   Lets a coroutine_handle be a key of a hashed container. Two handles to one
* coroutine hash alike, whatever promise type each was made with, since the hash
* is of the frame's address.
*
*   A HEADER OF ITS OWN, as optional's hash is, so that coroutine_handle.hpp
* does not bring <functional> along.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash<re_std::coroutine_handle<Promise> >,
* part of re_std's <coroutine>. Where the compiler has no coroutines the header
* is empty, and RE_STD_HAS_COROUTINE is 0.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_COROUTINE, which coroutine_traits.hpp finds and a build may
* define to 0 first.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/coroutine/coroutine_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COROUTINE_HASH_HPP
#define RE_STD_COROUTINE_HASH_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./coroutine_traits.hpp"  // RE_STD_HAS_COROUTINE
#include "./coroutine_handle.hpp"  // coroutine_handle
#include "../functional/hash.hpp"  // hash

#if RE_STD_HAS_COROUTINE


namespace re_std
{

// hash<coroutine_handle<Promise>>
//   struct: hash support for a handle.
template<typename Promise>
struct hash<coroutine_handle<Promise> >
{
    // argument_type
    //   type: coroutine_handle<Promise>.
    typedef coroutine_handle<Promise> argument_type;

    // result_type
    //   type: size_t.
    typedef size_t result_type;

    /**
     * @brief Hashes a handle by its coroutine's address.
     *
     * @param[in] _handle  the handle; may be null.
     * @return hash<void*>()(_handle.address()).
     */
    size_t operator()(
        const coroutine_handle<Promise>& _handle
    ) const RE_STD_NOEXCEPT
    {
        return hash<void*>()(_handle.address());
    }
};

}  // re_std

#endif  // RE_STD_HAS_COROUTINE


#endif  // RE_STD_COROUTINE_HASH_HPP
