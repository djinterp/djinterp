/*******************************************************************************
* djinterp [sync]                                            threadsafe_common.h
*
* The thread-safety vocabulary C shares with C++, and a spinlock. datomic.h
* has the atomic flag and dmutex.h the full mutexes, but neither has a
* spinlock: this header builds one on the flag, which spins on one atomic
* test-and-set and costs nothing beyond that instruction.
*   It also names the thread-safety levels in C, as the C++ DThreadSafetyLevel
* does (lock_policy.hpp), so a C container reports its guarantee in the same
* words as a C++ one.
*   Every function here is static inline, so no symbol is emitted. Where
* <stdatomic.h> or <atomic> is available the spinlock is a loop on the
* standard's atomic_flag; elsewhere it goes through datomic.h's fallback, at
* the cost of the Interlocked* or __sync_* instruction it maps to. The header
* is C99, C11, C17 and C23, and C++98 through C++26.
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
*                                                            revised: 2026.12.21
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
#include "./datomic.h"  // dj_atomic_flag, D_MEMORY_ORDER_*
#include "./dmutex.h"   // D_MUTEX_SUCCESS, D_MUTEX_BUSY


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
// the lightest mutex there is: one atomic flag, taken with acquire and given
// back with release. It suits a critical section of a few instructions,
// where a full mutex's wait queue would cost more than the work.

// 2.1    The type
//------------------------------------------------------------------------------
// dj_spinlock
//   struct: a spinlock: one atomic flag, set while the lock is held.
struct dj_spinlock
{
    dj_atomic_flag flag;  // set while held
};

// dj_spinlock_t
//   type: the name a caller uses for struct dj_spinlock.
typedef struct dj_spinlock dj_spinlock_t;

// D_SPINLOCK_INIT
//   macro: a dj_spinlock_t's static initializer: not held.
#define D_SPINLOCK_INIT                                                       \
    {                                                                         \
        D_ATOMIC_FLAG_INIT                                                    \
    }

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
    d_atomic_flag_clear(&_lock->flag);

    return;
}

/**
 * @brief Takes a spinlock, spinning until it is free.
 *
 * @param[in,out] _lock  the lock.
 * @pre the calling thread does not hold it.
 *
 * The test-and-set acquires, so everything the critical section reads comes
 * after the lock is taken.
 */
static inline
void
d_spinlock_lock(
    dj_spinlock_t* _lock
)
{
    // spin while another thread holds it; a critical section this lock
    // suits is a few instructions long
    while (d_atomic_flag_test_and_set_explicit(&_lock->flag,
                                               D_MEMORY_ORDER_ACQUIRE))
    {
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
    // set already: another thread holds it
    if (d_atomic_flag_test_and_set_explicit(&_lock->flag,
                                            D_MEMORY_ORDER_ACQUIRE))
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
 * The clear releases, so everything the critical section wrote is seen by the
 * next thread to take the lock.
 */
static inline
void
d_spinlock_unlock(
    dj_spinlock_t* _lock
)
{
    d_atomic_flag_clear_explicit(&_lock->flag,
                                 D_MEMORY_ORDER_RELEASE);

    return;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_SYNC_THREADSAFE_COMMON_H
