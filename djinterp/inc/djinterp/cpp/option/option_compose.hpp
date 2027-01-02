/*******************************************************************************
* djinterp [option]                                           option_compose.hpp
*
*   Fluent idioms for defining an option's surface and folding it into an
* DOptionSet in one expression: the "declare and add" layer over DOption<>
* (option.hpp), DOptionSet<> (option_set.hpp) and the merge engine
* (option_override.hpp). The framework is purely type-level: a DOptionSet
* is an immutable aggregate of DOption<> types, not a mutable container, so
* adding an option in one statement means producing a new set type, the old
* set extended by a newly described option, all at compile time. Nothing
* here mutates; every idiom yields a type.
*
*   It has three layers, each more fluent than the last. DDefopt<Key,
* Args...> defines an option's surface: a thin alias for DOption<Key,
* Args...>, so a call site reads as a declaration rather than a raw
* template instantiation. with_option_t<Set, Key, Args...> defines the
* surface and adds it in one statement, folding DDefopt<Key, Args...> into
* Set under the default policy, DOverrideReplace, a colliding key taking
* the new args; with_option_as_t<Policy, ...> lets the caller name the
* policy. with_options_t<Set, Surfaces...> and compose_options_t<...> fold
* a whole pack of surfaces, or sets, into a base from left to right;
* compose_options_t builds a set up from empty in one declaration.
*
*   Every fold goes through option_set_override, so option_override.hpp's
* whole vocabulary of policies is open - DOverrideReplace, the default,
* DOverrideStrict, value_only_delta, DArgUnionDelta and the rest. The
* default replaces because "add this option" most naturally means "this
* option now holds for this key", over any earlier surface.
*
* HOW TO USE
* ----------
*   using with_width = with_option_t<base_set, k::width, slot_a>; or
* compose_options_t<DDefopt<k::a>, DDefopt<k::b>> from nothing.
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
* path:      /inc/djinterp/cpp/option/option_compose.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.03
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULT OPTIONS
    ---------------
    1.  Default options
         1.  DDefopt
2.  ONE OPTION
    ----------
    1.  One option
         1.  as_set
              1.  as_set_t
         2.  with_option_as_t
         3.  with_option_t
3.  SEVERAL OPTIONS
    ---------------
    1.  Several options
         1.  as_delta_set
         2.  as_delta_set<...>
              1.  as_delta_set_t
         3.  with_options_fold
         4.  with_options_fold<...>
         5.  with_options_as_t
         6.  with_options_t
4.  COMPOSITION
    -----------
    1.  Composition
         1.  compose_options_as_t
         2.  compose_options_t
*/

#ifndef DJINTERP_OPTION_COMPOSE_HPP
#define DJINTERP_OPTION_COMPOSE_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../djinterp.hpp"        // framework root
#include "../meta/override.hpp"   // OverridePolicy
#include "./option.hpp"           // DOption<>
#include "./option_set.hpp"       // DOptionSet<>
#include "./option_override.hpp"  // option_set_override_t, the policies


NS_DJINTERP


//==============================================================================
// 1.  DEFAULT OPTIONS
//==============================================================================

// 1.1    Default options
//------------------------------------------------------------------------------
// 1.1.1
// DDefopt
//   type: defines an option SURFACE.  An intention-revealing alias for
// DOption<Key, Args...> so call sites read as a declaration of the
// surface being described rather than a bare template instantiation.
// Carries no semantics of its own; args remain opaque per option.hpp, and the
// value<> of these examples is an arg type of the program's own.
//
// Usage:
//   using title_surface = DDefopt<window_opt::title, value<"Untitled">>;
template<auto        Key,
         typename... Args>
using DDefopt = DOption<Key, Args...>;


//==============================================================================
// 2.  ONE OPTION
//==============================================================================

NS_INTERNAL

// 2.1    One option
//------------------------------------------------------------------------------
    // 2.1.1
    // as_set
    //   trait: wrap a single surface as a one-element DOptionSet so it
    // can be fed to the merge engine, which speaks only in sets.
    template<typename Surface>
    struct as_set
    {
        using type = DOptionSet<Surface>;
    };

    // 2.1.1.1
    // as_set_t
    //   type: as_set's result.
    template<typename Surface>
    using as_set_t = typename as_set<Surface>::type;

NS_END  // internal

// 2.1.2
// with_option_as_t
//   trait: define the surface DOption<Key, Args...> AND add it to Set
// under an explicit Policy, in one statement.  Yields a new option_set.
// The new surface is the DELTA, so policy hooks (on_both / on_delta_only)
// fire with the fresh surface as the override candidate.
//
// Usage:
//   using s2 = with_option_as_t<DOverrideStrict,
//                               s1, window_opt::title, value<"Untitled">>;
template<D_CONCEPT_PARAM(OverridePolicy) Policy,
         typename                        Set,
         auto                            Key,
         typename...                     Args>
    using with_option_as_t = option_set_override_t<
        Set,
        internal::as_set_t<DDefopt<Key, Args...>>,
        Policy
    >;

// 2.1.3
// with_option_t
//   trait: define the surface AND add it to Set under the default
// policy (DOverrideReplace - a colliding key takes the new surface's
// args).  The common case: "this option now holds for this key."
//
// Usage:
//   using s2 = with_option_t<s1, window_opt::title, value<"Untitled">>;
template<typename    Set,
         auto        Key,
         typename... Args>
using with_option_t = with_option_as_t<DOverrideReplace, Set, Key, Args...>;


//==============================================================================
// 3.  SEVERAL OPTIONS
//==============================================================================

NS_INTERNAL

// 3.1    Several options
//------------------------------------------------------------------------------
    // 3.1.1
    // as_delta_set
    //   trait: normalize one fold input to an option_set.  A surface
    // (DOption<>) becomes a one-element set; an already-formed
    // DOptionSet passes through unchanged.  Lets with_options_fold
    // accept a mixed pack of surfaces and sub-sets uniformly.
    template<typename Entry>
    struct as_delta_set
    {
        using type = DOptionSet<Entry>;
    };

    // 3.1.2
    // as_delta_set<...>
    //   trait: a set, already a delta set, as it is.
    template<typename... Opts>
    struct as_delta_set<DOptionSet<Opts...>>
    {
        using type = DOptionSet<Opts...>;
    };

    // 3.1.2.1
    // as_delta_set_t
    //   type: as_delta_set's result.
    template<typename Entry>
    using as_delta_set_t = typename as_delta_set<Entry>::type;

    // 3.1.3
    // with_options_fold
    //   trait: left fold of Deltas... into Acc under Policy.  Each
    // delta is normalized to a set, then merged via option_set_override.
    template<D_CONCEPT_PARAM(OverridePolicy) Policy,
             typename                        Acc,
             typename...                     Deltas>
    struct with_options_fold
    {
        using type = Acc;
    };

    // 3.1.4
    // with_options_fold<...>
    //   trait: one surface folded in, then the rest.
    template<D_CONCEPT_PARAM(OverridePolicy) Policy,
             typename                        Acc,
             typename                        Head,
             typename...                     Tail>
    struct with_options_fold<Policy, Acc, Head, Tail...>
    {
    private:
        using merged = option_set_override_t<Acc, as_delta_set_t<Head>, Policy>;

    public:
        using type = typename with_options_fold<
            Policy, merged, Tail...>::type;
    };

NS_END  // internal

// 3.1.5
// with_options_as_t
//   trait: fold a pack of already-defined surfaces (and/or sub-sets) into
// Base, left to right, under an explicit Policy.  Later entries win per
// the policy's collision rule.  Yields a new option_set.
template<D_CONCEPT_PARAM(OverridePolicy) Policy,
         typename                        Base,
         typename...                     Surfaces>
using with_options_as_t =
    typename internal::with_options_fold<Policy, Base, Surfaces...>::type;

// 3.1.6
// with_options_t
//   trait: fold a pack of surfaces (and/or sub-sets) into Base under the
// default policy (DOverrideReplace).  The multi-surface counterpart to
// with_option_t.
//
// Usage:
//   using full = with_options_t<base_set, title_surface, size_surface>;
template<typename    Base,
         typename... Surfaces>
using with_options_t = with_options_as_t<DOverrideReplace, Base, Surfaces...>;


//==============================================================================
// 4.  COMPOSITION
//==============================================================================

// 4.1    Composition
//------------------------------------------------------------------------------
// 4.1.1
// compose_options_as_t
//   trait: build a DOptionSet from EMPTY by folding Surfaces... under
// an explicit Policy.  The from-scratch counterpart to with_options_as_t.
template<D_CONCEPT_PARAM(OverridePolicy) Policy,
         typename...                     Surfaces>
using compose_options_as_t =
    with_options_as_t<Policy, DOptionSet<>, Surfaces...>;

// 4.1.2
// compose_options_t
//   trait: build a DOptionSet from EMPTY by folding Surfaces... under
// the default policy (DOverrideReplace) - define every surface and add
// each one, in a single declaration.
//
// Usage:
//   using window_opts = compose_options_t<
//       DDefopt<window_opt::title, value<"Untitled">>,
//       DDefopt<window_opt::width, value<800>>,
//       DDefopt<window_opt::height, value<600>>>;
template<typename... Surfaces>
using compose_options_t = compose_options_as_t<DOverrideReplace, Surfaces...>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_COMPOSE_HPP
