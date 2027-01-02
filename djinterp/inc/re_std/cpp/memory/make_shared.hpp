/*******************************************************************************
* djinterp [re_std]                                              make_shared.hpp
*
* make_shared:
*   new and shared_ptr in one: the object and what counts its owners are in
* one piece of memory, so that memory is asked for once, and nothing is lost
* where something else in the same expression throws. make_shared<T[]>(n) and
* make_shared<T[N]>() make arrays, whose elements have the value that their
* type has by itself, or are copies of one that is given.
*
* HOW TO USE
* ----------
*   make_shared<int>(5), make_shared<int[]>(3), make_shared<int[3]>(7).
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
* path:      /inc/re_std/cpp/memory/make_shared.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_SHARED_HPP
#define RE_STD_MEMORY_MAKE_SHARED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "./shared_ptr.hpp"                // shared_ptr
#include "./sp_array.hpp"                  // sp_array
#include "./sp_control_block.hpp"          // the blocks that count
#include "../utility/forward.hpp"          // forward


namespace re_std
{

/**
 * @brief Makes an object, and its first owner.
 *
 * @param[in] _args  what its constructor is given.
 * @return the owner.
 */
template<typename    Type,
         typename... Args>
typename enable_if<!is_array<Type>::value, shared_ptr<Type> >::type
make_shared(
    Args&&... _args
)
{
    typedef internal::sp_cb_objects<Type,
                                    internal::sp_by_new,
                                    internal::sp_by_new> block;

    internal::sp_control_block_base* control = nullptr;
    typename remove_cv<Type>::type* const object = block::make_one(
        control,
        internal::sp_by_new(),
        re_std::forward<Args>(_args)...);

    return internal::sp_access::made<Type>(object, control);
}

/**
 * @brief Makes an array of so many elements, and its first owner.
 *
 * @param[in] _count  how many elements.
 * @return the owner.
 */
template<typename Type>
typename enable_if<is_unbounded_array<Type>::value, shared_ptr<Type> >::type
make_shared(
    std::size_t _count
)
{
    typedef internal::sp_array<Type,
                               internal::sp_by_new,
                               internal::sp_by_new> array;

    return array::make(internal::sp_by_new(),
                       _count,
                       internal::sp_each_by_itself());
}

/**
 * @brief Makes an array of so many elements that are copies of a value, and its
 *        first owner.
 *
 * @param[in] _count  how many elements.
 * @param[in] _value  the value of each element.
 * @return the owner.
 */
template<typename Type>
typename enable_if<is_unbounded_array<Type>::value, shared_ptr<Type> >::type
make_shared(
    std::size_t                               _count,
    const typename remove_extent<Type>::type& _value
)
{
    typedef internal::sp_array<Type,
                               internal::sp_by_new,
                               internal::sp_by_new> array;

    return array::make(internal::sp_by_new(), _count, array::like(_value));
}

/**
 * @brief Makes an array whose length its type says, and its first owner.
 *
 * @return the owner.
 */
template<typename Type>
typename enable_if<is_bounded_array<Type>::value, shared_ptr<Type> >::type
make_shared()
{
    typedef internal::sp_array<Type,
                               internal::sp_by_new,
                               internal::sp_by_new> array;

    return array::make(internal::sp_by_new(),
                       extent<Type>::value,
                       internal::sp_each_by_itself());
}

/**
 * @brief Makes one whose elements are copies of a value, and its first owner.
 *
 * @param[in] _value  the value of each element.
 * @return the owner.
 */
template<typename Type>
typename enable_if<is_bounded_array<Type>::value, shared_ptr<Type> >::type
make_shared(
    const typename remove_extent<Type>::type& _value
)
{
    typedef internal::sp_array<Type,
                               internal::sp_by_new,
                               internal::sp_by_new> array;

    return array::make(internal::sp_by_new(),
                       extent<Type>::value,
                       array::like(_value));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_MAKE_SHARED_HPP
