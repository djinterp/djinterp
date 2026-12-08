/*******************************************************************************
* djinterp [cpp][sync]                                         lock_policy_c.hpp
*
* C-backed lock policies for the thread-safe framework.
*   Provides lock policies that use platform C APIs (pthreads on POSIX,
* CRITICAL_SECTION / SRWLOCK on Windows) instead of C++ standard library
* mutexes. Useful when:
*   - Targeting C++98/03 (no <mutex>)
*   - Interoperating with C code that uses the same mutexes
*   - Requiring recursive or spin-lock semantics not offered by
*     the standard C++ policies
*
* POLICY STRUCTS:
*   DCExclusive    - platform exclusive mutex (pthread_mutex / CRITICAL_SECTION)
*   DCShared       - platform read-write lock (pthread_rwlock / SRWLOCK)
*   DCRecursive    - platform recursive mutex
*   DCSpinlock     - test-and-set spinlock (atomic_flag)
*
* VERSIONING:
*   C++98/03:  DCExclusive, DCRecursive (pthreads / Win32)
*   C++11:     + DCSpinlock (requires std::atomic_flag)
*   C++17:     + DCShared on all platforms
*
*
* path:      /inc/djinterp/cpp/sync/lock_policy_c.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.10.03
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    PLATFORM EXCLUSIVE MUTEX
      ------------------------

II.   C-BACKED RAII GUARDS
      --------------------

III.  C-BACKED LOCK POLICY STRUCTS
      ----------------------------

IV.   SPINLOCK POLICY (C++11+)
      ------------------------
*/

#ifndef DJINTERP_SYNC_LOCK_POLICY_C_HPP
#define DJINTERP_SYNC_LOCK_POLICY_C_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

#ifndef __cplusplus
    #error "lock_policy_c.hpp can only be used in C++ compilation mode"
#endif

// djinterp
#include "../djinterp.hpp"
#include "./lock_policy.hpp"
#include "./sync_common.hpp"

// --- platform includes ---
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    // windows
    #include <windows.h>
#elif defined(_POSIX_VERSION) ||                                              \
      defined(__unix__)       ||                                              \
      defined(__APPLE__)
    // windows
    #include <pthread.h>
    #define D_HAS_PTHREADS 1
#else
    #define D_HAS_PTHREADS 0
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <atomic>
#endif


NS_DJINTERP


// I.    Platform exclusive mutex
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// DCMutexWin32
//   class: wraps CRITICAL_SECTION.
class DCMutexWin32
{
public:
    DCMutexWin32()
    {
        InitializeCriticalSection(&m_cs);
    }

    ~DCMutexWin32()
    {
        DeleteCriticalSection(&m_cs);
    }

    void lock()
    {
        EnterCriticalSection(&m_cs);
    }

    void unlock()
    {
        LeaveCriticalSection(&m_cs);
    }

    bool try_lock()
    {
        return (TryEnterCriticalSection(&m_cs) != 0);
    }

private:
    DCMutexWin32(
        const DCMutexWin32&
    );
    DCMutexWin32& operator=(
        const DCMutexWin32&
    );

    CRITICAL_SECTION m_cs;
};

// DCRwlockWin32
//   class: wraps SRWLOCK (Vista+).
class DCRwlockWin32
{
public:
    DCRwlockWin32()
    {
        InitializeSRWLock(&m_srw);
    }

    ~DCRwlockWin32() {}

    void lock()
    {
        AcquireSRWLockExclusive(&m_srw);
    }

    void unlock()
    {
        ReleaseSRWLockExclusive(&m_srw);
    }

    bool try_lock()
    {
        return (TryAcquireSRWLockExclusive(&m_srw) != 0);
    }

    void lock_shared()
    {
        AcquireSRWLockShared(&m_srw);
    }

    void unlock_shared()
    {
        ReleaseSRWLockShared(&m_srw);
    }

private:
    DCRwlockWin32(
        const DCRwlockWin32&
    );
    DCRwlockWin32& operator=(
        const DCRwlockWin32&
    );

    SRWLOCK m_srw;
};

#elif D_HAS_PTHREADS

// DCMutexPosix
//   class: wraps pthread_mutex_t.
class DCMutexPosix
{
public:
    DCMutexPosix()
    {
        pthread_mutex_init(&m_mutex, NULL);
    }

    ~DCMutexPosix()
    {
        pthread_mutex_destroy(&m_mutex);
    }

    void lock()
    {
        pthread_mutex_lock(&m_mutex);
    }

    void unlock()
    {
        pthread_mutex_unlock(&m_mutex);
    }

    bool try_lock()
    {
        return (pthread_mutex_trylock(&m_mutex) == 0);
    }

private:
    DCMutexPosix(
        const DCMutexPosix&
    );
    DCMutexPosix& operator=(
        const DCMutexPosix&
    );

    pthread_mutex_t m_mutex;
};

// DCRecursiveMutexPosix
//   class: wraps pthread_mutex_t with PTHREAD_MUTEX_RECURSIVE.
class DCRecursiveMutexPosix
{
public:
    DCRecursiveMutexPosix()
    {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(
            &attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&m_mutex, &attr);
        pthread_mutexattr_destroy(&attr);
    }

    ~DCRecursiveMutexPosix()
    {
        pthread_mutex_destroy(&m_mutex);
    }

    void lock()
    {
        pthread_mutex_lock(&m_mutex);
    }

    void unlock()
    {
        pthread_mutex_unlock(&m_mutex);
    }

    bool try_lock()
    {
        return (pthread_mutex_trylock(&m_mutex) == 0);
    }

private:
    DCRecursiveMutexPosix(
        const DCRecursiveMutexPosix&
    );
    DCRecursiveMutexPosix& operator=(
        const DCRecursiveMutexPosix&
    );

    pthread_mutex_t m_mutex;
};

// DCRwlockPosix
//   class: wraps pthread_rwlock_t.
class DCRwlockPosix
{
public:
    DCRwlockPosix()
    {
        pthread_rwlock_init(&m_rwlock, NULL);
    }

    ~DCRwlockPosix()
    {
        pthread_rwlock_destroy(&m_rwlock);
    }

    void lock()
    {
        pthread_rwlock_wrlock(&m_rwlock);
    }

    void unlock()
    {
        pthread_rwlock_unlock(&m_rwlock);
    }

    bool try_lock()
    {
        return (pthread_rwlock_trywrlock(
            &m_rwlock) == 0);
    }

    void lock_shared()
    {
        pthread_rwlock_rdlock(&m_rwlock);
    }

    void unlock_shared()
    {
        pthread_rwlock_unlock(&m_rwlock);
    }

private:
    DCRwlockPosix(
        const DCRwlockPosix&
    );
    DCRwlockPosix& operator=(
        const DCRwlockPosix&
    );

    pthread_rwlock_t m_rwlock;
};

#endif  // platform


// II.   C-backed raii guards
// DCLockGuard
//   class: RAII exclusive guard for C-backed mutexes.
template<typename Mutex>
class DCLockGuard
{
public:
    explicit DCLockGuard(Mutex& _m)
        : m_mutex(_m)
    {
        m_mutex.lock();
    }

    ~DCLockGuard()
    {
        m_mutex.unlock();
    }

    DCLockGuard(
        const DCLockGuard&
    ) D_DELETE;
    DCLockGuard& operator=(
        const DCLockGuard&
    ) D_DELETE;

private:
    Mutex& m_mutex;
};

// DCSharedGuard
//   class: RAII shared (reader) guard for C-backed
// read-write locks.
template<typename RWLock>
class DCSharedGuard
{
public:
    explicit DCSharedGuard(RWLock& _m)
        : m_rwlock(_m)
    {
        m_rwlock.lock_shared();
    }

    ~DCSharedGuard()
    {
        m_rwlock.unlock_shared();
    }

    DCSharedGuard(
        const DCSharedGuard&
    ) D_DELETE;
    DCSharedGuard& operator=(
        const DCSharedGuard&
    ) D_DELETE;

private:
    RWLock& m_rwlock;
};


// III.  C-backed lock policy structs
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// DCExclusive
//   struct: lock policy using Win32 CRITICAL_SECTION.
struct DCExclusive
{
    typedef DCMutexWin32                    mutex_type;
    typedef DCLockGuard<DCMutexWin32>      read_lock_type;
    typedef DCLockGuard<DCMutexWin32>      write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
#endif
};

// DCShared
//   struct: lock policy using Win32 SRWLOCK.
struct DCShared
{
    typedef DCRwlockWin32                       mutex_type;
    typedef DCSharedGuard<DCRwlockWin32>       read_lock_type;
    typedef DCLockGuard<DCRwlockWin32>          write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = true;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared;
#endif
};

// DCRecursive
//   struct: lock policy using Win32 recursive
// CRITICAL_SECTION (CRITICAL_SECTION is recursive by
// default on Windows).
struct DCRecursive
{
    typedef DCMutexWin32                    mutex_type;
    typedef DCLockGuard<DCMutexWin32>      read_lock_type;
    typedef DCLockGuard<DCMutexWin32>      write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
#endif
};

#elif D_HAS_PTHREADS

// DCExclusive
//   struct: lock policy using pthread_mutex_t.
struct DCExclusive
{
    typedef DCMutexPosix                    mutex_type;
    typedef DCLockGuard<DCMutexPosix>      read_lock_type;
    typedef DCLockGuard<DCMutexPosix>      write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
#endif
};

// DCShared
//   struct: lock policy using pthread_rwlock_t.
struct DCShared
{
    typedef DCRwlockPosix                       mutex_type;
    typedef DCSharedGuard<DCRwlockPosix>       read_lock_type;
    typedef DCLockGuard<DCRwlockPosix>          write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = true;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::shared;
#endif
};

// DCRecursive
//   struct: lock policy using recursive pthread_mutex_t.
struct DCRecursive
{
    typedef DCRecursiveMutexPosix                    mutex_type;
    typedef DCLockGuard<DCRecursiveMutexPosix>      read_lock_type;
    typedef DCLockGuard<DCRecursiveMutexPosix>      write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = false;
    static const bool is_timed      = false;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
#endif
};

#endif  // platform


// IV.   Spinlock policy (C++11+)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DSpinlockMutex
//   class: test-and-set spinlock using std::atomic_flag.
// Suitable for very short critical sections where context
// switching overhead exceeds the expected wait time.
//
// WARNING: spinlocks are NOT fair and can cause
// priority inversion. Do not use for long-held locks.
class DSpinlockMutex
{
public:
    // works for C++11-26
    // TO DO: make compatible with C++98
    DSpinlockMutex() noexcept
    {
        m_flag.clear(std::memory_order_relaxed);
    }

    void lock() noexcept
    {
        //   The wait is sync_common.hpp's backoff: it opens
        // with the same platform pause hint this loop used to
        // spell out inline, then lengthens the spin and finally
        // yields the core. The escalation matters here - a
        // spinlock that ONLY pauses can livelock on an
        // oversubscribed core, since the thread holding the
        // flag may be the one waiting for a timeslice.
        DBackoff bo;

        while (m_flag.test_and_set(
            std::memory_order_acquire))
        {
            bo.pause();
        }
    }

    void unlock() noexcept
    {
        m_flag.clear(std::memory_order_release);
    }

    bool try_lock() noexcept
    {
        return !m_flag.test_and_set(
            std::memory_order_acquire);
    }

private:
    std::atomic_flag m_flag;
};

// DCSpinlock
//   struct: lock policy using the DSpinlockMutex.
struct DCSpinlock
{
    using mutex_type      = DSpinlockMutex;
    using read_lock_type  = DCLockGuard<DSpinlockMutex>;
    using write_lock_type = DCLockGuard<DSpinlockMutex>;

    static constexpr bool is_threadsafe = true;
    static constexpr bool is_shared     = false;
    static constexpr bool is_timed      = false;

    static constexpr DThreadSafetyLevel::value level =
        DThreadSafetyLevel::exclusive;
};

#endif  // C++11


NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_LOCK_POLICY_C_HPP
