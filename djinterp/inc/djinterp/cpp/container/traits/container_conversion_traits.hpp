/*******************************************************************************
* djinterp [container]                           container_conversion_traits.hpp
*
* How a conversion from one container type to another stands.
*   Conversion - the carrying of a container of one type to another - is an
* operation founded on comparison: it is classified by the content level it
* preserves and by its definedness, exactly the readings of the comparison
* model. This module reads a From -> To pair off the comparison profile and the
* element relation and says how the conversion stands.
*   Four tiers, coarsest work to greatest, the maximum concern the pair raises:
*     view         a reinterpretation - no data moves. From already offers
*                  everything To asks: the same elements, the same content level
*                  and backing shape, a discipline no weaker (dropping a
*                  restriction is free). A stronger thing read through a weaker
*                  interface.
*     constructive data moves but is preserved - an O(n)/O(n log n) build. A
*                  differing backing (vector to list), a converting element
*                  copy, or a lossless invariant added (unsorted to sorted, by
*                  the monotone enumeration of Order). Total, and faithful at
*                  the level the two share.
*     lossy        the conversion forgets - it factors through a strict
*                  coarsening. The canonical quotients: forget order (a sequence
*                  to a multiset), forget multiplicity (a multiset to a set,
*                  i.e. deduplication). Adding a capacity bound is the guarded
*                  case - defined only where the count already fits.
*     structural   a topology change - flat <-> hierarchical - a full
*                  reconstruction, not a level of the flat content hierarchy.
*   The tier obeys the discipline order of the model: a move toward a weaker
* overlay is total and lossless (view or constructive), a move toward a stronger
* one is guarded (constructive, where the invariant holds) or collapsing
* (lossy).
*   Reliability. "No data moves" needs the backing shape, which the profile
* alone does not carry - a vector and a list share a profile yet differ in
* layout. View therefore additionally requires an identical sequential layout,
* the framework's backing-shape proxy; the distinction is a type-level
* approximation, honest at the sequence layouts and conservative elsewhere.
*   Portability. C++11 baseline; `_v` companions degrade with the language, as
* elsewhere.
*
* HOW TO USE
* ----------
*   Include it and ask conversion_tier_of<From, To>, is_view_conversion,
* is_lossless_conversion, is_lossy_conversion and the rest, or read
* DConversionClass<From, To>.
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
* path:      /inc/djinterp/cpp/container/traits/container_conversion_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONVERSION TIER
    ---------------
2.  CONSTRUCTION-PATH DETECTION
    ---------------------------
3.  PER-CONCERN ANALYSIS
    --------------------
4.  CONVERSION CLASSIFICATION
    -------------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_CONVERSION_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_CONVERSION_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <iterator>     // std::begin, std::end
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../meta/trait_detect.hpp"        // D_VOID_T, detection macros
#include "./container_comparison_traits.hpp"  // profile: native level,
                                              // refinement
#include "./element_relation_traits.hpp"      // elements_same /
                                              // elements_convertible
#include "./bounded_container_traits.hpp"     // is_bounded_container (capacity)
#include "./ordered_container_traits.hpp"     // sequential_layout_of


NS_DJINTERP


//==============================================================================
// 1.  CONVERSION TIER
//==============================================================================

// DConversionTier
//   enum: the cost/loss class of a conversion - the greatest concern the pair
// raises. Ordered by severity; `none` is off the scale (no conversion exists).
enum class DConversionTier
{
    view,           // zero-cost reinterpretation
    constructive,   // O(n) / O(n log n), data preserved
    lossy,          // data forgotten (a coarsening, or a capacity clamp)
    structural,     // topology change (flat <-> hierarchical)
    none            // no conversion path
};

// conversion_tier_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
conversion_tier_name(
    DConversionTier _t
) noexcept
{
    return ( _t == DConversionTier::view         ? "view"
           : _t == DConversionTier::constructive ? "constructive"
           : _t == DConversionTier::lossy        ? "lossy"
           : _t == DConversionTier::structural   ? "structural"
           :                                       "none" );
}


//==============================================================================
// 2.  CONSTRUCTION-PATH DETECTION
//==============================================================================

NS_INTERNAL

    // range_constructible_helper
    //   helper: To can be built from From's iterator range, To(begin, end).
    template<typename To,
             typename From,
             typename = void>
    struct range_constructible_helper : std::false_type
    {};

    // range_constructible_helper specialization
    //   helper: the detected case - selected when the type exposes the
    // expression `To(...)`.
    template<typename To,
             typename From>
    struct range_constructible_helper<To, From,
        D_VOID_T<decltype(To(
            std::begin(std::declval<const From&>()),
            std::end  (std::declval<const From&>())))>> : std::true_type
    {};

    // range_insertable_helper
    //   helper: To accepts From's range through insert(begin, end).
    template<typename To,
             typename From,
             typename = void>
    struct range_insertable_helper : std::false_type
    {};

    // range_insertable_helper specialization
    //   helper: the detected case - selected when the type exposes the member
    // function `insert()`.
    template<typename To,
             typename From>
    struct range_insertable_helper<To, From,
        D_VOID_T<decltype(std::declval<To&>().insert(
            std::begin(std::declval<const From&>()),
            std::end  (std::declval<const From&>())))>> : std::true_type
    {};

NS_END  // internal

// is_range_constructible
//   trait: To can be constructed from From's range, To(begin, end).
template<typename From,
         typename To>
struct is_range_constructible
    : std::integral_constant<bool,
            ( is_iterable_container<clean_t<From>>::value &&
              internal::range_constructible_helper<
                clean_t<To>, clean_t<From>>::value )>
{};

// is_range_insertable
//   trait: To accepts From's range through insert(begin, end).
template<typename From,
         typename To>
struct is_range_insertable
    : std::integral_constant<bool,
            ( is_iterable_container<clean_t<From>>::value &&
              internal::range_insertable_helper<
                clean_t<To>, clean_t<From>>::value )>
{};

// has_constructive_path
//   trait: some data-preserving construction of To from From exists.
template<typename From,
         typename To>
struct has_constructive_path
    : std::integral_constant<bool,
            ( is_range_constructible<From, To>::value ||
              is_range_insertable<From, To>::value )>
{};


//==============================================================================
// 3.  PER-CONCERN ANALYSIS
//==============================================================================

// elements_compatible
//   trait: From's elements are the same as, or convertible to, To's - the
// prerequisite of any conversion.
template<typename From,
         typename To>
struct elements_compatible
    : std::integral_constant<bool,
            ( elements_same_type<From, To>::value ||
              elements_convertible<From, To>::value )>
{};

NS_INTERNAL

    // static_extent_helper
    //   helper: a type's compile-time extent, where it has one: a constant
    // `extent` member (djinterp's convention), else std::tuple_size
    // (std::array). `present` says whether there is one.
    template<typename Type,
             typename = void>
    struct static_extent_tuple_helper
    {
        static constexpr bool        present = false;
        static constexpr std::size_t value   = 0;
    };

    // static_extent_tuple_helper specialization
    //   helper: the std::tuple_size case.
    template<typename Type>
    struct static_extent_tuple_helper<Type,
        D_VOID_T<std::integral_constant<std::size_t,
                     std::tuple_size<Type>::value>>>
    {
        static constexpr bool        present = true;
        static constexpr std::size_t value   = std::tuple_size<Type>::value;
    };

    template<typename Type,
             typename = void>
    struct static_extent_helper
        : static_extent_tuple_helper<Type>
    {};

    // static_extent_helper specialization
    //   helper: the constant `extent` member case.
    template<typename Type>
    struct static_extent_helper<Type,
        D_VOID_T<std::integral_constant<std::size_t,
                     static_cast<std::size_t>(Type::extent)>>>
    {
        static constexpr bool        present = true;
        static constexpr std::size_t value   =
            static_cast<std::size_t>(Type::extent);
    };

    // static_extents_agree
    //   helper: false only when both types have a compile-time extent and the
    // two differ.  Two arrays of different length share a layout (a shape),
    // so the view predicate needs this as well: reading a 3-element array as a
    // 64-element one overruns it.
    template<typename From,
             typename To>
    struct static_extents_agree
        : std::integral_constant<bool,
              !( static_extent_helper<clean_t<From>>::present  &&
                 static_extent_helper<clean_t<To>>::present    &&
                 ( static_extent_helper<clean_t<From>>::value
                != static_extent_helper<clean_t<To>>::value ) )>
    {};

    // static_extent_narrows
    //   helper: both types have a compile-time extent, and To's is smaller.
    template<typename From,
             typename To>
    struct static_extent_narrows
        : std::integral_constant<bool,
              ( static_extent_helper<clean_t<From>>::present  &&
                static_extent_helper<clean_t<To>>::present    &&
                ( static_extent_helper<clean_t<To>>::value
                < static_extent_helper<clean_t<From>>::value ) )>
    {};

NS_END  // internal

// conversion_forgets_content
//   trait: To's native content level is strictly coarser than From's - the
// conversion factors through a coarsening (forget order, forget multiplicity).
// Both must have a content level: `none` means "not a container, or not
// known" (std::forward_list has no size(), so no multiplicity), not the
// coarsest rung, so a conversion into or out of it forgets nothing it can name.
template<typename From,
         typename To>
struct conversion_forgets_content
    : std::integral_constant<bool,
            ( ( native_content_level_of<clean_t<From>>::value
                  != DContentLevel::none )    &&
              ( native_content_level_of<clean_t<To>>::value
                    != DContentLevel::none )  &&
              ( content_level_rank(native_content_level_of<clean_t<To>>::value)
              < content_level_rank(
                    native_content_level_of<clean_t<From>>::value) ) )>
{};

// conversion_clamps_capacity
//   trait: To bounds a capacity From leaves unbounded, or both have a
// compile-time extent and To's is smaller - a guarded conversion, defined only
// where the count already fits.
template<typename From,
         typename To>
struct conversion_clamps_capacity
    : std::integral_constant<bool,
            ( ( !is_bounded_container<clean_t<From>>::value &&
                is_bounded_container<clean_t<To>>::value ) ||
              internal::static_extent_narrows<From, To>::value )>
{};

// conversion_changes_topology
//   trait: From and To sit on opposite sides of the flat / hierarchical divide
// - a reconstruction, not a level of the flat content hierarchy.
template<typename From,
         typename To>
struct conversion_changes_topology
    : std::integral_constant<bool,
            ( is_hierarchical_container<clean_t<From>>::value
           != is_hierarchical_container<clean_t<To>>::value )>
{};

NS_INTERNAL

    // is_reinterpretation_helper
    //   helper: the VIEW predicate. No data moves iff the elements are the
    // same, the content level and backing layout are identical, no topology
    // changes, each realization axis is EQUIVALENT (a differing lifetime or
    // storage betrays a materialization - a std::array is contiguous like a
    // std::vector yet compile-staged and inline, so array -> vector is a
    // copy), and From's discipline is no weaker (dropping a restriction is
    // free).
    //   Two clauses were added on 2026.11.15.  The first comes first: both
    // are containers (each has a content level), or the two are the same
    // type.  For a non-container every axis
    // reads its bottom value, so without it any two unrelated non-containers
    // passed the other eight vacuously and read as a free view of each other,
    // while no path could build one from the other.  The identity stays a
    // view for any type.  The second: compile-time extents, where both have
    // one, are equal (static_extents_agree).
    template<typename From,
             typename To>
    struct is_reinterpretation_helper
        : std::integral_constant<bool,
                ( ( std::is_same<clean_t<From>, clean_t<To>>::value ||
                    ( (native_content_level_of<clean_t<From>>::value
                          != DContentLevel::none) &&
                      (native_content_level_of<clean_t<To>>::value
                          != DContentLevel::none) ) )              &&
                  elements_same_type<From, To>::value              &&
                  static_extents_agree<From, To>::value            &&
                  ( native_content_level_of<clean_t<From>>::value
                 == native_content_level_of<clean_t<To>>::value )  &&
                  !conversion_changes_topology<From, To>::value    &&
                  ( sequential_layout_of<clean_t<From>>::value
                 == sequential_layout_of<clean_t<To>>::value )     &&
                  ( lifetime_relation<From, To>::value
                        == DOrderRelation::equivalent )            &&
                  ( storage_relation<From, To>::value
                        == DOrderRelation::equivalent )            &&
                  ( DIterabilityRelation<From, To>::value
                        == DOrderRelation::equivalent )            &&
                  ( (discipline_relation<From, To>::value
                        == DOrderRelation::equivalent) ||
                    (discipline_relation<From, To>::value
                        == DOrderRelation::greater) ) )>
    {};

NS_END  // internal


//==============================================================================
// 4.  CONVERSION CLASSIFICATION
//==============================================================================

// conversion_tier_of
//   trait: the tier of a From -> To conversion, the greatest concern the pair
// raises. A topology change is judged first - it relates the leaves, not the
// top-level elements, so it stands apart from element compatibility; otherwise
// incompatible elements admit no conversion, and among compatible ones a
// forgetting or capacity clamp dominates, then a free reinterpretation, and
// failing those a data-preserving construction (or none, if none can build
// To).
template<typename From,
         typename To>
struct conversion_tier_of
{
private:
    using from_type = clean_t<From>;
    using to_type   = clean_t<To>;

public:
    static constexpr DConversionTier value =
        ( conversion_changes_topology<from_type, to_type>::value )
              ? DConversionTier::structural
      : ( !elements_compatible<from_type, to_type>::value )
              ? DConversionTier::none
      : ( conversion_forgets_content<from_type, to_type>::value ||
          conversion_clamps_capacity<from_type, to_type>::value )
              ? DConversionTier::lossy
      : ( internal::is_reinterpretation_helper<from_type, to_type>::value )
              ? DConversionTier::view
      : ( has_constructive_path<from_type, to_type>::value )
              ? DConversionTier::constructive
      :         DConversionTier::none;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename From,
             typename To>
    inline constexpr DConversionTier conversion_tier_of_v =
        conversion_tier_of<From, To>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename From,
             typename To>
    constexpr DConversionTier conversion_tier_of_v =
        conversion_tier_of<From, To>::value;
#endif

// is_convertible_between
//   trait: any conversion path exists (the tier is not `none`).
template<typename From,
         typename To>
struct is_convertible_between
    : std::integral_constant<bool,
          conversion_tier_of<From, To>::value != DConversionTier::none>
{};

// is_view_conversion
//   trait: the conversion is a zero-cost reinterpretation.
template<typename From,
         typename To>
struct is_view_conversion
    : std::integral_constant<bool,
          conversion_tier_of<From, To>::value == DConversionTier::view>
{};

// is_lossless_conversion
//   trait: the conversion preserves all content - a view or a construction.
template<typename From,
         typename To>
struct is_lossless_conversion
    : std::integral_constant<bool,
            ( (conversion_tier_of<From, To>::value == DConversionTier::view) ||
              (conversion_tier_of<From, To>::value ==
                  DConversionTier::constructive) )>
{};

// is_lossy_conversion
//   trait: the conversion forgets content or clamps a capacity.
template<typename From,
         typename To>
struct is_lossy_conversion
    : std::integral_constant<bool,
          conversion_tier_of<From, To>::value == DConversionTier::lossy>
{};

// conversion_requires_restructuring
//   trait: the conversion crosses the flat / hierarchical divide.
template<typename From,
         typename To>
struct conversion_requires_restructuring
    : std::integral_constant<bool,
          conversion_tier_of<From, To>::value == DConversionTier::structural>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename From,
             typename To>
    inline constexpr bool is_convertible_between_v =
        is_convertible_between<From, To>::value;
    template<typename From,
             typename To>
    inline constexpr bool is_view_conversion_v =
        is_view_conversion<From, To>::value;
    template<typename From,
             typename To>
    inline constexpr bool is_lossless_conversion_v =
        is_lossless_conversion<From, To>::value;
    template<typename From,
             typename To>
    inline constexpr bool is_lossy_conversion_v =
        is_lossy_conversion<From, To>::value;
    template<typename From,
             typename To>
    inline constexpr bool conversion_requires_restructuring_v =
        conversion_requires_restructuring<From, To>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename From,
             typename To>
    constexpr bool is_convertible_between_v =
        is_convertible_between<From, To>::value;
    template<typename From,
             typename To>
    constexpr bool is_view_conversion_v =
        is_view_conversion<From, To>::value;
    template<typename From,
             typename To>
    constexpr bool is_lossless_conversion_v =
        is_lossless_conversion<From, To>::value;
    template<typename From,
             typename To>
    constexpr bool is_lossy_conversion_v =
        is_lossy_conversion<From, To>::value;
    template<typename From,
             typename To>
    constexpr bool conversion_requires_restructuring_v =
        conversion_requires_restructuring<From, To>::value;
#endif

// DConversionClass
//   trait: the assembled classification of a From -> To conversion - its tier,
// whether the elements are compatible at all, whether a construction path
// exists, whether it is lossless, and the content level the two share (the
// finest a lossless conversion preserves).
template<typename From,
         typename To>
struct DConversionClass
{
private:
    using from_type = clean_t<From>;
    using to_type   = clean_t<To>;

public:
    static constexpr DConversionTier tier =
        conversion_tier_of<from_type, to_type>::value;
    static constexpr bool elements_ok =
        elements_compatible<from_type, to_type>::value;
    static constexpr bool has_path =
        has_constructive_path<from_type, to_type>::value;
    static constexpr bool lossless =
        is_lossless_conversion<from_type, to_type>::value;
    static constexpr DContentLevel shared_content_level =
        content_level_coarser(native_content_level_of<from_type>::value,
                              native_content_level_of<to_type>::value);
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_CONVERSION_TRAITS_HPP
