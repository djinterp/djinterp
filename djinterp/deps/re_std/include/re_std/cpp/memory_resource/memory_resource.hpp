/*******************************************************************************
* re_std [memory_resource]                                   memory_resource.hpp
*
* where memory comes from:
*   A memory_resource is an object that gives memory and takes it back, by
* virtual functions, so that what is made of memory, a container above all, need
* not have the kind of it in its type. re_std::pmr::polymorphic_allocator<T> is
* an allocator that asks one.
*
*   A class derived from it says how memory is given (do_allocate), how it is
* taken back (do_deallocate), and which other resource can take back what this
* one gave (do_is_equal). Two resources are equal where each can.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::memory_resource and its comparisons,
* part of re_std's <memory_resource>. std has them from C++17, and re_std at
* every level.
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
* path:      /include/re_std/cpp/memory_resource/memory_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MEMORY_RESOURCE
    ---------------
2.  WHETHER TWO ARE EQUAL
    ---------------------
*/

#ifndef RE_STD_MEMORY_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory/aligned_memory.hpp"  // max_alignment

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace pmr
{


//==============================================================================
// 1.  MEMORY_RESOURCE
//==============================================================================

// memory_resource
//   class: gives memory, and takes it back.
class memory_resource
{
public:
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a resource; there is nothing in one.
     */
    memory_resource() = default;

    /**
     * @brief Copies a resource; there is nothing in one.
     */
    memory_resource(
        const memory_resource&
    ) = default;

    /**
     * @brief Assigns a resource; there is nothing in one.
     *
     * @return *this.
     */
    memory_resource&
    operator=(
        const memory_resource&
    ) = default;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys the resource.
     */
    virtual
    ~memory_resource()
    {}

    /**
     * @brief Gives memory.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment, a power of two; what no type goes
     *                        beyond that comes with the language if not given.
     * @return the memory; throws where there is none.
     */
    RE_STD_NODISCARD
    void*
    allocate(
        std::size_t _bytes,
        std::size_t _alignment = re_std::internal::max_alignment::value
    )
    {
        return do_allocate(_bytes,
                           _alignment);
    }

    /**
     * @brief Takes memory back.
     *
     * @param[in] _memory     the memory, from allocate of this resource or of
     *                        one that is equal.
     * @param[in] _bytes      how much, as allocate was told.
     * @param[in] _alignment  the alignment, as allocate was told.
     */
    void
    deallocate(
        void*       _memory,
        std::size_t _bytes,
        std::size_t _alignment = re_std::internal::max_alignment::value
    )
    {
        do_deallocate(_memory,
                      _bytes,
                      _alignment);

        return;
    }

    /**
     * @brief Tests whether what one of the two gives the other can take back.
     *
     * @param[in] _other  the other resource.
     * @return whether.
     */
    RE_STD_NODISCARD
    bool
    is_equal(
        const memory_resource& _other
    ) const RE_STD_NOEXCEPT
    {
        return do_is_equal(_other);
    }

private:
    // do_allocate, do_deallocate, do_is_equal
    //   function: what a class derived from this one says of the three above.
    virtual
    void*
    do_allocate(
        std::size_t _bytes,
        std::size_t _alignment
    ) = 0;

    virtual
    void
    do_deallocate(
        void*       _memory,
        std::size_t _bytes,
        std::size_t _alignment
    ) = 0;

    virtual
    bool
    do_is_equal(
        const memory_resource& _other
    ) const RE_STD_NOEXCEPT = 0;
};


//==============================================================================
// 2.  WHETHER TWO ARE EQUAL
//==============================================================================

/**
 * @brief Tests whether two resources are one, or say that they are equal.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return whether.
 */
RE_STD_NODISCARD inline
bool
operator==(
    const memory_resource& _a,
    const memory_resource& _b
) RE_STD_NOEXCEPT
{
    return ( (&_a == &_b) ||
             (_a.is_equal(_b)) );
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether two resources are not equal. C++20 makes it of ==.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return whether.
 */
RE_STD_NODISCARD inline
bool
operator!=(
    const memory_resource& _a,
    const memory_resource& _b
) RE_STD_NOEXCEPT
{
    return (!(_a == _b));
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_HPP
