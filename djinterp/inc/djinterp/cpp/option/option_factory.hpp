/*******************************************************************************
* djinterp [option]                                           option_factory.hpp
*
*   Factories for assembling DOption<> values, at the type level
* (make_option_t) and at the value level (make_option()), and key_carrier<>,
* the least bridge that brings a non-type key into a typename pack - for
* option_builder.hpp's partition wrapper, say.
*
*   Nothing here imposes meaning on an option's args. The factory exists
* for three reasons. A flat schema needs to name its keys by a type, since
* the partition wrapper's signature, template<typename...>, takes types
* only; key_carrier<auto> is the framework's bridge, and any type of the
* same shape, a static constexpr ::value member, serves as well. Call sites
* that make an option read like the rest of the framework where the built-in
* DOption<> is the type. And a custom option type, any type meeting
* option.hpp's contract, may follow the same naming - make_my_option_t,
* make_my_option() - with no scaffolding per type: no central customization
* point is needed, because no central caller needs polymorphism over option
* types.
*
* HOW TO USE
* ----------
*   make_option_t<k::width, slot_a> names an option's type;
* make_option<k::width, slot_a>() makes one; key_carrier<k::width> carries a
* key in a typename pack.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; below it, the
* header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_factory.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KEY CARRIER
    ---------------
    1.  The key carrier
         1.  key_carrier
2.  THE OPTION'S TYPE
    -----------------
    1.  The option's type
         1.  make_option_t
3.  MAKING AN OPTION
    ----------------
    1.  Making an option
         1.  make_option
*/

#ifndef DJINTERP_OPTION_FACTORY_HPP
#define DJINTERP_OPTION_FACTORY_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../djinterp.hpp"  // framework root
#include "./option.hpp"     // DOption<>


NS_DJINTERP


//==============================================================================
// 1.  THE KEY CARRIER
//==============================================================================

// 1.1    The key carrier
//------------------------------------------------------------------------------
// 1.1.1
// key_carrier
//   type: minimal NTTP-to-type bridge.  Exposes `::value` (the
// carried key) and `::value_type` (the key's type).
//
//   This is the ONLY framework-provided helper that bridges
// "key as NTTP" and "key as typename slot".  It is NOT an
// option tag - it carries no relationship to the args that
// follow the key in a DOption<>, and the framework never
// inspects what an option carries beyond the key.  Any user-
// defined type exposing the same `static constexpr ::value`
// shape is interchangeable with key_carrier at every call site
// the framework controls.
//
// Usage:
//   key_carrier<my_enum::foo>   // typename slot in a flat schema
template<auto Value>
struct key_carrier
{
    using value_type = decltype(Value);

    static D_CONSTEXPR value_type value = Value;
};


//==============================================================================
// 2.  THE OPTION'S TYPE
//==============================================================================

// 2.1    The option's type
//------------------------------------------------------------------------------
// 2.1.1
// make_option_t
//   type: compile-time option factory.  Yields
// DOption<Key, Args...>.  Stylistic counterpart to the
// runtime factory below; the args are taken verbatim and
// passed straight through to the DOption<> template.
//
//   The framework imposes no shape on Args.  See option.hpp
// for the DOption<> type itself.
template<auto        Key,
         typename... Args>
using make_option_t = DOption<Key, Args...>;


//==============================================================================
// 3.  MAKING AN OPTION
//==============================================================================

// 3.1    Making an option
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The runtime option factory: a value-initialized
 *        DOption<Key, Args...>. The built-in DOption<> is stateless, so this
 *        is mostly a shorthand, and a naming convention's anchor: an option
 *        type that does carry state, a valued_option say, may ship its own
 *        make_X<...>(value) factory, and call sites read alike across option
 *        types. For example:
 *            constexpr auto opt = make_option<my_enum::foo, slot_a, slot_b>();
 *
 * @return the option.
 */
template<auto        Key,
         typename... Args>
D_CONSTEXPR
DOption<Key, Args...>
make_option() noexcept
{
    return DOption<Key, Args...>{};
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_FACTORY_HPP
