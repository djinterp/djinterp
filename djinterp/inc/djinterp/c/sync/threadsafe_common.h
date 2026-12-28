/*******************************************************************************
* djinterp [sync]                                            threadsafe_common.h
*
* The thread-safety vocabulary C shares with C++, and a spinlock. datomic.h
* has the atomics and dmutex.h the full mutexes, but neither has a spinlock:
* this header builds one on a 32-bit atomic word, which spins on one atomic
* exchange and costs nothing beyond that instruction. The word is four bytes
* at every level, C99 to C23 and C++98 to C++26, so a spinlock in a struct
* that C and C++ share, or that units of different levels share, has one
* layout in all of them.
*   It also names the thread-safety levels in C, as the C++ DThreadSafetyLevel
* does (lock_policy.hpp), so a C container reports its guarantee in the same
* words as a C++ one.
*   Every function here is static inline, so no symbol is emitted. Where
* <stdatomic.h> or <atomic> is available the word is the standard's atomic
* uint32_t; elsewhere it goes through datomic.h's fallback, at the cost of the
* Interlocked* or __sync_* instruction it maps to. An atomic_flag would not
* do: it is one byte where the standard's atomics hold it and four on the
* fallbacks. The header is C99, C11, C17 and C23, and C++98 through C++26.
*
* HOW TO USE
* ----------
*   Include it for the spinlock: set a dj_spinlock_t up with d_spinlock_init,
* then d_spinlock_lock, d_spinlock_trylock and d_spinlock_unlock. Hold it only
* for a few instructions; a longer wait wants a dmutex.h mutex.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/sync/threadsafe_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.28
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THREAD-SAFETY LEVELS
    --------------------
2.  THE SPINLOCK
    ------------
    1.  The type
    2.  Operations
*/

#ifndef DJINTERP_C_SYNC_THREADSAFE_COMMON_H
#define DJINTERP_C_SYNC_THREADSAFE_COMMON_H 1

// djinterp
#include "../djinterp.h"  // framework root
#include "./datomic.h"    // dj_atomic_uint32, D_MEMORY_ORDER_*
#include "./dmutex.h"     // D_MUTEX_SUCCESS, D_MUTEX_BUSY


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THREAD-SAFETY LEVELS
//==============================================================================

// dj_thread_safety_levels
//   enum: how much synchronization a container gives, as lock_policy.hpp's
// DThreadSafetyLevel classifies it for C++.
enum dj_thread_safety_levels
{
    D_THREAD_SAFETY_NONE         = 0,
    D_THREAD_SAFETY_ATOMIC_ONLY  = 1,
    D_THREAD_SAFETY_EXCLUSIVE    = 2,
    D_THREAD_SAFETY_SHARED       = 3,
    D_THREAD_SAFETY_TIMED        = 4,
    D_THREAD_SAFETY_SHARED_TIMED = 5
};


//==============================================================================
// 2.  THE SPINLOCK
//==============================================================================
// the lightest mutex there is: one atomic word, taken with acquire and given
// back with release. It suits a critical section of a few instructions,
// where a full mutex's wait queue would cost more than the work.

// 2.1    The type
//------------------------------------------------------------------------------
// dj_spinlock
//   struct: a spinlock: one 32-bit atomic word, 1 while the lock is held and
// 0 while it is free; four bytes at every level.
struct dj_spinlock
{
    dj_atomic_uint32 word;  // 1 while held
};

// dj_spinlock_t
//   type: the name a caller uses for struct dj_spinlock.
typedef struct dj_spinlock dj_spinlock_t;

// D_SPINLOCK_INIT
//   macro: a dj_spinlock_t's static initializer: not held. C++'s
// std::atomic member is list-initialized, as it cannot be copied.
#if ( D_ATOMIC_USE_STDATOMIC && defined(__cplusplus) )
    #define D_SPINLOCK_INIT                                                   \
        {                                                                     \
            { 0u }                                                            \
        }
#else
    #define D_SPINLOCK_INIT                                                   \
        {                                                                     \
            D_ATOMIC_VAR_INIT(0u)                                             \
        }
#endif  // D_ATOMIC_USE_STDATOMIC && defined(__cplusplus)

// 2.2    Operations
//------------------------------------------------------------------------------
/**
 * @brief Prepares a spinlock at run time, as D_SPINLOCK_INIT does for one
 *        that is static.
 *
 * @param[out] _lock  the lock.
 * @post the lock is not held.
 */
static inline
void
d_spinlock_init(
    dj_spinlock_t* _lock
)
{
    d_atomic_store_uint32(&_lock->word,
                          0u);

    return;
}

/**
 * @brief Takes a spinlock, spinning until it is free.
 *
 * @param[in,out] _lock  the lock.
 * @pre the calling thread does not hold it.
 *
 * The exchange acquires, so everything the critical section reads comes after
 * the lock is taken. While another thread holds it, the wait reads the word
 * without writing, so the waiters do not take its cache line from the holder.
 */
static inline
void
d_spinlock_lock(
    dj_spinlock_t* _lock
)
{
    // spin while another thread holds it; a critical section this lock
    // suits is a few instructions long
    while (d_atomic_exchange_uint32_explicit(&_lock->word,
                                             1u,
                                             D_MEMORY_ORDER_ACQUIRE) != 0u)
    {
        // held: read until it looks free, then try again
        while (d_atomic_load_uint32_explicit(&_lock->word,
                                             D_MEMORY_ORDER_RELAXED) != 0u)
        {
        }
    }

    return;
}

/**
 * @brief Takes a spinlock if it is free, without spinning.
 *
 * @param[in,out] _lock  the lock.
 * @return `D_MUTEX_SUCCESS` when taken, or `D_MUTEX_BUSY` when another thread
 *         holds it.
 */
static inline
int
d_spinlock_trylock(
    dj_spinlock_t* _lock
)
{
    // held already: another thread holds it
    if (d_atomic_exchange_uint32_explicit(&_lock->word,
                                          1u,
                                          D_MEMORY_ORDER_ACQUIRE) != 0u)
    {
        return D_MUTEX_BUSY;
    }

    return D_MUTEX_SUCCESS;
}

/**
 * @brief Gives back a spinlock the calling thread holds.
 *
 * @param[in,out] _lock  the lock.
 * @pre the calling thread holds it.
 *
 * The store releases, so everything the critical section wrote is seen by the
 * next thread to take the lock.
 */
static inline
void
d_spinlock_unlock(
    dj_spinlock_t* _lock
)
{
    d_atomic_store_uint32_explicit(&_lock->word,
                                   0u,
                                   D_MEMORY_ORDER_RELEASE);

    return;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_SYNC_THREADSAFE_COMMON_H
