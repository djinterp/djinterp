/*******************************************************************************
* djinterp [sync]                                                lock_policy.hpp
*
* Lock policy definitions for the thread-safe framework.
*   Provides a hierarchy of lock policies that wrap different mutex types,
* each exposing a uniform interface for RAII guard construction. Policies are
* selected at compile time through template parameters; DNullLockPolicy
* compiles to zero instructions, so the same code serves single-threaded and
* multi-threaded use. The levels of guarantee, weakest first:
*
*   none            no synchronization (single-threaded)
*   atomic_only     lock-free atomics only (no mutex)
*   exclusive       std::mutex (C++11) or a platform mutex
*   timed           std::timed_mutex (C++11)
*   shared          std::shared_mutex (C++17)
*   shared_timed    std::shared_timed_mutex (C++14)
*
* The policies, and what picks one:
*
*   DNullLockPolicy           no-op (every lock and unlock inlined away)
*   DExclusiveLockPolicy      std::mutex-backed exclusive locking (C++11)
*   DTimedLockPolicy          std::timed_mutex-backed timed locking (C++11)
*   DSharedLockPolicy         std::shared_mutex reader/writer locking (C++17)
*   DSharedTimedLockPolicy    std::shared_timed_mutex (C++14)
*   DSelectLockPolicy<Level>  maps a DThreadSafetyLevel to a policy type
*   DDefaultLockPolicy        the project default
*
*   Below C++11 only DNullLockPolicy is there, since there is no <mutex>.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp, and give a container a policy as its lock
* parameter: DExclusiveLockPolicy, DSharedLockPolicy, DSharedTimedLockPolicy,
* DTimedLockPolicy, or DNullLockPolicy for none.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/sync/lock_policy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE THREAD-SAFETY LEVELS
    ------------------------
2.  THE NULL POLICY
    ---------------
3.  THE EXCLUSIVE POLICY
    --------------------
4.  THE TIMED POLICY
    ----------------
5.  THE SHARED POLICY
    -----------------
6.  THE SHARED TIMED POLICY
    -----------------------
7.  THE POLICY SELECTOR
    -------------------
8.  THE DEFAULT POLICY
    ------------------
*/

#ifndef DJINTERP_SYNC_LOCK_POLICY_HPP
#define DJINTERP_SYNC_LOCK_POLICY_HPP 1

// env.h first: the language checks below and the gates after them read
// its D_ENV_* results (it used to be a precondition, an #error if absent)
#include "../../env/env.h"  // D_ENV_LANG_*, D_ENV_CPP_FEATURE_*
#include "../djinterp.hpp"  // framework root

#ifndef __cplusplus
    #error "lock_policy.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <mutex>  // std::mutex, std::timed_mutex, std::unique_lock
#endif

#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    // std
    #include <shared_mutex>  // std::shared_timed_mutex, std::shared_mutex
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <shared_mutex>  // std::shared_timed_mutex, std::shared_mutex
#endif

NS_DJINTERP


//==============================================================================
// 1.  THE THREAD-SAFETY LEVELS
//==============================================================================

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


//==============================================================================
// 2.  THE NULL POLICY
//==============================================================================

// DNoOpMutex
//   struct: zero-cost mutex substitute. Every operation
// is a no-op, compiled to nothing. Used by
// DNullLockPolicy for single-threaded use.
struct DNoOpMutex
{
    /**
     * @brief Does nothing: there is no other thread to keep out.
     */
    void lock()
    {
        return;
    }

    /**
     * @brief Does nothing.
     */
    void unlock()
    {
        return;
    }

    /**
     * @brief Takes nothing, and always succeeds.
     *
     * @return `true`.
     */
    bool try_lock()
    {
        return true;
    }

    /**
     * @brief Does nothing, as lock() does.
     */
    void lock_shared()
    {
        return;
    }

    /**
     * @brief Does nothing.
     */
    void unlock_shared()
    {
        return;
    }
};

// DNoOpGuard
//   struct: zero-cost RAII guard substitute. Holds a
// reference to the no-op mutex for interface consistency.
struct DNoOpGuard
{
    /**
     * @brief Takes nothing: the mutex is a no-op.
     *
     * @param[in] _mutex  the no-op mutex; unused.
     */
    explicit
    DNoOpGuard(
        DNoOpMutex& _mutex
    )
    {
        (void)_mutex;
    }

    /**
     * @brief Gives nothing back.
     */
    ~DNoOpGuard()
    {}

    DNoOpGuard(
        const DNoOpGuard& _other
    ) D_DELETE;
    DNoOpGuard& operator=(
        const DNoOpGuard& _other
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
    // the mutex and the locks the guards take
    typedef DNoOpMutex mutex_type;
    typedef DNoOpGuard read_lock_type;
    typedef DNoOpGuard write_lock_type;

    // what the policy guarantees
    static const bool is_threadsafe = false;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::none;
#endif
};

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  THE EXCLUSIVE POLICY
//==============================================================================

// DExclusiveLockPolicy
//   struct: wraps std::mutex for exclusive (writer-only)
// locking. Both read and write operations acquire the
// same exclusive lock - no reader concurrency.
struct DExclusiveLockPolicy
{
    // the mutex and the locks the guards take
    using mutex_type      = std::mutex;
    using read_lock_type  = std::unique_lock<std::mutex>;
    using write_lock_type = std::unique_lock<std::mutex>;

    // what the policy guarantees
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = false;
    static constexpr bool is_timed      = false;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
};


//==============================================================================
// 4.  THE TIMED POLICY
//==============================================================================

// DTimedLockPolicy
//   struct: wraps std::timed_mutex for exclusive locking
// with timeout support. Enables try_lock_for /
// try_lock_until on the underlying mutex.
struct DTimedLockPolicy
{
    // the mutex and the locks the guards take
    using mutex_type      = std::timed_mutex;
    using read_lock_type  = std::unique_lock<std::timed_mutex>;
    using write_lock_type = std::unique_lock<std::timed_mutex>;

    // what the policy guarantees
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = false;
    static constexpr bool is_timed      = true;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::timed;
};

#endif  // C++11

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 5.  THE SHARED POLICY
//==============================================================================

// DSharedLockPolicy
//   struct: wraps std::shared_mutex for reader/writer
// locking. Multiple readers can hold the lock
// concurrently; writers are exclusive.
struct DSharedLockPolicy
{
    // the mutex and the locks the guards take
    using mutex_type      = std::shared_mutex;
    using read_lock_type  = std::shared_lock<std::shared_mutex>;
    using write_lock_type = std::unique_lock<std::shared_mutex>;

    // what the policy guarantees
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = true;
    static constexpr bool is_timed      = false;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared;
};

#endif  // C++17

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 6.  THE SHARED TIMED POLICY
//==============================================================================

// DSharedTimedLockPolicy
//   struct: wraps std::shared_timed_mutex for reader/writer
// locking with timeout support. The most capable policy -
// supports concurrent readers, exclusive writers, and
// timed lock acquisition.
struct DSharedTimedLockPolicy
{
    // the mutex and the locks the guards take
    using mutex_type      = std::shared_timed_mutex;
    using read_lock_type  = std::shared_lock<std::shared_timed_mutex>;
    using write_lock_type = std::unique_lock<std::shared_timed_mutex>;

    // what the policy guarantees
    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = true;
    static constexpr bool is_timed      = true;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared_timed;
};

#endif  // C++14


//==============================================================================
// 7.  THE POLICY SELECTOR
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // select_lock_policy_impl
    //   trait: the policy for a level; declared, and defined only by its
    // specializations.
    template<DThreadSafetyLevel::value Level>
    struct select_lock_policy_impl;

    // select_lock_policy_impl
    //   trait (specialization): none selects DNullLockPolicy.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::none>
    {
        using type = DNullLockPolicy;
    };

    // select_lock_policy_impl
    //   trait (specialization): atomic_only selects DNullLockPolicy: it has
    // no mutex.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::atomic_only>
    {
        using type = DNullLockPolicy;
    };

    // select_lock_policy_impl
    //   trait (specialization): exclusive selects DExclusiveLockPolicy.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::exclusive>
    {
        using type = DExclusiveLockPolicy;
    };

    // select_lock_policy_impl
    //   trait (specialization): timed selects DTimedLockPolicy.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::timed>
    {
        using type = DTimedLockPolicy;
    };

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    // select_lock_policy_impl
    //   trait (specialization): shared selects DSharedLockPolicy.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared>
    {
        using type = DSharedLockPolicy;
    };

#else

    // select_lock_policy_impl
    //   trait (specialization): shared selects DExclusiveLockPolicy before
    // C++17.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared>
    {
        using type = DExclusiveLockPolicy;
    };

#endif  // C++17

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

    // select_lock_policy_impl
    //   trait (specialization): shared_timed selects DSharedTimedLockPolicy.
    template<>
    struct select_lock_policy_impl<DThreadSafetyLevel::shared_timed>
    {
        using type = DSharedTimedLockPolicy;
    };

#else

    // select_lock_policy_impl
    //   trait (specialization): shared_timed selects DTimedLockPolicy before
    // C++14.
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


//==============================================================================
// 8.  THE DEFAULT POLICY
//==============================================================================

// DDefaultLockPolicy
//   type: the project's default policy: shared locking where it is
// available (C++17), exclusive otherwise, and null before C++11.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    using DDefaultLockPolicy = DSharedLockPolicy;
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    using DDefaultLockPolicy = DExclusiveLockPolicy;
#else
    typedef DNullLockPolicy DDefaultLockPolicy;
#endif

NS_END  // djinterp


#endif  // DJINTERP_SYNC_LOCK_POLICY_HPP
