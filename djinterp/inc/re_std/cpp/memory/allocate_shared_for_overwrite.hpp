/*******************************************************************************
* djinterp [re_std]                            allocate_shared_for_overwrite.hpp
*
* allocate_shared_for_overwrite:
*   allocate_shared without values where a type has no constructor, for what
* is to be written anyway. The allocator gives the memory; the objects are
* made without it. std has it from C++20.
*
* HOW TO USE
* ----------
*   allocate_shared_for_overwrite<char[]>(alloc, 4096).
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
* path:      /inc/re_std/cpp/memory/allocate_shared_for_overwrite.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATE_SHARED_FOR_OVERWRITE_HPP
#define RE_STD_MEMORY_ALLOCATE_SHARED_FOR_OVERWRITE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "./allocator_traits.hpp"          // allocator_traits
#include "./shared_ptr.hpp"                // shared_ptr
#include "./sp_array.hpp"                  // sp_array
#include "./sp_control_block.hpp"          // the blocks that count


namespace re_std
{

/**
 * @brief Makes an object without a value where its type has no constructor,
 *        with memory of an allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<!is_array<Type>::value, shared_ptr<Type> >::type
allocate_shared_for_overwrite(
    const Alloc& _alloc
)
{
    typedef internal::sp_cb_objects<Type, Alloc, internal::sp_by_new> block;

    internal::sp_control_block_base* control = nullptr;
    typename remove_cv<Type>::type* const object =
        block::make_all(control, _alloc, 1u, internal::sp_each_unmade());

    return internal::sp_access::made<Type>(object, control);
}

/**
 * @brief Makes an array of so many elements without values where their type has
 *        no constructor, with memory of an allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @param[in] _count  how many elements.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_unbounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared_for_overwrite(
    const Alloc& _alloc,
    std::size_t  _count
)
{
    typedef internal::sp_array<Type, Alloc, internal::sp_by_new> array;

    return array::make(_alloc, _count, internal::sp_each_unmade());
}

/**
 * @brief Makes an array whose length its type says without values where their
 *        type has no constructor, with memory of an allocator, and its first
 *        owner.
 *
 * @param[in] _alloc  the allocator.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_bounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared_for_overwrite(
    const Alloc& _alloc
)
{
    typedef internal::sp_array<Type, Alloc, internal::sp_by_new> array;

    return array::make(_alloc, extent<Type>::value, internal::sp_each_unmade());
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_ALLOCATE_SHARED_FOR_OVERWRITE_HPP
