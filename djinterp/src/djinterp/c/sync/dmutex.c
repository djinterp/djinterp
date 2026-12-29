/*******************************************************************************
* djinterp [sync]                                                       dmutex.c
*
* The mutexes, threads, condition variables, thread-local storage, read-write
* locks and once-only initialization of dmutex.h, for the backend dmutex.h
* chose: C11's <threads.h>, POSIX threads, or the Windows API, with a fallback
* where a backend lacks a part (read-write locks built from a mutex and two
* condition variables, before Windows 7; condition variables from a queue of
* waiters with an event each, before Vista).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/sync/dmutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/sync/dmutex.h"  // corresponding header

// std
#include <stdlib.h>  // free, malloc
#include <time.h>    // struct timespec, and POSIX's clock_gettime, nanosleep
// djinterp
#include "../../../../inc/djinterp/env/c/env_errno.h"  // EBUSY, ETIMEDOUT
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t
#if D_MUTEX_HAS_C11_THREADS
    // std
    #include <threads.h>  // mtx_lock, cnd_timedwait, thrd_create, call_once
#endif  // D_MUTEX_HAS_C11_THREADS
#if D_MUTEX_HAS_PTHREAD
    // posix
    #include <pthread.h>  // pthread_mutex_lock, pthread_cond_timedwait
    #include <sched.h>    // sched_yield
    #include <unistd.h>   // sysconf, _SC_NPROCESSORS_ONLN, _POSIX_TIMEOUTS
#endif  // D_MUTEX_HAS_PTHREAD
#if D_MUTEX_HAS_WINDOWS_THREADS
    // djinterp
    #include "../../../../inc/djinterp/c/sync/sync_windows.h"  // <windows.h> lean
    // windows
    #include <process.h>  // _beginthreadex, _endthreadex
    #include <windows.h>  // AcquireSRWLockExclusive, SleepConditionVariableSRW
#endif  // D_MUTEX_HAS_WINDOWS_THREADS


// D_INTERNAL_MUTEX_HAS_TIMEOUTS
//   feature: 1 where the POSIX backend has its timed locks. An option a system
// does not have may be left undefined or defined as -1, as macOS defines this
// one, so the value is what tells.
#ifndef D_INTERNAL_MUTEX_HAS_TIMEOUTS
    #if ( (D_MUTEX_HAS_PTHREAD)     &&                                         \
          defined(_POSIX_TIMEOUTS)  &&                                         \
          ((_POSIX_TIMEOUTS + 0) >= 0) )
        #define D_INTERNAL_MUTEX_HAS_TIMEOUTS  1
    #else
        #define D_INTERNAL_MUTEX_HAS_TIMEOUTS  0
    #endif
#endif  // D_INTERNAL_MUTEX_HAS_TIMEOUTS

#if !D_INTERNAL_MUTEX_HAS_TIMEOUTS

#if ( D_MUTEX_HAS_WINDOWS_THREADS &&                                           \
      (!D_MUTEX_HAS_C11_THREADS) )
    static
    DWORD
    d_internal_mutex_ms_until(
        const struct timespec* _deadline
    );
#endif

/**
 * @brief Sleeps a millisecond, unless a time has come: what a timed lock does
 *        between two tries where the backend has only the try.
 *
 * @param[in] _deadline  the time: absolute, by the realtime clock.
 * @return 1 where it slept, 0 where the time has come.
 */
static
int
d_internal_mutex_nap_until(
    const struct timespec* _deadline
)
{
    const struct timespec nap = { 0, 1000000L };

#if ( D_MUTEX_HAS_WINDOWS_THREADS &&                                           \
      (!D_MUTEX_HAS_C11_THREADS) )
    if (d_internal_mutex_ms_until(_deadline) == 0u)
    {
        return 0;
    }
#else
    struct timespec now = { 0, 0L };

    #if D_MUTEX_HAS_C11_THREADS
        timespec_get(&now, TIME_UTC);
    #else
        clock_gettime(CLOCK_REALTIME, &now);
    #endif

    if ( (now.tv_sec > _deadline->tv_sec)     ||
         ( (now.tv_sec == _deadline->tv_sec)  &&
           (now.tv_nsec >= _deadline->tv_nsec) ) )
    {
        return 0;
    }
#endif

    d_thread_sleep(&nap, NULL);

    return 1;
}

#endif  // !D_INTERNAL_MUTEX_HAS_TIMEOUTS


//==============================================================================
// 1.  MUTEXES
//==============================================================================

// 1.1    Plain
//------------------------------------------------------------------------------
#if D_MUTEX_HAS_C11_THREADS

/*
d_mutex_init
  C11's <threads.h>: mtx_init.
*/
int
d_mutex_init(
    dj_mutex_t* _mutex
)
{
    int result = mtx_init(_mutex,
                          mtx_plain);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_destroy
  C11's <threads.h>: mtx_destroy.
*/
int
d_mutex_destroy(
    dj_mutex_t* _mutex
)
{
    mtx_destroy(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_mutex_lock
  C11's <threads.h>: mtx_lock.
*/
int
d_mutex_lock(
    dj_mutex_t* _mutex
)
{
    int result = mtx_lock(_mutex);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_trylock
  C11's <threads.h>: mtx_trylock.
*/
int
d_mutex_trylock(
    dj_mutex_t* _mutex
)
{
    int result = mtx_trylock(_mutex);
    if (result == thrd_success)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == thrd_busy)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_mutex_unlock
  C11's <threads.h>: mtx_unlock.
*/
int
d_mutex_unlock(
    dj_mutex_t* _mutex
)
{
    int result = mtx_unlock(_mutex);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_timedlock
  C11's <threads.h>: mtx_timedlock.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    int result = mtx_timedlock(_mutex,
                               _timeout);
    if (result == thrd_success)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == thrd_timedout)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

#elif D_MUTEX_HAS_PTHREAD

/*
d_mutex_init
  POSIX threads: pthread_mutex_init.
*/
int
d_mutex_init(
    dj_mutex_t* _mutex
)
{
    int result = pthread_mutex_init(_mutex,
                                    NULL);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_destroy
  POSIX threads: pthread_mutex_destroy.
*/
int
d_mutex_destroy(
    dj_mutex_t* _mutex
)
{
    int result = pthread_mutex_destroy(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_lock
  POSIX threads: pthread_mutex_lock.
*/
int
d_mutex_lock(
    dj_mutex_t* _mutex
)
{
    int result = pthread_mutex_lock(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_trylock
  POSIX threads: pthread_mutex_trylock.
*/
int
d_mutex_trylock(
    dj_mutex_t* _mutex
)
{
    int result = pthread_mutex_trylock(_mutex);
    if (result == 0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == EBUSY)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_mutex_unlock
  POSIX threads: pthread_mutex_unlock.
*/
int
d_mutex_unlock(
    dj_mutex_t* _mutex
)
{
    int result = pthread_mutex_unlock(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_timedlock
  POSIX threads: pthread_mutex_timedlock; without it, d_mutex_trylock and a
sleep of a millisecond, until the time passes.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    #if D_INTERNAL_MUTEX_HAS_TIMEOUTS
        int result = pthread_mutex_timedlock(_mutex,
                                             _timeout);
        if (result == 0)
        {
            return D_MUTEX_SUCCESS;
        }
        else if (result == ETIMEDOUT)
        {
            return D_MUTEX_TIMEDOUT;
        }
        else
        {
            return D_MUTEX_ERROR;
        }
    #else
        // no pthread_mutex_timedlock: try, and sleep a millisecond, until the
        // time passes
        while (1)
        {
            const int result = d_mutex_trylock(_mutex);

            if (result != D_MUTEX_BUSY)
            {
                return result;
            }

            if (!d_internal_mutex_nap_until(_timeout))
            {
                return D_MUTEX_TIMEDOUT;
            }
        }
    #endif
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

// D_INTERNAL_MUTEX_FILETIME_UNIX
//   constant: the Unix epoch on Windows' FILETIME clock, in its 100 ns ticks
// since 1601-01-01.
#define D_INTERNAL_MUTEX_FILETIME_UNIX  116444736000000000LL

// D_INTERNAL_MUTEX_LONGEST_SECONDS
//   constant: the furthest absolute time, in seconds, a deadline's ticks can
// say in a signed 64-bit count; a later deadline waits as long as a wait can.
#define D_INTERNAL_MUTEX_LONGEST_SECONDS  900000000000LL

/**
 * @brief Gives the milliseconds from now until an absolute time by the
 *        realtime clock, rounded up so a wait does not end early.
 *
 * @param[in] _deadline  the time: seconds and nanoseconds since the Unix
 *                       epoch, as TIME_UTC gives them.
 * @return the milliseconds; 0 once the time has come; INFINITE - 1 at most,
 *         so a wait that long ends and works out the rest again.
 */
static
DWORD
d_internal_mutex_ms_until(
    const struct timespec* _deadline
)
{
    FILETIME           now_ft = {0};
    ULARGE_INTEGER     now    = {0};
    long long          ticks  = 0;
    unsigned long long ms     = 0u;

    // before the epoch
    if (_deadline->tv_sec < 0)
    {
        return 0u;
    }

    // past what the ticks can say
    if ((long long)_deadline->tv_sec >= D_INTERNAL_MUTEX_LONGEST_SECONDS)
    {
        return INFINITE - 1u;
    }

    GetSystemTimeAsFileTime(&now_ft);
    now.LowPart  = now_ft.dwLowDateTime;
    now.HighPart = now_ft.dwHighDateTime;
    ticks        = ((long long)_deadline->tv_sec * 10000000LL)               +
                   ((long long)_deadline->tv_nsec / 100LL)                    +
                   D_INTERNAL_MUTEX_FILETIME_UNIX                             -
                   (long long)now.QuadPart;

    // the time has come
    if (ticks <= 0)
    {
        return 0u;
    }

    ms = ((unsigned long long)ticks + 9999u) / 10000u;

    return (ms >= (unsigned long long)INFINITE) ? (INFINITE - 1u)
                                                : (DWORD)ms;
}

#if D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE

// from Vista on: a monitor. The slim lock guards the owner's id; a locker
// waits on `released` while another thread owns the mutex.

/**
 * @brief Takes ownership of a monitor's mutex, its guard held, waiting on
 *        `released` while another thread owns it, until a deadline if one
 *        is given.
 *
 * @param[in,out] _mutex     the mutex, its guard held; still held on return.
 * @param[in]     _self      the calling thread's id.
 * @param[in]     _deadline  the absolute time to give up at; `NULL` for
 *                           none.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT` when the deadline passes
 *         first; or `D_MUTEX_ERROR`.
 */
static
int
d_internal_mutex_take_locked(
    dj_mutex_t*            _mutex,
    DWORD                  _self,
    const struct timespec* _deadline
)
{
    DWORD wait_ms = INFINITE;

    // another thread owns it
    while (_mutex->owner != 0u)
    {
        if (_deadline != NULL)
        {
            wait_ms = d_internal_mutex_ms_until(_deadline);

            // the time has come
            if (wait_ms == 0u)
            {
                return D_MUTEX_TIMEDOUT;
            }
        }

        // a wait that failed, other than by running out
        if ( (!SleepConditionVariableSRW(&_mutex->released,
                                         &_mutex->guard,
                                         wait_ms,
                                         0)) &&
             (GetLastError() != ERROR_TIMEOUT) )
        {
            return D_MUTEX_ERROR;
        }
    }

    _mutex->owner = _self;

    return D_MUTEX_SUCCESS;
}

/**
 * @brief Locks a monitor's mutex, waiting until a deadline if one is given.
 *
 * @param[in,out] _mutex     the mutex.
 * @param[in]     _deadline  the absolute time to give up at; `NULL` for
 *                           none.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT`; or `D_MUTEX_ERROR`, also when
 *         the calling thread holds it already.
 */
static
int
d_internal_mutex_lock_until(
    dj_mutex_t*            _mutex,
    const struct timespec* _deadline
)
{
    const DWORD self   = GetCurrentThreadId();
    int         result = D_MUTEX_ERROR;

    AcquireSRWLockExclusive(&_mutex->guard);

    // not the holder already: the mutex is not recursive
    if (_mutex->owner != self)
    {
        result = d_internal_mutex_take_locked(_mutex,
                                              self,
                                              _deadline);
    }

    ReleaseSRWLockExclusive(&_mutex->guard);

    return result;
}

/*
d_mutex_init
  Windows from Vista on: InitializeSRWLock, InitializeConditionVariable.
*/
int
d_mutex_init(
    dj_mutex_t* _mutex
)
{
    InitializeSRWLock(&_mutex->guard);
    InitializeConditionVariable(&_mutex->released);
    _mutex->owner = 0u;

    return D_MUTEX_SUCCESS;
}

/*
d_mutex_destroy
  Windows from Vista on: works on its own state, with no call to the platform;
a slim lock and a condition variable hold nothing to give back.
*/
int
d_mutex_destroy(
    dj_mutex_t* _mutex
)
{
    return (_mutex->owner == 0u) ? D_MUTEX_SUCCESS
                                 : D_MUTEX_ERROR;
}

/*
d_mutex_lock
  Windows from Vista on: d_internal_mutex_lock_until, with no deadline.
*/
int
d_mutex_lock(
    dj_mutex_t* _mutex
)
{
    return d_internal_mutex_lock_until(_mutex,
                                       NULL);
}

/*
d_mutex_trylock
  Windows from Vista on: AcquireSRWLockExclusive, ReleaseSRWLockExclusive.
*/
int
d_mutex_trylock(
    dj_mutex_t* _mutex
)
{
    int result = D_MUTEX_BUSY;

    AcquireSRWLockExclusive(&_mutex->guard);

    // no thread owns it
    if (_mutex->owner == 0u)
    {
        _mutex->owner = GetCurrentThreadId();
        result        = D_MUTEX_SUCCESS;
    }

    ReleaseSRWLockExclusive(&_mutex->guard);

    return result;
}

/*
d_mutex_unlock
  Windows from Vista on: AcquireSRWLockExclusive, WakeConditionVariable,
ReleaseSRWLockExclusive.
*/
int
d_mutex_unlock(
    dj_mutex_t* _mutex
)
{
    int result = D_MUTEX_ERROR;

    AcquireSRWLockExclusive(&_mutex->guard);

    // the calling thread owns it: one locker may take it now
    if (_mutex->owner == GetCurrentThreadId())
    {
        _mutex->owner = 0u;
        result        = D_MUTEX_SUCCESS;
        WakeConditionVariable(&_mutex->released);
    }

    ReleaseSRWLockExclusive(&_mutex->guard);

    return result;
}

/*
d_mutex_timedlock
  Windows from Vista on: d_internal_mutex_lock_until.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    return d_internal_mutex_lock_until(_mutex,
                                       _timeout);
}

#else

// before Vista: a Win32 mutex, and its holder's id, which only the holder
// tests, so locking it twice is an error rather than a second hold.

/**
 * @brief Says whether a wait on a Win32 mutex took it: it was released, or
 *        abandoned by a thread that ended holding it.
 *
 * @param[in] _result  what the wait returned.
 * @return `true` when the caller holds the mutex now.
 */
static
bool
d_internal_mutex_took(
    DWORD _result
)
{
    return ( (_result == WAIT_OBJECT_0) ||
             (_result == WAIT_ABANDONED) );
}

/*
d_mutex_init
  Windows before Vista: CreateMutex.
*/
int
d_mutex_init(
    dj_mutex_t* _mutex
)
{
    _mutex->handle = CreateMutex(NULL,
                                 FALSE,
                                 NULL);
    _mutex->owner  = 0u;

    return (_mutex->handle != NULL) ? D_MUTEX_SUCCESS
                                    : D_MUTEX_ERROR;
}

/*
d_mutex_destroy
  Windows before Vista: CloseHandle.
*/
int
d_mutex_destroy(
    dj_mutex_t* _mutex
)
{
    return CloseHandle(_mutex->handle) ? D_MUTEX_SUCCESS
                                       : D_MUTEX_ERROR;
}

/*
d_mutex_lock
  Windows before Vista: WaitForSingleObject.
*/
int
d_mutex_lock(
    dj_mutex_t* _mutex
)
{
    const DWORD self = GetCurrentThreadId();

    // the holder already: the mutex is not recursive
    if (_mutex->owner == self)
    {
        return D_MUTEX_ERROR;
    }

    // not taken
    if (!d_internal_mutex_took(WaitForSingleObject(_mutex->handle,
                                                   INFINITE)))
    {
        return D_MUTEX_ERROR;
    }

    _mutex->owner = self;

    return D_MUTEX_SUCCESS;
}

/*
d_mutex_trylock
  Windows before Vista: WaitForSingleObject, with no wait.
*/
int
d_mutex_trylock(
    dj_mutex_t* _mutex
)
{
    const DWORD self   = GetCurrentThreadId();
    DWORD       result = 0u;

    // the holder already: as busy as for another thread
    if (_mutex->owner == self)
    {
        return D_MUTEX_BUSY;
    }

    result = WaitForSingleObject(_mutex->handle,
                                 0u);

    // another thread holds it
    if (result == WAIT_TIMEOUT)
    {
        return D_MUTEX_BUSY;
    }

    // not taken
    if (!d_internal_mutex_took(result))
    {
        return D_MUTEX_ERROR;
    }

    _mutex->owner = self;

    return D_MUTEX_SUCCESS;
}

/*
d_mutex_unlock
  Windows before Vista: ReleaseMutex.
*/
int
d_mutex_unlock(
    dj_mutex_t* _mutex
)
{
    // not the holder
    if (_mutex->owner != GetCurrentThreadId())
    {
        return D_MUTEX_ERROR;
    }

    _mutex->owner = 0u;

    return ReleaseMutex(_mutex->handle) ? D_MUTEX_SUCCESS
                                        : D_MUTEX_ERROR;
}

/*
d_mutex_timedlock
  Windows before Vista: WaitForSingleObject, for what is left of the time,
again whenever a wait ends with time left.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    const DWORD self    = GetCurrentThreadId();
    DWORD       wait_ms = 0u;
    DWORD       result  = 0u;

    // the holder already: the mutex is not recursive
    if (_mutex->owner == self)
    {
        return D_MUTEX_ERROR;
    }

    for (;;)
    {
        wait_ms = d_internal_mutex_ms_until(_timeout);
        result  = WaitForSingleObject(_mutex->handle,
                                      wait_ms);

        // taken
        if (d_internal_mutex_took(result))
        {
            _mutex->owner = self;

            return D_MUTEX_SUCCESS;
        }

        // a failed wait
        if (result != WAIT_TIMEOUT)
        {
            return D_MUTEX_ERROR;
        }

        // the time has come
        if (wait_ms == 0u)
        {
            return D_MUTEX_TIMEDOUT;
        }
    }
}

#endif  // D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE

#endif

// 1.2    Recursive
//------------------------------------------------------------------------------
#if D_MUTEX_HAS_C11_THREADS

/*
d_recursive_mutex_init
  C11's <threads.h>: mtx_init.
*/
int
d_recursive_mutex_init(
    dj_recursive_mutex_t* _mutex
)
{
    int result = mtx_init(_mutex,
                          mtx_recursive);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_recursive_mutex_destroy
  C11's <threads.h>: mtx_destroy.
*/
int
d_recursive_mutex_destroy(
    dj_recursive_mutex_t* _mutex
)
{
    mtx_destroy(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_recursive_mutex_lock
  C11's <threads.h>: mtx_lock.
*/
int
d_recursive_mutex_lock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = mtx_lock(_mutex);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_recursive_mutex_trylock
  C11's <threads.h>: mtx_trylock.
*/
int
d_recursive_mutex_trylock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = mtx_trylock(_mutex);
    if (result == thrd_success)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == thrd_busy)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_recursive_mutex_unlock
  C11's <threads.h>: mtx_unlock.
*/
int
d_recursive_mutex_unlock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = mtx_unlock(_mutex);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

#elif D_MUTEX_HAS_PTHREAD

/*
d_recursive_mutex_init
  POSIX threads: pthread_mutexattr_init, pthread_mutexattr_settype,
pthread_mutex_init, pthread_mutexattr_destroy.
*/
int
d_recursive_mutex_init(
    dj_recursive_mutex_t* _mutex
)
{
    pthread_mutexattr_t attr;  // filled by pthread_mutexattr_init

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr,
                              PTHREAD_MUTEX_RECURSIVE);
    int result = pthread_mutex_init(_mutex,
                                    &attr);
    pthread_mutexattr_destroy(&attr);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_recursive_mutex_destroy
  POSIX threads: pthread_mutex_destroy.
*/
int
d_recursive_mutex_destroy(
    dj_recursive_mutex_t* _mutex
)
{
    int result = pthread_mutex_destroy(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_recursive_mutex_lock
  POSIX threads: pthread_mutex_lock.
*/
int
d_recursive_mutex_lock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = pthread_mutex_lock(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_recursive_mutex_trylock
  POSIX threads: pthread_mutex_trylock.
*/
int
d_recursive_mutex_trylock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = pthread_mutex_trylock(_mutex);
    if (result == 0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == EBUSY)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_recursive_mutex_unlock
  POSIX threads: pthread_mutex_unlock.
*/
int
d_recursive_mutex_unlock(
    dj_recursive_mutex_t* _mutex
)
{
    int result = pthread_mutex_unlock(_mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

/*
d_recursive_mutex_init
  Windows: InitializeCriticalSection.
*/
int
d_recursive_mutex_init(
    dj_recursive_mutex_t* _mutex
)
{
    InitializeCriticalSection(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_recursive_mutex_destroy
  Windows: DeleteCriticalSection.
*/
int
d_recursive_mutex_destroy(
    dj_recursive_mutex_t* _mutex
)
{
    DeleteCriticalSection(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_recursive_mutex_lock
  Windows: EnterCriticalSection.
*/
int
d_recursive_mutex_lock(
    dj_recursive_mutex_t* _mutex
)
{
    EnterCriticalSection(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_recursive_mutex_trylock
  Windows: TryEnterCriticalSection.
*/
int
d_recursive_mutex_trylock(
    dj_recursive_mutex_t* _mutex
)
{
    BOOL result = TryEnterCriticalSection(_mutex);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_BUSY;
}

/*
d_recursive_mutex_unlock
  Windows: LeaveCriticalSection.
*/
int
d_recursive_mutex_unlock(
    dj_recursive_mutex_t* _mutex
)
{
    LeaveCriticalSection(_mutex);

    return D_MUTEX_SUCCESS;
}

#endif


//==============================================================================
// 2.  THREADS
//==============================================================================

// 2.1    Lifetime, identity and scheduling
//------------------------------------------------------------------------------
#if D_MUTEX_HAS_C11_THREADS

/*
d_thread_create
  C11's <threads.h>: thrd_create.
*/
int
d_thread_create(
    dj_thread_t*     _thread,
    dj_thread_func_t _func,
    void*            _arg
)
{
    int result = thrd_create(_thread,
                             _func,
                             _arg);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_join
  C11's <threads.h>: thrd_join.
*/
int
d_thread_join(
    dj_thread_t         _thread,
    dj_thread_result_t* _result
)
{
    int result = thrd_join(_thread,
                           _result);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_detach
  C11's <threads.h>: thrd_detach.
*/
int
d_thread_detach(
    dj_thread_t _thread
)
{
    int result = thrd_detach(_thread);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_exit
  C11's <threads.h>: thrd_exit.
*/
void
d_thread_exit(
    dj_thread_result_t _result
)
{
    thrd_exit(_result);

    return;
}

/*
d_thread_yield
  C11's <threads.h>: thrd_yield.
*/
void
d_thread_yield(void)
{
    thrd_yield();

    return;
}

/*
d_thread_sleep
  C11's <threads.h>: thrd_sleep.
*/
int
d_thread_sleep(
    const struct timespec* _duration,
    struct timespec*       _remaining
)
{
    int result = thrd_sleep(_duration,
                            _remaining);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_current
  C11's <threads.h>: thrd_current.
*/
dj_thread_t
d_thread_current(void)
{
    return thrd_current();
}

/*
d_thread_equal
  C11's <threads.h>: thrd_equal.
*/
int
d_thread_equal(
    dj_thread_t _t1,
    dj_thread_t _t2
)
{
    return thrd_equal(_t1,
                      _t2);
}

#elif D_MUTEX_HAS_PTHREAD

// what d_thread_create hands the new thread on POSIX: the function and its
// argument, freed by the thread once read
typedef struct
{
    dj_thread_func_t func;
    void*            arg;
} dj_pthread_wrapper_arg_t;

/**
 * @brief The function a POSIX thread starts in: it runs the caller's.
 *
 * @param[in] _arg  the dj_pthread_wrapper_arg_t d_thread_create allocated;
 *                  freed here once read.
 * @return what the caller's function returned.
 */
static
void*
d_internal_pthread_wrapper(
    void* _arg
)
{
    dj_pthread_wrapper_arg_t* wrapper = (dj_pthread_wrapper_arg_t*)_arg;
    dj_thread_func_t func = wrapper->func;
    void* arg = wrapper->arg;
    free(wrapper);

    return func(arg);
}

/*
d_thread_create
  POSIX threads: malloc, pthread_create, free.
*/
int
d_thread_create(
    dj_thread_t*     _thread,
    dj_thread_func_t _func,
    void*            _arg
)
{
    dj_pthread_wrapper_arg_t* wrapper =
        (dj_pthread_wrapper_arg_t*)malloc(sizeof(dj_pthread_wrapper_arg_t));
    if (wrapper == NULL)
    {
        return D_MUTEX_NOMEM;
    }

    wrapper->func = _func;
    wrapper->arg = _arg;

    int result = pthread_create(_thread,
                                NULL,
                                d_internal_pthread_wrapper,
                                wrapper);
    if (result != 0)
    {
        free(wrapper);

        return D_MUTEX_ERROR;
    }

    return D_MUTEX_SUCCESS;
}

/*
d_thread_join
  POSIX threads: pthread_join.
*/
int
d_thread_join(
    dj_thread_t         _thread,
    dj_thread_result_t* _result
)
{
    int result = pthread_join(_thread,
                              _result);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_detach
  POSIX threads: pthread_detach.
*/
int
d_thread_detach(
    dj_thread_t _thread
)
{
    int result = pthread_detach(_thread);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_exit
  POSIX threads: pthread_exit.
*/
void
d_thread_exit(
    dj_thread_result_t _result
)
{
    pthread_exit(_result);

    return;
}

/*
d_thread_yield
  POSIX threads: sched_yield, nanosleep.
*/
void
d_thread_yield(void)
{
    #if ( defined(_POSIX_PRIORITY_SCHEDULING) &&                               \
          ((_POSIX_PRIORITY_SCHEDULING + 0) >= 0) )
        sched_yield();
    #else
        // a short sleep where there is no better wait
        struct timespec ts = {0, 1};
        nanosleep(&ts,
                  NULL);
    #endif

    return;
}

/*
d_thread_sleep
  POSIX threads: nanosleep.
*/
int
d_thread_sleep(
    const struct timespec* _duration,
    struct timespec*       _remaining
)
{
    int result = nanosleep(_duration,
                           _remaining);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_current
  POSIX threads: pthread_self.
*/
dj_thread_t
d_thread_current(void)
{
    return pthread_self();
}

/*
d_thread_equal
  POSIX threads: pthread_equal.
*/
int
d_thread_equal(
    dj_thread_t _t1,
    dj_thread_t _t2
)
{
    return pthread_equal(_t1,
                         _t2);
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

// what d_thread_create hands the new thread on Windows, as on POSIX
typedef struct
{
    dj_thread_func_t func;
    void*            arg;
} dj_win_thread_wrapper_arg_t;

/**
 * @brief The function a Windows thread starts in: it runs the caller's.
 *
 * @param[in] _arg  the dj_win_thread_wrapper_arg_t d_thread_create allocated;
 *                  freed here once read.
 * @return what the caller's function returned, as the thread's exit code.
 */
static
unsigned int __stdcall
d_internal_win_thread_wrapper(
    void* _arg
)
{
    dj_win_thread_wrapper_arg_t* wrapper = (dj_win_thread_wrapper_arg_t*)_arg;
    dj_thread_func_t func = wrapper->func;
    void* arg = wrapper->arg;
    free(wrapper);

    void* result = func(arg);

    return (unsigned int)(uintptr_t)result;
}

/*
d_thread_create
  Windows: malloc, _beginthreadex, free.
*/
int
d_thread_create(
    dj_thread_t*     _thread,
    dj_thread_func_t _func,
    void*            _arg
)
{
    size_t                       size    = sizeof(dj_win_thread_wrapper_arg_t);
    dj_win_thread_wrapper_arg_t* wrapper =
        (dj_win_thread_wrapper_arg_t*)malloc(size);
    if (wrapper == NULL)
    {
        return D_MUTEX_NOMEM;
    }

    wrapper->func = _func;
    wrapper->arg = _arg;

    // _beginthreadex writes an unsigned; the id is a DWORD
    {
        unsigned id = 0;

        _thread->handle = (HANDLE)_beginthreadex(
            NULL,
            0,
            d_internal_win_thread_wrapper,
            wrapper,
            0,
            &id);
        _thread->id = (DWORD)id;
    }

    if (_thread->handle == NULL)
    {
        free(wrapper);

        return D_MUTEX_ERROR;
    }

    return D_MUTEX_SUCCESS;
}

/*
d_thread_join
  Windows: WaitForSingleObject, CloseHandle.
*/
int
d_thread_join(
    dj_thread_t         _thread,
    dj_thread_result_t* _result
)
{
    DWORD wait_result = WaitForSingleObject(_thread.handle,
                                            INFINITE);
    if (wait_result != WAIT_OBJECT_0)
    {
        return D_MUTEX_ERROR;
    }

    if (_result != NULL)
    {
        DWORD exit_code = 0;

        if (GetExitCodeThread(_thread.handle,
                              &exit_code))
        {
            *_result = (void*)(uintptr_t)exit_code;
        }
    }

    CloseHandle(_thread.handle);

    return D_MUTEX_SUCCESS;
}

/*
d_thread_detach
  Windows: CloseHandle.
*/
int
d_thread_detach(
    dj_thread_t _thread
)
{
    BOOL result = CloseHandle(_thread.handle);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_thread_exit
  Windows: _endthreadex.
*/
void
d_thread_exit(
    dj_thread_result_t _result
)
{
    _endthreadex((unsigned int)(uintptr_t)_result);

    return;
}

/*
d_thread_yield
  Windows: SwitchToThread.
*/
void
d_thread_yield(void)
{
    SwitchToThread();

    return;
}

/*
d_thread_sleep
  Windows: Sleep.
*/
int
d_thread_sleep(
    const struct timespec* _duration,
    struct timespec*       _remaining
)
{
    DWORD milliseconds = (DWORD)(_duration->tv_sec * 1000 +
                                  _duration->tv_nsec / 1000000);
    Sleep(milliseconds);

    if (_remaining != NULL)
    {
        _remaining->tv_sec = 0;
        _remaining->tv_nsec = 0;
    }

    return D_MUTEX_SUCCESS;
}

/*
d_thread_current
  Windows: GetCurrentThread, GetCurrentThreadId.
*/
dj_thread_t
d_thread_current(void)
{
    dj_thread_t thread;
    thread.handle = GetCurrentThread();
    thread.id = GetCurrentThreadId();

    return thread;
}

/*
d_thread_equal
  Windows: works on its own state, with no call to the platform.
*/
int
d_thread_equal(
    dj_thread_t _t1,
    dj_thread_t _t2
)
{
    return (_t1.id == _t2.id);
}

#endif

// 2.2    Thread-local storage
//------------------------------------------------------------------------------
#if D_MUTEX_HAS_C11_THREADS

/*
d_tss_create
  C11's <threads.h>: tss_create.
*/
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
)
{
    int result = tss_create(_key,
                            _dtor);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_tss_delete
  C11's <threads.h>: tss_delete.
*/
int
d_tss_delete(
    dj_tss_t _key
)
{
    tss_delete(_key);

    return D_MUTEX_SUCCESS;
}

/*
d_tss_get
  C11's <threads.h>: tss_get.
*/
void*
d_tss_get(
    dj_tss_t _key
)
{
    return tss_get(_key);
}

/*
d_tss_set
  C11's <threads.h>: tss_set.
*/
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
)
{
    int result = tss_set(_key,
                         _value);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

#elif D_MUTEX_HAS_PTHREAD

/*
d_tss_create
  POSIX threads: pthread_key_create.
*/
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
)
{
    int result = pthread_key_create(_key,
                                    _dtor);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_tss_delete
  POSIX threads: pthread_key_delete.
*/
int
d_tss_delete(
    dj_tss_t _key
)
{
    int result = pthread_key_delete(_key);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_tss_get
  POSIX threads: pthread_getspecific.
*/
void*
d_tss_get(
    dj_tss_t _key
)
{
    return pthread_getspecific(_key);
}

/*
d_tss_set
  POSIX threads: pthread_setspecific.
*/
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
)
{
    int result = pthread_setspecific(_key,
                                     _value);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_FLS

// from Vista on: fiber-local storage, whose callback runs when a thread
// ends. Each thread's slot holds a small record of its value and its key, as
// the callback is given only the slot's value; d_tss_delete marks the key
// first, so the callbacks FlsFree runs give the records back without the
// destructor.

// dj_tss_key
//   struct: a key's record.
struct dj_tss_key
{
    DWORD         index;     // the fiber-local index
    dj_tss_dtor_t dtor;      // run on a thread's value when it ends
    volatile LONG deleting;  // 1 while d_tss_delete frees the index
};

// dj_internal_tss_slot
//   struct: what a thread's slot holds: its value, and the key's record.
struct dj_internal_tss_slot
{
    struct dj_tss_key* key;    // the key
    void*              value;  // the thread's value
};

/**
 * @brief The fiber-local callback: runs the key's destructor on a value a
 *        thread ends with, unless the key is being deleted, and gives back
 *        the slot's record.
 *
 * @param[in] _slot  the slot's struct dj_internal_tss_slot; `NULL` for none.
 */
static
VOID WINAPI
d_internal_tss_ended(
    PVOID _slot
)
{
    struct dj_internal_tss_slot* slot  = (struct dj_internal_tss_slot*)_slot;
    void*                        value = NULL;

    // nothing held
    if (slot == NULL)
    {
        return;
    }

    value       = slot->value;
    slot->value = NULL;

    // a value to destroy, and a key not being deleted
    if ( (value != NULL)            &&
         (slot->key->dtor != NULL)  &&
         (InterlockedCompareExchange(&slot->key->deleting,
                                     0,
                                     0) == 0) )
    {
        slot->key->dtor(value);
    }

    free(slot);

    return;
}

/*
d_tss_create
  Windows from Vista on: FlsAlloc, with the key's record.
*/
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
)
{
    struct dj_tss_key* key = (struct dj_tss_key*)malloc(sizeof(*key));

    // no record
    if (key == NULL)
    {
        return D_MUTEX_NOMEM;
    }

    key->index    = FlsAlloc(&d_internal_tss_ended);
    key->dtor     = _dtor;
    key->deleting = 0;

    // no index left
    if (key->index == FLS_OUT_OF_INDEXES)
    {
        free(key);

        return D_MUTEX_ERROR;
    }

    *_key = key;

    return D_MUTEX_SUCCESS;
}

/*
d_tss_delete
  Windows from Vista on: the key marked, then FlsFree, whose callbacks give
back each thread's record without the destructor.
*/
int
d_tss_delete(
    dj_tss_t _key
)
{
    BOOL freed = FALSE;

    (void)InterlockedExchange(&_key->deleting,
                              1);
    freed = FlsFree(_key->index);
    free(_key);

    return freed ? D_MUTEX_SUCCESS
                 : D_MUTEX_ERROR;
}

/*
d_tss_get
  Windows from Vista on: FlsGetValue.
*/
void*
d_tss_get(
    dj_tss_t _key
)
{
    const struct dj_internal_tss_slot* slot =
        (const struct dj_internal_tss_slot*)FlsGetValue(_key->index);

    return (slot != NULL) ? slot->value
                          : NULL;
}

/*
d_tss_set
  Windows from Vista on: FlsGetValue, and FlsSetValue with a new record when
the thread has none.
*/
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
)
{
    struct dj_internal_tss_slot* slot =
        (struct dj_internal_tss_slot*)FlsGetValue(_key->index);

    // the thread's record already
    if (slot != NULL)
    {
        slot->value = _value;

        return D_MUTEX_SUCCESS;
    }

    // nothing to hold
    if (_value == NULL)
    {
        return D_MUTEX_SUCCESS;
    }

    slot = (struct dj_internal_tss_slot*)malloc(sizeof(*slot));

    // no record
    if (slot == NULL)
    {
        return D_MUTEX_NOMEM;
    }

    slot->key   = _key;
    slot->value = _value;

    // not stored
    if (!FlsSetValue(_key->index,
                     slot))
    {
        free(slot);

        return D_MUTEX_ERROR;
    }

    return D_MUTEX_SUCCESS;
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

// before Vista: thread-local storage, which runs nothing when a thread ends,
// so the destructor is not kept (see the contract)

/*
d_tss_create
  Windows before Vista: TlsAlloc.
*/
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
)
{
    (void)_dtor;  // no callback before Vista: see the contract
    *_key = TlsAlloc();

    return (*_key != TLS_OUT_OF_INDEXES) ? D_MUTEX_SUCCESS
                                         : D_MUTEX_ERROR;
}

/*
d_tss_delete
  Windows before Vista: TlsFree.
*/
int
d_tss_delete(
    dj_tss_t _key
)
{
    return TlsFree(_key) ? D_MUTEX_SUCCESS
                         : D_MUTEX_ERROR;
}

/*
d_tss_get
  Windows before Vista: TlsGetValue.
*/
void*
d_tss_get(
    dj_tss_t _key
)
{
    return TlsGetValue(_key);
}

/*
d_tss_set
  Windows before Vista: TlsSetValue.
*/
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
)
{
    return TlsSetValue(_key,
                       _value) ? D_MUTEX_SUCCESS
                               : D_MUTEX_ERROR;
}

#endif


//==============================================================================
// 3.  CONDITION VARIABLES
//==============================================================================

#if D_MUTEX_HAS_C11_THREADS

/*
d_cond_init
  C11's <threads.h>: cnd_init.
*/
int
d_cond_init(
    dj_cond_t* _cond
)
{
    int result = cnd_init(_cond);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_destroy
  C11's <threads.h>: cnd_destroy.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    cnd_destroy(_cond);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_signal
  C11's <threads.h>: cnd_signal.
*/
int
d_cond_signal(
    dj_cond_t* _cond
)
{
    int result = cnd_signal(_cond);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_broadcast
  C11's <threads.h>: cnd_broadcast.
*/
int
d_cond_broadcast(
    dj_cond_t* _cond
)
{
    int result = cnd_broadcast(_cond);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_wait
  C11's <threads.h>: cnd_wait.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    int result = cnd_wait(_cond,
                          _mutex);

    return (result == thrd_success) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_timedwait
  C11's <threads.h>: cnd_timedwait.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    int result = cnd_timedwait(_cond,
                               _mutex,
                               _timeout);
    if (result == thrd_success)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == thrd_timedout)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

#elif D_MUTEX_HAS_PTHREAD

/*
d_cond_init
  POSIX threads: pthread_cond_init.
*/
int
d_cond_init(
    dj_cond_t* _cond
)
{
    int result = pthread_cond_init(_cond,
                                   NULL);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_destroy
  POSIX threads: pthread_cond_destroy.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    int result = pthread_cond_destroy(_cond);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_signal
  POSIX threads: pthread_cond_signal.
*/
int
d_cond_signal(
    dj_cond_t* _cond
)
{
    int result = pthread_cond_signal(_cond);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_broadcast
  POSIX threads: pthread_cond_broadcast.
*/
int
d_cond_broadcast(
    dj_cond_t* _cond
)
{
    int result = pthread_cond_broadcast(_cond);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_wait
  POSIX threads: pthread_cond_wait.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    int result = pthread_cond_wait(_cond,
                                   _mutex);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_timedwait
  POSIX threads: pthread_cond_timedwait.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    int result = pthread_cond_timedwait(_cond,
                                        _mutex,
                                        _timeout);
    if (result == 0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == ETIMEDOUT)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE

// from Vista on: Windows' condition variables, slept on with the mutex's
// slim lock, so giving the mutex up and sleeping are one step.

/**
 * @brief Gives up a monitor's mutex and sleeps on a condition variable, until
 *        a deadline if one is given, then takes the mutex again.
 *
 * @param[in,out] _cond      the condition variable.
 * @param[in,out] _mutex     the mutex the calling thread holds.
 * @param[in]     _deadline  the absolute time to give up at; `NULL` for
 *                           none.
 * @return `D_MUTEX_SUCCESS`, also for a wake before the deadline with no
 *         signal; `D_MUTEX_TIMEDOUT`; or `D_MUTEX_ERROR`, also when the
 *         calling thread does not hold the mutex.
 */
static
int
d_internal_cond_wait_until(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _deadline
)
{
    const DWORD self    = GetCurrentThreadId();
    DWORD       wait_ms = INFINITE;
    int         result  = D_MUTEX_SUCCESS;
    int         retaken = D_MUTEX_SUCCESS;

    AcquireSRWLockExclusive(&_mutex->guard);

    // not the holder
    if (_mutex->owner != self)
    {
        ReleaseSRWLockExclusive(&_mutex->guard);

        return D_MUTEX_ERROR;
    }

    if (_deadline != NULL)
    {
        wait_ms = d_internal_mutex_ms_until(_deadline);
    }

    // the time has come already: the mutex is kept
    if (wait_ms == 0u)
    {
        ReleaseSRWLockExclusive(&_mutex->guard);

        return D_MUTEX_TIMEDOUT;
    }

    // give it up, so one locker may take it, and sleep: the guard is let go
    // as the sleep begins, so no signal falls between
    _mutex->owner = 0u;
    WakeConditionVariable(&_mutex->released);

    if (!SleepConditionVariableSRW(_cond,
                                   &_mutex->guard,
                                   wait_ms,
                                   0))
    {
        // ran out: timed out only once the deadline has passed
        if (GetLastError() == ERROR_TIMEOUT)
        {
            result = ( (_deadline != NULL) &&
                       (d_internal_mutex_ms_until(_deadline) == 0u) )
                         ? D_MUTEX_TIMEDOUT
                         : D_MUTEX_SUCCESS;
        }
        else
        {
            result = D_MUTEX_ERROR;
        }
    }

    // the mutex again, however the sleep ended
    retaken = d_internal_mutex_take_locked(_mutex,
                                           self,
                                           NULL);

    ReleaseSRWLockExclusive(&_mutex->guard);

    return (retaken == D_MUTEX_SUCCESS) ? result
                                        : retaken;
}

/*
d_cond_init
  Windows from Vista on: InitializeConditionVariable.
*/
int
d_cond_init(
    dj_cond_t* _cond
)
{
    InitializeConditionVariable(_cond);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_destroy
  Windows from Vista on: works on its own state, with no call to the platform.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    (void)_cond;  // a condition variable holds nothing to give back

    return D_MUTEX_SUCCESS;
}

/*
d_cond_signal
  Windows from Vista on: WakeConditionVariable.
*/
int
d_cond_signal(
    dj_cond_t* _cond
)
{
    WakeConditionVariable(_cond);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_broadcast
  Windows from Vista on: WakeAllConditionVariable.
*/
int
d_cond_broadcast(
    dj_cond_t* _cond
)
{
    WakeAllConditionVariable(_cond);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_wait
  Windows from Vista on: d_internal_cond_wait_until, with no deadline.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    return d_internal_cond_wait_until(_cond,
                                      _mutex,
                                      NULL);
}

/*
d_cond_timedwait
  Windows from Vista on: d_internal_cond_wait_until.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    return d_internal_cond_wait_until(_cond,
                                      _mutex,
                                      _timeout);
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

// before Vista: a queue of waiters, each on its own stack with an event of
// its own. A waiter joins the queue before it lets the mutex go, so a signal
// sent once the mutex is free finds it there; a signal takes the first
// waiter off the queue and sets its event.

// dj_cond_waiter
//   struct: one waiter of a condition variable before Vista.
struct dj_cond_waiter
{
    HANDLE                 event;  // set when it is woken
    struct dj_cond_waiter* next;   // the waiter after it
};

/**
 * @brief Takes a waiter off a condition variable's queue, if it is on it.
 *
 * @param[in,out] _cond    the condition variable, its lock held.
 * @param[in]     _waiter  the waiter.
 * @return `true` when it was on the queue.
 */
static
bool
d_internal_cond_leave_locked(
    dj_cond_t*             _cond,
    struct dj_cond_waiter* _waiter
)
{
    struct dj_cond_waiter* before = NULL;
    struct dj_cond_waiter* at     = _cond->head;

    // to the waiter, or the end
    while ( (at != NULL) &&
            (at != _waiter) )
    {
        before = at;
        at     = at->next;
    }

    // not on the queue: a signal took it off
    if (at == NULL)
    {
        return false;
    }

    if (before == NULL)
    {
        _cond->head = at->next;
    }
    else
    {
        before->next = at->next;
    }

    if (_cond->tail == at)
    {
        _cond->tail = before;
    }

    return true;
}

/**
 * @brief Joins a condition variable's queue, lets the mutex go and waits for
 *        a signal, until a deadline if one is given, then locks the mutex
 *        again.
 *
 * @param[in,out] _cond      the condition variable.
 * @param[in,out] _mutex     the mutex the calling thread holds.
 * @param[in]     _deadline  the absolute time to give up at; `NULL` for
 *                           none.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT`; or `D_MUTEX_ERROR`, also when
 *         the calling thread does not hold the mutex or no event could be
 *         made.
 */
static
int
d_internal_cond_wait_until(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _deadline
)
{
    struct dj_cond_waiter self    = { NULL, NULL };
    DWORD                 wait_ms = INFINITE;
    DWORD                 woke    = 0u;
    int                   result  = D_MUTEX_SUCCESS;

    // not the holder
    if (_mutex->owner != GetCurrentThreadId())
    {
        return D_MUTEX_ERROR;
    }

    self.event = CreateEvent(NULL,
                             TRUE,
                             FALSE,
                             NULL);

    // no event to wait on
    if (self.event == NULL)
    {
        return D_MUTEX_ERROR;
    }

    // on the queue first, then the mutex goes
    EnterCriticalSection(&_cond->lock);

    if (_cond->tail == NULL)
    {
        _cond->head = &self;
    }
    else
    {
        _cond->tail->next = &self;
    }

    _cond->tail = &self;
    LeaveCriticalSection(&_cond->lock);
    (void)d_mutex_unlock(_mutex);

    for (;;)
    {
        if (_deadline != NULL)
        {
            wait_ms = d_internal_mutex_ms_until(_deadline);
        }

        woke = WaitForSingleObject(self.event,
                                   wait_ms);

        // signalled
        if (woke == WAIT_OBJECT_0)
        {
            break;
        }

        // ran out with time left: wait for the rest
        if ( (woke == WAIT_TIMEOUT) &&
             (wait_ms != 0u) )
        {
            continue;
        }

        // ran out, or the wait failed: off the queue, unless a signal took
        // it off meanwhile, which then counts
        EnterCriticalSection(&_cond->lock);

        if (d_internal_cond_leave_locked(_cond,
                                         &self))
        {
            result = (woke == WAIT_TIMEOUT) ? D_MUTEX_TIMEDOUT
                                            : D_MUTEX_ERROR;
        }

        LeaveCriticalSection(&_cond->lock);

        break;
    }

    (void)CloseHandle(self.event);

    // the mutex again, however the wait ended
    return (d_mutex_lock(_mutex) == D_MUTEX_SUCCESS) ? result
                                                     : D_MUTEX_ERROR;
}

/*
d_cond_init
  Windows before Vista: InitializeCriticalSection, and an empty queue.
*/
int
d_cond_init(
    dj_cond_t* _cond
)
{
    InitializeCriticalSection(&_cond->lock);
    _cond->head = NULL;
    _cond->tail = NULL;

    return D_MUTEX_SUCCESS;
}

/*
d_cond_destroy
  Windows before Vista: DeleteCriticalSection.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    DeleteCriticalSection(&_cond->lock);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_signal
  Windows before Vista: the first waiter off the queue, and SetEvent.
*/
int
d_cond_signal(
    dj_cond_t* _cond
)
{
    struct dj_cond_waiter* first = NULL;

    EnterCriticalSection(&_cond->lock);
    first = _cond->head;

    // a waiter to wake: its event is set while the lock is held, before it
    // can leave and close it
    if (first != NULL)
    {
        _cond->head = first->next;

        if (_cond->head == NULL)
        {
            _cond->tail = NULL;
        }

        (void)SetEvent(first->event);
    }

    LeaveCriticalSection(&_cond->lock);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_broadcast
  Windows before Vista: every waiter off the queue, and SetEvent for each.
*/
int
d_cond_broadcast(
    dj_cond_t* _cond
)
{
    struct dj_cond_waiter* at   = NULL;
    struct dj_cond_waiter* next = NULL;

    EnterCriticalSection(&_cond->lock);
    at          = _cond->head;
    _cond->head = NULL;
    _cond->tail = NULL;

    // each waiter: the next is read before the event is set, as a woken
    // waiter's record goes with its stack
    while (at != NULL)
    {
        next = at->next;
        (void)SetEvent(at->event);
        at   = next;
    }

    LeaveCriticalSection(&_cond->lock);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_wait
  Windows before Vista: d_internal_cond_wait_until, with no deadline.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    return d_internal_cond_wait_until(_cond,
                                      _mutex,
                                      NULL);
}

/*
d_cond_timedwait
  Windows before Vista: d_internal_cond_wait_until.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    return d_internal_cond_wait_until(_cond,
                                      _mutex,
                                      _timeout);
}

#endif


//==============================================================================
// 4.  READ-WRITE LOCKS
//==============================================================================

#if D_MUTEX_HAS_PTHREAD

/*
d_rwlock_init
  POSIX threads: pthread_rwlock_init.
*/
int
d_rwlock_init(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_init(&_rwlock->rwlock,
                                     NULL);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_rwlock_destroy
  POSIX threads: pthread_rwlock_destroy.
*/
int
d_rwlock_destroy(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_destroy(&_rwlock->rwlock);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_rwlock_rdlock
  POSIX threads: pthread_rwlock_rdlock.
*/
int
d_rwlock_rdlock(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_rdlock(&_rwlock->rwlock);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_rwlock_tryrdlock
  POSIX threads: pthread_rwlock_tryrdlock.
*/
int
d_rwlock_tryrdlock(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_tryrdlock(&_rwlock->rwlock);
    if (result == 0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == EBUSY)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_rwlock_wrlock
  POSIX threads: pthread_rwlock_wrlock.
*/
int
d_rwlock_wrlock(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_wrlock(&_rwlock->rwlock);

    return (result == 0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_rwlock_trywrlock
  POSIX threads: pthread_rwlock_trywrlock.
*/
int
d_rwlock_trywrlock(
    struct dj_rwlock_t* _rwlock
)
{
    int result = pthread_rwlock_trywrlock(&_rwlock->rwlock);
    if (result == 0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == EBUSY)
    {
        return D_MUTEX_BUSY;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

/*
d_rwlock_unlock
  POSIX threads: pthread_rwlock_unlock.
*/
int
d_rwlock_unlock(
    struct dj_rwlock_t* _rwlock
)
{
    return (pthread_rwlock_unlock(&_rwlock->rwlock) == 0)
        ? D_MUTEX_SUCCESS
        : D_MUTEX_ERROR;
}

/*
d_rwlock_timedrdlock
  POSIX threads: pthread_rwlock_timedrdlock; without it, d_rwlock_tryrdlock
and a sleep of a millisecond, until the time passes.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    #if D_INTERNAL_MUTEX_HAS_TIMEOUTS
        int result = pthread_rwlock_timedrdlock(&_rwlock->rwlock,
                                                _timeout);

        if (result == 0)
        {
            return D_MUTEX_SUCCESS;
        }
        else if (result == ETIMEDOUT)
        {
            return D_MUTEX_TIMEDOUT;
        }
        else
        {
            return D_MUTEX_ERROR;
        }
    #else
        // no pthread_rwlock_timedrdlock: try, and sleep a millisecond, until
        // the time passes
        while (1)
        {
            const int result = d_rwlock_tryrdlock(_rwlock);

            if (result != D_MUTEX_BUSY)
            {
                return result;
            }

            if (!d_internal_mutex_nap_until(_timeout))
            {
                return D_MUTEX_TIMEDOUT;
            }
        }
    #endif
}

/*
d_rwlock_timedwrlock
  POSIX threads: pthread_rwlock_timedwrlock; without it, d_rwlock_trywrlock
and a sleep of a millisecond, until the time passes.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    #if D_INTERNAL_MUTEX_HAS_TIMEOUTS
        int result = pthread_rwlock_timedwrlock(&_rwlock->rwlock,
                                                _timeout);

        if (result == 0)
        {
            return D_MUTEX_SUCCESS;
        }
        else if (result == ETIMEDOUT)
        {
            return D_MUTEX_TIMEDOUT;
        }
        else
        {
            return D_MUTEX_ERROR;
        }
    #else
        // no pthread_rwlock_timedwrlock: try, and sleep a millisecond, until
        // the time passes
        while (1)
        {
            const int result = d_rwlock_trywrlock(_rwlock);

            if (result != D_MUTEX_BUSY)
            {
                return result;
            }

            if (!d_internal_mutex_nap_until(_timeout))
            {
                return D_MUTEX_TIMEDOUT;
            }
        }
    #endif
}

#elif ( D_MUTEX_HAS_WINDOWS_THREADS &&  \
        D_MUTEX_HAS_WINDOWS_SRWLOCK )

// from Windows 7 on: slim read-write locks, with their try forms. A writer
// marks the lock while it holds it, so d_rwlock_unlock gives it back in the
// mode it was taken in; a reader cannot see the mark set.

/*
d_rwlock_init
  Windows' slim read-write locks: InitializeSRWLock.
*/
int
d_rwlock_init(
    struct dj_rwlock_t* _rwlock
)
{
    InitializeSRWLock(&_rwlock->srwlock);
    _rwlock->exclusive = false;

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_destroy
  Windows' slim read-write locks: works on its own state, with no call to the
platform.
*/
int
d_rwlock_destroy(
    struct dj_rwlock_t* _rwlock
)
{
    (void)_rwlock;  // SRW locks don't need cleanup

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_rdlock
  Windows' slim read-write locks: AcquireSRWLockShared.
*/
int
d_rwlock_rdlock(
    struct dj_rwlock_t* _rwlock
)
{
    AcquireSRWLockShared(&_rwlock->srwlock);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_tryrdlock
  Windows' slim read-write locks: TryAcquireSRWLockShared.
*/
int
d_rwlock_tryrdlock(
    struct dj_rwlock_t* _rwlock
)
{
    BOOLEAN result = TryAcquireSRWLockShared(&_rwlock->srwlock);

    return result
        ? D_MUTEX_SUCCESS
        : D_MUTEX_BUSY;
}

/*
d_rwlock_wrlock
  Windows' slim read-write locks: AcquireSRWLockExclusive, and the writer's
mark.
*/
int
d_rwlock_wrlock(
    struct dj_rwlock_t* _rwlock
)
{
    AcquireSRWLockExclusive(&_rwlock->srwlock);
    _rwlock->exclusive = true;

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_trywrlock
  Windows' slim read-write locks: TryAcquireSRWLockExclusive, and the
writer's mark when it took the lock.
*/
int
d_rwlock_trywrlock(
    struct dj_rwlock_t* _rwlock
)
{
    // held by someone
    if (!TryAcquireSRWLockExclusive(&_rwlock->srwlock))
    {
        return D_MUTEX_BUSY;
    }

    _rwlock->exclusive = true;

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_unlock
  Windows' slim read-write locks: ReleaseSRWLockExclusive for the writer,
whose mark only it can see set, and ReleaseSRWLockShared for a reader.
*/
int
d_rwlock_unlock(
    struct dj_rwlock_t* _rwlock
)
{
    // the writer: its mark goes before the lock does
    if (_rwlock->exclusive)
    {
        _rwlock->exclusive = false;
        ReleaseSRWLockExclusive(&_rwlock->srwlock);

        return D_MUTEX_SUCCESS;
    }

    ReleaseSRWLockShared(&_rwlock->srwlock);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_timedrdlock
  Windows' slim read-write locks: d_rwlock_tryrdlock and a sleep of a
millisecond, until the time passes.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    while (1)
    {
        const int result = d_rwlock_tryrdlock(_rwlock);

        if (result != D_MUTEX_BUSY)
        {
            return result;
        }

        if (!d_internal_mutex_nap_until(_timeout))
        {
            return D_MUTEX_TIMEDOUT;
        }
    }
}

/*
d_rwlock_timedwrlock
  Windows' slim read-write locks: d_rwlock_trywrlock and a sleep of a
millisecond, until the time passes.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    while (1)
    {
        const int result = d_rwlock_trywrlock(_rwlock);

        if (result != D_MUTEX_BUSY)
        {
            return result;
        }

        if (!d_internal_mutex_nap_until(_timeout))
        {
            return D_MUTEX_TIMEDOUT;
        }
    }
}

#else

// no read-write lock in the backend: one from a mutex and two condition
// variables, which gives waiting writers priority
/*
d_rwlock_init
  The fallback, from this module's own primitives: d_mutex_init, d_cond_init.
*/
int
d_rwlock_init(
    struct dj_rwlock_t* _rwlock
)
{
    d_mutex_init(&_rwlock->mutex);
    d_cond_init(&_rwlock->readers_cond);
    d_cond_init(&_rwlock->writers_cond);

    _rwlock->readers = 0;
    _rwlock->writers = 0;
    _rwlock->waiting_writers = 0;

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_destroy
  The fallback, from this module's own primitives: d_mutex_destroy,
d_cond_destroy.
*/
int
d_rwlock_destroy(
    struct dj_rwlock_t* _rwlock
)
{
    d_mutex_destroy(&_rwlock->mutex);
    d_cond_destroy(&_rwlock->readers_cond);
    d_cond_destroy(&_rwlock->writers_cond);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_rdlock
  The fallback, from this module's own primitives: d_mutex_lock, d_cond_wait,
d_mutex_unlock.
*/
int
d_rwlock_rdlock(
    struct dj_rwlock_t* _rwlock
)
{
    d_mutex_lock(&_rwlock->mutex);

    while ( (_rwlock->writers > 0) ||
            (_rwlock->waiting_writers > 0) )
    {
        d_cond_wait(&_rwlock->readers_cond,
                    &_rwlock->mutex);
    }

    _rwlock->readers++;
    d_mutex_unlock(&_rwlock->mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_tryrdlock
  The fallback, from this module's own primitives: d_mutex_trylock,
d_mutex_unlock.
*/
int
d_rwlock_tryrdlock(
    struct dj_rwlock_t* _rwlock
)
{
    if (d_mutex_trylock(&_rwlock->mutex) != D_MUTEX_SUCCESS)
    {
        return D_MUTEX_BUSY;
    }

    if ( (_rwlock->writers > 0) ||
         (_rwlock->waiting_writers > 0) )
    {
        d_mutex_unlock(&_rwlock->mutex);

        return D_MUTEX_BUSY;
    }

    _rwlock->readers++;
    d_mutex_unlock(&_rwlock->mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_wrlock
  The fallback, from this module's own primitives: d_mutex_lock, d_cond_wait,
d_mutex_unlock.
*/
int
d_rwlock_wrlock(
    struct dj_rwlock_t* _rwlock
)
{
    d_mutex_lock(&_rwlock->mutex);

    _rwlock->waiting_writers++;
    while ( (_rwlock->readers > 0) ||
            (_rwlock->writers > 0) )
    {
        d_cond_wait(&_rwlock->writers_cond,
                    &_rwlock->mutex);
    }
    _rwlock->waiting_writers--;

    _rwlock->writers++;
    d_mutex_unlock(&_rwlock->mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_trywrlock
  The fallback, from this module's own primitives: d_mutex_trylock,
d_mutex_unlock.
*/
int
d_rwlock_trywrlock(
    struct dj_rwlock_t* _rwlock
)
{
    if (d_mutex_trylock(&_rwlock->mutex) != D_MUTEX_SUCCESS)
    {
        return D_MUTEX_BUSY;
    }

    if ( (_rwlock->readers > 0) ||
         (_rwlock->writers > 0) )
    {
        d_mutex_unlock(&_rwlock->mutex);

        return D_MUTEX_BUSY;
    }

    _rwlock->writers++;
    d_mutex_unlock(&_rwlock->mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_unlock
  The fallback, from this module's own primitives: d_mutex_lock, d_cond_signal,
d_cond_broadcast, d_mutex_unlock.
*/
int
d_rwlock_unlock(
    struct dj_rwlock_t* _rwlock
)
{
    d_mutex_lock(&_rwlock->mutex);

    if (_rwlock->writers > 0)
    {
        _rwlock->writers--;
        if (_rwlock->waiting_writers > 0)
        {
            d_cond_signal(&_rwlock->writers_cond);
        }
        else
        {
            d_cond_broadcast(&_rwlock->readers_cond);
        }
    }
    else if (_rwlock->readers > 0)
    {
        _rwlock->readers--;
        if ( (_rwlock->readers == 0) &&
             (_rwlock->waiting_writers > 0) )
        {
            d_cond_signal(&_rwlock->writers_cond);
        }
    }

    d_mutex_unlock(&_rwlock->mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_timedrdlock
  The fallback: d_rwlock_tryrdlock and a sleep of a millisecond, until the time
passes.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    while (1)
    {
        const int result = d_rwlock_tryrdlock(_rwlock);

        if (result != D_MUTEX_BUSY)
        {
            return result;
        }

        if (!d_internal_mutex_nap_until(_timeout))
        {
            return D_MUTEX_TIMEDOUT;
        }
    }
}

/*
d_rwlock_timedwrlock
  The fallback: d_rwlock_trywrlock and a sleep of a millisecond, until the time
passes.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    while (1)
    {
        const int result = d_rwlock_trywrlock(_rwlock);

        if (result != D_MUTEX_BUSY)
        {
            return result;
        }

        if (!d_internal_mutex_nap_until(_timeout))
        {
            return D_MUTEX_TIMEDOUT;
        }
    }
}

#endif


//==============================================================================
// 5.  ONCE-ONLY INITIALIZATION
//==============================================================================

#if D_MUTEX_HAS_C11_THREADS

/*
d_call_once
  C11's <threads.h>: call_once.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    call_once(_flag,
              _func);

    return;
}

#elif D_MUTEX_HAS_PTHREAD

/*
d_call_once
  POSIX threads: pthread_once.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    pthread_once(_flag,
                 _func);

    return;
}

#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_INIT_ONCE

/**
 * @brief The callback InitOnceExecuteOnce runs: it calls the caller's
 *        function.
 *
 * @param[in] _init_once  the once flag; unused.
 * @param[in] _parameter  the caller's function.
 * @param[in] _context    unused.
 * @return `TRUE`: the function cannot fail.
 */
static
BOOL CALLBACK
d_internal_once_wrapper(
    PINIT_ONCE _init_once,
    PVOID      _parameter,
    PVOID*     _context
)
{
    void (*func)(void) = (void (*)(void))_parameter;

    (void)_init_once;
    (void)_context;

    func();

    return TRUE;
}

/*
d_call_once
  Windows from Vista on: InitOnceExecuteOnce.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    InitOnceExecuteOnce(_flag,
                        d_internal_once_wrapper,
                        (PVOID)_func,
                        NULL);

    return;
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

/*
d_call_once
  Windows before Vista: InterlockedCompareExchange on the flag's state. The
first caller moves it from 0 to 1, runs the function and sets 2; the others
yield until they see 2.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    // the first caller runs it
    if (InterlockedCompareExchange(&_flag->state,
                                   1,
                                   0) == 0)
    {
        _func();
        (void)InterlockedExchange(&_flag->state,
                                  2);

        return;
    }

    // the others wait until it has run
    while (InterlockedCompareExchange(&_flag->state,
                                      2,
                                      2) != 2)
    {
        Sleep(1);
    }

    return;
}

#else

/*
d_call_once
  The fallback: works on its own state, with no call to the platform.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    // a plain flag, for a build with no thread API (see the contract)
    if (_flag->done == 0)
    {
        _func();
        _flag->done = 1;
    }

    return;
}

#endif


//==============================================================================
// 6.  PROCESSORS
//==============================================================================

/*
d_thread_hardware_concurrency
  The backend: GetSystemInfo, sysconf.
*/
int
d_thread_hardware_concurrency(void)
{
    #if D_MUTEX_HAS_WINDOWS_THREADS
        SYSTEM_INFO sysinfo;
        GetSystemInfo(&sysinfo);

        return (int)sysinfo.dwNumberOfProcessors;
    #elif defined(_SC_NPROCESSORS_ONLN)
        long nprocs = sysconf(_SC_NPROCESSORS_ONLN);

        return (nprocs > 0) ? (int)nprocs : 1;
    #elif defined(_SC_NPROC_ONLN)
        long nprocs = sysconf(_SC_NPROC_ONLN);

        return (nprocs > 0) ? (int)nprocs : 1;
    #else
        return 1;  // a platform that cannot say: one
    #endif
}
