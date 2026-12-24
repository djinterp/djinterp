/*******************************************************************************
* djinterp [meta]                                                    storage.hpp
*
* The storage vocabulary: where a container's cells are sited.
*   The framework's foundational storage vocabulary - the static / dynamic
* classification of where a container sites its cells, factored out so every
* subsystem draws its "inline, or out of line?" answer from one place. This is
* the C++ embodiment of the Storage axis: the siting of a container's cells, and
* the lattice those sitings form. It is the spatial complement of
* meta/lifetime.hpp (when data are fixed) - storage answers where they reside.
*   The model (two sitings, aligned with the two Lifetime stages):
*   A container's cells are sited in one of two ways:
*       static  (stat)   reserved inline, within the container object's own
*                        footprint, fixed before execution, never separately
*                        acquired or released - an in-object array;
*       dynamic (dyn)    sited out of line, in a region acquired during
*                        execution through an allocator and named by a handle -
*                        a heap-backed vector, list, or map.
*   The two combine: a small-storage (SBO) container reserves an inline buffer
* for up to k cells and spills to dynamic storage beyond k, and so is both.
* Encoding one bit per siting, a container's storage is one of:
*       DStorageDuration::static_storage    inline only           (stat);
*       DStorageDuration::dynamic_storage   out of line only      (dyn);
*       DStorageDuration::hybrid_storage    both (small-storage / SBO);
*       DStorageDuration::unknown           siting undetermined   (bottom).
*   Composition (join == union of sitings):
*   Where a composite's lifetime is the meet of its parts (constexpr only if
* every part is), its storage is the join of the sitings present: a container
* has the static bit if any cells are inline and the dynamic bit if any cells
* are out of line. storage_join is therefore the canonical combiner here - the
* dual of lifetime_meet on the lifetime lattice.
*   The entailment (the one link to Lifetime):
*   Storage and Lifetime are distinct axes (where versus when), and a
* statically-lived value may be held in dynamic storage. The only entailment
* runs one way: inline (static) storage forces a compile-time-expressible size,
*       site(c) = stat  =>  stage(|c|) = c        (but not conversely),
*   because an inline footprint fixed before execution cannot hold a
* runtime-chosen number of cells. This header expresses that bridge at the value
* level (storage_forces_compile_time_size / storage_lifetime_consistent); the
* per-type check, which needs a container's size lifetime, lives with the
* container storage traits.
*   Storage is not the allocator, nor growability. The allocator a container
* draws upon, and the disciplines it implements, are the subject of the Memory
* Strategies layer; this axis fixes only the siting. In particular a
* runtime-fixed, non-growable out-of-line buffer is still dynamic siting (its
* cells are out of line) - growability is a Boundedness concern, orthogonal to
* where the cells live. The memory layer's richer DStorageKind (which splits
* dynamic into fixed / growable) projects onto this siting axis; unifying the
* two is the business of that layer, not this one.
*   Container-agnostic. This header owns only the siting vocabulary, its
* algebra, a carrier, the cross-axis bridge, an opt-in classifier, and derived
* predicates. It performs no shape inference: deciding a container's siting from
* an extent, an allocator, or a reserve() is container-domain and lives with the
* container storage traits, which express their finding as a DStorageDuration.
*   Portability. C++11 baseline. The `_v` companions degrade with the language
* (inline variable on C++17+, plain variable template on C++14, absent on C++11
* - where the `::value` member is always present).
*
* HOW TO USE
* ----------
*   Include it and read storage_of<T>::value, or is_static_storage_type,
* is_dynamic_storage_type and is_hybrid_storage_type; combine sitings with
* storage_join. A type states its own with a static storage_duration_category
* member.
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
* path:      /inc/djinterp/cpp/meta/storage.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STORAGE-DURATION LATTICE
    ----------------------------
2.  STORAGE-DURATION ALGEBRA
    ------------------------
3.  TYPE-LEVEL CARRIER
    ------------------
4.  CROSS-AXIS BRIDGE TO LIFETIME
    -----------------------------
5.  OPT-IN DETECTION
    ----------------
6.  CLASSIFICATION UMBRELLA
    -----------------------
7.  DERIVED SITING PREDICATES
    -------------------------
*/

#ifndef DJINTERP_META_STORAGE_HPP
#define DJINTERP_META_STORAGE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
// djinterp
#include "../djinterp.hpp"     // framework root
#include "./type_utility.hpp"  // clean_t
#include "./trait_detect.hpp"  // D_VOID_T, D_TYPE_TRAIT_* detection macros
#include "./lifetime.hpp"      // DLifetime, is_compile_time (cross-axis bridge)


NS_DJINTERP


//==============================================================================
// 1.  THE STORAGE-DURATION LATTICE
//==============================================================================

// DStorageDuration
//   enum: a container's cell SITING - static (inline) or dynamic (out of line)
// - with one bit per siting so the four values form a lattice.  static storage
// aligns with the compile-time stage (cells reserved, trivially, at stage c);
// dynamic storage with the runtime stage (cells acquired at stage r).
struct DStorageDuration
{
    enum value
    {
        // siting undetermined (bottom)
        unknown         = 0u,
        // inline / in-object (formal stat)
        static_storage  = (1u << 0),
        // out of line / allocated (formal dyn)
        dynamic_storage = (1u << 1),
        // both: small-storage / SBO (top)
        hybrid_storage  = (static_storage | dynamic_storage)
    };
};


//==============================================================================
// 2.  STORAGE-DURATION ALGEBRA
//==============================================================================
//   join/meet over the lattice, the siting predicates, and a builder.  Plain
// `constexpr` (not D_CONSTEXPR) so the algebra is always usable in constant
// expressions - including the static initializers of the traits below -
// regardless of the constexpr-instrumentation toggle.

// storage_join
//   function: the lattice join (union of sitings) - the storage of a container
// whose cells include both inline parts (siting _a) and out-of-line parts
// (siting _b).  A container has the static bit if any cells are inline and the
// dynamic bit if any are out of line; combining a static part with a dynamic
// part yields hybrid.  This is the canonical COMPOSITION operator for storage,
// the DUAL of lifetime_meet.
constexpr
DStorageDuration::value
storage_join(
    DStorageDuration::value _a,
    DStorageDuration::value _b
) noexcept
{
    return static_cast<DStorageDuration::value>(
        static_cast<unsigned>(_a) | static_cast<unsigned>(_b) );
}

// storage_meet
//   function: the lattice meet (intersection of sitings) - provided for lattice
// completeness and cross-axis intersection; storage composition itself uses the
// join.
constexpr
DStorageDuration::value
storage_meet(
    DStorageDuration::value _a,
    DStorageDuration::value _b
) noexcept
{
    return static_cast<DStorageDuration::value>(
        static_cast<unsigned>(_a) & static_cast<unsigned>(_b) );
}

// make_storage_duration
//   function: builds a DStorageDuration from two independent siting facts (does
// the container site any cells inline? any cells out of line?).  Both true
// yields hybrid; neither yields unknown.
constexpr
DStorageDuration::value
make_storage_duration(
    bool _has_static_cells,
    bool _has_dynamic_cells
) noexcept
{
    return static_cast<DStorageDuration::value>(
        ( _has_static_cells
              ? static_cast<unsigned>(DStorageDuration::static_storage)
              : 0u ) |
        ( _has_dynamic_cells
              ? static_cast<unsigned>(DStorageDuration::dynamic_storage)
              : 0u ) );
}

// has_static_storage_component
//   function: true iff the siting includes the static (inline) bit - i.e. some
// cells are inline (static_storage or hybrid_storage).
constexpr
bool
has_static_storage_component(
    DStorageDuration::value _dur
) noexcept
{
    return ( ( static_cast<unsigned>(_dur) &
               static_cast<unsigned>(DStorageDuration::static_storage) ) !=
             0u );
}

// has_dynamic_storage_component
//   function: true iff the siting includes the dynamic (out-of-line) bit
// (dynamic_storage or hybrid_storage).
constexpr
bool
has_dynamic_storage_component(
    DStorageDuration::value _dur
) noexcept
{
    return ( ( static_cast<unsigned>(_dur) &
               static_cast<unsigned>(DStorageDuration::dynamic_storage) ) !=
             0u );
}

// is_static_storage
//   function: true iff the siting is static (inline) EXCLUSIVELY - the cells
// are wholly in-object.
constexpr
bool
is_static_storage(
    DStorageDuration::value _dur
) noexcept
{
    return ( _dur == DStorageDuration::static_storage );
}

// is_dynamic_storage
//   function: true iff the siting is dynamic (out of line) EXCLUSIVELY - the
// cells wholly live in an acquired region.
constexpr
bool
is_dynamic_storage(
    DStorageDuration::value _dur
) noexcept
{
    return ( _dur == DStorageDuration::dynamic_storage );
}

// is_hybrid_storage
//   function: true iff the siting spans both - an inline buffer that spills to
// an out-of-line region (small-storage / SBO).
constexpr
bool
is_hybrid_storage(
    DStorageDuration::value _dur
) noexcept
{
    return ( _dur == DStorageDuration::hybrid_storage );
}

// is_unknown_storage
//   function: true iff the siting could not be determined (the bottom).
constexpr
bool
is_unknown_storage(
    DStorageDuration::value _dur
) noexcept
{
    return ( _dur == DStorageDuration::unknown );
}

// storage_duration_name
//   function: a stable human-readable spelling of a DStorageDuration, for
// diagnostics and agent-facing summaries.
constexpr
const char*
storage_duration_name(
    DStorageDuration::value _dur
) noexcept
{
    return ( _dur == DStorageDuration::hybrid_storage  ? "hybrid_storage"
           : _dur == DStorageDuration::static_storage  ? "static_storage"
           : _dur == DStorageDuration::dynamic_storage ? "dynamic_storage"
           :                                             "unknown" );
}


//==============================================================================
// 3.  TYPE-LEVEL CARRIER
//==============================================================================
//   Lets a DStorageDuration travel through templates as a type and serve as
// the `::type` of the classifier below.

// DStorageDurationConstant
//   type: an integral_constant specialized to a DStorageDuration value (the
// storage analogue of std::bool_constant).
template<DStorageDuration::value Dur>
using DStorageDurationConstant =
    std::integral_constant<DStorageDuration::value, Dur>;

// DUnknownStorageDuration / DStaticStorageDuration / ...
//   type: named carriers for the four lattice values, for tag dispatch.
using DUnknownStorageDuration =
    DStorageDurationConstant<DStorageDuration::unknown>;
using DStaticStorageDuration =
    DStorageDurationConstant<DStorageDuration::static_storage>;
using DDynamicStorageDuration =
    DStorageDurationConstant<DStorageDuration::dynamic_storage>;
using DHybridStorageDuration =
    DStorageDurationConstant<DStorageDuration::hybrid_storage>;


//==============================================================================
// 4.  CROSS-AXIS BRIDGE TO LIFETIME
//==============================================================================
//   The two intrinsic axes are distinct, and meet only in a single one-way
// entailment: static siting forces a compile-time-expressible size.  These
// value-level helpers state it; the per-type check lives with the container
// storage traits (it needs a container's size lifetime).

// storage_forces_compile_time_size
//   function: the formal site(c) = stat => stage(|c|) = c.  True iff the siting
// has a static (inline) component, which an inline footprint requires its size
// be fixed at compile time.
constexpr
bool
storage_forces_compile_time_size(
    DStorageDuration::value _dur
) noexcept
{
    return has_static_storage_component(_dur);
}

// storage_lifetime_consistent
//   function: tests the entailment for a (siting, size-lifetime) pair - holds
// iff the siting is not static, OR the size is compile-time-expressible.  A
// static siting paired with a runtime-only size violates the axis and yields
// false; every other combination is consistent.
constexpr
bool
storage_lifetime_consistent(
    DStorageDuration::value _dur,
    DLifetime::value        _size_life
) noexcept
{
    return ( ( !storage_forces_compile_time_size(_dur) ) ||
             is_compile_time(_size_life) );
}


//==============================================================================
// 5.  OPT-IN DETECTION
//==============================================================================
//   A type declares its own siting by exposing a static member
//       static constexpr djinterp::DStorageDuration::value
//           storage_duration_category = ...;
// This is the highest-priority signal: it overrides any structural default.
// (A small-storage type, whose SBO siting cannot be read from its public
// surface, declares hybrid_storage here.)

// has_storage_duration_category
//   trait: detects the opt-in `storage_duration_category` static member (cv-ref
// stripped via clean_t, so the answer agrees for T, const T, T&).
D_TYPE_TRAIT_TRUE(has_storage_duration_category,
                  decltype(clean_t<Type>::storage_duration_category))

NS_INTERNAL

    // storage_duration_category_member
    //   trait: yields the opt-in `storage_duration_category` when declared,
    // else DStorageDuration::unknown (primary template - member absent).  The
    // fallback is observed only when has_storage_duration_category is false,
    // where the classifier discards it.
    template<typename Type,
             typename = void>
    struct storage_duration_category_member
    {
        static constexpr DStorageDuration::value value =
            DStorageDuration::unknown;
    };

    // storage_duration_category_member (opt-in present)
    //   trait: reads clean_t<Type>::storage_duration_category.
    template<typename Type>
    struct storage_duration_category_member<Type,
        D_VOID_T<decltype(clean_t<Type>::storage_duration_category)>>
    {
        static constexpr DStorageDuration::value value =
            clean_t<Type>::storage_duration_category;
    };

NS_END  // internal


//==============================================================================
// 6.  CLASSIFICATION UMBRELLA
//==============================================================================

// storage_of
//   trait: the container-agnostic siting of a type - its opt-in
// `storage_duration_category` if declared, else DStorageDuration::unknown.
// This header knows nothing of container shape; the structural inference (an
// extent, an allocator, a reserve()) that resolves the unknown case lives with
// the container storage traits, which feed this opt-in priority.  Exposes the
// value plus a DStorageDurationConstant carrier as `::type`.
template<typename Type>
struct storage_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DStorageDuration::value value =
        ( has_storage_duration_category<clean_type>::value
              ? internal::storage_duration_category_member<clean_type>::value
              : DStorageDuration::unknown );

    using type = DStorageDurationConstant<value>;
};

// storage_of_t
//   type: convenience alias for storage_of<Type>::type (a carrier).
template<typename Type>
using storage_of_t = typename storage_of<Type>::type;

// storage_of_v
//   value: the `_v` companion of storage_of (a DStorageDuration, not a bool, so
// it is emitted by hand rather than via D_TYPE_TRAIT_VALUE_BOOL - same
// degradation).
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DStorageDuration::value storage_of_v =
        storage_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DStorageDuration::value storage_of_v = storage_of<Type>::value;
#endif


//==============================================================================
// 7.  DERIVED SITING PREDICATES
//==============================================================================
//   Boolean trait projections of storage_of, for SFINAE branches and
// requires-clauses.  At this container-agnostic layer they fire only for types
// that opt in via storage_duration_category; the container storage traits
// provide the shape-based predicates for the std:: and djinterp containers.
// Each emits its `_v` companion through the canonical trait_detect macro.

// is_static_storage_type
//   trait: true iff Type's declared siting is static (inline) exclusively.
template<typename Type>
struct is_static_storage_type
    : std::integral_constant<bool,
          is_static_storage(storage_of<Type>::value)>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_static_storage_type)

// is_dynamic_storage_type
//   trait: true iff Type's declared siting is dynamic (out of line)
// exclusively.
template<typename Type>
struct is_dynamic_storage_type
    : std::integral_constant<bool,
          is_dynamic_storage(storage_of<Type>::value)>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_dynamic_storage_type)

// is_hybrid_storage_type
//   trait: true iff Type's declared siting spans both (small-storage / SBO).
template<typename Type>
struct is_hybrid_storage_type
    : std::integral_constant<bool,
          is_hybrid_storage(storage_of<Type>::value)>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_hybrid_storage_type)

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_META_STORAGE_HPP
