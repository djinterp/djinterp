/*******************************************************************************
* djinterp [re_std]                                              make_unique.hpp
*
* make_unique, make_unique_for_overwrite:
*   new and unique_ptr in one, so that nothing is lost where something else in
* the same expression throws: make_unique<T>(args) for an object,
* make_unique<T[]>(n) for an array. The forms for_overwrite leave numbers
* without a value, for what is to be written anyway.
*
*   PORTABILITY:
*   From C++11 on, where std has the first from C++14 and the others from C++20;
* in constant expressions from C++20 on, where std has them from C++23.
*
* HOW TO USE
* ----------
*   make_unique<int>(5), make_unique<int[]>(3).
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
* path:      /inc/re_std/cpp/memory/make_unique.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_UNIQUE_HPP
#define RE_STD_MEMORY_MAKE_UNIQUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/forward.hpp"          // forward
#include "./unique_ptr.hpp"                // unique_ptr


namespace re_std
{

/**
 * @brief Makes an object, and what owns it.
 *
 * @param[in] _args  what its constructor is given.
 * @return its owner.
 */
template<typename    Type,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
typename enable_if<!is_array<Type>::value, unique_ptr<Type> >::type
make_unique(
    Args&&... _args
)
{
    return unique_ptr<Type>(new Type(re_std::forward<Args>(_args)...));
}

/**
 * @brief Makes an array whose elements have the value that their type has by
 *        itself, and what owns it.
 *
 * @param[in] _count  how many elements.
 * @return its owner.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP20
typename enable_if<is_unbounded_array<Type>::value, unique_ptr<Type> >::type
make_unique(
    std::size_t _count
)
{
    typedef typename remove_extent<Type>::type element_type;

    return unique_ptr<Type>(new element_type[_count]());
}

// make_unique
//   function: none for an array whose length is in its type.
template<typename    Type,
         typename... Args>
typename enable_if<is_bounded_array<Type>::value>::type
make_unique(
    Args&&...
) = delete;

/**
 * @brief Makes an object without a value where its type has no constructor, and
 *        what owns it.
 *
 * @return its owner.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP20
typename enable_if<!is_array<Type>::value, unique_ptr<Type> >::type
make_unique_for_overwrite()
{
    return unique_ptr<Type>(new Type);
}

/**
 * @brief Makes an array whose elements have no value where their type has no
 *        constructor, and what owns it.
 *
 * @param[in] _count  how many elements.
 * @return its owner.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP20
typename enable_if<is_unbounded_array<Type>::value, unique_ptr<Type> >::type
make_unique_for_overwrite(
    std::size_t _count
)
{
    typedef typename remove_extent<Type>::type element_type;

    return unique_ptr<Type>(new element_type[_count]);
}

// make_unique_for_overwrite
//   function: none for an array whose length is in its type.
template<typename    Type,
         typename... Args>
typename enable_if<is_bounded_array<Type>::value>::type
make_unique_for_overwrite(
    Args&&...
) = delete;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_MAKE_UNIQUE_HPP
