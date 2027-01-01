/*******************************************************************************
* djinterp [container]                              bounded_container_traits.hpp
*
* Structural traits for the boundedness axis: capacity and domain.
*   SFINAE structural traits for the boundedness axis. A container may be
* bounded along two independent sub-axes (the spec, Boundedness):
*     Capacity.   The capacity kappa in N-bar_{>=0} = {0,1,2,...} U {inf} is
*                 the bound on total size - c is valid only if |c| <= kappa.
*                 The type is bounded (in size) iff kappa < inf and unbounded
*                 iff kappa = inf.
*     Domain.     A container is domain-bounded by a closed interval I = [x,y,z]
*                 iff every element value lies in its carrier <I>. Orthogonal
*                 to capacity: a fixed array is size-bounded but domain-free,
*                 whereas a closed interval is bounded on both.
*   Capacity detection. The reliable positive evidence for kappa < inf is a
* fixed compile-time extent; a growable heap container (vector, list, deque,
* set, ...) is unbounded. The promoting signals are:
*     1. a static `extent` constant (djinterp fixed-capacity convention)
*     2. a std::tuple_size specialization (std::array and fixed-size
*        aggregates)
*     3. static interval bounds (lower_bound / upper_bound -> finite carrier
*        -> finite capacity)
*     4. a capacity() accessor without reserve() (fixed, non-extensible
*        capacity)
*   max_size() is deliberately not a promoting signal: a growable std::vector
* also exposes max_size() (returning SIZE_MAX), so its presence does not
* separate kappa = N from kappa = inf. It is retained below only as an
* informational accessor.
*   Domain detection. Static `lower_bound` / `upper_bound` mark a
* closed-interval domain (the spec's I = [x,y,z]); such a type is
* domain-bounded, and - its carrier being finite - capacity-bounded as well.
*   The boundedness axis is orthogonal to the other intrinsic axes.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask is_bounded_container, is_unbounded_container,
* is_domain_bounded_container or capacity_bound_of, or read
* DBoundedContainerClass<T>.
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
* path:      /inc/djinterp/cpp/container/traits/bounded_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRUCTURAL SIGNALS
    ------------------
2.  CAPACITY CLASSIFICATION
    -----------------------
3.  DOMAIN CLASSIFICATION (orthogonal sub-axis)
    -------------------------------------------
4.  CAPACITY-BOUND SUMMARY
    ----------------------
5.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_BOUNDED_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_BOUNDED_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple_size
#include <type_traits>  // std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/trait_detect.hpp"  // D_TYPE_TRAIT_* detection macros
#include "./interval_protocol.hpp"      // interval_static_bounds


NS_DJINTERP


//==============================================================================
// 1.  STRUCTURAL SIGNALS
//==============================================================================

// has_fixed_extent_signal
//   trait: detects a static `extent` constant - the djinterp compile-time
// fixed-capacity convention. A promoting (bounded) signal. The probe takes
// `extent` as a std::size_t template argument, so only a constant does: a
// static constant or an enumerator. A data member or a function named
// `extent` is no constant, and every compiler declines it; probed with
// decltype, compilers differed on both.
D_TYPE_TRAIT_TRUE(has_fixed_extent_signal,
                  std::integral_constant<std::size_t, clean_t<Type>::extent>)

// has_tuple_size_signal
//   trait: detects a std::tuple_size specialization - the canonical mark of a
// fixed-size aggregate (std::array, and conforming types). Its ::value is a
// compile-time count, so it is the robust compile-time-capacity signal; the
// std::tuple_size primary template is incomplete for non-aggregates, so the
// probe is SFINAE-clean (false) for vector, list, and friends. A promoting
// (bounded) signal.
D_TYPE_TRAIT_TRUE(has_tuple_size_signal,
                  decltype(std::tuple_size<clean_t<Type>>::value))

// has_static_bounds_signal
//   trait: detects static `lower_bound` AND `upper_bound` - a closed-interval
// domain I = [x,y,z]. A finite domain has a finite carrier, so this is both
// the DOMAIN signal and a promoting CAPACITY (bounded) signal.
template<typename Type>
struct has_static_bounds_signal
    : internal::interval_static_bounds<clean_t<Type>>
{};

D_TYPE_TRAIT_VALUE_BOOL(has_static_bounds_signal)

// has_capacity_signal
//   trait: detects a capacity() accessor on a const lvalue.
D_TYPE_TRAIT_TRUE(has_capacity_signal,
                  decltype(std::declval<const clean_t<Type>&>().capacity()))

// has_reserve_signal
//   trait: detects a reserve(size_type) call - the growability ANTI-signal
// that disqualifies a capacity() accessor from meaning a FIXED capacity.
D_TYPE_TRAIT_TRUE(has_reserve_signal,
                  decltype(std::declval<clean_t<Type>&>().reserve(
                               std::declval<std::size_t>())))

// has_max_size_signal
//   trait: detects a max_size() accessor on a const lvalue. Informational only
// - NOT a promoting signal (see the file header: a growable vector exposes it
// too).
D_TYPE_TRAIT_TRUE(has_max_size_signal,
                  decltype(std::declval<const clean_t<Type>&>().max_size()))

// has_size_signal
//   trait: detects a size() accessor - the "looks like a container" guard.
D_TYPE_TRAIT_TRUE(has_size_signal,
                  decltype(std::declval<const clean_t<Type>&>().size()))


//==============================================================================
// 2.  CAPACITY CLASSIFICATION
//==============================================================================

// is_bounded_container
//   trait: true iff the container has compile-time-or-fixed capacity evidence
// - kappa < inf. (Not gated on size(): an interval's bound is its static
// endpoints, not a size() accessor.)
template<typename Type>
struct is_bounded_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_fixed_extent_signal<clean_type>::value   ||
          has_tuple_size_signal<clean_type>::value     ||
          has_static_bounds_signal<clean_type>::value  ||
          ( has_capacity_signal<clean_type>::value &&
            !has_reserve_signal<clean_type>::value ) );
};

D_TYPE_TRAIT_VALUE_BOOL(is_bounded_container)

// is_unbounded_container
//   trait: true iff the type looks like a container (has size()) but exposes
// no capacity-bounding evidence - kappa = inf.
template<typename Type>
struct is_unbounded_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_size_signal<clean_type>::value &&
          !is_bounded_container<clean_type>::value );
};

D_TYPE_TRAIT_VALUE_BOOL(is_unbounded_container)


//==============================================================================
// 3.  DOMAIN CLASSIFICATION (orthogonal sub-axis)
//==============================================================================

// is_domain_bounded_container
//   trait: true iff the container confines its values to a closed-interval
// domain - detected by static interval bounds.
template<typename Type>
struct is_domain_bounded_container
    : std::integral_constant<bool,
          has_static_bounds_signal<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_domain_bounded_container)


//==============================================================================
// 4.  CAPACITY-BOUND SUMMARY
//==============================================================================

// DCapacityBound
//   enum: the container's position on the capacity sub-axis. Ordered by
// permissiveness: bounded (kappa < inf) is the more restrictive, unbounded the
// more permissive; unknown is reserved for types that are not containers.
enum class DCapacityBound
{
    unknown,    // not a container
    bounded,    // kappa < inf
    unbounded   // kappa = inf
};

// capacity_bound_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
capacity_bound_name(
    DCapacityBound _b
) noexcept
{
    return ( _b == DCapacityBound::unknown ? "unknown"
           : _b == DCapacityBound::bounded ? "bounded"
           :                                 "unbounded" );
}

// capacity_bound_of
//   trait: classifies a type - bounded when there is capacity evidence,
// unbounded when it is a container without it, unknown otherwise.
template<typename Type>
struct capacity_bound_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DCapacityBound value =
        (  is_bounded_container<clean_type>::value )
              ? DCapacityBound::bounded
      : (  has_size_signal<clean_type>::value )
              ? DCapacityBound::unbounded
      :         DCapacityBound::unknown;

    using type = std::integral_constant<DCapacityBound, value>;
};

// capacity_bound_of_t / capacity_bound_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of capacity_bound_of.
template<typename Type>
using capacity_bound_of_t = typename capacity_bound_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DCapacityBound capacity_bound_of_v =
        capacity_bound_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DCapacityBound capacity_bound_of_v =
        capacity_bound_of<Type>::value;
#endif


//==============================================================================
// 5.  AGGREGATE SNAPSHOT
//==============================================================================

// DBoundedContainerClass
//   trait: one-shot snapshot of the boundedness axis for `Type`. Gathers every
// signal and verdict this header computes into a single instantiation, so
// a caller that needs several of them pays for detection once rather than per
// query.
template<typename Type>
struct DBoundedContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // signals
    static constexpr bool has_extent =
        has_fixed_extent_signal<clean_type>::value;
    static constexpr bool has_tuple_size =
        has_tuple_size_signal<clean_type>::value;
    static constexpr bool has_static_bounds =
        has_static_bounds_signal<clean_type>::value;
    static constexpr bool has_capacity =
        has_capacity_signal<clean_type>::value;
    static constexpr bool has_reserve =
        has_reserve_signal<clean_type>::value;
    static constexpr bool has_max_size =
        has_max_size_signal<clean_type>::value;

    // verdicts
    static constexpr bool is_bounded =
        is_bounded_container<clean_type>::value;
    static constexpr bool is_unbounded =
        is_unbounded_container<clean_type>::value;
    static constexpr bool is_domain_bounded =
        is_domain_bounded_container<clean_type>::value;

    // summary
    static constexpr DCapacityBound capacity =
        capacity_bound_of<clean_type>::value;
    static constexpr const char*   capacity_name =
        capacity_bound_name(capacity);
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_BOUNDED_CONTAINER_TRAITS_HPP
