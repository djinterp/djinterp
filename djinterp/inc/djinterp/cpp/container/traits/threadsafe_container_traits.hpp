/*******************************************************************************
* djinterp [container]                           threadsafe_container_traits.hpp
*
* Thread-safety detection: lock policies, mutexes and safety levels.
*   Provides compile-time detection of thread-safety capabilities at the
* container level, including lock policy classification, mutex type extraction,
* and synchronization strategy selection.
*   Detection operates at three levels:
*     1. Lock policy:    does the container expose a lock_policy_type
*        alias with the expected structural members (mutex_type,
*        read_lock_type, write_lock_type, is_threadsafe, etc.)?
*     2. Direct locking: does the container itself expose lock(),
*        unlock(), try_lock(), lock_shared(), etc.?
*     3. Atomic state:   does the container use atomic members for
*        lock-free metadata (size, version)?
*   The lockable named requirement traits (is_basic_lockable, is_lockable,
* is_shared_lockable, is_timed_lockable) are defined in section 3 below using
* structural SFINAE detection. They mirror the standard library's named
* requirements:
*     BasicLockable   - lock(), unlock()
*     Lockable        - BasicLockable + try_lock()
*     SharedLockable  - lock_shared(), unlock_shared() (C++17)
*     TimedLockable   - try_lock_for(duration) (C++11)
*   All detection is purely structural SFINAE.
*   Layering (monograph "Concurrency"). This is the mechanism layer: it answers
* how a container synchronizes and distils that into a DThreadSafetyLevel (a
* lock-policy taxonomy). The formal concurrency axis - is a container
* linearizable, and with what (progress, arity, iteration, reclamation)
* signature - is the semantics layer's remit and lives in
* concurrency_strategy_traits.hpp, which is built on top of this file. The one
* formal coordinate the mechanism can supply by itself is the progress grade of
* the lock discipline; section 6.1 bridges to it (lock_progress_of). Everything
* else is deliberately left upstream so the two layers do not restate each
* other.
*   Dependencies:
*     container_traits.hpp            - container classification
*     threadsafe.hpp                  - lock policies, DThreadSafetyLevel
*     concurrency_strategy_tags.hpp   - DConcurrencyProgress (bridge, 6.2)
*
* HOW TO USE
* ----------
*   Include it and ask is_threadsafe_container, container_thread_safety_level,
* lock_policy_of, container_mutex_type, is_lockable and its kin, or read
* DContainerThreadsafeClass<T>.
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
* path:      /inc/djinterp/cpp/container/traits/threadsafe_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.23
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOCK POLICY DETECTION
    ---------------------
2.  LOCK POLICY CLASSIFICATION
    --------------------------
3.  DIRECT LOCKING DETECTION
    ------------------------
    1.  Lockable Named Requirement Traits
    2.  Direct Lockable Container Detection
4.  ATOMIC STATE DETECTION
    ----------------------
5.  MUTEX TYPE EXTRACTION
    ---------------------
6.  THREAD SAFETY LEVEL DEDUCTION
    -----------------------------
    1.  Monograph Progress Bridge
7.  CONVENIENCE PREDICATES
    ----------------------
8.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_THREADSAFE_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_THREADSAFE_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono
#include <type_traits>  // std::false_type, std::true_type,
                        // std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/type_traits.hpp"                // clean_t,
                                                     // through type_utility.hpp
#include "../../sync/threadsafe.hpp"                 // DThreadSafetyLevel,
                                                     // through lock_policy.hpp
#include "../../sync/concurrency_strategy_tags.hpp"  // DConcurrencyProgress
#include "./container_traits.hpp"                    // D_TYPE_TRAIT_DETECTED,
                                                     // through trait_detect.hpp


NS_DJINTERP


//==============================================================================
// 1.  LOCK POLICY DETECTION
//==============================================================================
// Detects whether a container exposes a lock_policy_type
// alias and whether that policy satisfies the structural
// contract defined in threadsafe.hpp.

// has_lock_policy_type
//   type trait: true if the container exposes a lock_policy_type alias.
D_TYPE_TRAIT_DETECTED(has_lock_policy_type,
                      typename Type::lock_policy_type)

// has_mutex_type_alias
//   type trait: true if the container (or its policy) exposes a mutex_type
// alias.
D_TYPE_TRAIT_DETECTED(has_mutex_type_alias,
                      typename Type::mutex_type)

NS_INTERNAL

    // --- policy structural checks ---

    // policy_has_mutex_type
    template<typename Predicate,
             typename = void>
    struct policy_has_mutex_type : std::false_type
    {};

    // policy_has_mutex_type<Predicate, void_t<typename
    // Predicate::mutex_type>>
    //   trait: the `void_t<typename Predicate::mutex_type>` case; it reports
    // true.
    template<typename Predicate>
    struct policy_has_mutex_type<Predicate,
        void_t<typename Predicate::mutex_type>>
        : std::true_type
    {};

    // policy_has_read_lock
    template<typename Predicate,
             typename = void>
    struct policy_has_read_lock : std::false_type
    {};

    // policy_has_read_lock<Predicate, void_t<typename
    // Predicate::read_lock_type>>
    //   trait: the `void_t<typename Predicate::read_lock_type>` case; it
    // reports true.
    template<typename Predicate>
    struct policy_has_read_lock<Predicate,
                                void_t<typename Predicate::read_lock_type>>
        : std::true_type
    {};

    // policy_has_write_lock
    template<typename Predicate,
             typename = void>
    struct policy_has_write_lock : std::false_type
    {};

    // policy_has_write_lock<Predicate, void_t<typename
    // Predicate::write_lock_type>>
    //   trait: the `void_t<typename Predicate::write_lock_type>` case; it
    // reports true.
    template<typename Predicate>
    struct policy_has_write_lock<Predicate,
        void_t<typename Predicate::write_lock_type>>
        : std::true_type
    {};

    // policy_has_is_threadsafe
    template<typename Predicate,
             typename = void>
    struct policy_has_is_threadsafe : std::false_type
    {};

    // policy_has_is_threadsafe<Predicate,
    // void_t<decltype(Predicate::is_threadsafe)>>
    //   trait: the `void_t<decltype(Predicate::is_threadsafe)>` case; it
    // reports true.
    template<typename Predicate>
    struct policy_has_is_threadsafe<Predicate,
        void_t<decltype(Predicate::is_threadsafe)>>
        : std::true_type
    {};

    // policy_has_level
    template<typename Predicate,
             typename = void>
    struct policy_has_level : std::false_type
    {};

    // policy_has_level<Predicate, void_t<decltype(Predicate::level)>>
    //   trait: the `void_t<decltype(Predicate::level)>` case; it reports true.
    template<typename Predicate>
    struct policy_has_level<Predicate,
        void_t<decltype(Predicate::level)>>
        : std::true_type
    {};

    // policy_has_supports_shared
    template<typename Predicate,
             typename = void>
    struct policy_has_supports_shared : std::false_type
    {};

    // policy_has_supports_shared<Predicate,
    // void_t<decltype(Predicate::supports_shared)>>
    //   trait: the `void_t<decltype(Predicate::supports_shared)>` case; it
    // reports true.
    template<typename Predicate>
    struct policy_has_supports_shared<Predicate,
        void_t<decltype(Predicate::supports_shared)>>
        : std::true_type
    {};

    // policy_has_supports_timed
    template<typename Predicate,
             typename = void>
    struct policy_has_supports_timed : std::false_type
    {};

    // policy_has_supports_timed<Predicate,
    // void_t<decltype(Predicate::supports_timed)>>
    //   trait: the `void_t<decltype(Predicate::supports_timed)>` case; it
    // reports true.
    template<typename Predicate>
    struct policy_has_supports_timed<Predicate,
        void_t<decltype(Predicate::supports_timed)>>
        : std::true_type
    {};

    // is_valid_lock_policy_check
    //   helper: true when a policy type satisfies the minimum structural
    // contract (mutex_type + read_lock_type + write_lock_type + is_threadsafe).
    template<typename Predicate>
    struct is_valid_lock_policy_check
    {
        static constexpr bool value =
            ( policy_has_mutex_type<Predicate>::value  &&
              policy_has_read_lock<Predicate>::value   &&
              policy_has_write_lock<Predicate>::value  &&
              policy_has_is_threadsafe<Predicate>::value );
    };

    // safe_lock_policy
    //   helper: extracts lock_policy_type from a container if present,
    // otherwise yields DNullLockPolicy.
    template<typename Type,
             typename = void>
    struct safe_lock_policy
    {
        using type = DNullLockPolicy;
    };

    // safe_lock_policy<Type, void_t<typename Type::lock_policy_type>>
    //   trait: the `void_t<typename Type::lock_policy_type>` case; it maps to
    // `typename Type::lock_policy_type`.
    template<typename Type>
    struct safe_lock_policy<Type, void_t<typename Type::lock_policy_type>>
    {
        using type = typename Type::lock_policy_type;
    };

    template<typename Type>
    using safe_lock_policy_t = typename safe_lock_policy<Type>::type;

NS_END  // internal

// has_valid_lock_policy
//   type trait: true if the container exposes a lock_policy_type that
// satisfies the structural contract (mutex_type, read/write lock types,
// is_threadsafe flag).
template<typename Type>
struct has_valid_lock_policy
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( has_lock_policy_type_v<clean_type> &&
          internal::is_valid_lock_policy_check<
              internal::safe_lock_policy_t<
                  clean_type>>::value );
};

template<typename Type>
inline constexpr bool has_valid_lock_policy_v =
    has_valid_lock_policy<Type>::value;


//==============================================================================
// 2.  LOCK POLICY CLASSIFICATION
//==============================================================================
// Queries the policy's static constexpr members to
// classify its capabilities.

// DPolicyIsThreadsafe
//   type trait: true if the container's lock policy has is_threadsafe == true.
template<typename Type>
struct DPolicyIsThreadsafe
{
    using clean_type = clean_t<Type>;
    using policy =
        internal::safe_lock_policy_t<clean_type>;

    static constexpr bool value =
        ( has_valid_lock_policy_v<clean_type> &&
          policy::is_threadsafe );
};

template<typename Type>
inline constexpr bool policy_is_threadsafe_v =
    DPolicyIsThreadsafe<Type>::value;

// DPolicySupportsShared
//   type trait: true if the container's lock policy supports reader/writer
// (shared) locking.
NS_INTERNAL

    // policy_shared_value
    //   trait: a policy's supports_shared, read only where the policy has
    // one - a && does not keep the compiler from naming the member of a
    // policy that lacks it.
    template<typename Policy,
             bool     Has = policy_has_supports_shared<Policy>::value>
    struct policy_shared_value : std::false_type
    {};

    // policy_shared_value<Policy, true>
    //   trait: the member, where there is one.
    template<typename Policy>
    struct policy_shared_value<Policy, true>
        : std::integral_constant<bool, Policy::supports_shared>
    {};

NS_END  // internal

template<typename Type>
struct DPolicySupportsShared
{
    using clean_type = clean_t<Type>;
    using policy =
        internal::safe_lock_policy_t<clean_type>;

    static constexpr bool value =
        ( has_valid_lock_policy_v<clean_type> &&
          internal::policy_shared_value<policy>::value );
};

template<typename Type>
inline constexpr bool policy_supports_shared_v =
    DPolicySupportsShared<Type>::value;

// DPolicySupportsTimed
//   type trait: true if the container's lock policy supports timeout-based
// locking.
template<typename Type>
struct DPolicySupportsTimed
{
    using clean_type = clean_t<Type>;
    using policy =
        internal::safe_lock_policy_t<clean_type>;

    static constexpr bool value =
        ( has_valid_lock_policy_v<clean_type>  &&
          internal::policy_has_supports_timed<
              policy>::value                   &&
          policy::supports_timed );
};

template<typename Type>
inline constexpr bool policy_supports_timed_v =
    DPolicySupportsTimed<Type>::value;


//==============================================================================
// 3.  DIRECT LOCKING DETECTION
//==============================================================================
// Detects whether the container itself exposes lock/unlock
// methods (as opposed to delegating to a policy).
//
// Section 3.1 defines the lockable named requirement
// traits (BasicLockable, Lockable, SharedLockable,
// TimedLockable).  Section 3.2 applies them to container
// types via the is_directly_* family.

// 3.1    Lockable Named Requirement Traits
//------------------------------------------------------------------------------
// Structural SFINAE detection mirroring the standard
// library's lockable named requirements.  Detection is
// purely on the presence of the required member functions;
// the return types are not constrained, matching the named
// requirement specifications.

// has_lock_method
//   type trait: true if Type exposes a .lock() method.
D_TYPE_TRAIT_DETECTED(has_lock_method,
                      decltype(std::declval<Type&>().lock()))

// has_unlock_method
//   type trait: true if Type exposes a .unlock() method.
D_TYPE_TRAIT_DETECTED(has_unlock_method,
                      decltype(std::declval<Type&>().unlock()))

// has_try_lock_method
//   type trait: true if Type exposes a .try_lock() method.
D_TYPE_TRAIT_DETECTED(has_try_lock_method,
                      decltype(std::declval<Type&>().try_lock()))

// has_lock_shared_method
//   type trait: true if Type exposes a .lock_shared() method.
D_TYPE_TRAIT_DETECTED(has_lock_shared_method,
                      decltype(std::declval<Type&>().lock_shared()))

// has_unlock_shared_method
//   type trait: true if Type exposes a .unlock_shared() method.
D_TYPE_TRAIT_DETECTED(has_unlock_shared_method,
                      decltype(std::declval<Type&>().unlock_shared()))

// has_try_lock_shared_method
//   type trait: true if Type exposes a .try_lock_shared() method.
D_TYPE_TRAIT_DETECTED(has_try_lock_shared_method,
                      decltype(std::declval<Type&>().try_lock_shared()))

NS_INTERNAL

    // has_try_lock_for_helper
    //   helper: detects try_lock_for(duration) by probing with a concrete
    // std::chrono::nanoseconds argument.
    template<typename Type,
             typename = void>
    struct has_try_lock_for_helper : std::false_type
    {};

    // has_try_lock_for_helper<Type,
    // void_t<decltype(std::declval<Type&>().try_lock_for(
    // std::declval<std::chrono::nanoseconds>()))>>
    //   trait: the `void_t<decltype(std::declval<Type&>().try_lock_for(
    // std::declval<std::chrono::nanoseconds>()))>` case; it reports true.
    template<typename Type>
    struct has_try_lock_for_helper<Type,
        void_t<decltype(std::declval<Type&>().try_lock_for(
                            std::declval<std::chrono::nanoseconds>()))>>
        : std::true_type
    {};

NS_END  // internal

// has_try_lock_for_method
//   type trait: true if Type exposes try_lock_for(duration).
template<typename Type>
struct has_try_lock_for_method
{
    static constexpr bool value =
        internal::has_try_lock_for_helper<Type>::value;
};

template<typename Type>
inline constexpr bool has_try_lock_for_method_v =
    has_try_lock_for_method<Type>::value;

// is_basic_lockable
//   type trait: true if Type satisfies the BasicLockable named requirement:
// exposes lock() and unlock().
template<typename Type>
struct is_basic_lockable
{
    static constexpr bool value =
        ( has_lock_method<Type>::value &&
          has_unlock_method<Type>::value );
};

template<typename Type>
inline constexpr bool is_basic_lockable_v =
    is_basic_lockable<Type>::value;

// is_lockable
//   type trait: true if Type satisfies the Lockable named requirement:
// BasicLockable + try_lock().
template<typename Type>
struct is_lockable
{
    static constexpr bool value =
        ( is_basic_lockable<Type>::value &&
          has_try_lock_method<Type>::value );
};

template<typename Type>
inline constexpr bool is_lockable_v =
    is_lockable<Type>::value;

// is_shared_lockable
//   type trait: true if Type satisfies the SharedLockable named requirement:
// lock_shared() and unlock_shared().
template<typename Type>
struct is_shared_lockable
{
    static constexpr bool value =
        ( has_lock_shared_method<Type>::value &&
          has_unlock_shared_method<Type>::value );
};

template<typename Type>
inline constexpr bool is_shared_lockable_v =
    is_shared_lockable<Type>::value;

// is_timed_lockable
//   type trait: true if Type satisfies the TimedLockable named requirement:
// BasicLockable + try_lock_for(duration).
template<typename Type>
struct is_timed_lockable
{
    static constexpr bool value =
        ( is_basic_lockable<Type>::value &&
          has_try_lock_for_method<Type>::value );
};

template<typename Type>
inline constexpr bool is_timed_lockable_v =
    is_timed_lockable<Type>::value;

// 3.2    Direct Lockable Container Detection
//------------------------------------------------------------------------------
// is_directly_lockable
//   type trait: true if the container itself satisfies the BasicLockable named
// requirement (has lock()/unlock()).
template<typename Type>
struct is_directly_lockable
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        djinterp::is_basic_lockable<
            clean_type>::value;
};

template<typename Type>
inline constexpr bool is_directly_lockable_v =
    is_directly_lockable<Type>::value;

// is_directly_shared_lockable
//   type trait: true if the container itself satisfies the SharedLockable
// named requirement.
template<typename Type>
struct is_directly_shared_lockable
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        djinterp::is_shared_lockable<
            clean_type>::value;
};

template<typename Type>
inline constexpr bool is_directly_shared_lockable_v =
    is_directly_shared_lockable<Type>::value;

// is_directly_timed_lockable
//   type trait: true if the container itself satisfies the TimedLockable named
// requirement.
template<typename Type>
struct is_directly_timed_lockable
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        djinterp::is_timed_lockable<
            clean_type>::value;
};

template<typename Type>
inline constexpr bool is_directly_timed_lockable_v =
    is_directly_timed_lockable<Type>::value;

// has_get_mutex_method
//   type trait: true if the container exposes a .get_mutex() or .mutex()
// method returning a reference to its internal mutex.
D_TYPE_TRAIT_DETECTED(has_get_mutex_method,
                      decltype(std::declval<Type&>().mutex()))

D_TYPE_TRAIT_DETECTED(has_get_mutex_accessor,
                      decltype(std::declval<Type&>().get_mutex()))


//==============================================================================
// 4.  ATOMIC STATE DETECTION
//==============================================================================
// Detects whether the container uses atomic members for
// lock-free metadata tracking.

// has_atomic_size
//   type trait: true if the container exposes an atomic_size_type alias or
// uses std::atomic<size_t> for its size member.
D_TYPE_TRAIT_DETECTED(has_atomic_size_type,
                      typename Type::atomic_size_type)

// has_atomic_version
//   type trait: true if the container exposes a version stamp via std::atomic
// for ABA-safe operations.
D_TYPE_TRAIT_DETECTED(has_atomic_version_type,
                      typename Type::atomic_version_type)

// has_version_method
//   type trait: true if the container has a .version() const method returning
// a version stamp. Defined in container_traits.hpp, which n-ary trees read
// too (decision L1).


//==============================================================================
// 5.  MUTEX TYPE EXTRACTION
//==============================================================================
// SFINAE-safe extraction of the mutex type from a
// container's lock policy or direct members.

NS_INTERNAL

    template<typename Type,
             typename = void>
    struct container_mutex_type_impl
    {
        using type = void;
    };

    // priority 1: lock_policy_type::mutex_type
    template<typename Type>
    struct container_mutex_type_impl<Type,
        std::enable_if_t<
            ( has_lock_policy_type_v<Type> &&
              policy_has_mutex_type<
                safe_lock_policy_t<Type>>::value )>>
    {
        using type =
            typename safe_lock_policy_t<
                Type>::mutex_type;
    };

    // priority 2: direct mutex_type alias
    template<typename Type>
    struct container_mutex_type_impl<Type,
        std::enable_if_t<
            ( !has_lock_policy_type_v<Type> &&
              has_mutex_type_alias_v<Type> )>>
    {
        using type = typename Type::mutex_type;
    };

NS_END  // internal

// container_mutex_type
//   type trait: extracts the mutex type from a container, yielding void if
// none is available.
template<typename Type>
struct container_mutex_type
{
    using type =
        typename internal::container_mutex_type_impl<
            clean_t<Type>>::type;
};

// container_mutex_type_t
//   type: the carrier of container_mutex_type - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Type>
using container_mutex_type_t =
    typename container_mutex_type<Type>::type;

// lock_policy_of
//   type trait: extracts the lock policy from a container, yielding
// DNullLockPolicy if none is declared.
template<typename Type>
struct lock_policy_of
{
    using type =
        internal::safe_lock_policy_t<clean_t<Type>>;
};

// lock_policy_of_t
//   type: the carrier of lock_policy_of - its `::type`, for use where a type
// rather than a value is wanted.
template<typename Type>
using lock_policy_of_t =
    typename lock_policy_of<Type>::type;


//==============================================================================
// 6.  THREAD SAFETY LEVEL DEDUCTION
//==============================================================================
// Determines the effective DThreadSafetyLevel for a
// container based on its detected capabilities.

NS_INTERNAL

    // DPolicyLevelOrNone
    //   trait: a lock policy's own `level`, or none when it declares no level.
    // `Policy::level` is named only in the specialization chosen when the
    // policy has one, so no compiler instantiates it for a policy without one.
    template<typename Policy,
             bool     HasLevel = policy_has_level<Policy>::value>
    struct DPolicyLevelOrNone
    {
        static constexpr DThreadSafetyLevel::value value =
            DThreadSafetyLevel::none;
    };

    template<typename Policy>
    struct DPolicyLevelOrNone<Policy, true>
    {
        static constexpr DThreadSafetyLevel::value value = Policy::level;
    };

    template<typename Type>
    struct DThreadSafetyLevelImpl
    {
        using clean_type = clean_t<Type>;
        using policy = safe_lock_policy_t<clean_type>;

        static constexpr DThreadSafetyLevel::value value =

            // policy with explicit level
            ( has_valid_lock_policy_v<clean_type> &&
              policy_has_level<policy>::value )
                ? DPolicyLevelOrNone<policy>::value

            // directly shared + timed lockable
            : ( is_directly_shared_lockable_v<
                    clean_type> &&
                is_directly_timed_lockable_v<
                    clean_type> )
                ? DThreadSafetyLevel::shared_timed

            // directly shared lockable
            : is_directly_shared_lockable_v<clean_type>
                ? DThreadSafetyLevel::shared

            // directly timed lockable
            : is_directly_timed_lockable_v<clean_type>
                ? DThreadSafetyLevel::timed

            // directly exclusively lockable
            : is_directly_lockable_v<clean_type>
                ? DThreadSafetyLevel::exclusive

            // has atomic state only
            : ( has_atomic_size_type_v<clean_type> ||
                has_atomic_version_type_v<clean_type> )
                ? DThreadSafetyLevel::atomic_only

            : DThreadSafetyLevel::none;
    };

NS_END  // internal

// container_thread_safety_level
//   type trait: deduces the effective thread safety level for a container.
template<typename Type>
struct container_thread_safety_level
{
    static constexpr DThreadSafetyLevel::value value =
        internal::DThreadSafetyLevelImpl<
            Type>::value;
};

template<typename Type>
inline constexpr DThreadSafetyLevel::value
    container_thread_safety_level_v =
        container_thread_safety_level<Type>::value;

// 6.1    Monograph Progress Bridge
//------------------------------------------------------------------------------
//   This file is the MECHANISM layer: it detects HOW a container
// synchronizes (lock policy, lockable requirements, mutex, atomic state) and
// distils it into DThreadSafetyLevel.  That level is a lock-policy taxonomy,
// not one of the monograph's concurrency coordinates.  The single bridge to
// the formal vocabulary that the mechanism alone can supply is the PROGRESS
// grade of the lock discipline:
//
//     none          -> sequential   (safe only under a single agent)
//     atomic_only   -> lock_free     (lock-free metadata; no held lock)
//     exclusive     -> blocking      (an agent waits on a held lock)
//     timed         -> blocking
//     shared        -> blocking      (readers concurrent - see
//     shared_timed  -> blocking       DSupportsConcurrentReads - but a
//                                     writer still blocks)
//
//   The rest of the monograph signature - ARITY, ITERATION overlap-
// semantics, and the RECLAMATION obligation - is NOT derivable from the lock
// mechanism (a lock-free or immutable container carries level `none` yet is
// concurrent), so it is deliberately left to the strategy layer,
// concurrency_strategy_traits.hpp, which maps a strategy to a full
// DConcurrencySignature.  Keeping the bridge this thin is what prevents the
// two layers from duplicating each other.
//   The reader-side arity refinement the mechanism DOES know
// (shared -> concurrent readers) is already exposed as
// DSupportsConcurrentReads below.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // lock_progress_impl
    //   helper: maps a container's deduced DThreadSafetyLevel to the progress
    // grade of its lock discipline.
    template<typename Type>
    struct lock_progress_impl
    {
        static constexpr DThreadSafetyLevel::value lvl =
            container_thread_safety_level_v<clean_t<Type>>;

        static constexpr DConcurrencyProgress::value value =
            ( lvl == DThreadSafetyLevel::none )
                ? DConcurrencyProgress::sequential
            : ( lvl == DThreadSafetyLevel::atomic_only )
                ? DConcurrencyProgress::lock_free
                : DConcurrencyProgress::blocking;
    };

NS_END  // internal

// lock_progress_of
//   type trait: the monograph progress grade (sequential / lock_free /
// blocking) that a container's LOCK discipline provides. This is the only
// concurrency-axis coordinate the mechanism layer can supply on its own;
// arity, iteration, and reclamation come from the strategy layer.
template<typename Type>
struct lock_progress_of
{
    static constexpr DConcurrencyProgress::value value =
        internal::lock_progress_impl<Type>::value;
};

template<typename Type>
inline constexpr DConcurrencyProgress::value lock_progress_of_v =
    lock_progress_of<Type>::value;

#endif  // C++11


//==============================================================================
// 7.  CONVENIENCE PREDICATES
//==============================================================================

// is_threadsafe_container
//   type trait: true if the container provides any form of thread safety
// (policy-based, direct locking, or atomic state).
template<typename Type>
struct is_threadsafe_container
{
    static constexpr bool value =
        ( container_thread_safety_level_v<Type> !=
          DThreadSafetyLevel::none );
};

template<typename Type>
inline constexpr bool is_threadsafe_container_v =
    is_threadsafe_container<Type>::value;

// is_non_threadsafe_container
//   type trait: true if the container has no thread safety mechanisms.
template<typename Type>
struct is_non_threadsafe_container
{
    static constexpr bool value =
        ( container_thread_safety_level_v<Type> ==
          DThreadSafetyLevel::none );
};

template<typename Type>
inline constexpr bool is_non_threadsafe_container_v =
    is_non_threadsafe_container<Type>::value;

// DSupportsConcurrentReads
//   type trait: true if the container supports multiple concurrent readers
// (shared locking or atomic-only).
template<typename Type>
struct DSupportsConcurrentReads
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( policy_supports_shared_v<clean_type>       ||
          is_directly_shared_lockable_v<clean_type>  ||
          ( container_thread_safety_level_v<
                clean_type> ==
            DThreadSafetyLevel::atomic_only ) );
};

template<typename Type>
inline constexpr bool supports_concurrent_reads_v =
    DSupportsConcurrentReads<Type>::value;

// DSupportsTimedLocking
//   type trait: true if the container supports timeout-based lock acquisition.
template<typename Type>
struct DSupportsTimedLocking
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( policy_supports_timed_v<clean_type> ||
          is_directly_timed_lockable_v<clean_type> );
};

template<typename Type>
inline constexpr bool supports_timed_locking_v =
    DSupportsTimedLocking<Type>::value;

// has_version_tracking
//   type trait: true if the container tracks a version stamp for optimistic
// concurrency control or ABA prevention.
template<typename Type>
struct has_version_tracking
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( has_atomic_version_type_v<clean_type> ||
          has_version_method_v<clean_type> );
};

template<typename Type>
inline constexpr bool has_version_tracking_v =
    has_version_tracking<Type>::value;


//==============================================================================
// 8.  COMBINED CLASSIFICATION
//==============================================================================

// DContainerThreadsafeClass
//   struct: complete thread-safety classification of a container type. All
// members are static constexpr.
template<typename Type>
struct DContainerThreadsafeClass
{
    // lock policy
    static constexpr bool has_policy =
        has_valid_lock_policy_v<Type>;
    static constexpr bool policy_threadsafe =
        policy_is_threadsafe_v<Type>;
    static constexpr bool policy_shared =
        policy_supports_shared_v<Type>;
    static constexpr bool policy_timed =
        policy_supports_timed_v<Type>;

    // direct locking
    static constexpr bool directly_lockable =
        is_directly_lockable_v<Type>;
    static constexpr bool directly_shared =
        is_directly_shared_lockable_v<Type>;
    static constexpr bool directly_timed =
        is_directly_timed_lockable_v<Type>;
    static constexpr bool has_mutex_accessor =
        ( has_get_mutex_method_v<Type> ||
          has_get_mutex_accessor_v<Type> );

    // atomic state
    static constexpr bool has_atomic_size =
        has_atomic_size_type_v<Type>;
    static constexpr bool has_atomic_version =
        has_atomic_version_type_v<Type>;
    static constexpr bool has_version =
        has_version_tracking_v<Type>;

    // deduced level
    static constexpr DThreadSafetyLevel::value level =
        container_thread_safety_level_v<Type>;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // monograph progress bridge (the lock discipline's progress grade; arity /
    // iteration / reclamation are the strategy layer's remit)
    static constexpr DConcurrencyProgress::value lock_progress =
        lock_progress_of_v<Type>;
#endif  // C++11

    // aggregate
    static constexpr bool is_threadsafe =
        is_threadsafe_container_v<Type>;
    static constexpr bool concurrent_reads =
        supports_concurrent_reads_v<Type>;
    static constexpr bool timed_locking =
        supports_timed_locking_v<Type>;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_THREADSAFE_CONTAINER_TRAITS_HPP
