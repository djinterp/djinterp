/*******************************************************************************
* djinterp [container]                                         array_options.hpp
*
* Option aliases and a factory for building DArray from an option pack.
*   Convenience facade for constructing `DArray<...>` instances from a template
* option pack. Three things live here:
*     1. The canonical-form option aliases (`DArrayOptType<T>`,
*        `DArrayOptExtent<N>`).  These wrap the array-specific keys
*        defined in array.hpp into fully-formed `DOption<...>` entries
*        so users do not have to spell out `std::integral_constant`
*        wrappers.
*     2. The trait `array_from_options<...>` and its `_t` alias,
*        which expose the resolved `DArray<...>` instantiation as a
*        public type.  Since `DArray<>` is itself an options-pack
*        primary template, the trait is essentially an identity -
*        but it remains useful as a documentation surface and as a
*        place for future helper logic.
*     3. The factory function `make_array_from_options(...)`, which
*        constructs an array and infers extent from the argument
*        count if no `array_extent_key` is present in the pack.
*   Everything in this header is a thin wrapper over machinery in `array.hpp`
* and `container_options.hpp`; both must be included (they are pulled in
* transitively). No new resolver lives here - axis resolution is owned by
* `internal::DArrayAxesResolver` in array.hpp.
*   Dependencies:
*     djinterp.hpp          - namespace macros, D_CONSTEXPR
*     options/option.hpp    - DOption<...>
*     container_options.hpp - DContainerLifetime,
*                             DContainerIterability, keys,
*                             container_opt_* aliases
*     array.hpp             - DArray<...>, array_type_key,
*                             array_extent_key,
*                             internal::DArrayAxesResolver
*
* HOW TO USE
* ----------
*   Include it and spell an array's element type and extent with
* DArrayOptType<T> and DArrayOptExtent<N>, read the resolved type with
* array_from_options_t, or build one with make_array_from_options(...), which
* infers the extent from the argument count.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/array/array_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.05
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CANONICAL-FORM OPTION ALIASES (array-specific)
    ----------------------------------------------
2.  array_from_options TRAIT
    ------------------------
3.  make_array_from_options FACTORY
    -------------------------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_OPTIONS_HPP
#define DJINTERP_CONTAINER_ARRAY_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::integral_constant
#include <utility>      // std::forward
// djinterp
#include "../../djinterp.hpp"        // framework root
#include "../../option/option.hpp"   // option
#include "../container_options.hpp"  // option, through option.hpp
#include "./array.hpp"               // DArray, array_extent_key, array_type_key


NS_DJINTERP


//==============================================================================
// 1.  CANONICAL-FORM OPTION ALIASES (array-specific)
//==============================================================================
// Convenience aliases that wrap an array-specific axis value into a
// fully-formed `DOption<key, value>`.  For the universal axes (lifetime
// and iterability) use `DContainerOptLifetime<>` and
// `DContainerOptIterability<>` from container_options.hpp.

// DArrayOptType
//   alias: `DOption<array_type_key, Type>` for the element type axis.
template<typename Type>
using DArrayOptType = DOption<array_type_key, Type>;

// DArrayOptExtent
//   alias: `DOption<array_extent_key, integral_constant<size_t, N>>` for the
// static-extent axis.
template<std::size_t N>
using DArrayOptExtent = DOption<array_extent_key,
                                std::integral_constant<std::size_t, N>>;


//==============================================================================
// 2.  array_from_options TRAIT
//==============================================================================

// array_from_options
//   trait: exposes the `DArray<...>` instantiation produced by a given options
// pack as `::type`. Since `DArray<>` is itself options-pack-shaped, this trait
// is almost an identity - but it is useful as a self-documenting alias and as
// an extension point for future post-processing (e.g. sanity checks,
// normalization of the pack).
template<typename... Options>
struct array_from_options
{
    using type = DArray<Options...>;
};

// array_from_options_t
//   type: convenience alias for array_from_options<...>::type.
template<typename... Options>
using array_from_options_t = typename array_from_options<Options...>::type;


//==============================================================================
// 3.  make_array_from_options FACTORY
//==============================================================================

// make_array_from_options
//   factory: constructs an `DArray<...>` from a template option pack and a
// runtime element-initializer pack. When `array_extent_key` is absent from
// `Options...`, the factory injects an extent equal to `sizeof...(Args)` so
// that callers can omit extent altogether and let the argument count drive it
// - mirroring the deduction `make_array` already performs.
//
// Implementation note: the function builds a fresh axes resolver
// with the appropriate fallback extent, looks up which extent would actually
// apply, and instantiates `DArray<...>` with an `DArrayOptExtent<>` injection
// if needed. When the pack already contains an extent option, the user's value
// wins and the injected option is shadowed by `option_list_lookup_t`'s
// first-match rule.
//
// Example (extent deduced from args):
//   auto a = make_array_from_options<DArrayOptType<int>>(1, 2, 3);
//   // a is DArray<DArrayOptType<int>, ...> with extent 3
//
// Example (extent supplied explicitly):
//   auto b = make_array_from_options<
//                DArrayOptType<int>,
//                DArrayOptExtent<8>,
//                DContainerOptLifetime<DContainerLifetime::immutable>>();
//   // b is the immutable, extent-8 array
template<typename... Options,
         typename... Args>
D_CONSTEXPR
DArray<Options...,
      DArrayOptExtent<sizeof...(Args)>>
make_array_from_options(
    Args&&... _args
)
{
    // Append an extent option carrying sizeof...(Args). If the
    // user already supplied an extent, theirs comes first in the pack and
    // `option_list_lookup_t` will return it; the trailing injection becomes
    // unreachable.
    return DArray<Options...,
                 DArrayOptExtent<sizeof...(Args)>>(
        std::forward<Args>(_args)...);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_OPTIONS_HPP
