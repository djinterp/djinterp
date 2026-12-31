/*******************************************************************************
* re_std [memory_resource]                                  default_resource.hpp
*
* the resource that is taken where none is named:
*   get_default_resource() finds it, and set_default_resource() sets it. It is
* new_delete_resource() until a program sets another, and is again where it is
* set to null. A polymorphic_allocator, a pool and a monotonic buffer that are
* made without a resource ask for it at that time, and keep what they found.
*
*   Threads may do both at once.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::get_default_resource and
* re_std::pmr::set_default_resource, part of re_std's <memory_resource>. std has
* them from C++17, and re_std at every level.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory_resource/default_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_DEFAULT_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_DEFAULT_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory/atomic_pointer.hpp"  // pointer_load, pointer_exchange
#include "./memory_resource.hpp"         // memory_resource
#include "./new_delete_resource.hpp"     // new_delete_resource


namespace re_std
{

namespace internal
{

    /**
     * @brief Finds the pointer to the default resource.
     *
     * @return it, which is null where that is new_delete_resource().
     */
    inline
    pmr::memory_resource*&
    default_resource() RE_STD_NOEXCEPT
    {
        static pmr::memory_resource* resource = 0;

        return resource;
    }

}  // internal

namespace pmr
{

/**
 * @brief Finds the default resource.
 *
 * @return a pointer to it.
 */
RE_STD_NODISCARD inline
memory_resource*
get_default_resource() RE_STD_NOEXCEPT
{
    memory_resource* const resource = re_std::internal::pointer_load(
        re_std::internal::default_resource());

    return (resource != 0) ? resource : pmr::new_delete_resource();
}

/**
 * @brief Sets the default resource.
 *
 * @param[in] _resource  what it is to be; null for new_delete_resource().
 * @return a pointer to what it was.
 */
inline
memory_resource*
set_default_resource(
    memory_resource* _resource
) RE_STD_NOEXCEPT
{
    memory_resource* const before = re_std::internal::pointer_exchange(
        re_std::internal::default_resource(),
        _resource);

    return (before != 0) ? before : pmr::new_delete_resource();
}

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_DEFAULT_RESOURCE_HPP
