/*******************************************************************************
* re_std [iterator]                                                 iterator.hpp
*
* iterator class header:
*   the `iterator` base class template - DEPRECATED IN C++17, shipped anyway.
*
*   WHY SHIP A DEPRECATED FACILITY.
*   Because re_std's job is compiling existing code. Iterators written before
* C++17 routinely derive from std::iterator to pick up the five member
* typedefs, and that code does not stop existing when the standard deprecates
* the base. Omitting it would make re_std unusable for exactly the C++98-era
* codebases it is aimed at.
*
*   WHY IT WAS DEPRECATED, so the note is useful rather than just a warning:
* deriving publicly to obtain typedefs is fragile. The base is not a real
* interface, its presence perturbs overload resolution and traits like
* is_base_of, and an iterator that inherits five typedefs it does not
* deliberately declare is easy to get subtly wrong - a mutable iterator that
* forgets to override `reference`, for instance. Declaring the five typedefs
* directly is clearer and is what iterator_traits actually reads.
*
*   NOT MARKED [[deprecated]]. The attribute would fire on every use in the
* legacy code this exists to serve, which is noise rather than information -
* the user already cannot change that code, or they would not need re_std.
*
*   STD WAS C++98 (deprecated C++17); re_std IS C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iterator, part of re_std's <iterator>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/iterator/iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_HPP
#define RE_STD_ITERATOR_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits


namespace re_std
{

// iterator
//   struct: supplies the five iterator typedefs to a derived iterator.
template<typename Category,
         typename Type,
         typename Distance = ptrdiff_t,
         typename Pointer = Type*,
         typename Reference = Type&>
struct iterator
{
    // iterator_category
    //   type: Category, the iterator category.
    typedef Category iterator_category;

    // value_type
    //   type: Type, the value type.
    typedef Type value_type;

    // difference_type
    //   type: Distance, the difference type.
    typedef Distance difference_type;

    // pointer
    //   type: Pointer, the pointer type.
    typedef Pointer pointer;

    // reference
    //   type: Reference, the reference type.
    typedef Reference reference;
};

}

#endif  // floor, for now


#endif  // RE_STD_ITERATOR_HPP
