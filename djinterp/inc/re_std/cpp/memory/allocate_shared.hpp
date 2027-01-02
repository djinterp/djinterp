/*******************************************************************************
* djinterp [re_std]                                          allocate_shared.hpp
*
* allocate_shared:
*   make_shared with memory of an allocator, which makes the objects, too, and
* ends them. It is asked for memory once.
*
* HOW TO USE
* ----------
*   allocate_shared<int>(alloc, 5), allocate_shared<int[]>(alloc, 3).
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
* path:      /inc/re_std/cpp/memory/allocate_shared.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATE_SHARED_HPP
#define RE_STD_MEMORY_ALLOCATE_SHARED_HPP 1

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
#include "../utility/forward.hpp"          // forward


namespace re_std
{

/**
 * @brief Makes an object, with memory of an allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @param[in] _args   what its constructor is given.
 * @return the owner.
 */
template<typename    Type,
         typename    Alloc,
         typename... Args>
typename enable_if<!is_array<Type>::value, shared_ptr<Type> >::type
allocate_shared(
    const Alloc& _alloc,
    Args&&...    _args
)
{
    typedef internal::sp_cb_objects<Type, Alloc, Alloc> block;

    internal::sp_control_block_base* control = nullptr;
    typename remove_cv<Type>::type* const object = block::make_one(
        control,
        _alloc,
        re_std::forward<Args>(_args)...);

    return internal::sp_access::made<Type>(object, control);
}

/**
 * @brief Makes an array of so many elements, with memory of an allocator, and
 *        its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @param[in] _count  how many elements.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_unbounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared(
    const Alloc& _alloc,
    std::size_t  _count
)
{
    typedef internal::sp_array<Type, Alloc, Alloc> array;

    return array::make(_alloc, _count, internal::sp_each_by_itself());
}

/**
 * @brief Makes an array of so many elements that are copies of a value, with
 *        memory of an allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @param[in] _count  how many elements.
 * @param[in] _value  the value of each element.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_unbounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared(
    const Alloc&                              _alloc,
    std::size_t                               _count,
    const typename remove_extent<Type>::type& _value
)
{
    typedef internal::sp_array<Type, Alloc, Alloc> array;

    return array::make(_alloc, _count, array::like(_value));
}

/**
 * @brief Makes an array whose length its type says, with memory of an
 *        allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_bounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared(
    const Alloc& _alloc
)
{
    typedef internal::sp_array<Type, Alloc, Alloc> array;

    return array::make(_alloc,
                       extent<Type>::value,
                       internal::sp_each_by_itself());
}

/**
 * @brief Makes one whose elements are copies of a value, with memory of an
 *        allocator, and its first owner.
 *
 * @param[in] _alloc  the allocator.
 * @param[in] _value  the value of each element.
 * @return the owner.
 */
template<typename Type,
         typename Alloc>
typename enable_if<is_bounded_array<Type>::value, shared_ptr<Type> >::type
allocate_shared(
    const Alloc&                              _alloc,
    const typename remove_extent<Type>::type& _value
)
{
    typedef internal::sp_array<Type, Alloc, Alloc> array;

    return array::make(_alloc, extent<Type>::value, array::like(_value));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_ALLOCATE_SHARED_HPP
