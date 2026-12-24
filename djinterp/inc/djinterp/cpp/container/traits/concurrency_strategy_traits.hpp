/*******************************************************************************
* djinterp [container]                           concurrency_strategy_traits.hpp
*
* Traits that read how a container synchronizes, and what that signs.
*   Orthogonal companion to threadsafe_container_traits.hpp. Where the
* threadsafe traits classify a container by safety level (none, atomic_only,
* exclusive, shared, timed, shared_timed), this header classifies by the
* synchronization strategy - the realisation by which a container witnesses the
* monograph's concurrency axis (linearizability of every history):
*     locked    - mutual exclusion under a lock policy (one lock per op)
*                 (DThreadsafeArray, threadsafe_tree, ...)
*     cow       - copy-on-write: writers publish a new immutable version
*                 (DCowArray, DCowState-backed containers)
*     rcu       - read-copy-update: readers run lock-free, writers defer
*                 reclamation to a grace period
*                 (rcu_array, DRcuProtected-backed containers)
*     atomic    - lock-free per-element std::atomic<T>
*                 (DAtomicArray, atomic counters)
*     hazard    - hazard-pointer-protected lock-free pointer chasing
*                 (lock-free lists, queues with deferred reclamation)
*     none      - no synchronization (the sequential, non-concurrent default;
*                 an immutable container is nonetheless concurrent vacuously)
*     hybrid    - combines two or more of the above
*   Formal basis (containers_monograph, "Concurrency"). A container is
* concurrent iff every history it admits, over every finite agent set, is
* linearizable with respect to its sequential specification. The immutable case
* is trivial (no mutation to order), so the axis has weight only on mutable,
* shared containers. What distinguishes concurrent containers is not their
* content but their realisation, and each realisation leaves a characteristic
* signature on the surrounding axes:
*     - a progress grade   : sequential < blocking < lock-free < wait-free
*     - an arity           : single-writer/multi-reader < multi-writer/...
*     - an iteration mode  : snapshot / weakly-consistent (/ inconsistent)
*     - a reclamation duty : none / individual / reference-count /
*                            grace-period / hazard / collector
*   Section 6 records that signature per strategy; section 4.1 records the
* vacuous-concurrency rule (immutable => concurrent) and its complement (mutable
* + unsynchronised => sequential).
*   The two axes (level and strategy) are independent. A DCowArray<T, N, L, I,
* DSharedLockPolicy> is both `shared` level and `cow` strategy. An
* DAtomicArray<T, N> is `atomic_only` level and `atomic` strategy.
*   Detection has two paths:
*     1. Tag-alias (preferred): containers expose
*        `using concurrency_strategy_tag = DLockedStrategyTag;`
*        and the trait reads it directly.  Fast and unambiguous.
*     2. Structural fallback: when no tag is present, the trait
*        looks for canonical members (e.g. `lock_policy_type` +
*        `read_lock()` for locked; `snapshot()` returning an
*        DImmutableSnapshot for cow; etc.).
*   Dependencies:
*     threadsafe_container_traits.hpp  - level detection, mutex extraction
*     threadsafe.hpp                   - strategy primitives (DCowState,
*                                        DRcuProtected, hazard_domain)
*
* HOW TO USE
* ----------
*   Include it and ask concurrency_strategy_of, is_locked_container,
* is_cow_container, is_rcu_container, is_concurrent_container and the rest, or
* concurrency_signature_of for the progress, arity, iteration and reclamation a
* strategy carries.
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
* path:      /inc/djinterp/cpp/container/traits/concurrency_strategy_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRATEGY ENUM AND TAG TYPES
    ---------------------------
2.  TAG-ALIAS DETECTION
    -------------------
3.  STRUCTURAL DETECTION HELPERS
    ----------------------------
4.  PER-STRATEGY PREDICATES
    -----------------------
    1.  Vacuous Concurrency and the Sequential Complement
5.  STRATEGY DEDUCTION
    ------------------
6.  MONOGRAPH CONCURRENCY SIGNATURE
    -------------------------------
7.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONCURRENCY_STRATEGY_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONCURRENCY_STRATEGY_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same, std::false_type, std::true_type
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/type_traits.hpp"                // D_TYPE_TRAIT_DETECTED
#include "../../sync/concurrency_strategy_tags.hpp"  // DConcurrencyProgress
#include "container_traits.hpp"                      // D_TYPE_TRAIT_DETECTED
#include "threadsafe_container_traits.hpp"           // DConcurrencyProgress


NS_DJINTERP


//==============================================================================
// 1.  STRATEGY ENUM AND TAG TYPES
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DConcurrencyStrategy
//   enum: classifies the synchronization strategy. Orthogonal to
// DThreadSafetyLevel - the two axes combine to fully describe a container's
// concurrency.
enum class DConcurrencyStrategy
{
    none    = 0,
    locked  = 1,
    cow     = 2,
    rcu     = 3,
    atomic  = 4,
    hazard  = 5,
    hybrid  = 6
};

// concurrency_strategy_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
// ADDED. Every other axis enum in the framework carries one - DCapacityBound,
// DStorageDuration, memory_discipline, DOrderingKind, sortedness,
// DMultiplicityKind, DStructureKind, DIterationMode, mutability, DMergeKind,
// DFilterStage, DConversionTier. Concurrency was the only axis a summary could
// not print, so an audit of every axis had to fall back to an integer for this
// one.
constexpr
const char*
concurrency_strategy_name(
    DConcurrencyStrategy _s
) noexcept
{
    return ( _s == DConcurrencyStrategy::none       ? "none"
           : _s == DConcurrencyStrategy::locked     ? "locked"
           : _s == DConcurrencyStrategy::cow        ? "cow"
           : _s == DConcurrencyStrategy::rcu        ? "rcu"
           : _s == DConcurrencyStrategy::atomic     ? "atomic"
           : _s == DConcurrencyStrategy::hazard     ? "hazard"
           :                                          "hybrid" );
}

#else

struct DConcurrencyStrategy
{
    enum value_type
    {
        none    = 0,
        locked  = 1,
        cow     = 2,
        rcu     = 3,
        atomic  = 4,
        hazard  = 5,
        hybrid  = 6
    };
};

// C++98: expose the enumerators through the ordinary-namespace name too, so
// `DConcurrencyStrategy::locked` (tag lookup) and a `DConcurrencyStrategy`
// typed variable both spell the same thing. (The C++11 branch needs no such
//   alias: the scoped enum already IS the type of that name.)
typedef DConcurrencyStrategy::value_type concurrency_strategy_value;

#endif  // C++11

// strategy tag types
//   tag-dispatch: concrete types expose one of these as
// `concurrency_strategy_tag` to declare their strategy.
//
//   The seven tag struct definitions live in
// /sync/concurrency_strategy_tags.hpp so that the foundation primitives in
// /sync (atomic, cow, rcu, hazard_pointer) and the container base in
// /container can self-tag without taking a transitive dependency on this trait
// header. They are visible here unchanged through the
// concurrency_strategy_tags.hpp include above.


//==============================================================================
// 2.  TAG-ALIAS DETECTION
//==============================================================================

// has_concurrency_strategy_tag
//   type trait: true if the container exposes a concurrency_strategy_tag alias.
D_TYPE_TRAIT_DETECTED(has_concurrency_strategy_tag,
                  typename Type::concurrency_strategy_tag)

NS_INTERNAL

    // tag_to_strategy
    //   helper: maps a tag type to its DConcurrencyStrategy value.
    template<typename Tag>
    struct tag_to_strategy
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::none;
    };

    // tag_to_strategy<DLockedStrategyTag>
    //   trait: the `DLockedStrategyTag` case; it reports
    // `DConcurrencyStrategy::locked`.
    template<>
    struct tag_to_strategy<DLockedStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::locked;
    };

    // tag_to_strategy<DCowStrategyTag>
    //   trait: the `DCowStrategyTag` case; it reports
    // `DConcurrencyStrategy::cow`.
    template<>
    struct tag_to_strategy<DCowStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::cow;
    };

    // tag_to_strategy<DRcuStrategyTag>
    //   trait: the `DRcuStrategyTag` case; it reports
    // `DConcurrencyStrategy::rcu`.
    template<>
    struct tag_to_strategy<DRcuStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::rcu;
    };

    // tag_to_strategy<DAtomicStrategyTag>
    //   trait: the `DAtomicStrategyTag` case; it reports
    // `DConcurrencyStrategy::atomic`.
    template<>
    struct tag_to_strategy<DAtomicStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::atomic;
    };

    template<>
    struct tag_to_strategy<DHazardStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::hazard;
    };

    template<>
    struct tag_to_strategy<DHybridStrategyTag>
    {
        static constexpr DConcurrencyStrategy value =
            DConcurrencyStrategy::hybrid;
    };

    // safe_strategy_tag
    //   helper: yields Type::concurrency_strategy_tag if the alias exists,
    // otherwise DNoneStrategyTag. The SFINAE indirection is required because
    // `&&` short-
    // circuits value evaluation but NOT type instantiation
    // - a bare `typename Type::concurrency_strategy_tag` hard-fails for types
    // that lack the alias, regardless of any preceding has_*_v<> guard in the
    // same expression. Using this helper makes the tag lookup always
    // well-formed; types without the alias
    // yield
    // DNoneStrategyTag, which never matches any real strategy tag in the
    // per-predicate is_same<> checks.
    template<typename Type,
             bool = has_concurrency_strategy_tag_v<Type>>
    struct safe_strategy_tag
    {
        using type = DNoneStrategyTag;
    };

    // safe_strategy_tag<Type, true>
    //   helper: the case where `has_concurrency_strategy_tag_v<Type>` is
    // true; it maps to `typename Type::concurrency_strategy_tag`.
    template<typename Type>
    struct safe_strategy_tag<Type, true>
    {
        using type = typename Type::concurrency_strategy_tag;
    };

    template<typename Type>
    using safe_strategy_tag_t =
        typename safe_strategy_tag<Type>::type;

NS_END  // internal


//==============================================================================
// 3.  STRUCTURAL DETECTION HELPERS
//==============================================================================
// Used as fallback when no concurrency_strategy_tag is
// present.  Each helper detects a canonical member that
// indicates the strategy.

// --- locked: container has a lock policy + read_lock() ---
D_TYPE_TRAIT_DETECTED(has_read_lock_method,
                  decltype(std::declval<const Type&>().read_lock()))

D_TYPE_TRAIT_DETECTED(has_write_lock_method,
                  decltype(std::declval<Type&>().write_lock()))

// --- cow: container has a snapshot() returning a copy-handle ---
D_TYPE_TRAIT_DETECTED(has_snapshot_method,
                  decltype(std::declval<const Type&>().snapshot()))

D_TYPE_TRAIT_DETECTED(has_cow_state_type,
                  typename Type::cow_state_type)

// --- rcu: container has rcu_read() / DRcuProtected member ---
D_TYPE_TRAIT_DETECTED(has_rcu_protected_type,
                  typename Type::rcu_protected_type)

D_TYPE_TRAIT_DETECTED(has_epoch_type,
                  typename Type::epoch_counter_type)

// --- atomic: value_type is std::atomic<U>, or has load(i, order) ---
NS_INTERNAL

    template<typename Type, typename = void>
    struct value_is_atomic_check : std::false_type
    {};

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    //   NOTE: uses djinterp's portable `void_t` (from meta/type_traits.hpp),
    // NOT
    //   std::void_t - the latter is C++17 and would break this C++11-guarded
    // branch on C++11/14 toolchains.
    template<typename Type>
    struct value_is_atomic_check<Type,
        void_t<typename Type::value_type>>
    {
        // strip cvref, then probe for the std::atomic<U> interface: a
        // load(memory_order) member that returns something convertible from
        // the atomic.
        template<typename U>
        static
        auto test(
            int
        )
            -> decltype(std::declval<U&>().load(
                            std::memory_order_seq_cst),
                        std::true_type{});

        template<typename>
        static
        std::false_type test(
            ...
        );

        static constexpr bool value =
            decltype(test<typename Type::value_type>(0))::value;
    };
#endif

NS_END  // internal

D_TYPE_TRAIT_DETECTED(has_atomic_load_at,
    decltype(std::declval<const Type&>().load(
        std::declval<std::size_t>())))

// --- hazard: container has a hazard_domain member type ---

D_TYPE_TRAIT_DETECTED(has_hazard_domain_type,
    typename Type::hazard_domain_type)


//==============================================================================
// 4.  PER-STRATEGY PREDICATES
//==============================================================================

// is_locked_container
//   type trait: true if the container uses mutex/rwlock synchronization under
// a lock policy.
//
//   Detection precedence: when the type declares a `concurrency_strategy_tag`
// alias the tag is authoritative and structural detection is ignored;
// otherwise the structural fallback (lock policy + read_lock/write_lock
// methods) is consulted. This mirrors the same rule used by
// `DConcurrencyStrategyHelper` below and prevents incidental structural
// matches (e.g. a locked container that also exposes `snapshot()`) from being
// misclassified as a different strategy.
template<typename Type>
struct is_locked_container
{
private:
    using clean_type = clean_t<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr bool tag_present =
        has_concurrency_strategy_tag_v<clean_type>;

    static constexpr bool by_tag =
        ( tag_present &&
          std::is_same<
              internal::safe_strategy_tag_t<clean_type>,
              DLockedStrategyTag>::value );
#else
    static const bool tag_present = false;
    static const bool by_tag      = false;
#endif

    static constexpr bool by_structure =
        ( has_lock_policy_type_v<clean_type> &&
          ( has_read_lock_method_v<clean_type> ||
            has_write_lock_method_v<clean_type> ) );

public:
    // tag wins when present; structural detection only fires for tag-less
    // types.
    static constexpr bool value =
        ( tag_present ? by_tag : by_structure );
};

template<typename Type>
inline constexpr bool is_locked_container_v =
    is_locked_container<Type>::value;

// is_mutex_container
//   alias: synonym for is_locked_container. "mutex" reads more naturally at
// some call sites; "locked" reads more naturally at others. Both spellings are
// first-class.
template<typename Type>
using is_mutex_container = is_locked_container<Type>;

template<typename Type>
inline constexpr bool is_mutex_container_v =
    is_locked_container_v<Type>;

// is_cow_container
//   type trait: true if the container uses copy-on-write.
//   Detection precedence matches `is_locked_container`: the strategy tag (when
// declared) is authoritative, otherwise structural detection (DCowState alias
// or a `snapshot()` method) is used.
template<typename Type>
struct is_cow_container
{
private:
    using clean_type = clean_t<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr bool tag_present =
        has_concurrency_strategy_tag_v<clean_type>;

    static constexpr bool by_tag =
        ( tag_present &&
          std::is_same<
              internal::safe_strategy_tag_t<clean_type>,
              DCowStrategyTag>::value );
#else
    static const bool tag_present = false;
    static const bool by_tag      = false;
#endif

    static constexpr bool by_structure =
        ( has_cow_state_type_v<clean_type> ||
          has_snapshot_method_v<clean_type> );

public:
    static constexpr bool value =
        ( tag_present ? by_tag : by_structure );
};

template<typename Type>
inline constexpr bool is_cow_container_v =
    is_cow_container<Type>::value;

// is_rcu_container
//   type trait: true if the container uses RCU / epoch-based reclamation.
//   Detection precedence matches `is_locked_container`: the strategy tag (when
// declared) is authoritative.
template<typename Type>
struct is_rcu_container
{
private:
    using clean_type = clean_t<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr bool tag_present =
        has_concurrency_strategy_tag_v<clean_type>;

    static constexpr bool by_tag =
        ( tag_present &&
          std::is_same<
              internal::safe_strategy_tag_t<clean_type>,
              DRcuStrategyTag>::value );
#else
    static const bool tag_present = false;
    static const bool by_tag      = false;
#endif

    static constexpr bool by_structure =
        ( has_rcu_protected_type_v<clean_type> ||
          has_epoch_type_v<clean_type> );

public:
    static constexpr bool value =
        ( tag_present ? by_tag : by_structure );
};

template<typename Type>
inline constexpr bool is_rcu_container_v =
    is_rcu_container<Type>::value;

// is_atomic_container
//   type trait: true if the container's elements are individually atomic
// (lock-free element access).
//   Detection precedence matches `is_locked_container`: the strategy tag (when
// declared) is authoritative.
template<typename Type>
struct is_atomic_container
{
private:
    using clean_type = clean_t<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr bool tag_present =
        has_concurrency_strategy_tag_v<clean_type>;

    static constexpr bool by_tag =
        ( tag_present &&
          std::is_same<
              internal::safe_strategy_tag_t<clean_type>,
              DAtomicStrategyTag>::value );

    static constexpr bool by_structure =
        ( internal::value_is_atomic_check<clean_type>::value ||
          has_atomic_load_at_v<clean_type> );
#else
    static const bool tag_present  = false;
    static const bool by_tag       = false;
    static const bool by_structure = false;
#endif

public:
    static constexpr bool value =
        ( tag_present ? by_tag : by_structure );
};

template<typename Type>
inline constexpr bool is_atomic_container_v =
    is_atomic_container<Type>::value;

// is_hazard_container
//   type trait: true if the container uses hazard pointer reclamation.
//   Detection precedence matches `is_locked_container`: the strategy tag (when
// declared) is authoritative.
template<typename Type>
struct is_hazard_container
{
private:
    using clean_type = clean_t<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr bool tag_present =
        has_concurrency_strategy_tag_v<clean_type>;

    static constexpr bool by_tag =
        ( tag_present &&
          std::is_same<
              internal::safe_strategy_tag_t<clean_type>,
              DHazardStrategyTag>::value );
#else
    static const bool tag_present = false;
    static const bool by_tag      = false;
#endif

    static constexpr bool by_structure =
        has_hazard_domain_type_v<clean_type>;

public:
    static constexpr bool value =
        ( tag_present ? by_tag : by_structure );
};

template<typename Type>
inline constexpr bool is_hazard_container_v =
    is_hazard_container<Type>::value;

// 4.1    Vacuous Concurrency and the Sequential Complement
//------------------------------------------------------------------------------
//   The monograph's concurrency axis is entailed-INTO by immutability:
// an immutable container is concurrent VACUOUSLY (all its operations are
// queries, so no history has anything to linearize, and any linear extension
// of real-time order witnesses it).  A synchronization strategy is therefore
// SUFFICIENT for concurrency but not NECESSARY.  Conversely, a MUTABLE
// container with no strategy is SEQUENTIAL (non-concurrent): correct only
// under a single agent.

// is_vacuously_concurrent
//   type trait: true if Type is concurrent for the trivial reason - it is
// immutable, so there is no mutation to order (monograph: "the immutable case
// is trivial"). Carries no synchronization machinery.
template<typename Type>
struct is_vacuously_concurrent
{
    static constexpr bool value =
        is_immutable_container_v<clean_t<Type>>;
};

template<typename Type>
inline constexpr bool is_vacuously_concurrent_v =
    is_vacuously_concurrent<Type>::value;

// is_concurrent_container
//   type trait: true if the container is concurrent in the monograph's sense -
// either it carries a synchronization strategy (a witness for linearizability
// under mutation) OR it is immutable (concurrent vacuously). This is the
// trait's alignment with the formal definition: concurrency is NOT the same as
// "has a lock".
template<typename Type>
struct is_concurrent_container
{
    static constexpr bool value =
        ( is_locked_container_v<Type>  ||
          is_cow_container_v<Type>     ||
          is_rcu_container_v<Type>     ||
          is_atomic_container_v<Type>  ||
          is_hazard_container_v<Type>  ||
          is_vacuously_concurrent_v<Type> );
};

template<typename Type>
inline constexpr bool is_concurrent_container_v =
    is_concurrent_container<Type>::value;

// is_synchronized_container
//   type trait: true if the container carries an ACTIVE synchronization
// strategy (locked / cow / rcu / atomic / hazard). This is the narrower
// question "does it run machinery to stay linearizable under mutation?",
// distinct from is_concurrent_container, which also admits the immutable
// (machinery-free) case.
template<typename Type>
struct is_synchronized_container
{
    static constexpr bool value =
        ( is_locked_container_v<Type>  ||
          is_cow_container_v<Type>     ||
          is_rcu_container_v<Type>     ||
          is_atomic_container_v<Type>  ||
          is_hazard_container_v<Type> );
};

template<typename Type>
inline constexpr bool is_synchronized_container_v =
    is_synchronized_container<Type>::value;

// is_unsynchronized_container
//   type trait: true if the container is NON-concurrent - the tacit
// single-agent default of the preceding chapters. A container is sequential
// exactly when it is neither synchronized nor immutable.
//   (Note: "sequential" here is the monograph's concurrency-axis term for "not
// safe under overlap"; it is unrelated to sequence/ordered shape.)
template<typename Type>
struct is_unsynchronized_container
{
    static constexpr bool value =
        !is_concurrent_container_v<Type>;
};

template<typename Type>
inline constexpr bool is_unsynchronized_container_v =
    is_unsynchronized_container<Type>::value;


//==============================================================================
// 5.  STRATEGY DEDUCTION
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    template<typename Type>
    struct DConcurrencyStrategyHelper
    {
        using clean_type = clean_t<Type>;

        // count of strategy hits - used to detect hybrid
        static constexpr int hit_count =
            ( is_locked_container_v<clean_type>  ? 1 : 0 ) +
            ( is_cow_container_v<clean_type>     ? 1 : 0 ) +
            ( is_rcu_container_v<clean_type>     ? 1 : 0 ) +
            ( is_atomic_container_v<clean_type>  ? 1 : 0 ) +
            ( is_hazard_container_v<clean_type>  ? 1 : 0 );

        // tag wins if present
        static constexpr bool has_tag =
            has_concurrency_strategy_tag_v<clean_type>;

        static constexpr DConcurrencyStrategy value =
            has_tag
                ? internal::tag_to_strategy<
                      internal::safe_strategy_tag_t<clean_type>>::value
            : ( hit_count >= 2 )
                ? DConcurrencyStrategy::hybrid
            : is_locked_container_v<clean_type>
                ? DConcurrencyStrategy::locked
            : is_cow_container_v<clean_type>
                ? DConcurrencyStrategy::cow
            : is_rcu_container_v<clean_type>
                ? DConcurrencyStrategy::rcu
            : is_atomic_container_v<clean_type>
                ? DConcurrencyStrategy::atomic
            : is_hazard_container_v<clean_type>
                ? DConcurrencyStrategy::hazard
            : DConcurrencyStrategy::none;
    };

NS_END  // internal

// concurrency_strategy_of
//   type trait: deduces the DConcurrencyStrategy value for a container.
template<typename Type>
struct concurrency_strategy_of
{
    static constexpr DConcurrencyStrategy value =
        internal::DConcurrencyStrategyHelper<Type>::value;
};

template<typename Type>
inline constexpr DConcurrencyStrategy concurrency_strategy_of_v =
    concurrency_strategy_of<Type>::value;

#endif  // C++11


//==============================================================================
// 6.  MONOGRAPH CONCURRENCY SIGNATURE
//==============================================================================
//   The monograph fixes a container's place on the concurrency axis as a
// tuple: a PROGRESS grade and an ARITY, together with the ITERATION overlap-
// semantics it offers and the RECLAMATION discipline it owes.  Each strategy
// carries a characteristic value of that tuple (the strategy table of the
// "Concurrency by strategy" section).  The per-strategy signature below makes
// that tuple first-class, so a container's realisation can be read off its
// strategy rather than restated by hand.
//
//   The four coordinate enums (DConcurrencyProgress, DConcurrencyArity,
// DIterationConsistency, DReclamationObligation) are the shared concurrency
// VOCABULARY and are defined once in concurrency_strategy_tags.hpp (included
// above), so the lower mechanism layer can name a progress grade without a
// cycle.  This header owns only the strategy -> signature MAPPING and the
// `DConcurrencySignature` aggregate that bundles them.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DConcurrencySignature
//   struct: the monograph tuple for a realisation. Progress is split into READ
// and WRITE grades because several strategies differ across the two (e.g.
// copy-on-write and RCU are wait-free for readers while serializing writers).
struct DConcurrencySignature
{
    DConcurrencyProgress::value   m_read_progress;
    DConcurrencyProgress::value   m_write_progress;
    DConcurrencyArity::value      m_arity;
    DIterationConsistency::value  m_iteration;
    DReclamationObligation::value m_reclamation;
};

NS_INTERNAL

    // concurrency_signature_for
    //   helper: the signature carried by each strategy, taken from the
    // monograph's strategy table. Primary template covers `none` and any
    // future value (the sequential, non-concurrent default).
    template<DConcurrencyStrategy S>
    struct concurrency_signature_for
    {
        // none: the single-agent default. (An immutable container is
        // concurrent vacuously - wait-free / mwmr / snapshot / none - but
        // that is a property of the VALUE, tested by is_vacuously_concurrent,
        // not of this strategy classification.)
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::sequential,
            DConcurrencyProgress::sequential,
            DConcurrencyArity::swmr,
            DIterationConsistency::inconsistent,
            DReclamationObligation::none
        };
    };

    // locked: one lock per operation. Blocking; MWMR at the interface but
    // serial in execution (a reader-writer policy grants concurrent reads -
    // see DSupportsConcurrentReads). A traversal under the lock sees a frozen
    // value (snapshot). Reclamation is individual: freeing happens under the
    // lock, so no agent can hold a stale reference.
    // concurrency_signature_for<DConcurrencyStrategy::locked>
    //   trait: the `DConcurrencyStrategy::locked` case; it reports `{
    // DConcurrencyProgress::blocking,
    // DConcurrencyArity::mwmr, DIterationConsistency::snapshot,
    // DReclamationObligation::individual }`.
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::locked>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::blocking,
            DConcurrencyProgress::blocking,
            DConcurrencyArity::mwmr,
            DIterationConsistency::snapshot,
            DReclamationObligation::individual
        };
    };

    // cow: writers publish a new immutable version by a single atomic swing of
    // the root; readers dereference once and then read an immutable body.
    // Wait-free reads; writers lock-free (CAS on root) or serialized. A
    // reader's version never changes under it (snapshot by construction). Old
    // versions are freed once no reader holds them (reference count on
    // versions).
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::cow>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::wait_free,
            DConcurrencyProgress::lock_free,
            DConcurrencyArity::swmr,
            DIterationConsistency::snapshot,
            DReclamationObligation::reference_count
        };
    };

    // rcu: readers run in a synchronization-free critical section (a single
    // dereference); writers, serialized among themselves, publish with a
    // release and defer reclamation to a grace period. Wait-free reads;
    // writers serialized (blocking). Weakly-consistent unless a reader
    // snapshots.
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::rcu>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::wait_free,
            DConcurrencyProgress::blocking,
            DConcurrencyArity::swmr,
            DIterationConsistency::weakly_consistent,
            DReclamationObligation::grace_period
        };
    };

    // atomic: lock-free per-element std::atomic<T> over inline storage.
    // Lock-free reads and writes, MWMR, weakly-consistent traversal. Cells are
    // inline (not separately allocated node cells), so there is no
    // deferred-reclamation obligation.
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::atomic>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::lock_free,
            DConcurrencyProgress::lock_free,
            DConcurrencyArity::mwmr,
            DIterationConsistency::weakly_consistent,
            DReclamationObligation::none
        };
    };

    // hazard: lock-free pointer chasing where each reader publishes a hazard
    // and validates before dereferencing; a reclaimer frees an unlinked node
    // only when no hazard slot names it. Lock-free, MWMR, weakly-consistent;
    // reclamation by hazard scan (bounded un-reclaimed memory per agent).
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::hazard>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::lock_free,
            DConcurrencyProgress::lock_free,
            DConcurrencyArity::mwmr,
            DIterationConsistency::weakly_consistent,
            DReclamationObligation::hazard
        };
    };

    // hybrid: two or more strategies combined (e.g. locked metadata over a cow
    // payload). No single signature is exact; the conservative meet is
    // reported - blocking, MWMR, weakly-consistent, individual - and callers
    // that need precision should inspect the component strategies.
    template<>
    struct concurrency_signature_for<DConcurrencyStrategy::hybrid>
    {
        static constexpr DConcurrencySignature value = {
            DConcurrencyProgress::blocking,
            DConcurrencyProgress::blocking,
            DConcurrencyArity::mwmr,
            DIterationConsistency::weakly_consistent,
            DReclamationObligation::individual
        };
    };

NS_END  // internal

// concurrency_signature_of
//   type trait: the monograph signature (progress / arity / iteration /
// reclamation) a container carries, deduced from its strategy.
template<typename Type>
struct concurrency_signature_of
{
    static constexpr DConcurrencySignature value =
        internal::concurrency_signature_for<
            concurrency_strategy_of_v<Type>>::value;
};

template<typename Type>
inline constexpr DConcurrencySignature concurrency_signature_of_v =
    concurrency_signature_of<Type>::value;

// --- convenience projections of the signature -------------------------------

// read_progress_of / write_progress_of
//   trait: the per-side progress grade of Type's realisation.
template<typename Type>
inline constexpr DConcurrencyProgress::value read_progress_of_v =
    concurrency_signature_of<Type>::value.m_read_progress;

template<typename Type>
inline constexpr DConcurrencyProgress::value write_progress_of_v =
    concurrency_signature_of<Type>::value.m_write_progress;

// concurrency_arity_of
//   trait: the interface arity (SWMR / MWMR) of Type's realisation.
template<typename Type>
inline constexpr DConcurrencyArity::value concurrency_arity_of_v =
    concurrency_signature_of<Type>::value.m_arity;

// iteration_consistency_of
//   trait: the overlap-semantics of a concurrent traversal of Type.
template<typename Type>
inline constexpr DIterationConsistency::value iteration_consistency_of_v =
    concurrency_signature_of<Type>::value.m_iteration;

// reclamation_obligation_of
//   trait: the safe-reclamation discipline Type owes.
template<typename Type>
inline constexpr DReclamationObligation::value reclamation_obligation_of_v =
    concurrency_signature_of<Type>::value.m_reclamation;

// is_lock_free_container / is_wait_free_reader_container
//   trait: progress-grade shorthands. A container is "lock-free" here when
// BOTH sides are at least lock-free; "wait-free reader" when reads are
// wait-free (the property COW and RCU buy).
template<typename Type>
inline constexpr bool is_lock_free_container_v =
    ( read_progress_of_v<Type>  >= DConcurrencyProgress::lock_free &&
      write_progress_of_v<Type> >= DConcurrencyProgress::lock_free );

template<typename Type>
inline constexpr bool is_wait_free_reader_container_v =
    ( read_progress_of_v<Type> == DConcurrencyProgress::wait_free );

// offers_snapshot_iteration_v
//   trait: true if a concurrent traversal sees one frozen value.
template<typename Type>
inline constexpr bool offers_snapshot_iteration_v =
    ( iteration_consistency_of_v<Type> == DIterationConsistency::snapshot );

#endif  // C++11


//==============================================================================
// 7.  COMBINED CLASSIFICATION
//==============================================================================

// DContainerConcurrencyClass
//   struct: complete concurrency classification. Combines strategy (this file)
// with safety level (threadsafe container traits) and the monograph signature.
// All members are static constexpr.
template<typename Type>
struct DContainerConcurrencyClass
{
    // strategy
    static constexpr bool is_locked = is_locked_container_v<Type>;
    static constexpr bool is_cow    = is_cow_container_v<Type>;
    static constexpr bool is_rcu    = is_rcu_container_v<Type>;
    static constexpr bool is_atomic = is_atomic_container_v<Type>;
    static constexpr bool is_hazard = is_hazard_container_v<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DConcurrencyStrategy strategy =
        concurrency_strategy_of_v<Type>;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // level (forwarded from threadsafe traits)
    static constexpr DThreadSafetyLevel::value level =
        container_thread_safety_level_v<Type>;

    // aggregate concurrency (monograph axis)
    static constexpr bool is_concurrent = is_concurrent_container_v<Type>;
    static constexpr bool is_synchronized = is_synchronized_container_v<Type>;
    static constexpr bool is_vacuously_concurrent =
        is_vacuously_concurrent_v<Type>;
    static constexpr bool is_sequential = is_unsynchronized_container_v<Type>;
    static constexpr bool concurrent_reads =
        supports_concurrent_reads_v<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // monograph signature (progress / arity / iteration / reclamation)
    static constexpr DConcurrencySignature         signature =
        concurrency_signature_of_v<Type>;
    static constexpr DConcurrencyProgress::value   read_progress =
        signature.m_read_progress;
    static constexpr DConcurrencyProgress::value   write_progress =
        signature.m_write_progress;
    static constexpr DConcurrencyArity::value      arity =
        signature.m_arity;
    static constexpr DIterationConsistency::value  iteration =
        signature.m_iteration;
    static constexpr DReclamationObligation::value reclamation =
        signature.m_reclamation;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONCURRENCY_STRATEGY_TRAITS_HPP
