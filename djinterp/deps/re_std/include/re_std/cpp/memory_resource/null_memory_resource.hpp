/*******************************************************************************
* re_std [memory_resource]                              null_memory_resource.hpp
*
* the resource that has none:
*   What null_memory_resource() points to throws bad_alloc whatever it is asked
* for. Behind a monotonic_buffer_resource it says that the buffer is all there
* is, and what does not fit into it is an error and not a call of operator new.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::null_memory_resource, part of re_std's
* <memory_resource>. std has it from C++17, and re_std at every level.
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
* path:      /include/re_std/cpp/memory_resource/null_memory_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_NULL_MEMORY_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_NULL_MEMORY_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory/aligned_memory.hpp"  // throw_bad_alloc
#include "./lasting_resource.hpp"        // lasting_resource
#include "./memory_resource.hpp"         // memory_resource

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{

    // null_memory
    //   class: that resource.
    class null_memory
        : public pmr::memory_resource
    {
    private:
        /**
         * @brief Throws bad_alloc, or ends the program where exceptions are
         *        off.
         *
         * @return never.
         */
        virtual
        void*
        do_allocate(
            std::size_t,
            std::size_t
        ) RE_STD_OVERRIDE
        {
            internal::throw_bad_alloc();

            return 0;
        }

        /**
         * @brief Does nothing: there is nothing that it gave.
         */
        virtual
        void
        do_deallocate(
            void*,
            std::size_t,
            std::size_t
        ) RE_STD_OVERRIDE
        {
            return;
        }

        /**
         * @brief Tests whether another resource is this one.
         *
         * @param[in] _other  the other resource.
         * @return whether.
         */
        virtual
        bool
        do_is_equal(
            const pmr::memory_resource& _other
        ) const RE_STD_NOEXCEPT RE_STD_OVERRIDE
        {
            return (this == &_other);
        }
    };

}  // internal

namespace pmr
{

/**
 * @brief Finds the resource that has no memory.
 *
 * @return a pointer to it, the same each time.
 */
RE_STD_NODISCARD inline
memory_resource*
null_memory_resource() RE_STD_NOEXCEPT
{
    return re_std::internal::lasting_resource<
        re_std::internal::null_memory>::get();
}

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_NULL_MEMORY_RESOURCE_HPP
