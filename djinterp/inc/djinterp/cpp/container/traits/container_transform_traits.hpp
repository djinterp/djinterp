/*******************************************************************************
* djinterp [container]                            container_transform_traits.hpp
*
* The transformability axis: whether a container maps, and what survives.
*   The Transformability axis: whether a container may be transformed -
* rewritten position by position by a map on its element type, every element
* replaced by its image - and what of its anatomy survives. Transformability is
* the twin of Filterability: the same composite alignment of a read capability
* (iterability, to visit each element) and a build capability (mutability, to
* gather the images), exercised now over a map f : tau -> sigma rather than a
* predicate.
*   A type is transformable when mapping is closed up to its element type - the
* image is a container of its shape over sigma (its own type when sigma = tau,
* its constructor rebound to sigma otherwise), which needs both read and build.
* A type that can be read but not grown is a transform source only: it feeds a
* mapping whose result is built in another type. The strategy names the
* strongest realization the type's iterability grants (native, indexed,
* bidirectional, forward, external); the stage names when a mapping may run
* (compile-time, as a functional transformation, or runtime).
*   The weight of the axis is preservation, and it is the exact complement of
* selection's. Because mapping keeps every position and its arrangement but
* rewrites the value at it, it preserves the value-independent anatomy and may
* break the value-dependent: arrangement (order, structure) carries over, and
* size is preserved entirely - both the capacity ceiling and any capacity floor,
* since no count changes - while sortedness need not survive (a map may invert
* an order) and uniqueness need not survive (a non-injective map may collide
* distinct values). Selection keeps sortedness and uniqueness but breaks the
* floor; mapping keeps the floor but breaks sortedness and uniqueness. Each
* keeps what the other drops.
*   These preservation traits are read of a container: arrangement gives
* transform_preserves_order = is_ordered (the result is ordered when the source
* is); size gives ceiling and floor preserved, unconditionally; and sortedness
* and uniqueness are unconditionally not preserved, since the type cannot
* constrain an arbitrary map to be monotone or injective.
*   Result type. transform_result_type<C, Sigma> is the container a mapping into
* Sigma builds. Where C is a simple element-parametric constructor it is rebound
* by rebind_element (its first type argument replaced by Sigma); otherwise - a
* standard container, whose allocator is coupled to its element type, or a non
* type-pack template such as a fixed array - a std::vector<Sigma> is offered
* instead. rebind is confined to this result helper on purpose: the capability,
* strategy, stage, and preservation traits reason about the container alone and
* never form a rebound type, so an element type that cannot be safely rebound
* costs only the precision of the result, never the axis. (This mirrors
* functor.hpp, which likewise keeps rebind out of the functor protocol, mapped
* result types being function-dependent.)
*   Portability. C++11 baseline; `_v` companions degrade with the language, as
* elsewhere.
*   Note (stage source). The stage mirrors filter's is_compile_time(...) form
* but reads the compile-time lifetime from the meta-level lifetime_of rather
* than the container-trait DContainerLifetime, because
* constexpr_container_traits.hpp cannot at present be included alongside
* iterator_category_traits.hpp (the two iterator-category layers define
* overlapping symbols). The two classifiers agree on every container tested;
* swapping in DContainerLifetime is a one-line change once that overlap is
* reconciled.
*
* HOW TO USE
* ----------
*   Include it and ask is_container_transformable, is_transform_source,
* has_native_transform, transform_stage_of and the transform_preserves_* traits,
* or name the image with transform_result_type_t<C, Sigma>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/traits/container_transform_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.02
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAPABILITY DETECTION
    --------------------
2.  STRATEGY (the realization)
    --------------------------
3.  STAGE (when a mapping may run)
    ------------------------------
4.  PRESERVATION (the weight of the axis)
    -------------------------------------
5.  RESULT TYPE AND ELEMENT REBIND
    ------------------------------
6.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_TRANSFORM_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_TRANSFORM_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/trait_detect.hpp"               // D_VOID_T,
                                                     // D_TYPE_TRAIT_VALUE_BOOL
#include "../../meta/lifetime.hpp"                   // lifetime_of,
                                                     // is_compile_time (stage)
#include "./iterable_container_traits.hpp"           // is_iterable_container
                                                     // (read)
#include "./element_relation_traits.hpp"             // element_type_of_t,
                                                     // has_element_type_helper
                                                     // (read)
#include "./read_write_container_traits.hpp"         // build_capable_helper
                                                     // (build)
#include "../iterator/iterator_category_traits.hpp"  // data accessor + iterator
                                                     // category
#include "./ordered_container_traits.hpp"            // is_ordered_container
                                                     // (order)


NS_DJINTERP


//==============================================================================
// 1.  CAPABILITY DETECTION
//==============================================================================

NS_INTERNAL

    // The READ half (has_element_type_helper) is element_relation_traits.hpp's
    // and the BUILD half (build_capable_helper: push_back or insert) is
    // read_write_container_traits.hpp's, shared with the filter axis.

    // native_transform_helper
    //   helper: the container exposes its own transform(map) primitive, taking
    // a value_type(const value_type&) map (the element-preserving
    // representative).
    template<typename Container,
             typename = void>
    struct native_transform_helper : std::false_type {};
    template<typename Container>
    struct native_transform_helper<Container,
        D_VOID_T<decltype(std::declval<const Container&>().transform(
            std::declval<typename Container::value_type(*)(
                const typename Container::value_type&)>()))>>
        : std::true_type {};

NS_END  // internal

// is_transform_source
//   trait: the container can supply elements to a mapping - it is iterable and
// typed (the READ capability), whether or not it can build a result.
template<typename Type>
struct is_transform_source
    : std::integral_constant<bool,
            is_iterable_container<clean_t<Type>>::value
         && internal::has_element_type_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_transform_source)

// is_container_transformable
//   trait: mapping is closed on the container up to its element type - it can
// be read AND can gather the images into a container of its own shape (read
// plus build).
template<typename Type>
struct is_container_transformable
    : std::integral_constant<bool,
            is_transform_source<clean_t<Type>>::value
         && internal::build_capable_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_container_transformable)

// is_transform_input_only
//   trait: the container can feed a mapping but not receive its result - a
// source without the build capability, so transforming it needs an external
// target.
template<typename Type>
struct is_transform_input_only
    : std::integral_constant<bool,
            is_transform_source<clean_t<Type>>::value
         && !internal::build_capable_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_transform_input_only)

// has_native_transform
//   trait: the container exposes a transform(map) member of its own.
template<typename Type>
struct has_native_transform
    : internal::native_transform_helper<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(has_native_transform)


//==============================================================================
// 2.  STRATEGY (the realization)
//==============================================================================

// DTransformStrategy
//   enum: the strongest mapping realization a type's iterability grants. All
// compute the same result; the strategy is realization, not meaning.
enum class DTransformStrategy
{
    native,         // the type's own transform() primitive
    indexed,        // contiguous store: index-based mapping
    bidirectional,  // bidirectional iteration
    forward,        // single-pass forward iteration
    external,       // a source only: gather into a separate result
    unsupported     // not even a source
};

// transform_strategy_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
transform_strategy_name(
    DTransformStrategy _s
) noexcept
{
    return ( _s == DTransformStrategy::native        ? "native"
           : _s == DTransformStrategy::indexed        ? "indexed"
           : _s == DTransformStrategy::bidirectional  ? "bidirectional"
           : _s == DTransformStrategy::forward        ? "forward"
           : _s == DTransformStrategy::external       ? "external"
           :                                            "unsupported" );
}

// DContainerTransformStrategy
//   trait: the mapping strategy for a container - native first, then a
// source-only container maps externally, and a transformable one by the
// strongest category its iterator grants (indexed, bidirectional, forward).
template<typename Type>
struct DContainerTransformStrategy
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DTransformStrategy value =
        ( !is_transform_source<clean_type>::value )
              ? DTransformStrategy::unsupported
      : ( has_native_transform<clean_type>::value )
              ? DTransformStrategy::native
      : ( !is_container_transformable<clean_type>::value )
              ? DTransformStrategy::external
      : ( has_data_accessor<clean_type>::value
       && is_random_access_iterable<clean_type>::value )
              ? DTransformStrategy::indexed
      : ( is_bidirectional_iterable<clean_type>::value )
              ? DTransformStrategy::bidirectional
      :         DTransformStrategy::forward;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DTransformStrategy container_transform_strategy_v =
        DContainerTransformStrategy<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DTransformStrategy container_transform_strategy_v =
        DContainerTransformStrategy<Type>::value;
#endif


//==============================================================================
// 3.  STAGE (when a mapping may run)
//==============================================================================

// DTransformStage
//   enum: the stage at which a container admits mapping. Compile-time mapping
// is a functional transformation over a statically-iterable source; runtime
// mapping runs during execution; none, where the type is not even a source.
enum class DTransformStage
{
    none,
    runtime,
    compile_time
};

// transform_stage_name
constexpr
const char*
transform_stage_name(
    DTransformStage _s
) noexcept
{
    return ( _s == DTransformStage::none         ? "none"
           : _s == DTransformStage::runtime       ? "runtime"
           :                                        "compile_time" );
}

// transform_stage_of
//   trait: the stage a container can be mapped at - compile-time when its data
// are compile-staged (a functional transformation, the map assumed statically
// evaluable), else runtime; none for a non-source.
template<typename Type>
struct transform_stage_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DTransformStage value =
        ( !is_transform_source<clean_type>::value )
              ? DTransformStage::none
      : ( is_compile_time(lifetime_of<clean_type>::value) )
              ? DTransformStage::compile_time
      :         DTransformStage::runtime;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DTransformStage transform_stage_of_v =
        transform_stage_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DTransformStage transform_stage_of_v =
        transform_stage_of<Type>::value;
#endif


//==============================================================================
// 4.  PRESERVATION (the weight of the axis)
//==============================================================================

// transform_preserves_order
//   trait: mapping keeps every position in its place, so the result is ordered
// exactly when the source is.
template<typename Type>
struct transform_preserves_order
    : is_ordered_container<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(transform_preserves_order)

// transform_preserves_size
//   trait: mapping rewrites values but adds and drops no position, so the size
// is unchanged - unconditionally true.
template<typename Type>
struct transform_preserves_size : std::true_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool transform_preserves_size_v = true;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool transform_preserves_size_v = true;
#endif

// transform_preserves_capacity_ceiling
//   trait: the size is unchanged, so a capacity ceiling always survives
// mapping - unconditionally true.
template<typename Type>
struct transform_preserves_capacity_ceiling : std::true_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool transform_preserves_capacity_ceiling_v = true;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool transform_preserves_capacity_ceiling_v = true;
#endif

// transform_preserves_capacity_floor
//   trait: the size is unchanged, so a capacity floor survives too - mapping
// keeps every position, and so cannot empty a container the way selection can.
// Unconditionally true; the exact complement of selection's single asymmetry.
template<typename Type>
struct transform_preserves_capacity_floor : std::true_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool transform_preserves_capacity_floor_v = true;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool transform_preserves_capacity_floor_v = true;
#endif

// transform_preserves_sortedness
//   trait: a map need not be monotone, so it may invert an order - the image
// of a sorted container need not be sorted. Unconditionally false; the type
// cannot constrain an arbitrary map to monotone.
template<typename Type>
struct transform_preserves_sortedness : std::false_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool transform_preserves_sortedness_v = false;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool transform_preserves_sortedness_v = false;
#endif

// transform_preserves_uniqueness
//   trait: a map need not be injective, so distinct values may collide - the
// image of a unique container need not be unique. Unconditionally false; the
// type cannot constrain an arbitrary map to injective.
template<typename Type>
struct transform_preserves_uniqueness : std::false_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool transform_preserves_uniqueness_v = false;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool transform_preserves_uniqueness_v = false;
#endif


//==============================================================================
// 5.  RESULT TYPE AND ELEMENT REBIND
//==============================================================================

NS_INTERNAL

    // is_type_pack_template_helper
    //   helper: whether Container is a specialization of a template all of
    // whose parameters are types - the shape rebind_element can act on.
    template<typename Container>
    struct is_type_pack_template_helper : std::false_type {};
    template<template<typename...> class Tmpl,
             typename...                 Args>
    struct is_type_pack_template_helper<Tmpl<Args...>> : std::true_type {};

    // has_allocator_helper
    //   helper: whether the container couples an allocator to its element type
    // - the mark of a standard container, whose first-argument rebind alone
    // would leave the allocator mistyped.
    template<typename Container,
             typename = void>
    struct has_allocator_helper : std::false_type {};
    // has_allocator_helper specialization
    //   helper: the detected case - selected when the type declares the
    // nested type `allocator_type`.
    template<typename Container>
    struct has_allocator_helper<Container,
        D_VOID_T<typename Container::allocator_type>>
        : std::true_type {};

    // rebind_element_impl
    //   helper: the container's constructor with its FIRST type argument
    // replaced by Sigma; void for a non type-pack template.
    template<typename Container,
             typename Sigma>
    struct rebind_element_impl
    {
        using type = void;
    };
    template<template<typename...> class Tmpl,
             typename    First,
             typename... Rest,
             typename    Sigma>
    struct rebind_element_impl<Tmpl<First, Rest...>, Sigma>
    {
        using type = Tmpl<Sigma, Rest...>;
    };

    // cleanly_rebindable_helper
    //   helper: a type-pack template with no allocator coupling - one whose
    // first-argument rebind yields a well-formed same-shape container.
    template<typename Container>
    struct cleanly_rebindable_helper
        : std::integral_constant<bool,
                is_type_pack_template_helper<Container>::value
             && !has_allocator_helper<Container>::value>
    {};

NS_END  // internal

// rebind_element
//   trait: the container type Container with its element (first type
// argument) replaced by Sigma - Box<int> rebound by double is Box<double>.
// void when Container is not a type-pack template.
template<typename Container,
         typename Sigma>
struct rebind_element
{
    using type =
        typename internal::rebind_element_impl<clean_t<Container>, Sigma>::type;
};

// rebind_element_t
//   type: the carrier of rebind_element - its `::type`, for use where a type
// rather than a value is wanted.
template<typename Container,
         typename Sigma>
using rebind_element_t = typename rebind_element<Container, Sigma>::type;

NS_INTERNAL

    // transform_result_type_helper
    //   helper: the container a mapping into Sigma builds. A source that is a
    // simple element-parametric constructor rebinds to Sigma; any other
    // source - a standard container, or a non type-pack template - builds a
    // std::vector of Sigma; a non-source has no result.
    template<typename Container,
             typename Sigma,
             bool     Source     = is_transform_source<Container>::value,
             bool     Rebindable =
                 internal::cleanly_rebindable_helper<Container>::value>
    struct transform_result_type_helper
    {
        using type = void;
    };

    template<typename Container,
             typename Sigma>
    struct transform_result_type_helper<Container, Sigma, true, true>
    {
        using type =
            typename internal::rebind_element_impl<Container, Sigma>::type;
    };

    template<typename Container,
             typename Sigma>
    struct transform_result_type_helper<Container, Sigma, true, false>
    {
        using type = std::vector<Sigma>;
    };

NS_END  // internal

// transform_result_type
//   trait: the output container type of a mapping of Type into Sigma.
template<typename Type,
         typename Sigma>
struct transform_result_type
{
    using type =
        typename internal::transform_result_type_helper<
            clean_t<Type>, Sigma>::type;
};

// transform_result_type_t
//   type: the carrier of transform_result_type - its `::type`, for use where
// a type rather than a value is wanted.
template<typename Type,
         typename Sigma>
using transform_result_type_t =
    typename transform_result_type<Type, Sigma>::type;


//==============================================================================
// 6.  COMBINED CLASSIFICATION
//==============================================================================

// DContainerTransformClass
//   trait: the assembled Transformability of a container - its capability,
// strategy, stage, and the invariants a mapping preserves (and those it may
// break).
template<typename Type>
struct DContainerTransformClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // capability
    static constexpr bool is_transformable =
        is_container_transformable<clean_type>::value;
    static constexpr bool is_source =
        is_transform_source<clean_type>::value;
    static constexpr bool is_input_only =
        is_transform_input_only<clean_type>::value;
    static constexpr bool has_native =
        has_native_transform<clean_type>::value;

    // realization
    static constexpr DTransformStrategy strategy =
        DContainerTransformStrategy<clean_type>::value;
    static constexpr DTransformStage stage =
        transform_stage_of<clean_type>::value;

    // preservation
    static constexpr bool preserves_order =
        transform_preserves_order<clean_type>::value;
    static constexpr bool preserves_size             = true;
    static constexpr bool preserves_capacity_ceiling = true;
    static constexpr bool preserves_capacity_floor   = true;
    static constexpr bool preserves_sortedness       = false;
    static constexpr bool preserves_uniqueness       = false;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_TRANSFORM_TRAITS_HPP
