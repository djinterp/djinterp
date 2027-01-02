/*******************************************************************************
* re_std [forward_list]                                   forward_list_erase.hpp
*
* erase and erase_if of a forward_list:
*   every element that is equal to a value, or that a test is true of, goes; the
* others stay where they are.
*
*   C++20, BACK-PORTED to every level. They are what the list's own remove and
* remove_if do; erase takes a value of any type that an element compares with.
*
* HOW TO USE
* ----------
*   Include this header for erase and erase_if of re_std::forward_list, part of
* re_std's <forward_list>.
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
* path:      /include/re_std/cpp/forward_list/forward_list_erase.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_FORWARD_LIST_ERASE_HPP
#define RE_STD_FORWARD_LIST_ERASE_HPP 1

// re_std
#include "../../config.hpp"               // RE_STD_* configuration
#include "./forward_list.hpp"             // forward_list
#include "../memory/container_nodes.hpp"  // element_is


namespace re_std
{

/**
 * @brief Takes every element that a test is true of out of a list.
 *
 * @param[in,out] _elements   the list.
 * @param[in]     _predicate  the test: true for an element that goes.
 * @return how many went.
 */
template<typename Type,
         typename Allocator,
         typename Predicate>
RE_STD_CONSTEXPR_CPP20
typename forward_list<Type, Allocator>::size_type
erase_if(
    forward_list<Type, Allocator>& _elements,
    Predicate                      _predicate
)
{
    return _elements.remove_if(_predicate);
}

/**
 * @brief Takes every element equal to a value out of a list.
 *
 * @param[in,out] _elements  the list.
 * @param[in]     _value     the value; it may be one of the elements.
 * @return how many went.
 */
template<typename Type,
         typename Allocator,
         typename Value
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
                        = Type
#endif
        >
RE_STD_CONSTEXPR_CPP20
typename forward_list<Type, Allocator>::size_type
erase(
    forward_list<Type, Allocator>& _elements,
    const Value&                   _value
)
{
    return _elements.remove_if(internal::element_is<Value>(_value));
}

}  // re_std


#endif  // RE_STD_FORWARD_LIST_ERASE_HPP
