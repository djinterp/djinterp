/*******************************************************************************
* re_std [concepts]                                       copy_constructible.hpp
*
* copy_constructible concept header:
*   Type is copy-constructible from every cv/value-category spelling.
*
*   Six conjuncts, testing Type&, const Type& and const Type in both the
* construct and convert directions, on top of move_constructible.  The apparently
* redundant `const Type` (a const PRVALUE) is the one that catches a class whose
* copy constructor takes a non-const reference: such a type is copyable from an
* lvalue but not from a const temporary, and would break as soon as generic code
* passed it through a const-returning function.
*
*   C++20 ONLY - AND THAT IS NOT A GAP.
*   `concept` is a core language keyword with no builtin behind it, so unlike
* re_std's intrinsic-backed traits there is nothing to detect and nothing to
* back-port.  Below C++20 this header is EMPTY rather than degraded: a concept
* that does not exist cannot give a wrong answer, and naming one is an
* immediate, localised compile error.  Test RE_STD_LANG_IS_CPP20_OR_HIGHER, or
* use the trait-shaped equivalents in re_std::type_traits, which reach C++98.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <concepts> at once: it
* includes each header of its folder, concepts/.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/concepts/copy_constructible.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_COPY_CONSTRUCTIBLE_HPP
#define RE_STD_CONCEPTS_COPY_CONSTRUCTIBLE_HPP 1

// re_std — the language-tier probe, and nothing else, before the gate
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "move_constructible.hpp"          // move_constructible
#include "constructible_from.hpp"          // constructible_from
#include "convertible_to.hpp"              // convertible_to


namespace re_std
{

// copy_constructible
//   concept: Type is constructible and convertible from Type&,
// const Type& and const Type, as well as from an rvalue.
template<typename Type>
concept copy_constructible
    =  move_constructible<Type>
    && constructible_from<Type, Type&>       && convertible_to<Type&, Type>
    && constructible_from<Type, const Type&> && convertible_to<const Type&, Type>
    && constructible_from<Type, const Type>  && convertible_to<const Type, Type>;

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_COPY_CONSTRUCTIBLE_HPP
