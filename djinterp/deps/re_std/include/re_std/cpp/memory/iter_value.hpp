/*******************************************************************************
* re_std [memory]                                                 iter_value.hpp
*
* minimal iterator-value-type helper for use inside <memory>:
*   internal::iter_value<It>::type yields the value_type associated with
*   iterator type It.
*
* this is NOT iterator_traits. It handles only what the uninitialized_*
* algorithm family needs:
*   - class iterators that expose a value_type member typedef
*   - raw pointers (T*, const T*, T* const, const T* const)
*
* re_std's full iterator_traits will land when <iterator> is implemented;
* at that point this helper will be replaced and code that uses it will
* be updated to depend on the public trait.
*
* the const-pointer specialisations strip top-level const to match
* std::iterator_traits<const T*>::value_type, which is T (not const T).
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_value, part of re_std's <memory>.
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
* path:      /include/re_std/cpp/memory/iter_value.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_ITER_VALUE_HPP
#define RE_STD_MEMORY_ITER_VALUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{
namespace internal
{

// iter_value
//   trait: the value type of an iterator, taken from its value_type member.
template<typename It>
struct iter_value
{
    // type
    //   type: It::value_type.
    typedef typename It::value_type type;
};

// iter_value<T*>
//   trait: the value type of a raw pointer.
template<typename T>
struct iter_value<T*>
{
    // type
    //   type: T.
    typedef T type;
};

// iter_value<const T*>
//   trait: the value type of a raw pointer to const: T, not const T.
template<typename T>
struct iter_value<const T*>
{
    // type
    //   type: T.
    typedef T type;
};

}  // internal
}  // re_std


#endif  // RE_STD_MEMORY_ITER_VALUE_HPP
