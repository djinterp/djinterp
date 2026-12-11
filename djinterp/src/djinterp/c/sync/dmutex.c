/*******************************************************************************
* djinterp [sync]                                                       dmutex.c
*
* The mutexes, threads, condition variables, thread-local storage, read-write
* locks and once-only initialization of dmutex.h, for the backend dmutex.h
* chose: C11's <threads.h>, POSIX threads, or the Windows API, with a fallback
* where a backend lacks a part (read-write locks built from a mutex and two
* condition variables; condition variables from an event, before Vista).
*
*
* path:      /src/djinterp/c/sync/dmutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../inc/djinterp/c/sync/dmutex.h"  // corresponding header

// std
#include <stdlib.h>  // free, malloc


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
  POSIX threads: pthread_mutex_timedlock, pthread_mutex_trylock, clock_gettime,
nanosleep.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    #ifdef _POSIX_TIMEOUTS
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
        // no pthread_mutex_timedlock: try, then sleep a millisecond, until
        // the time passes
        struct timespec now = *_timeout;
        struct timespec end = *_timeout;

        while (1)
        {
            if (pthread_mutex_trylock(_mutex) == 0)
            {
                return D_MUTEX_SUCCESS;
            }

            clock_gettime(CLOCK_REALTIME,
                          &now);
            if ( (now.tv_sec > end.tv_sec) ||
                 ( (now.tv_sec == end.tv_sec) &&
                   (now.tv_nsec >= end.tv_nsec) ) )
            {
                return D_MUTEX_TIMEDOUT;
            }

            // sleep briefly rather than spin
            struct timespec sleep_time = {0, 1000000}; // 1ms
            nanosleep(&sleep_time,
                      NULL);
        }
    #endif
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

/*
d_mutex_init
  Windows: CreateMutex.
*/
int
d_mutex_init(
    dj_mutex_t* _mutex
)
{
    _mutex->handle = CreateMutex(NULL,
                                 FALSE,
                                 NULL);
    _mutex->is_recursive = false;

    return (_mutex->handle != NULL) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_destroy
  Windows: CloseHandle.
*/
int
d_mutex_destroy(
    dj_mutex_t* _mutex
)
{
    BOOL result = CloseHandle(_mutex->handle);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_lock
  Windows: WaitForSingleObject.
*/
int
d_mutex_lock(
    dj_mutex_t* _mutex
)
{
    DWORD result = WaitForSingleObject(_mutex->handle,
                                       INFINITE);

    return (result == WAIT_OBJECT_0) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_trylock
  Windows: WaitForSingleObject.
*/
int
d_mutex_trylock(
    dj_mutex_t* _mutex
)
{
    DWORD result = WaitForSingleObject(_mutex->handle,
                                       0);
    if (result == WAIT_OBJECT_0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == WAIT_TIMEOUT)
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
  Windows: ReleaseMutex.
*/
int
d_mutex_unlock(
    dj_mutex_t* _mutex
)
{
    BOOL result = ReleaseMutex(_mutex->handle);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_mutex_timedlock
  Windows: WaitForSingleObject.
*/
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    // a known bug: _timeout is an absolute TIME_UTC time, read here as a
    // duration in milliseconds (see the contract)
    DWORD timeout_ms = (DWORD)(_timeout->tv_sec * 1000 +
                                _timeout->tv_nsec / 1000000);

    DWORD result = WaitForSingleObject(_mutex->handle,
                                       timeout_ms);
    if (result == WAIT_OBJECT_0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == WAIT_TIMEOUT)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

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
d_pthread_wrapper(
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
                                d_pthread_wrapper,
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
    #ifdef _POSIX_PRIORITY_SCHEDULING
        sched_yield();
    #else
        // a short sleep where there is no better wait
        struct timespec ts = {0, 1};
        nanosleep(&ts,
                  NULL);
    #endif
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
d_win_thread_wrapper(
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
            d_win_thread_wrapper,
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

#elif D_MUTEX_HAS_WINDOWS_THREADS

/*
d_tss_create
  Windows: TlsAlloc.
*/
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
)
{
    // a known bug: TlsAlloc's slots run nothing when a thread ends, so
    // _dtor is dropped and a value that owns memory leaks (see the
    // contract); FlsAlloc takes a callback
    (void)_dtor;
    *_key = TlsAlloc();

    return (*_key != TLS_OUT_OF_INDEXES) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_tss_delete
  Windows: TlsFree.
*/
int
d_tss_delete(
    dj_tss_t _key
)
{
    BOOL result = TlsFree(_key);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_tss_get
  Windows: TlsGetValue.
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
  Windows: TlsSetValue.
*/
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
)
{
    BOOL result = TlsSetValue(_key,
                              _value);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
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

/*
d_cond_init
  Windows' condition variables (Vista and later): InitializeConditionVariable.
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
  Windows' condition variables (Vista and later): works on its own state, with
no call to the platform.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    (void)_cond;  // Windows condition variables don't need cleanup

    return D_MUTEX_SUCCESS;
}

/*
d_cond_signal
  Windows' condition variables (Vista and later): WakeConditionVariable.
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
  Windows' condition variables (Vista and later): WakeAllConditionVariable.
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
  Windows' condition variables (Vista and later): SleepConditionVariableCS.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    // a known bug: here dj_mutex_t holds a Win32 mutex handle, not a
    // critical section, so this call is given the wrong object; reported
    BOOL result = SleepConditionVariableCS(_cond,
                                           (CRITICAL_SECTION*)_mutex,
                                           INFINITE);

    return result ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_timedwait
  Windows' condition variables (Vista and later): SleepConditionVariableCS.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    // a known bug: the absolute _timeout is read as a duration, as in
    // d_mutex_timedlock, and the mutex is handed over as d_cond_wait hands
    // it (see the contract)
    DWORD timeout_ms = (DWORD)(_timeout->tv_sec * 1000 +
                                _timeout->tv_nsec / 1000000);

    BOOL result = SleepConditionVariableCS(_cond,
                                           (CRITICAL_SECTION*)_mutex,
                                           timeout_ms);
    if (result)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (GetLastError() == ERROR_TIMEOUT)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
}

#elif D_MUTEX_HAS_WINDOWS_THREADS

// before Vista: a condition variable from an auto-reset event and a count
// of waiters
/*
d_cond_init
  Windows: CreateEvent, InitializeCriticalSection.
*/
int
d_cond_init(
    dj_cond_t* _cond
)
{
    // a known bug: a manual-reset event that nothing resets, so after the
    // first signal every wait returns at once (see the contract)
    _cond->event = CreateEvent(NULL,
                               TRUE,
                               FALSE,
                               NULL);
    _cond->waiters_count = 0;
    InitializeCriticalSection(&_cond->waiters_count_lock);

    return (_cond->event != NULL) ? D_MUTEX_SUCCESS : D_MUTEX_ERROR;
}

/*
d_cond_destroy
  Windows: CloseHandle, DeleteCriticalSection.
*/
int
d_cond_destroy(
    dj_cond_t* _cond
)
{
    CloseHandle(_cond->event);
    DeleteCriticalSection(&_cond->waiters_count_lock);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_signal
  Windows: EnterCriticalSection, LeaveCriticalSection, SetEvent.
*/
int
d_cond_signal(
    dj_cond_t* _cond
)
{
    EnterCriticalSection(&_cond->waiters_count_lock);
    int have_waiters = (_cond->waiters_count > 0);
    LeaveCriticalSection(&_cond->waiters_count_lock);

    if (have_waiters)
    {
        SetEvent(_cond->event);
    }

    return D_MUTEX_SUCCESS;
}

/*
d_cond_broadcast
  Windows: d_cond_signal.
*/
int
d_cond_broadcast(
    dj_cond_t* _cond
)
{
    return d_cond_signal(_cond);
}

/*
d_cond_wait
  Windows: EnterCriticalSection, LeaveCriticalSection, d_mutex_unlock,
WaitForSingleObject, d_mutex_lock.
*/
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
)
{
    EnterCriticalSection(&_cond->waiters_count_lock);
    _cond->waiters_count++;
    LeaveCriticalSection(&_cond->waiters_count_lock);

    d_mutex_unlock(_mutex);
    WaitForSingleObject(_cond->event,
                        INFINITE);

    EnterCriticalSection(&_cond->waiters_count_lock);
    _cond->waiters_count--;
    LeaveCriticalSection(&_cond->waiters_count_lock);

    d_mutex_lock(_mutex);

    return D_MUTEX_SUCCESS;
}

/*
d_cond_timedwait
  Windows: EnterCriticalSection, LeaveCriticalSection, d_mutex_unlock,
WaitForSingleObject, d_mutex_lock.
*/
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
)
{
    // a known bug: the absolute _timeout is read as a duration, as in
    // d_mutex_timedlock (see the contract)
    DWORD timeout_ms = (DWORD)(_timeout->tv_sec * 1000 +
                                _timeout->tv_nsec / 1000000);

    EnterCriticalSection(&_cond->waiters_count_lock);
    _cond->waiters_count++;
    LeaveCriticalSection(&_cond->waiters_count_lock);

    d_mutex_unlock(_mutex);
    DWORD result = WaitForSingleObject(_cond->event,
                                       timeout_ms);

    EnterCriticalSection(&_cond->waiters_count_lock);
    _cond->waiters_count--;
    LeaveCriticalSection(&_cond->waiters_count_lock);

    d_mutex_lock(_mutex);

    if (result == WAIT_OBJECT_0)
    {
        return D_MUTEX_SUCCESS;
    }
    else if (result == WAIT_TIMEOUT)
    {
        return D_MUTEX_TIMEDOUT;
    }
    else
    {
        return D_MUTEX_ERROR;
    }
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
  POSIX threads: pthread_rwlock_timedrdlock, d_rwlock_rdlock.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    #ifdef _POSIX_TIMEOUTS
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
        (void)_timeout;

        return d_rwlock_rdlock(_rwlock);
    #endif
}

/*
d_rwlock_timedwrlock
  POSIX threads: pthread_rwlock_timedwrlock, d_rwlock_wrlock.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    #ifdef _POSIX_TIMEOUTS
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
        (void)_timeout;

        return d_rwlock_wrlock(_rwlock);
    #endif
}

#elif ( D_MUTEX_HAS_WINDOWS_THREADS &&  \
        D_MUTEX_HAS_WINDOWS_SRWLOCK )

/*
d_rwlock_init
  Windows' slim read-write locks (Vista and later): InitializeSRWLock.
*/
int
d_rwlock_init(
    struct dj_rwlock_t* _rwlock
)
{
    InitializeSRWLock(&_rwlock->srwlock);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_destroy
  Windows' slim read-write locks (Vista and later): works on its own state, with
no call to the platform.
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
  Windows' slim read-write locks (Vista and later): AcquireSRWLockShared.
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
  Windows' slim read-write locks (Vista and later): TryAcquireSRWLockShared.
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
  Windows' slim read-write locks (Vista and later): AcquireSRWLockExclusive.
*/
int
d_rwlock_wrlock(
    struct dj_rwlock_t* _rwlock
)
{
    AcquireSRWLockExclusive(&_rwlock->srwlock);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_trywrlock
  Windows' slim read-write locks (Vista and later): TryAcquireSRWLockExclusive.
*/
int
d_rwlock_trywrlock(
    struct dj_rwlock_t* _rwlock
)
{
    BOOLEAN result = TryAcquireSRWLockExclusive(&_rwlock->srwlock);

    return result
        ? D_MUTEX_SUCCESS
        : D_MUTEX_BUSY;
}

/*
d_rwlock_unlock
  Windows' slim read-write locks (Vista and later): ReleaseSRWLockExclusive.
*/
int
d_rwlock_unlock(
    struct dj_rwlock_t* _rwlock
)
{
    // a known bug: the lock does not record whether it is held for reading
    // or for writing, so this always releases it exclusively, which is
    // undefined for a lock held for reading; reported
    ReleaseSRWLockExclusive(&_rwlock->srwlock);

    return D_MUTEX_SUCCESS;
}

/*
d_rwlock_timedrdlock
  Windows' slim read-write locks (Vista and later): d_rwlock_rdlock.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    (void)_timeout;  // Windows SRW locks don't support timed operations

    return d_rwlock_rdlock(_rwlock);
}

/*
d_rwlock_timedwrlock
  Windows' slim read-write locks (Vista and later): d_rwlock_wrlock.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    (void)_timeout;

    return d_rwlock_wrlock(_rwlock);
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
  The fallback: d_rwlock_rdlock.
*/
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    (void)_timeout;

    return d_rwlock_rdlock(_rwlock);
}

/*
d_rwlock_timedwrlock
  The fallback: d_rwlock_wrlock.
*/
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
)
{
    (void)_timeout;

    return d_rwlock_wrlock(_rwlock);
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

#elif D_MUTEX_HAS_WINDOWS_THREADS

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
d_once_wrapper(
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
  Windows: InitOnceExecuteOnce.
*/
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
)
{
    // a known bug: InitOnceExecuteOnce is Vista's, so before Vista
    // (_WIN32_WINNT below 0x0600) this does not build (see the contract)
    InitOnceExecuteOnce(_flag,
                        d_once_wrapper,
                        _func,
                        NULL);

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
