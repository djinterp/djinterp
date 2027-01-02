/*******************************************************************************
* djinterp [sync]                                              lock_policy_c.hpp
*
* C-backed lock policies for the thread-safe framework.
*   Provides lock policies that use platform C APIs (pthreads on POSIX,
* djinterp's C mutex, CRITICAL_SECTION and SRWLOCK on Windows) instead of the
* C++ standard library's mutexes, for code that interoperates with C code
* using the same mutexes, or that needs recursive or spin-lock semantics the
* standard C++ policies do not offer:
*
*   DCExclusive  an exclusive mutex (pthread_mutex; on Windows, dj_mutex_t)
*   DCShared     the platform's read-write lock (pthread_rwlock, SRWLOCK)
*   DCRecursive  the platform's recursive mutex (a recursive pthread_mutex,
*                CRITICAL_SECTION)
*   DCSpinlock   a test-and-set spinlock (std::atomic_flag)
*
*   DCExclusive keeps every thread out while it is held, its holder included,
* on every platform: its holder's try_lock fails. On Windows it wraps
* djinterp's C mutex, dj_mutex_t, whose Windows backend refuses its holder,
* where a CRITICAL_SECTION would let it in; a program that uses it there links
* djinterp's C sync library. Its holder's lock() is refused there rather than
* left to deadlock, as a default pthread mutex would: it throws
* std::system_error (resource_deadlock_would_occur), as std::mutex may, or
* ends the program where exceptions are off. DCRecursive is the policy whose
* holder may take it again.
*   What a refused lock() does is the build's and the program's to choose
* (ruled 2026.12.22): cfg_lock_policy_c.h's D_CFG_LOCK_POLICY_C_RELOCK picks
* throwing or ending the program, and D_CFG_LOCK_POLICY_C_CHECKED makes the
* POSIX mutex an error-checking one, so that its holder is refused there too
* rather than deadlocked; at run time, set_relock_handler installs a handler a
* refused lock() calls first, to log it, say it, or answer it its own way.
*   The header is empty below C++11.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp, and give a container DCExclusive, DCShared,
* DCRecursive or DCSpinlock as its lock policy where it should lock through the
* platform's C API rather than the standard library's.
*
* OPTIONS
* -------
*   set_relock_handler: a handler, with its context, that a refused lock()
* calls before it throws or ends the program; NULL removes it.
*
* CONFIGURATION
* -------------
*   cfg_lock_policy_c.h: D_CFG_LOCK_POLICY_C_RELOCK, what a refused lock()
* does (THROW, the default, or ABORT); D_CFG_LOCK_POLICY_C_CHECKED, whether the
* POSIX mutex refuses its holder (0, the default, or 1).
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/lock_policy_c.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A REFUSED RELOCK
    ----------------
    1.  set_relock_handler
2.  THE PLATFORM MUTEXES
    --------------------
3.  THE C-BACKED GUARDS
    -------------------
4.  THE C-BACKED POLICIES
    ---------------------
5.  THE SPINLOCK POLICY
    -------------------
*/

#ifndef DJINTERP_SYNC_LOCK_POLICY_C_HPP
#define DJINTERP_SYNC_LOCK_POLICY_C_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

#ifndef __cplusplus
    #error "lock_policy_c.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// djinterp
#include "../djinterp.hpp"                            // framework root
#include "./lock_policy.hpp"                          // DThreadSafetyLevel
#include "./sync_common.hpp"                          // DBackoff
#include "../../config/cpp/sync/cfg_lock_policy_c.h"  // D_CFG_LOCK_POLICY_C_*
#include "../../env/c/env_attributes.h"               // D_NORETURN
// std
#if (D_INTERNAL_LOCK_POLICY_C_RELOCK == D_LOCK_POLICY_C_RELOCK_THROW)
    #include <system_error>  // std::system_error, std::errc
#endif  // D_INTERNAL_LOCK_POLICY_C_RELOCK
#include <cstdlib>  // std::abort

// D_HAS_PTHREADS
//   feature: 1 where this header wraps POSIX threads; the platform's headers
// come with it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    // djinterp
    #include "../../c/sync/sync_windows.h"  // <windows.h> lean
    #include "../../c/sync/dmutex.h"        // dj_mutex_t, d_mutex_lock
    // windows
    #include <windows.h>  // SRWLOCK, CRITICAL_SECTION
#elif defined(_POSIX_VERSION)  ||                                             \
      defined(__unix__)        ||                                             \
      defined(__APPLE__)
    // posix
    #include <pthread.h>  // pthread_mutex_t, pthread_rwlock_t
    #define D_HAS_PTHREADS 1
#else
    #define D_HAS_PTHREADS 0
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <atomic>  // std::atomic_flag
#endif

NS_DJINTERP


//==============================================================================
// 1.  A REFUSED RELOCK
//==============================================================================
// a lock() that cannot take its mutex - its caller holds it already, or the
// system failed the wait - never returns: it calls the program's handler, if
// one is installed, and then throws or ends the program as the build says
// (cfg_lock_policy_c.h).

NS_INTERNAL

// relock_hook
//   struct: the program's handler for a refused lock(), and its context,
// guarded by a flag so that the two are read and written together.
struct relock_hook
{
    std::atomic_flag busy;
    fn_callback      handler;
    void*            context;
};

/**
 * @brief The one hook the program has: a function's static, shared by every
 *        unit that includes this header.
 *
 * @return the hook.
 */
inline
relock_hook&
relock_hook_of()
{
    static relock_hook hook = { ATOMIC_FLAG_INIT, NULL, NULL };

    return hook;
}

/**
 * @brief Answers a refused lock(): the program's handler first, where one is
 *        installed; then throws std::system_error
 *        (resource_deadlock_would_occur) or ends the program, as
 *        D_INTERNAL_LOCK_POLICY_C_RELOCK says. Does not return.
 */
D_NORETURN
inline
void
relock_refused()
{
    relock_hook& hook = relock_hook_of();

    // the handler and its context, read together
    while (hook.busy.test_and_set(std::memory_order_acquire))
    {
    }

    const fn_callback handler = hook.handler;
    void* const       context = hook.context;

    hook.busy.clear(std::memory_order_release);

    // the program's say, before the build's
    if (handler != NULL)
    {
        handler(context);
    }

#if (D_INTERNAL_LOCK_POLICY_C_RELOCK == D_LOCK_POLICY_C_RELOCK_THROW)
    throw std::system_error(
        std::make_error_code(std::errc::resource_deadlock_would_occur));
#else
    std::abort();
#endif  // D_INTERNAL_LOCK_POLICY_C_RELOCK
}

NS_END  // internal

// 1.1
/**
 * @brief Installs the program's handler for a refused lock(), with the context
 *        it is handed; NULL removes it.
 *
 * A refused lock() calls the handler, then throws or ends the program as the
 * build says (D_CFG_LOCK_POLICY_C_RELOCK). The handler may log the refusal,
 * throw an exception of its own, or end the program its own way; if it
 * returns, the build's answer follows. It is called on the refused thread,
 * which still holds the mutex where it was its own relock that was refused.
 *
 * @param[in] _handler  the handler; or NULL for none.
 * @param[in] _context  what it is handed.
 */
inline
void
set_relock_handler(
    fn_callback _handler,
    void*       _context
)
{
    internal::relock_hook& hook = internal::relock_hook_of();

    while (hook.busy.test_and_set(std::memory_order_acquire))
    {
    }

    hook.handler = _handler;
    hook.context = _context;
    hook.busy.clear(std::memory_order_release);

    return;
}


//==============================================================================
// 2.  THE PLATFORM MUTEXES
//==============================================================================

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// DCMutexC
//   class: wraps djinterp's C mutex, dj_mutex_t, which keeps every thread out
// while it is held, its holder included.
class DCMutexC
{
public:
    /**
     * @brief Prepares the mutex (d_mutex_init).
     */
    DCMutexC()
    {
        d_mutex_init(&m_mutex);
    }

    /**
     * @brief Releases what the mutex holds (d_mutex_destroy); no thread may
     *        hold it.
     */
    ~DCMutexC()
    {
        d_mutex_destroy(&m_mutex);
    }

    /**
     * @brief Takes the mutex, waiting while another thread holds it.
     *
     * @warning The mutex is not recursive: its holder's lock() is refused,
     *          as is a wait the system fails. A refusal calls the program's
     *          relock handler, then throws std::system_error
     *          (resource_deadlock_would_occur) or ends the program, as the
     *          build says (cfg_lock_policy_c.h); it never returns without
     *          the mutex.
     */
    void lock()
    {
        if (d_mutex_lock(&m_mutex) != D_MUTEX_SUCCESS)
        {
            internal::relock_refused();
        }

        return;
    }

    /**
     * @brief Lets the mutex go; the calling thread must hold it.
     */
    void unlock()
    {
        d_mutex_unlock(&m_mutex);

        return;
    }

    /**
     * @brief Takes the mutex if no thread holds it, its caller included,
     *        without waiting.
     *
     * @return `true` when it took it.
     */
    bool try_lock()
    {
        return (d_mutex_trylock(&m_mutex) == D_MUTEX_SUCCESS);
    }

private:
    DCMutexC(
        const DCMutexC& _other
    ) D_DELETE;
    DCMutexC& operator=(
        const DCMutexC& _other
    ) D_DELETE;

    dj_mutex_t m_mutex;
};

// DCMutexWin32
//   class: wraps CRITICAL_SECTION, which lets its holder take it again.
class DCMutexWin32
{
public:
    /**
     * @brief Initializes the critical section.
     */
    DCMutexWin32()
    {
        InitializeCriticalSection(&m_cs);
    }

    /**
     * @brief Deletes the critical section; no thread may hold it.
     */
    ~DCMutexWin32()
    {
        DeleteCriticalSection(&m_cs);
    }

    /**
     * @brief Takes the mutex, waiting while another thread holds it.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock()
    {
        EnterCriticalSection(&m_cs);

        return;
    }

    /**
     * @brief Lets the mutex go; the calling thread must hold it.
     */
    void unlock()
    {
        LeaveCriticalSection(&m_cs);

        return;
    }

    /**
     * @brief Takes the mutex if no thread holds it, without waiting.
     *
     * @return `true` when it took it.
     */
    bool try_lock()
    {
        return (TryEnterCriticalSection(&m_cs) != 0);
    }

private:
    DCMutexWin32(
        const DCMutexWin32& _other
    ) D_DELETE;
    DCMutexWin32& operator=(
        const DCMutexWin32& _other
    ) D_DELETE;

    CRITICAL_SECTION m_cs;
};

// DCRwlockWin32
//   class: wraps SRWLOCK (Vista+).
class DCRwlockWin32
{
public:
    /**
     * @brief Initializes the slim reader/writer lock.
     */
    DCRwlockWin32()
    {
        InitializeSRWLock(&m_srw);
    }

    /**
     * @brief Does nothing: a slim reader/writer lock needs no clean-up. No
     *        thread may hold it.
     */
    ~DCRwlockWin32()
    {}

    /**
     * @brief Takes the lock for writing, waiting while another thread holds the
     *        lock.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock()
    {
        AcquireSRWLockExclusive(&m_srw);

        return;
    }

    /**
     * @brief Lets the lock for writing go; the calling thread must hold it.
     */
    void unlock()
    {
        ReleaseSRWLockExclusive(&m_srw);

        return;
    }

    /**
     * @brief Takes the lock for writing if no thread holds the lock, without
     *        waiting.
     *
     * @return `true` when it took the lock.
     */
    bool try_lock()
    {
        return (TryAcquireSRWLockExclusive(&m_srw) != 0);
    }

    /**
     * @brief Takes the lock for reading, waiting while a writer holds it.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock_shared()
    {
        AcquireSRWLockShared(&m_srw);

        return;
    }

    /**
     * @brief Lets a hold for reading go; the calling thread must hold the lock
     *        for reading.
     */
    void unlock_shared()
    {
        ReleaseSRWLockShared(&m_srw);

        return;
    }

private:
    DCRwlockWin32(
        const DCRwlockWin32& _other
    ) D_DELETE;
    DCRwlockWin32& operator=(
        const DCRwlockWin32& _other
    ) D_DELETE;

    SRWLOCK m_srw;
};

#elif D_HAS_PTHREADS

// DCMutexPosix
//   class: wraps pthread_mutex_t: the default one; or, where
// D_CFG_LOCK_POLICY_C_CHECKED is 1, an error-checking one, which refuses its
// holder's lock().
class DCMutexPosix
{
public:
    /**
     * @brief Initializes the pthread mutex: with the default attributes, or as
     *        an error-checking mutex where D_CFG_LOCK_POLICY_C_CHECKED is 1.
     */
    DCMutexPosix()
    {
#if D_CFG_IS_ON(D_CFG_LOCK_POLICY_C_CHECKED)
        pthread_mutexattr_t attr;  // filled by pthread_mutexattr_init

        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr,
                                  PTHREAD_MUTEX_ERRORCHECK);
        pthread_mutex_init(&m_mutex,
                           &attr);
        pthread_mutexattr_destroy(&attr);
#else
        pthread_mutex_init(&m_mutex,
                           NULL);
#endif  // D_CFG_LOCK_POLICY_C_CHECKED
    }

    /**
     * @brief Destroys the pthread mutex; no thread may hold it.
     */
    ~DCMutexPosix()
    {
        pthread_mutex_destroy(&m_mutex);
    }

    /**
     * @brief Takes the mutex, waiting while another thread holds it.
     *
     * @warning The mutex is not recursive. Where D_CFG_LOCK_POLICY_C_CHECKED
     *          is 1 its holder's lock() is refused, as is a wait the system
     *          fails, and answered as DCMutexC answers it; where it is 0 the
     *          holder's lock() deadlocks, and a failure is not reported.
     */
    void lock()
    {
#if D_CFG_IS_ON(D_CFG_LOCK_POLICY_C_CHECKED)
        if (pthread_mutex_lock(&m_mutex) != 0)
        {
            internal::relock_refused();
        }
#else
        pthread_mutex_lock(&m_mutex);
#endif  // D_CFG_LOCK_POLICY_C_CHECKED

        return;
    }

    /**
     * @brief Lets the mutex go; the calling thread must hold it.
     */
    void unlock()
    {
        pthread_mutex_unlock(&m_mutex);

        return;
    }

    /**
     * @brief Takes the mutex if no thread holds it, its caller included,
     *        without waiting.
     *
     * @return `true` when it took it.
     */
    bool try_lock()
    {
        return (pthread_mutex_trylock(&m_mutex) == 0);
    }

private:
    DCMutexPosix(
        const DCMutexPosix& _other
    ) D_DELETE;
    DCMutexPosix& operator=(
        const DCMutexPosix& _other
    ) D_DELETE;

    pthread_mutex_t m_mutex;
};

// DCRecursiveMutexPosix
//   class: wraps pthread_mutex_t with PTHREAD_MUTEX_RECURSIVE.
class DCRecursiveMutexPosix
{
public:
    /**
     * @brief Initializes the pthread mutex as recursive.
     */
    DCRecursiveMutexPosix()
    {
        pthread_mutexattr_t attr;  // filled by pthread_mutexattr_init

        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(
            &attr,
            PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&m_mutex,
                           &attr);
        pthread_mutexattr_destroy(&attr);
    }

    /**
     * @brief Destroys the pthread mutex; no thread may hold it.
     */
    ~DCRecursiveMutexPosix()
    {
        pthread_mutex_destroy(&m_mutex);
    }

    /**
     * @brief Takes the mutex, waiting while another thread holds it; the thread
     *        that holds it may take it again.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock()
    {
        pthread_mutex_lock(&m_mutex);

        return;
    }

    /**
     * @brief Lets the mutex go; the calling thread must hold it.
     */
    void unlock()
    {
        pthread_mutex_unlock(&m_mutex);

        return;
    }

    /**
     * @brief Takes the mutex if no thread holds it, without waiting; the thread
     *        that holds it may take it again.
     *
     * @return `true` when it took it.
     */
    bool try_lock()
    {
        return (pthread_mutex_trylock(&m_mutex) == 0);
    }

private:
    DCRecursiveMutexPosix(
        const DCRecursiveMutexPosix& _other
    ) D_DELETE;
    DCRecursiveMutexPosix& operator=(
        const DCRecursiveMutexPosix& _other
    ) D_DELETE;

    pthread_mutex_t m_mutex;
};

// DCRwlockPosix
//   class: wraps pthread_rwlock_t.
class DCRwlockPosix
{
public:
    /**
     * @brief Initializes the pthread rwlock with the default attributes.
     */
    DCRwlockPosix()
    {
        pthread_rwlock_init(&m_rwlock,
                            NULL);
    }

    /**
     * @brief Destroys the pthread rwlock; no thread may hold it.
     */
    ~DCRwlockPosix()
    {
        pthread_rwlock_destroy(&m_rwlock);
    }

    /**
     * @brief Takes the lock for writing, waiting while another thread holds the
     *        lock.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock()
    {
        pthread_rwlock_wrlock(&m_rwlock);

        return;
    }

    /**
     * @brief Lets the lock for writing go; the calling thread must hold it.
     */
    void unlock()
    {
        pthread_rwlock_unlock(&m_rwlock);

        return;
    }

    /**
     * @brief Takes the lock for writing if no thread holds the lock, without
     *        waiting.
     *
     * @return `true` when it took the lock.
     */
    bool try_lock()
    {
        return (pthread_rwlock_trywrlock(
            &m_rwlock) == 0);
    }

    /**
     * @brief Takes the lock for reading, waiting while a writer holds it.
     *
     * The platform call reports no failure, and none is returned.
     */
    void lock_shared()
    {
        pthread_rwlock_rdlock(&m_rwlock);

        return;
    }

    /**
     * @brief Lets a hold for reading go; the calling thread must hold the lock
     *        for reading.
     */
    void unlock_shared()
    {
        pthread_rwlock_unlock(&m_rwlock);

        return;
    }

private:
    DCRwlockPosix(
        const DCRwlockPosix& _other
    ) D_DELETE;
    DCRwlockPosix& operator=(
        const DCRwlockPosix& _other
    ) D_DELETE;

    pthread_rwlock_t m_rwlock;
};

#endif  // platform


//==============================================================================
// 3.  THE C-BACKED GUARDS
//==============================================================================

// DCLockGuard
//   class: RAII exclusive guard for C-backed mutexes.
template<typename Mutex>
class DCLockGuard
{
public:
    /**
     * @brief Takes `_m` for the guard's lifetime.
     *
     * @param[in,out] _m  the mutex, which must outlive the guard.
     */
    explicit
    DCLockGuard(
        Mutex& _m
    )
        : m_mutex(_m)
    {
        m_mutex.lock();
    }

    /**
     * @brief Gives the mutex back.
     */
    ~DCLockGuard()
    {
        m_mutex.unlock();
    }

    DCLockGuard(
        const DCLockGuard& _other
    ) D_DELETE;
    DCLockGuard& operator=(
        const DCLockGuard& _other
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
    /**
     * @brief Takes `_m` for reading for the guard's lifetime.
     *
     * @param[in,out] _m  the read-write lock, which must outlive the guard.
     */
    explicit
    DCSharedGuard(
        RWLock& _m
    )
        : m_rwlock(_m)
    {
        m_rwlock.lock_shared();
    }

    /**
     * @brief Gives the hold for reading back.
     */
    ~DCSharedGuard()
    {
        m_rwlock.unlock_shared();
    }

    DCSharedGuard(
        const DCSharedGuard& _other
    ) D_DELETE;
    DCSharedGuard& operator=(
        const DCSharedGuard& _other
    ) D_DELETE;

private:
    RWLock& m_rwlock;
};


//==============================================================================
// 4.  THE C-BACKED POLICIES
//==============================================================================

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// DCExclusive
//   struct: lock policy using djinterp's C mutex, dj_mutex_t, which keeps its
// holder out as a default pthread mutex does (see the banner).
struct DCExclusive
{
    typedef DCMutexC                    mutex_type;
    typedef DCLockGuard<DCMutexC>      read_lock_type;
    typedef DCLockGuard<DCMutexC>      write_lock_type;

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
//   struct: lock policy using Win32 CRITICAL_SECTION, which is recursive: its
// holder may take it again.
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


//==============================================================================
// 5.  THE SPINLOCK POLICY
//==============================================================================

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
    /**
     * @brief Clears the flag: the spinlock starts free.
     */
    DSpinlockMutex() noexcept
    {
        m_flag.clear(std::memory_order_relaxed);
    }

    /**
     * @brief Spins until it takes the flag: it pauses, then spins longer, then
     *        yields the core (DBackoff), so it cannot livelock a core it
     *        shares.
     */
    void lock() noexcept
    {
        // the wait is sync_common.hpp's backoff: it opens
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

        return;
    }

    /**
     * @brief Clears the flag; the calling thread must hold it.
     */
    void unlock() noexcept
    {
        m_flag.clear(std::memory_order_release);

        return;
    }

    /**
     * @brief Takes the flag if it is clear, without spinning.
     *
     * @return `true` when it took the flag.
     */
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
