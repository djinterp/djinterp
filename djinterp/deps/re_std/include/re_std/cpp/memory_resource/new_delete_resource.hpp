/*******************************************************************************
* re_std [memory_resource]                               new_delete_resource.hpp
*
* the resource that asks operator new:
*   What new_delete_resource() points to gives memory from ::operator new, at
* any alignment, and gives it back to ::operator delete. It is the default
* resource until a program sets another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::new_delete_resource, part of re_std's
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
* path:      /include/re_std/cpp/memory_resource/new_delete_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_NEW_DELETE_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_NEW_DELETE_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory/aligned_memory.hpp"  // aligned_memory
#include "./lasting_resource.hpp"        // lasting_resource
#include "./memory_resource.hpp"         // memory_resource
#include "./resource_size.hpp"           // resource_size

// std
#include <cstddef>  // size_t
#include <new>      // align_val_t


namespace re_std
{

namespace internal
{

    // new_delete_memory
    //   class: that resource.
    class new_delete_memory
        : public pmr::memory_resource
    {
    private:
        /**
         * @brief Gives memory from ::operator new.
         *
         * @note    That aligns what it gives for an object of the size that it
         *          is asked for. No object of 50 bytes is aligned to 16: for
         *          such a size the alignment is said, or below C++17 the size
         *          rounded up.
         *
         * @param[in] _bytes      how much.
         * @param[in] _alignment  the alignment.
         * @return the memory; throws bad_alloc where there is none.
         */
        virtual
        void*
        do_allocate(
            std::size_t _bytes,
            std::size_t _alignment
        ) RE_STD_OVERRIDE
        {
            if ((_bytes & (_alignment - 1)) == 0)
            {
                return aligned_memory::take(_bytes,
                                            _alignment);
            }

            #if ( defined(__cpp_aligned_new) && (__cpp_aligned_new >= 201606L) )
                return ::operator new(
                    _bytes,
                    static_cast<std::align_val_t>(_alignment));
            #else
                return aligned_memory::take(
                    resource_size::rounded(_bytes,
                                           _alignment),
                    _alignment);
            #endif
        }

        /**
         * @brief Gives it back to ::operator delete.
         *
         * @param[in] _memory     the memory.
         * @param[in] _bytes      how much, as it was taken.
         * @param[in] _alignment  the alignment that it was taken with.
         */
        virtual
        void
        do_deallocate(
            void*       _memory,
            std::size_t _bytes,
            std::size_t _alignment
        ) RE_STD_OVERRIDE
        {
            #if ( defined(__cpp_aligned_new) && (__cpp_aligned_new >= 201606L) )
                if ((_bytes & (_alignment - 1)) != 0)
                {
                    ::operator delete(
                        _memory,
                        static_cast<std::align_val_t>(_alignment));

                    return;
                }
            #else
                (void)_bytes;
            #endif

            aligned_memory::give(_memory,
                                 _alignment);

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
 * @brief Finds the resource that asks ::operator new.
 *
 * @return a pointer to it, the same each time.
 */
RE_STD_NODISCARD inline
memory_resource*
new_delete_resource() RE_STD_NOEXCEPT
{
    return re_std::internal::lasting_resource<
        re_std::internal::new_delete_memory>::get();
}

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_NEW_DELETE_RESOURCE_HPP
