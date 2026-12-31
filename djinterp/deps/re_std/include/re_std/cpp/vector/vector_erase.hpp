/*******************************************************************************
* re_std [vector]                                               vector_erase.hpp
*
* erase and erase_if of a vector:
*   every element that is equal to a value, or that a test is true of, goes, and
* the rest close up in their order. Each element moves once at most, where
* erasing them one by one would move the last ones again and again.
*
*   C++20, BACK-PORTED to every level.
*
* HOW TO USE
* ----------
*   Include this header for erase and erase_if of re_std::vector, part of
* re_std's <vector>.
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
* path:      /include/re_std/cpp/vector/vector_erase.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_VECTOR_ERASE_HPP
#define RE_STD_VECTOR_ERASE_HPP 1

// re_std
#include "../../config.hpp"            // RE_STD_* configuration
#include "./vector.hpp"                // vector
#include "../algorithm/remove.hpp"     // remove
#include "../algorithm/remove_if.hpp"  // remove_if


namespace re_std
{

/**
 * @brief Takes every element that a test is true of out of a vector.
 *
 * @param[in,out] _elements   the vector.
 * @param[in]     _predicate  the test: true for an element that goes.
 * @return how many went.
 */
template<typename Type,
         typename Allocator,
         typename Predicate>
RE_STD_CONSTEXPR_CPP20
typename vector<Type, Allocator>::size_type
erase_if(
    vector<Type, Allocator>& _elements,
    Predicate                _predicate
)
{
    typedef typename vector<Type, Allocator>::iterator iterator;

    const typename vector<Type, Allocator>::size_type size = _elements.size();
    const iterator                                    end  = _elements.end();

    _elements.erase(re_std::remove_if(_elements.begin(),
                                      end,
                                      _predicate),
                    end);

    return size - _elements.size();
}

/**
 * @brief Takes every element equal to a value out of a vector.
 *
 * @param[in,out] _elements  the vector.
 * @param[in]     _value     the value; it is not one of the elements.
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
typename vector<Type, Allocator>::size_type
erase(
    vector<Type, Allocator>& _elements,
    const Value&             _value
)
{
    typedef typename vector<Type, Allocator>::iterator iterator;

    const typename vector<Type, Allocator>::size_type size = _elements.size();
    const iterator                                    end  = _elements.end();

    _elements.erase(re_std::remove(_elements.begin(),
                                   end,
                                   _value),
                    end);

    return size - _elements.size();
}

}  // re_std


#endif  // RE_STD_VECTOR_ERASE_HPP
