/*******************************************************************************
* djinterp [cpp][sync]                                           lock_policy.hpp
*
* Lock policy definitions for the thread-safe framework.
*   Provides a hierarchy of lock policies that wrap different mutex types,
* each exposing a uniform interface for RAII guard construction. Policies
* are selected at compile time via template parameters; the DNullLockPolicy
* compiles to zero instructions, enabling the same code to be
* used in both single-threaded and multi-threaded contexts.
*
* THREAD SAFETY LEVEL HIERARCHY:
*   none            - no synchronization (single-threaded)
*   atomic_only     - lock-free atomics only (no mutex)
*   exclusive       - std::mutex (C++11) or platform mutex
*   timed           - std::timed_mutex (C++11)
*   shared          - std::shared_mutex (C++17)
*   shared_timed    - std::shared_timed_mutex (C++14/17)
*
* POLICY STRUCTS:
*   DNullLockPolicy         - no-op (all lock/unlock inlined away)
*   DExclusiveLockPolicy    - std::mutex-backed exclusive locking
*   DTimedLockPolicy        - std::timed_mutex-backed timed locking
*   DSharedLockPolicy       - std::shared_mutex reader/writer locking
*   DSharedTimedLockPolicy - std::shared_timed_mutex
*
* SELECTORS:
*   DSelectLockPolicy<Level> - maps DThreadSafetyLevel to a policy type
*   DDefaultLockPolicy       - alias for the project default
*
* VERSIONING:
*   C++98/03:  DNullLockPolicy only (no <mutex>)
*   C++11:     + DExclusiveLockPolicy, DTimedLockPolicy
*   C++14:     + DSharedTimedLockPolicy
*   C++17:     + DSharedLockPolicy
*
*
* path:      /inc/djinterp/cpp/sync/lock_policy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.10.03
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    THREAD SAFETY LEVEL ENUM
      ------------------------

II.   NULL LOCK POLICY
      ----------------

III.  EXCLUSIVE LOCK POLICY (C++11+)
      ------------------------------

IV.   TIMED LOCK POLICY (C++11+)
      --------------------------

V.    SHARED LOCK POLICY (C++17+)
      ---------------------------

VI.   SHARED TIMED LOCK POLICY (C++14+)
      ---------------------------------

VII.  POLICY SELECTOR
      ---------------

VIII. DEFAULT LOCK POLICY
      -------------------
*/

#ifndef DJINTERP_SYNC_LOCK_POLICY_HPP
#define DJINTERP_SYNC_LOCK_POLICY_HPP 1

// env.h first: the language checks below and the gates after them read
// its D_ENV_* results (it used to be a precondition, an #error if absent)
#include "../../env/env.h"  // D_ENV_LANG_*, D_ENV_CPP_FEATURE_*
#include "../djinterp.hpp"  // framework root

#ifndef __cplusplus
    #error "lock_policy.hpp can only be used in C++ compilation mode"
#endif

// std
#include <cstddef>

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <mutex>
#endif

#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    // std
    #include <shared_mutex>
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <shared_mutex>
#endif


NS_DJINTERP

// I.    Thread safety level enum
// DThreadSafetyLevel
//   enum: ordered hierarchy of thread-safety guarantees.
// Used by the trait system to classify types and by
// DSelectLockPolicy to map levels to concrete policy types.
//
// The ordering is significant: each level is a strict
// superset of the one below it.
struct DThreadSafetyLevel
{
    enum value
    {
        none         = 0,
        atomic_only  = 1,
        exclusive    = 2,
        timed        = 3,
        shared       = 4,
        shared_timed = 5
    };
};

// DThreadSafetyLeavel
//   type: the declaration's old, misspelled name, kept as an alias so that
// code written against it still builds; like the struct, it names the
// struct, not the enum, so `DThreadSafetyLeavel::exclusive` still spells a
// value at every level.
typedef DThreadSafetyLevel DThreadSafetyLeavel;


// II.   Null lock policy
// DNoOpMutex
//   struct: zero-cost mutex substitute. Every operation
// is a no-op, compiled to nothing. Used by
// DNullLockPolicy for single-threaded use.
struct DNoOpMutex
{
    void lock()           {}
    void unlock()         {}
    bool try_lock()       { return true; }

    // shared interface (no-ops)
    void lock_shared()    {}
    void unlock_shared()  {}
};

// DNoOpGuard
//   struct: zero-cost RAII guard substitute. Holds a
// reference to the no-op mutex for interface consistency.
struct DNoOpGuard
{
    explicit DNoOpGuard(DNoOpMutex& /*unused*/) {}
    ~DNoOpGuard() {}

    DNoOpGuard(
        const DNoOpGuard&
    ) D_DELETE;
    DNoOpGuard& operator=(
        const DNoOpGuard&
    ) D_DELETE;
};

// DNullLockPolicy
//   struct: lock policy that provides no synchronization.
// All operations compile to nothing. This is the default
// for single-threaded use and allows the same
// implementation to be used without locking
// overhead.
struct DNullLockPolicy
{
    // --- type aliases ---
    typedef DNoOpMutex mutex_type;
    typedef DNoOpGuard read_lock_type;
    typedef DNoOpGuard write_lock_type;

    // --- policy descriptors ---
    static const bool is_threadsafe = false;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::none;
#endif
};


// III.  Exclusive lock policy (C++11+)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DExclusiveLockPolicy
//   struct: wraps std::mutex for exclusive (writer-only)
// locking. Both read and write operations acquire the
// same exclusive lock - no reader concurrency.
struct DExclusiveLockPolicy
{
    // --- type aliases ---
    using mutex_type      = std::mutex;
    using read_lock_type  = std::unique_lock<std::mutex>;
    using write_lock_type = std::unique_lock<std::mutex>;

    // --- policy descriptors ---
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = false;
    static constexpr bool is_timed      = false;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
};


// IV.   Timed lock policy (C++11+)
// DTimedLockPolicy
//   struct: wraps std::timed_mutex for exclusive locking
// with timeout support. Enables try_lock_for /
// try_lock_until on the underlying mutex.
struct DTimedLockPolicy
{
    // --- type aliases ---
    using mutex_type      = std::timed_mutex;
    using read_lock_type  = std::unique_lock<std::timed_mutex>;
    using write_lock_type = std::unique_lock<std::timed_mutex>;

    // --- policy descriptors ---
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = false;
    static constexpr bool is_timed      = true;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::timed;
};

#endif  // C++11


// V.    Shared lock policy (C++17+)
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// DSharedLockPolicy
//   struct: wraps std::shared_mutex for reader/writer
// locking. Multiple readers can hold the lock
// concurrently; writers are exclusive.
struct DSharedLockPolicy
{
    // --- type aliases ---
    using mutex_type      = std::shared_mutex;
    using read_lock_type  = std::shared_lock<std::shared_mutex>;
    using write_lock_type = std::unique_lock<std::shared_mutex>;

    // --- policy descriptors ---
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = true;
    static constexpr bool is_timed      = false;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared;
};

#endif  // C++17


// VI.   Shared timed lock policy (C++14+)
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// DSharedTimedLockPolicy
//   struct: wraps std::shared_timed_mutex for reader/writer
// locking with timeout support. The most capable policy -
// supports concurrent readers, exclusive writers, and
// timed lock acquisition.
struct DSharedTimedLockPolicy
{
    // --- type aliases ---
    using mutex_type      = std::shared_timed_mutex;
    using read_lock_type  = std::shared_lock<std::shared_timed_mutex>;
    using write_lock_type = std::unique_lock<std::shared_timed_mutex>;

    // --- policy descriptors ---
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = true;
    static constexpr bool is_timed      = true;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared_timed;
};

#endif  // C++14


// VII.  Policy selector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // select_lock_policy_impl
    //   trait: primary template (unspecialized).
    template<DThreadSafetyLevel::value Level>
    struct select_lock_policy_impl;

    // none
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::none>
    {
        using type = DNullLockPolicy;
    };

    // atomic_only - no mutex, use DNullLockPolicy
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::atomic_only>
    {
        using type = DNullLockPolicy;
    };

    // exclusive
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::exclusive>
    {
        using type = DExclusiveLockPolicy;
    };

    // timed
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::timed>
    {
        using type = DTimedLockPolicy;
    };

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    // shared
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared>
    {
        using type = DSharedLockPolicy;
    };

#else

    // shared falls back to exclusive pre-C++17
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared>
    {
        using type = DExclusiveLockPolicy;
    };

#endif  // C++17

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

    // shared_timed
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared_timed>
    {
        using type = DSharedTimedLockPolicy;
    };

#else

    // shared_timed falls back to timed pre-C++14
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared_timed>
    {
        using type = DTimedLockPolicy;
    };

#endif  // C++14

NS_END  // internal

// DSelectLockPolicy
//   type: maps a DThreadSafetyLevel to the corresponding
// lock policy struct. Falls back to the highest available
// policy when the requested level is not supported by the
// current C++ standard.
template<DThreadSafetyLevel::value Level>
using DSelectLockPolicy =
    typename internal::select_lock_policy_impl<Level>::type;

#endif  // C++11


// VIII. Default lock policy
// The project default is shared locking when available
// (C++17+), exclusive otherwise, null pre-C++11.

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    using DDefaultLockPolicy = DSharedLockPolicy;
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    using DDefaultLockPolicy = DExclusiveLockPolicy;
#else
    typedef DNullLockPolicy DDefaultLockPolicy;
#endif


NS_END  // djinterp


#endif  // DJINTERP_SYNC_LOCK_POLICY_HPP
