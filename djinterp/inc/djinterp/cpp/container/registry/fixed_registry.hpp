/*******************************************************************************
* djinterp [container]                                        fixed_registry.hpp
*
* DFixedRegistry: a registry whose keys are fixed at construction.
*   fixed_registry - a registry whose key set is settled at construction and
* never grows or shrinks thereafter: Structurally fixed. On the Mutability axis
* it is the value-mutable grade with the map's key-const access restriction -
* element mutation (overwrite a value in place) without structural mutation (no
* insert / erase / clear). This is the runtime, value-carrying analogue of
* DOptionSet: fixed keys addressing settable value slots, established once and
* then only read or re-valued.
*     grade value-mutable (element mutation, no structural change)
*     access restriction key-const      (the key coordinate frozen)
*   Fixity forces reject. A registry's guarded update fold offers two answers to
* an edit that moves a key: reject (leave the entry) or reposition (erase the
* stale slot and reinsert at the new key). Reposition is structural mutation -
* it changes the set of positions - so it is unavailable here: a fixed_registry
* pins the rekey policy to reject_rekey and exposes update() (reject-only) and
* try_update(), but not update_or_move(). A key move is therefore always
* refused, the entry left untouched.
*   What is and is not offered. Re-exported from the base verbatim: the whole
* const surface (size / lookup / iteration), the key-const value surface (read
* always; the direct writes at / operator[] / set when the value region is
* disjoint from the key), and the reject-only update path. Withheld: insert,
* erase, erase_at, clear - the structural operations. The container is thus a
* container by the Mutability section's own test (it answers a const size() and
* admits element mutation), distinguished from a plain value, yet fixed in
* shape.
*   Note on lifetime vs mutability. "Fixed" here is a mutability statement
* (which changes the interface admits), not a Lifetime one: a fixed_registry is
* still built at runtime with a runtime-expressible size; its size simply cannot
* change once built. A fully const, observation-only registry (the immutable
* grade, withholding even value writes) is a further tightening of this one.
*   Portability. C++17 (inherits the base registry's requirements).
*
* HOW TO USE
* ----------
*   Include it and take a DFixedKvRegistry<Key, Value>, built with its keys;
* read and re-value entries with at, set, update and try_update, and nothing
* inserts or erases.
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
* path:      /inc/djinterp/cpp/container/registry/fixed_registry.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.12
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_fixed_registry (detection trait)
    -----------------------------------
2.  fixed_registry (class)
    ----------------------
3.  fixed_kv_registry
    -----------------
*/

#ifndef DJINTERP_CONTAINER_REGISTRY_FIXED_REGISTRY_HPP
#define DJINTERP_CONTAINER_REGISTRY_FIXED_REGISTRY_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>           // std::ptrdiff_t, std::size_t
#include <functional>        // std::less
#include <initializer_list>  // std::initializer_list
#include <type_traits>       // std::false_type, std::true_type
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./registry.hpp"      // registry (base), DKvPair, reject_rekey


NS_DJINTERP


//==============================================================================
// 1.  is_fixed_registry (detection trait)
//==============================================================================

// DFixedRegistry (fwd)
template<typename    Record,
         typename    KeyProj,
         typename    ValueProj,
         typename    KeyCompare,
         bool        UniqueKeys,
         bool        KeyDisjoint,
         typename    SizeType,
         typename    DifferenceType,
         typename... Options>
class DFixedRegistry;

NS_INTERNAL

    template<typename Type>
    struct is_fixed_registry_impl : std::false_type
    {};

    template<typename    R,
             typename    KP,
             typename    VP,
             typename    KC,
             bool        U,
             bool        KD,
             typename    S,
             typename    D,
             typename... O>
    struct is_fixed_registry_impl<
        DFixedRegistry<R, KP, VP, KC, U, KD, S, D, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_fixed_registry : internal::is_fixed_registry_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
template<typename Type>
inline constexpr bool is_fixed_registry_v = is_fixed_registry<Type>::value;
#endif


//==============================================================================
// 2.  fixed_registry (class)
//==============================================================================

// DFixedRegistry
//   class: the base registry with structural mutation withdrawn and the rekey
// policy pinned to reject. Private inheritance takes the implementation; the
// public surface re-exports everything EXCEPT the structural operations and
// the policy-taking update, and adds a reject-only update.
template<typename    Record,
         typename    KeyProj,
         typename    ValueProj,
         typename    KeyCompare     = std::less<>,
         bool        UniqueKeys     = true,
         bool        KeyDisjoint    = false,
         typename    SizeType       = std::size_t,
         typename    DifferenceType = std::ptrdiff_t,
         typename... Options>
class DFixedRegistry
    : private DRegistry<Record, KeyProj, ValueProj, KeyCompare,
                       UniqueKeys, KeyDisjoint, DRejectRekey,
                       SizeType, DifferenceType, Options...>
{
private:
    using base = DRegistry<Record, KeyProj, ValueProj, KeyCompare,
                          UniqueKeys, KeyDisjoint, DRejectRekey,
                          SizeType, DifferenceType, Options...>;

public:
    // --- 1. re-exported base surface ---

    // member types
    using typename base::value_type;
    using typename base::record_type;
    using typename base::size_type;
    using typename base::difference_type;
    using typename base::const_iterator;
    using typename base::key_projection;
    using typename base::value_projection;
    using typename base::key_compare;
    using typename base::rekey_policy;      // reject_rekey (pinned)
    using typename base::key_type;
    using typename base::mapped_type;

    // record access + iteration (const)
    using base::size;
    using base::empty;
    using base::record_at;
    using base::key_of;
    using base::begin;
    using base::end;
    using base::cbegin;
    using base::cend;

    // key queries
    using base::index_of;
    using base::find;
    using base::contains;
    using base::count;

    // value surface: read always; direct writes (at / operator[] / set /
    // try_get) when the value region is disjoint from the key - element
    // mutation, permitted for a fixed (value-mutable) registry
    using base::at;
    using base::try_get;
    using base::operator[];
    using base::set;

    // guarded reject-only update (try_update is reject-based already)
    using base::try_update;

    // sentinels carried through
    using base::npos;

    //   NOTE the DELIBERATE OMISSIONS: base::insert, base::erase,
    // base::erase_at, base::clear (structural mutation) and base::update /
    // base::update_or_move (the latter would reposition = structural). A
    // reject-only update is re-provided in section 4.

    // --- 2. axis markers ---

    static constexpr bool keyed            = base::keyed;
    static constexpr bool sorted_invariant = base::sorted_invariant;
    static constexpr bool unique_keys      = base::unique_keys;
    static constexpr bool key_const        = base::key_const;
    static constexpr bool value_disjoint   = base::value_disjoint;

    // fixity: structurally frozen, but value cells remain writable (key-const)
    static constexpr bool structurally_fixed  = true;
    static constexpr bool structural_mutation = false;
    static constexpr bool value_mutable       = true;

    static constexpr DContainerStorageKind  storage_kind = base::storage_kind;
    static constexpr DContainerOrdering     ordering     = base::ordering;
    static constexpr DContainerBounds       bounds       = base::bounds;
    static constexpr DContainerIterability  iterability  = base::iterability;
    static constexpr DContainerMultiplicity multiplicity_grade =
        base::multiplicity_grade;
    static constexpr DContainerStructure    structure    = base::structure;

    // fixed after construction: immutable lifetime (the value is settled and
    // enduring, even though its cells stay individually writable)
    static constexpr DContainerLifetime     lifetime     =
        DContainerLifetime::immutable;

    // --- 3. construction ---
    //   The key set is settled HERE and nowhere else. After construction no
    // structural operation exists, so the shape is frozen.

    DFixedRegistry()
        : base()
    {}

    explicit
    DFixedRegistry(
        KeyProj    _kproj,
        ValueProj  _vproj,
        KeyCompare _cmp = KeyCompare()
    )
        : base(_kproj, _vproj, _cmp)
    {}

    // record list: the frozen contents. Each record is placed at its sorted
    // key position (the base init-list constructor), establishing eta /
    // varsigma / mu once; thereafter the shape cannot change.
    DFixedRegistry(
        std::initializer_list<Record> _records,
        KeyProj                        _kproj = KeyProj(),
        ValueProj                      _vproj = ValueProj(),
        KeyCompare                     _cmp   = KeyCompare()
    )
        : base(_records, _kproj, _vproj, _cmp)
    {}

    DFixedRegistry(
        const DFixedRegistry&
    ) = default;

    DFixedRegistry(
        DFixedRegistry&&
    ) = default;

    DFixedRegistry& operator=(
        const DFixedRegistry&
    ) = default;

    DFixedRegistry& operator=(
        DFixedRegistry&&
    ) = default;

    ~DFixedRegistry() = default;

    // --- 4. value update (reject-only; no reposition) ---
    //   The universal value-edit path, hard-pinned to reject: a key move is
    // refused (repositioning it would be structural mutation, which this
    // container does not admit). For a whole-record (non-disjoint) registry
    // this is the only value-write path, and it guards the key.

    // update - edit the value at _k; a mutation that moves the key is
    // rejected and the entry left untouched. No policy parameter is offered
    // (reject is the only lawful answer for a fixed container).
    template<typename Mutate>
    DUpdateResult update(
        const key_type& _k,
        Mutate          _mutate
    )
    {
        return base::template update<DRejectRekey>(
            _k, static_cast<Mutate&&>(_mutate));
    }
};

// old name, until 0.9.0-rc.1
template<typename    Record,
         typename    KeyProj,
         typename    ValueProj,
         typename    KeyCompare     = std::less<>,
         bool        UniqueKeys     = true,
         bool        KeyDisjoint    = false,
         typename    SizeType       = std::size_t,
         typename    DifferenceType = std::ptrdiff_t,
         typename... Options>
using fixed_registry =
    DFixedRegistry<Record, KeyProj, ValueProj, KeyCompare, UniqueKeys,
                   KeyDisjoint, SizeType, DifferenceType, Options...>;


//==============================================================================
// 3.  fixed_kv_registry
//==============================================================================

// DFixedKvRegistry
//   alias: a structurally-frozen kv map/multimap - fixed keys, settable
// values. The direct value setters are available (the value region is disjoint
// from the key); the shape is fixed at construction. The runtime
// value-carrying DOptionSet, as a registry.
template<typename Key,
         typename Value,
         typename KeyCompare = std::less<>,
         bool     UniqueKeys = true>
using DFixedKvRegistry = DFixedRegistry<DKvPair<Key, Value>,
                                        DKvKey,
                                        DKvValue,
                                        KeyCompare,
                                        UniqueKeys,
                                        /*KeyDisjoint=*/true>;

// old name, until 0.9.0-rc.1
template<typename Key,
         typename Value,
         typename KeyCompare = std::less<>,
         bool     UniqueKeys = true>
using fixed_kv_registry = DFixedKvRegistry<Key, Value, KeyCompare, UniqueKeys>;

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_CONTAINER_REGISTRY_FIXED_REGISTRY_HPP
