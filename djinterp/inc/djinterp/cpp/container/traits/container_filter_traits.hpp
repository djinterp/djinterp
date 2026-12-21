/*******************************************************************************
* djinterp [container]                               container_filter_traits.hpp
*
* The filterability axis: whether a container filters, and what survives.
*   The Filterability axis: whether a container may be filtered - reduced to the
* sub-container of elements satisfying a predicate - and what of its anatomy
* survives. Filterability is the composite intrinsic axis: it holds where a read
* capability (iterability, to visit and test) and a build capability
* (mutability, to gather the survivors) align over a predicate on the element
* type.
*   A type is filterable when selection is closed on it - the result is again of
* its type, which needs both read and build. A type that can be read and tested
* but not grown is a filter source only: it feeds a selection whose result is
* built in another type. The strategy names the strongest realization the type's
* iterability grants (native, indexed, bidirectional, forward, external); the
* stage names when a selection may run (compile-time, as a functional selection,
* or runtime).
*   The weight of the axis is preservation. Because selection removes elements
* without reordering or transforming survivors, it preserves the whole anatomy
* of the survivors save one bound: arrangement (order, structure) and sortedness
* carry over, multiplicity can only fall so uniqueness is kept, and the capacity
* ceiling holds since the result is no larger. What it does not preserve is a
* capacity floor - the constant-false predicate empties the container - the
* single invariant selection can break.
*   These preservation traits are read of a container: because selection keeps
* the survivors' arrangement, the result is ordered / sorted / unique exactly
* when the source is (the trait reports that surviving status), the ceiling
* always holds, and a floor never does.
*   Portability. C++11 baseline; `_v` companions degrade with the language, as
* elsewhere.
*
* HOW TO USE
* ----------
*   Include it and ask is_container_filterable, is_filter_source,
* has_native_filter, filter_stage_of and the filter_preserves_* traits, or read
* DContainerFilterClass<C>.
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
* path:      /inc/djinterp/cpp/container/traits/container_filter_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAPABILITY DETECTION
    --------------------
2.  STRATEGY (the realization)
    --------------------------
3.  STAGE (when a selection may run)
    --------------------------------
4.  PRESERVATION (the weight of the axis)
    -------------------------------------
5.  RESULT TYPE
    -----------
6.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_FILTER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_FILTER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/trait_detect.hpp"               // D_VOID_T,
                                                     // D_TYPE_TRAIT_VALUE_BOOL
#include "../../meta/lifetime.hpp"                   // is_compile_time
#include "./constexpr_container_traits.hpp"          // container_lifetime_of
                                                     // (filter stage)
#include "./iterable_container_traits.hpp"           // is_iterable_container
                                                     // (read)
#include "./element_relation_traits.hpp"             // element_type_of_t,
                                                     // has_element_type_helper
                                                     // (read)
#include "./read_write_container_traits.hpp"         // build_capable_helper
                                                     // (build)
#include "./container_multiplicity_traits.hpp"       // is_unique_container
                                                     // (uniqueness)
#include "./bounded_container_traits.hpp"            // is_bounded_container
                                                     // (capacity)
#include "./ordered_container_traits.hpp"            // is_ordered_container
                                                     // (order)
#include "./sorted_container_traits.hpp"             // is_sorted_container
                                                     // (sortedness)
#include "../iterator/iterator_category_traits.hpp"  // is_*_iterable,
                                                     // iterator_category_of
                                                     // (moved here)


NS_DJINTERP


//==============================================================================
// 1.  CAPABILITY DETECTION
//==============================================================================

NS_INTERNAL

    // The READ half (has_element_type_helper) is element_relation_traits.hpp's
    // and the BUILD half (build_capable_helper: push_back or insert) is
    // read_write_container_traits.hpp's, shared with the transform axis.

    // native_filter_helper
    //   helper: the container exposes its own filter(predicate) primitive,
    // taking a bool(const value_type&) test.
    template<typename Container,
             typename = void>
    struct native_filter_helper : std::false_type {};
    template<typename Container>
    struct native_filter_helper<Container,
        D_VOID_T<decltype(std::declval<const Container&>().filter(
            std::declval<bool(*)(const typename Container::value_type&)>()))>>
        : std::true_type {};

NS_END  // internal

// is_filter_source
//   trait: the container can supply elements to a selection - it is iterable
// and typed (the READ capability), whether or not it can build a result.
template<typename Type>
struct is_filter_source
    : std::integral_constant<bool,
            is_iterable_container<clean_t<Type>>::value
         && internal::has_element_type_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_filter_source)

// is_container_filterable
//   trait: selection is closed on the container - it can be read AND can
// gather the survivors into a container of its own type (read plus build).
template<typename Type>
struct is_container_filterable
    : std::integral_constant<bool,
            is_filter_source<clean_t<Type>>::value
         && internal::build_capable_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_container_filterable)

// is_filter_input_only
//   trait: the container can feed a selection but not receive its result - a
// source without the build capability, so filtering it needs an external
// target.
template<typename Type>
struct is_filter_input_only
    : std::integral_constant<bool,
            is_filter_source<clean_t<Type>>::value
         && !internal::build_capable_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_filter_input_only)

// has_native_filter
//   trait: the container exposes a filter(predicate) member of its own.
template<typename Type>
struct has_native_filter
    : internal::native_filter_helper<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(has_native_filter)


//==============================================================================
// 2.  STRATEGY (the realization)
//==============================================================================

// DFilterStrategy
//   enum: the strongest selection realization a type's iterability grants. All
// compute the same result; the strategy is realization, not meaning.
enum class DFilterStrategy
{
    native,         // the type's own filter() primitive
    indexed,        // contiguous store: index-based selection
    bidirectional,  // bidirectional iteration
    forward,        // single-pass forward iteration
    external,       // a source only: gather into a separate result
    unsupported     // not even a source
};

// filter_strategy_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
filter_strategy_name(
    DFilterStrategy _s
) noexcept
{
    return ( _s == DFilterStrategy::native        ? "native"
           : _s == DFilterStrategy::indexed        ? "indexed"
           : _s == DFilterStrategy::bidirectional  ? "bidirectional"
           : _s == DFilterStrategy::forward        ? "forward"
           : _s == DFilterStrategy::external       ? "external"
           :                                         "unsupported" );
}

// DContainerFilterStrategy
//   trait: the selection strategy for a container - native first, then a
// source- only container filters externally, and a filterable one by the
// strongest category its iterator grants (indexed, bidirectional, forward).
template<typename Type>
struct DContainerFilterStrategy
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DFilterStrategy value =
        ( !is_filter_source<clean_type>::value )
              ? DFilterStrategy::unsupported
      : ( has_native_filter<clean_type>::value )
              ? DFilterStrategy::native
      : ( !is_container_filterable<clean_type>::value )
              ? DFilterStrategy::external
      : ( has_data_accessor<clean_type>::value
       && is_random_access_iterable<clean_type>::value )
              ? DFilterStrategy::indexed
      : ( is_bidirectional_iterable<clean_type>::value )
              ? DFilterStrategy::bidirectional
      :         DFilterStrategy::forward;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DFilterStrategy container_filter_strategy_v =
        DContainerFilterStrategy<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DFilterStrategy container_filter_strategy_v =
        DContainerFilterStrategy<Type>::value;
#endif


//==============================================================================
// 3.  STAGE (when a selection may run)
//==============================================================================

// DFilterStage
//   enum: the stage at which a container admits selection. Compile-time
// selection is a functional selection over a statically-iterable source;
// runtime selection runs during execution; none, where the type is not even a
// source.
enum class DFilterStage
{
    none,
    runtime,
    compile_time
};

// filter_stage_name
constexpr
const char*
filter_stage_name(
    DFilterStage _s
) noexcept
{
    return ( _s == DFilterStage::none         ? "none"
           : _s == DFilterStage::runtime       ? "runtime"
           :                                     "compile_time" );
}

// filter_stage_of
//   trait: the stage a container can be selected at - compile-time when its
// data are compile-staged (a functional selection, the predicate assumed
// statically evaluable), else runtime; none for a non-source.
template<typename Type>
struct filter_stage_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DFilterStage value =
        ( !is_filter_source<clean_type>::value )
              ? DFilterStage::none
      : ( is_compile_time(container_lifetime_of<clean_type>::value) )
              ? DFilterStage::compile_time
      :         DFilterStage::runtime;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DFilterStage filter_stage_of_v =
        filter_stage_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DFilterStage filter_stage_of_v =
        filter_stage_of<Type>::value;
#endif


//==============================================================================
// 4.  PRESERVATION (the weight of the axis)
//==============================================================================

// filter_preserves_order
//   trait: selection keeps the survivors' arrangement, so the result is
// ordered exactly when the source is.
template<typename Type>
struct filter_preserves_order
    : is_ordered_container<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(filter_preserves_order)

// filter_preserves_sortedness
//   trait: a sub-enumeration of a monotone enumeration is monotone, so the
// result is sorted exactly when the source is.
template<typename Type>
struct filter_preserves_sortedness
    : is_sorted_container<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(filter_preserves_sortedness)

// filter_preserves_uniqueness
//   trait: multiplicity can only fall under selection, so uniqueness is kept -
// the result is unique exactly when the source is.
template<typename Type>
struct filter_preserves_uniqueness
    : is_unique_container<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(filter_preserves_uniqueness)

// filter_preserves_capacity_ceiling
//   trait: the result is no larger than the source, so a capacity ceiling
// always survives selection - unconditionally true.
template<typename Type>
struct filter_preserves_capacity_ceiling : std::true_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool filter_preserves_capacity_ceiling_v = true;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool filter_preserves_capacity_ceiling_v = true;
#endif

// filter_preserves_capacity_floor
//   trait: the constant-false predicate empties the container, so no positive
// lower bound on size survives - unconditionally false. The single asymmetry.
template<typename Type>
struct filter_preserves_capacity_floor : std::false_type {};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr bool filter_preserves_capacity_floor_v = false;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool filter_preserves_capacity_floor_v = false;
#endif


//==============================================================================
// 5.  RESULT TYPE
//==============================================================================

NS_INTERNAL

    // filter_result_type_helper
    //   helper: the container a selection builds. A filterable type selects
    // into its own type; a source-only type into a std::vector of its
    // value_type.
    template<typename Container,
             bool     Filterable = is_container_filterable<Container>::value,
             bool     InputOnly  = is_filter_input_only<Container>::value>
    struct filter_result_type_helper
    {
        using type = void;
    };

    template<typename Container>
    struct filter_result_type_helper<Container, true, false>
    {
        using type = Container;
    };

    template<typename Container>
    struct filter_result_type_helper<Container, false, true>
    {
        using type = std::vector<typename Container::value_type>;
    };

NS_END  // internal

// filter_result_type
//   trait: the output container type of a selection over Type.
template<typename Type>
struct filter_result_type
{
    using type =
        typename internal::filter_result_type_helper<clean_t<Type>>::type;
};

// filter_result_type_t
//   type: the carrier of filter_result_type - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Type>
using filter_result_type_t = typename filter_result_type<Type>::type;


//==============================================================================
// 6.  COMBINED CLASSIFICATION
//==============================================================================

// DContainerFilterClass
//   trait: the assembled Filterability of a container - its capability,
// strategy, stage, and the invariants a selection preserves.
template<typename Type>
struct DContainerFilterClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // capability
    static constexpr bool is_filterable =
        is_container_filterable<clean_type>::value;
    static constexpr bool is_source =
        is_filter_source<clean_type>::value;
    static constexpr bool is_input_only =
        is_filter_input_only<clean_type>::value;
    static constexpr bool has_native =
        has_native_filter<clean_type>::value;

    // realization
    static constexpr DFilterStrategy strategy =
        DContainerFilterStrategy<clean_type>::value;
    static constexpr DFilterStage stage =
        filter_stage_of<clean_type>::value;

    // preservation
    static constexpr bool preserves_order =
        filter_preserves_order<clean_type>::value;
    static constexpr bool preserves_sortedness =
        filter_preserves_sortedness<clean_type>::value;
    static constexpr bool preserves_uniqueness =
        filter_preserves_uniqueness<clean_type>::value;
    static constexpr bool preserves_capacity_ceiling = true;
    static constexpr bool preserves_capacity_floor   = false;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_FILTER_TRAITS_HPP
