/*******************************************************************************
* djinterp [sync]                                                       dmutex.h
*
* Mutexes, threads and the rest of C11's <threads.h>, the same on every
* platform: plain and recursive mutexes, threads, condition variables, values
* each thread holds its own copy of, once-only initialization, and read-write
* locks, which C11 lacks.
*   Three backends stand behind the one face, chosen once, here: C11's
* <threads.h> where the C library has it, POSIX threads, and the Windows API.
* The types alias the backend's own; every operation returns a
* dj_mutex_result_t, 0 on success and negative on failure, whichever backend
* answered.
*   On Windows a mutex is a small monitor from Vista on (a slim lock that
* guards the owner's id, and a condition variable its lockers wait on), so a
* condition variable can give it up and sleep in one step; before Vista it is
* a Win32 mutex, and a condition variable is a queue of waiters, each woken
* by an event of its own. A key's destructor runs through fiber-local
* storage from Vista on. Every timed wait takes an absolute time and works
* out what is left of it each time it wakes.
*   Where the C library hides POSIX in a strict ISO mode, every file that
* includes this header builds with -D_XOPEN_SOURCE=700 (the C guide's rule):
* glibc declares pthread_rwlock_t only then.
*   The header is C99, C11, C17 and C23, and C++98 through C++26.
*
* HOW TO USE
* ----------
*   Include it, and build its translation units with -D_XOPEN_SOURCE=700 where
* the C library hides POSIX. Prepare each object with its _init function, use
* it, and give it back with its _destroy; a thread starts with d_thread_create
* and ends with d_thread_join or d_thread_detach.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_MUTEX_HAS_C11_THREADS, D_MUTEX_HAS_PTHREAD and D_MUTEX_HAS_WINDOWS_THREADS
* pick the backend; each is detected unless defined first.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/sync/dmutex.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BACKEND
    -------
    1.  Selection
    2.  Includes
2.  TYPES
    -----
    1.  Mutexes
    2.  Threads
    3.  Condition variables
    4.  Thread-local storage
    5.  Once-only initialization
    6.  Read-write locks
    7.  Results
3.  MUTEXES
    -------
    1.  Plain
    2.  Recursive
4.  THREADS
    -------
    1.  Lifetime
    2.  Identity and scheduling
    3.  Thread-local storage
5.  CONDITION VARIABLES
    -------------------
6.  READ-WRITE LOCKS
    ----------------
7.  ONCE-ONLY INITIALIZATION
    ------------------------
8.  PROCESSORS
    ----------
*/

#ifndef DJINTERP_C_SYNC_DMUTEX_H
#define DJINTERP_C_SYNC_DMUTEX_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root
#include "../dtime.h"     // struct timespec


//==============================================================================
// 1.  BACKEND
//==============================================================================

// 1.1    Selection
//------------------------------------------------------------------------------
// D_MUTEX_HAS_C11_THREADS
//   feature: 1 when C11's <threads.h> is used: at C11 or later, where
// __STDC_NO_THREADS__ is not defined and, where __has_include can say, the
// header is there. Windows takes its own threads instead (below), under MSVC
// and MinGW-w64 alike, at every C level: MinGW-w64's GCC neither defines
// __STDC_NO_THREADS__ nor has <threads.h>.
#ifndef D_MUTEX_HAS_C11_THREADS
    #if ( defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)  &&    \
          !defined(__STDC_NO_THREADS__)                               &&    \
          !defined(_WIN32) && !defined(_WIN64) )
        #if defined(__has_include)
            #if __has_include(<threads.h>)
                #define D_MUTEX_HAS_C11_THREADS 1
            #else
                #define D_MUTEX_HAS_C11_THREADS 0
            #endif
        #else
            #define D_MUTEX_HAS_C11_THREADS 1
        #endif
    #else
        #define D_MUTEX_HAS_C11_THREADS 0
    #endif
#endif  // D_MUTEX_HAS_C11_THREADS

// D_MUTEX_HAS_PTHREAD
//   feature: 1 when POSIX threads are available.
#ifndef D_MUTEX_HAS_PTHREAD
    #if ( defined(__unix__)     ||                                          \
          defined(__unix)       ||                                          \
          defined(__linux__)    ||                                          \
          defined(__APPLE__)    ||                                          \
          defined(__MACH__)     ||                                          \
          defined(__FreeBSD__)  ||                                          \
          defined(__OpenBSD__)  ||                                          \
          defined(__NetBSD__) )
        #define D_MUTEX_HAS_PTHREAD 1
    #else
        #define D_MUTEX_HAS_PTHREAD 0
    #endif
#endif  // D_MUTEX_HAS_PTHREAD

// D_MUTEX_HAS_WINDOWS_THREADS
//   feature: 1 when the Windows threading API is available.
#ifndef D_MUTEX_HAS_WINDOWS_THREADS
    #if defined(_WIN32) || defined(_WIN64) || defined(__CYGWIN__)
        #define D_MUTEX_HAS_WINDOWS_THREADS 1
    #else
        #define D_MUTEX_HAS_WINDOWS_THREADS 0
    #endif
#endif  // D_MUTEX_HAS_WINDOWS_THREADS

// 1.2    Includes
//------------------------------------------------------------------------------
// the backend's own headers
#if D_MUTEX_HAS_C11_THREADS
    // std
    #include <threads.h>  // mtx_t, thrd_t, cnd_t, tss_t, once_flag
#endif  // D_MUTEX_HAS_C11_THREADS
#if D_MUTEX_HAS_PTHREAD
    // posix
    #include <pthread.h>   // pthread_*
    #include <errno.h>     // the error codes: EBUSY, ETIMEDOUT
    #include <unistd.h>    // sysconf, _POSIX_TIMEOUTS
    #include <sys/time.h>  // gettimeofday
#endif  // D_MUTEX_HAS_PTHREAD
#if D_MUTEX_HAS_WINDOWS_THREADS
    // WIN32_LEAN_AND_MEAN
    //   macro: keeps <windows.h> to its core, unless the user chose first.
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN
    // windows
    #include <windows.h>  // the synchronization API
    #include <process.h>  // _beginthreadex
#endif  // D_MUTEX_HAS_WINDOWS_THREADS

// D_MUTEX_HAS_WINDOWS_SRWLOCK
//   feature: 1 when Windows' slim read-write locks serve as the read-write
// lock: their try forms came with Windows 7, so Vista itself builds the lock
// from a mutex and two condition variables.
#if D_MUTEX_HAS_WINDOWS_THREADS && defined(_WIN32_WINNT) &&                  \
    (_WIN32_WINNT >= 0x0601)
    #define D_MUTEX_HAS_WINDOWS_SRWLOCK 1
#else
    #define D_MUTEX_HAS_WINDOWS_SRWLOCK 0
#endif

// D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE
//   feature: 1 when Windows' condition variables and slim locks are there
// (Vista and later): the mutex is then a monitor built on them.
#if D_MUTEX_HAS_WINDOWS_THREADS && defined(_WIN32_WINNT) &&                  \
    (_WIN32_WINNT >= 0x0600)
    #define D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE 1
#else
    #define D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE 0
#endif

// D_MUTEX_HAS_WINDOWS_FLS
//   feature: 1 when Windows' fiber-local storage is there (Vista and later),
// whose callback runs a key's destructor when a thread ends.
#if D_MUTEX_HAS_WINDOWS_THREADS && defined(_WIN32_WINNT) &&                  \
    (_WIN32_WINNT >= 0x0600)
    #define D_MUTEX_HAS_WINDOWS_FLS 1
#else
    #define D_MUTEX_HAS_WINDOWS_FLS 0
#endif

// D_MUTEX_HAS_WINDOWS_INIT_ONCE
//   feature: 1 when Windows' one-time initialization is there (Vista and
// later); before it, d_call_once runs on an interlocked flag.
#if D_MUTEX_HAS_WINDOWS_THREADS && defined(_WIN32_WINNT) &&                  \
    (_WIN32_WINNT >= 0x0600)
    #define D_MUTEX_HAS_WINDOWS_INIT_ONCE 1
#else
    #define D_MUTEX_HAS_WINDOWS_INIT_ONCE 0
#endif

// forward declarations
//   the Windows backend's records that dmutex.c alone knows the fields of:
// a condition variable's waiter before Vista, and a key from Vista on
struct dj_cond_waiter;
struct dj_tss_key;

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Mutexes
//------------------------------------------------------------------------------
// dj_mutex_t
//   type: a mutex, which one thread holds at a time.
#if D_MUTEX_HAS_C11_THREADS
    typedef mtx_t dj_mutex_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_mutex_t dj_mutex_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE
    typedef struct dj_mutex_t
    {
        SRWLOCK            guard;     // guards `owner`
        CONDITION_VARIABLE released;  // lockers wait here for the owner
        DWORD              owner;     // the holding thread's id; 0 for none
    } dj_mutex_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef struct dj_mutex_t
    {
        HANDLE handle;  // a Win32 mutex
        DWORD  owner;   // the holding thread's id, which only that thread
                        // tests; 0 for none
    } dj_mutex_t;
#else
    #error "No mutex implementation available for this platform"
#endif

// dj_recursive_mutex_t
//   type: a recursive mutex, which the thread holding it may lock again.
#if D_MUTEX_HAS_C11_THREADS
    typedef mtx_t dj_recursive_mutex_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_mutex_t dj_recursive_mutex_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef CRITICAL_SECTION dj_recursive_mutex_t;
#else
    typedef dj_mutex_t dj_recursive_mutex_t;
#endif

// 2.2    Threads
//------------------------------------------------------------------------------
// dj_thread_t
//   type: a thread, as the backend identifies it.
#if D_MUTEX_HAS_C11_THREADS
    typedef thrd_t dj_thread_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_t dj_thread_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef struct dj_thread_t
    {
        HANDLE handle;
        DWORD  id;
    } dj_thread_t;
#else
    typedef unsigned long dj_thread_t;
#endif

// dj_thread_func_t
//   type: the function a thread runs: it returns int on the C11 backend and
// void* on the others, as dj_thread_result_t does.
#if D_MUTEX_HAS_C11_THREADS
    typedef int (*dj_thread_func_t)(void*);
#else
    typedef void* (*dj_thread_func_t)(void*);
#endif

// 2.3    Condition variables
//------------------------------------------------------------------------------
// dj_cond_t
//   type: a condition variable. Before Vista, Windows has none, and a queue of
// waiters stands in for one, each waiter woken by an event of its own.
#if D_MUTEX_HAS_C11_THREADS
    typedef cnd_t dj_cond_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_cond_t dj_cond_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_CONDITION_VARIABLE
    typedef CONDITION_VARIABLE dj_cond_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef struct dj_cond_t
    {
        CRITICAL_SECTION       lock;  // guards the queue
        struct dj_cond_waiter* head;  // the first waiter, woken first
        struct dj_cond_waiter* tail;  // the last waiter
    } dj_cond_t;
#else
    typedef struct dj_cond_t
    {
        int dummy;
    } dj_cond_t;
#endif

// 2.4    Thread-local storage
//------------------------------------------------------------------------------
// dj_tss_t
//   type: a key for a value each thread holds its own copy of.
#if D_MUTEX_HAS_C11_THREADS
    typedef tss_t dj_tss_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_key_t dj_tss_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_FLS
    typedef struct dj_tss_key* dj_tss_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef DWORD dj_tss_t;
#else
    typedef int dj_tss_t;
#endif

// dj_tss_dtor_t
//   type: the function that destroys a thread's value when the thread ends.
typedef void (*dj_tss_dtor_t)(void*);

// 2.5    Once-only initialization
//------------------------------------------------------------------------------
// dj_once_flag_t
//   type: the flag d_call_once runs a function once for.
#if D_MUTEX_HAS_C11_THREADS
    typedef once_flag dj_once_flag_t;
#elif D_MUTEX_HAS_PTHREAD
    typedef pthread_once_t dj_once_flag_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_INIT_ONCE
    typedef INIT_ONCE dj_once_flag_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS
    typedef struct dj_once_flag_t
    {
        volatile LONG state;  // 0 not run, 1 running, 2 run
    } dj_once_flag_t;
#else
    typedef struct dj_once_flag_t
    {
        volatile int done;
    } dj_once_flag_t;
#endif  // D_MUTEX_HAS_C11_THREADS

// dj_once_func_t
//   type: the function d_call_once runs.
typedef void (*dj_once_func_t)(void);

// D_ONCE_FLAG_INIT
//   macro: a dj_once_flag_t's initializer: not yet run.
#if D_MUTEX_HAS_C11_THREADS
    #define D_ONCE_FLAG_INIT ONCE_FLAG_INIT
#elif D_MUTEX_HAS_PTHREAD
    #define D_ONCE_FLAG_INIT PTHREAD_ONCE_INIT
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_INIT_ONCE
    #define D_ONCE_FLAG_INIT INIT_ONCE_STATIC_INIT
#else
    #define D_ONCE_FLAG_INIT {0}
#endif  // D_MUTEX_HAS_C11_THREADS

// 2.6    Read-write locks
//------------------------------------------------------------------------------
// dj_rwlock_t
//   type: a read-write lock, which many readers or one writer hold. The
// operations take `struct dj_rwlock_t*`, so the tag is part of the face. A
// backend without one builds it from a mutex and two condition variables.
#if D_MUTEX_HAS_PTHREAD
    typedef struct dj_rwlock_t
    {
        pthread_rwlock_t rwlock;
    } dj_rwlock_t;
#elif D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_SRWLOCK
    typedef struct dj_rwlock_t
    {
        SRWLOCK srwlock;    // the lock
        bool    exclusive;  // set by its writer while it holds it
    } dj_rwlock_t;
#else
    typedef struct dj_rwlock_t
    {
        dj_mutex_t mutex;
        dj_cond_t  readers_cond;
        dj_cond_t  writers_cond;
        int        readers;
        int        writers;
        int        waiting_writers;
    } dj_rwlock_t;
#endif  // D_MUTEX_HAS_PTHREAD

// D_RWLOCK_INIT
//   macro: a dj_rwlock_t's static initializer, on the Windows backend alone:
// the others must call d_rwlock_init, so it is left undefined there, and a
// portable caller calls d_rwlock_init.
#if D_MUTEX_HAS_WINDOWS_THREADS && D_MUTEX_HAS_WINDOWS_SRWLOCK &&            \
    !D_MUTEX_HAS_PTHREAD
    #define D_RWLOCK_INIT { SRWLOCK_INIT, false }
#endif  // D_RWLOCK_INIT

// 2.7    Results
//------------------------------------------------------------------------------
// dj_mutex_result_t
//   type: what every operation of the mutexes, the condition variables, the
// read-write locks and the threads returns: 0 on success, and a negative
// value for each failure, so `< 0` tests for any of them.
typedef enum
{
    D_MUTEX_SUCCESS  = 0,
    D_MUTEX_ERROR    = -1,
    D_MUTEX_BUSY     = -2,
    D_MUTEX_TIMEDOUT = -3,
    D_MUTEX_NOMEM    = -4
} dj_mutex_result_t;

// dj_thread_result_t
//   type: what a thread's function returns, and what d_thread_join writes
// back: int on the C11 backend, void* on the others, one of the few places
// the backend shows in a signature.
#if D_MUTEX_HAS_C11_THREADS
    typedef int dj_thread_result_t;
#else
    typedef void* dj_thread_result_t;
#endif  // D_MUTEX_HAS_C11_THREADS

// D_THREAD_SUCCESS
//   constant: the dj_thread_result_t of a thread that succeeded, so a caller
// never needs to know the backend.
#if D_MUTEX_HAS_C11_THREADS
    #define D_THREAD_SUCCESS 0
#else
    #define D_THREAD_SUCCESS ((void*)0)
#endif  // D_MUTEX_HAS_C11_THREADS

// D_THREAD_ERROR
//   constant: the dj_thread_result_t of a thread that failed.
#if D_MUTEX_HAS_C11_THREADS
    #define D_THREAD_ERROR   -1
#else
    #define D_THREAD_ERROR   ((void*)-1)
#endif  // D_MUTEX_HAS_C11_THREADS


//==============================================================================
// 3.  MUTEXES
//==============================================================================

// 3.1    Plain
//------------------------------------------------------------------------------
/**
 * @brief Prepares a mutex.
 *
 * @param[out] _mutex  the mutex.
 * @post on success, the mutex is unlocked and may be used until
 *       d_mutex_destroy.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_mutex_init(
    dj_mutex_t* _mutex
);

/**
 * @brief Releases what a mutex holds.
 *
 * @param[in,out] _mutex  the mutex.
 * @pre no thread holds or waits for it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_mutex_destroy(
    dj_mutex_t* _mutex
);

/**
 * @brief Locks a mutex, waiting for it as long as it takes.
 *
 * @param[in,out] _mutex  the mutex.
 * @pre the calling thread does not hold it: the mutex is not recursive.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_mutex_lock(
    dj_mutex_t* _mutex
);

/**
 * @brief Locks a mutex if no thread holds it, without waiting.
 *
 * @param[in,out] _mutex  the mutex.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_BUSY` when another thread holds it; or
 *         `D_MUTEX_ERROR`.
 */
int
d_mutex_trylock(
    dj_mutex_t* _mutex
);

/**
 * @brief Unlocks a mutex the calling thread holds.
 *
 * @param[in,out] _mutex  the mutex.
 * @pre the calling thread holds it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_mutex_unlock(
    dj_mutex_t* _mutex
);

/**
 * @brief Locks a mutex, waiting for it until a time.
 *
 * @param[in,out] _mutex    the mutex.
 * @param[in]     _timeout  the time to give up at: an absolute time by the
 *                          realtime clock (TIME_UTC, CLOCK_REALTIME).
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT` when the time passes first; or
 *         `D_MUTEX_ERROR`.
 */
int
d_mutex_timedlock(
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
);

// 3.2    Recursive
//------------------------------------------------------------------------------
/**
 * @brief Prepares a recursive mutex, which the thread holding it may lock
 *        again.
 *
 * @param[out] _mutex  the mutex.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_recursive_mutex_init(
    dj_recursive_mutex_t* _mutex
);

/**
 * @brief Releases what a recursive mutex holds.
 *
 * @param[in,out] _mutex  the mutex.
 * @pre no thread holds or waits for it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_recursive_mutex_destroy(
    dj_recursive_mutex_t* _mutex
);

/**
 * @brief Locks a recursive mutex, waiting for it as long as it takes, or once
 *        more when the calling thread holds it.
 *
 * @param[in,out] _mutex  the mutex.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_recursive_mutex_lock(
    dj_recursive_mutex_t* _mutex
);

/**
 * @brief Locks a recursive mutex if no other thread holds it, without waiting.
 *
 * @param[in,out] _mutex  the mutex.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_BUSY` when another thread holds it; or
 *         `D_MUTEX_ERROR`.
 */
int
d_recursive_mutex_trylock(
    dj_recursive_mutex_t* _mutex
);

/**
 * @brief Undoes one lock of a recursive mutex; the last one frees it.
 *
 * @param[in,out] _mutex  the mutex.
 * @pre the calling thread holds it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_recursive_mutex_unlock(
    dj_recursive_mutex_t* _mutex
);


//==============================================================================
// 4.  THREADS
//==============================================================================

// 4.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Starts a thread running a function.
 *
 * @warning Allocates, on the POSIX and Windows backends: a small record that
 *          carries `_func` and `_arg` to the new thread, which frees it.
 *
 * @param[out] _thread  receives the new thread.
 * @param[in]  _func    the function the thread runs.
 * @param[in]  _arg     what `_func` is given.
 * @post on success, the thread must be joined or detached, once.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_NOMEM` when the start-up record cannot be
 *         allocated; or `D_MUTEX_ERROR`.
 */
int
d_thread_create(
    dj_thread_t*     _thread,
    dj_thread_func_t _func,
    void*            _arg
);

/**
 * @brief Waits for a thread to finish, and takes its result.
 *
 * @param[in]  _thread  the thread; not detached, not joined before.
 * @param[out] _result  receives what the thread returned; may be `NULL`.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_thread_join(
    dj_thread_t         _thread,
    dj_thread_result_t* _result
);

/**
 * @brief Lets a thread finish without being joined.
 *
 * @param[in] _thread  the thread; not joined, not detached before.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_thread_detach(
    dj_thread_t _thread
);

/**
 * @brief Ends the calling thread, with a result for whoever joins it.
 *
 * @param[in] _result  the result.
 */
void
d_thread_exit(
    dj_thread_result_t _result
);

// 4.2    Identity and scheduling
//------------------------------------------------------------------------------
/**
 * @brief Offers the rest of the calling thread's time slice to another thread.
 */
void
d_thread_yield(void);

/**
 * @brief Suspends the calling thread for a duration.
 *
 * @param[in]  _duration   how long.
 * @param[out] _remaining  receives what was left when a signal woke it early;
 *                         may be `NULL`.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_thread_sleep(
    const struct timespec* _duration,
    struct timespec*       _remaining
);

/**
 * @brief Gives the calling thread's identifier.
 *
 * @return the identifier.
 */
dj_thread_t
d_thread_current(void);

/**
 * @brief Says whether two identifiers name one thread.
 *
 * @param[in] _t1  the first.
 * @param[in] _t2  the second.
 * @return non-zero when they name one thread; 0 otherwise.
 */
int
d_thread_equal(
    dj_thread_t _t1,
    dj_thread_t _t2
);

// 4.3    Thread-local storage
//------------------------------------------------------------------------------
/**
 * @brief Creates a key for a value each thread holds its own copy of.
 *
 * @warning On Windows before Vista (no fiber-local storage) the backend
 *          ignores `_dtor`: no destructor runs when a thread ends, so what a
 *          thread's value owns leaks there. From Vista on it allocates a
 *          small record for the key, and one for each thread's value.
 *
 * @param[out] _key   receives the key.
 * @param[in]  _dtor  called with a thread's non-`NULL` value when that thread
 *                    ends; may be `NULL`.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_tss_create(
    dj_tss_t*     _key,
    dj_tss_dtor_t _dtor
);

/**
 * @brief Deletes a key; no destructor runs for the values it held.
 *
 * @param[in] _key  the key.
 * @pre no thread that holds a value for it ends meanwhile: on Windows the
 *      key's record goes with it, and such a thread's end would read it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_tss_delete(
    dj_tss_t _key
);

/**
 * @brief Gives the calling thread's value for a key.
 *
 * @param[in] _key  the key.
 * @return the value, or `NULL` when the thread set none.
 */
void*
d_tss_get(
    dj_tss_t _key
);

/**
 * @brief Sets the calling thread's value for a key.
 *
 * @param[in] _key    the key.
 * @param[in] _value  the value.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_tss_set(
    dj_tss_t _key,
    void*    _value
);


//==============================================================================
// 5.  CONDITION VARIABLES
//==============================================================================

/**
 * @brief Prepares a condition variable.
 *
 * @param[out] _cond  the condition variable.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_cond_init(
    dj_cond_t* _cond
);

/**
 * @brief Releases what a condition variable holds.
 *
 * @param[in,out] _cond  the condition variable.
 * @pre no thread waits on it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_cond_destroy(
    dj_cond_t* _cond
);

/**
 * @brief Wakes one thread waiting on a condition variable, if any waits.
 *
 * @param[in,out] _cond  the condition variable.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_cond_signal(
    dj_cond_t* _cond
);

/**
 * @brief Wakes every thread waiting on a condition variable.
 *
 * @param[in,out] _cond  the condition variable.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_cond_broadcast(
    dj_cond_t* _cond
);

/**
 * @brief Unlocks a mutex and waits on a condition variable, then locks the
 *        mutex again.
 *
 * @note A wait may end without a signal: test the condition again, in a loop.
 *
 * @param[in,out] _cond   the condition variable.
 * @param[in,out] _mutex  the mutex the waiter holds.
 * @pre the calling thread holds `_mutex`.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_cond_wait(
    dj_cond_t*  _cond,
    dj_mutex_t* _mutex
);

/**
 * @brief Waits on a condition variable as d_cond_wait does, until a time.
 *
 * @param[in,out] _cond     the condition variable.
 * @param[in,out] _mutex    the mutex the waiter holds.
 * @param[in]     _timeout  the time to give up at: an absolute time by the
 *                          realtime clock (TIME_UTC, CLOCK_REALTIME).
 * @pre the calling thread holds `_mutex`.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT` when the time passes first; or
 *         `D_MUTEX_ERROR`.
 */
int
d_cond_timedwait(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _timeout
);


//==============================================================================
// 6.  READ-WRITE LOCKS
//==============================================================================

/**
 * @brief Prepares a read-write lock.
 *
 * @param[out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_rwlock_init(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Releases what a read-write lock holds.
 *
 * @param[in,out] _rwlock  the lock.
 * @pre no thread holds or waits for it.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_rwlock_destroy(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Takes a read-write lock for reading, waiting while a writer holds it.
 *
 * @param[in,out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_rwlock_rdlock(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Takes a read-write lock for reading if no writer holds it, without
 *        waiting.
 *
 * @param[in,out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_BUSY` when a writer holds it; or
 *         `D_MUTEX_ERROR`.
 */
int
d_rwlock_tryrdlock(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Takes a read-write lock for writing, waiting while anyone holds it.
 *
 * @param[in,out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_rwlock_wrlock(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Takes a read-write lock for writing if no one holds it, without
 *        waiting.
 *
 * @param[in,out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_BUSY` when anyone holds it; or
 *         `D_MUTEX_ERROR`.
 */
int
d_rwlock_trywrlock(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Gives back a read-write lock the calling thread holds, for reading or
 *        for writing.
 *
 * @param[in,out] _rwlock  the lock.
 * @return `D_MUTEX_SUCCESS`, or `D_MUTEX_ERROR`.
 */
int
d_rwlock_unlock(
    struct dj_rwlock_t* _rwlock
);

/**
 * @brief Takes a read-write lock for reading, waiting until a time.
 *
 * @note Only the POSIX backend with timeouts (_POSIX_TIMEOUTS) waits in the
 *       system. The others try the lock every millisecond, so a thread that
 *       waits by d_rwlock_rdlock may be given it first.
 *
 * @param[in,out] _rwlock   the lock.
 * @param[in]     _timeout  the time to give up at: an absolute time by the
 *                          realtime clock (TIME_UTC, CLOCK_REALTIME).
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT` when the time passes first; or
 *         `D_MUTEX_ERROR`.
 */
int
d_rwlock_timedrdlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
);

/**
 * @brief Takes a read-write lock for writing, waiting until a time.
 *
 * @note Only the POSIX backend with timeouts (_POSIX_TIMEOUTS) waits in the
 *       system. The others try the lock every millisecond, so a thread that
 *       waits by d_rwlock_wrlock may be given it first.
 *
 * @param[in,out] _rwlock   the lock.
 * @param[in]     _timeout  the time to give up at: an absolute time by the
 *                          realtime clock (TIME_UTC, CLOCK_REALTIME).
 * @return `D_MUTEX_SUCCESS`; `D_MUTEX_TIMEDOUT` when the time passes first; or
 *         `D_MUTEX_ERROR`.
 */
int
d_rwlock_timedwrlock(
    struct dj_rwlock_t*    _rwlock,
    const struct timespec* _timeout
);


//==============================================================================
// 7.  ONCE-ONLY INITIALIZATION
//==============================================================================

/**
 * @brief Runs a function exactly once for a flag, however many threads call.
 *
 * @note Where the build finds no thread API (neither C11, POSIX nor Windows),
 *       the flag is a plain one, which only one thread may use.
 *
 * @param[in,out] _flag  the flag, initialized with D_ONCE_FLAG_INIT.
 * @param[in]     _func  the function.
 * @post `_func` has returned, in this call or an earlier one.
 */
void
d_call_once(
    dj_once_flag_t* _flag,
    dj_once_func_t  _func
);


//==============================================================================
// 8.  PROCESSORS
//==============================================================================

/**
 * @brief Gives the number of processors the system reports.
 *
 * @return the number, at least 1.
 */
int
d_thread_hardware_concurrency(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_SYNC_DMUTEX_H
