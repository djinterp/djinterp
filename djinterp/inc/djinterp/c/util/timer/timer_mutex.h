/*******************************************************************************
* djinterp [utility]                                               timer_mutex.h
*
* The guarded timers: timer.h's two timers, each behind a mutex. Every
* function takes the lock, calls timer.h's function of the same name on the
* guarded timer, and lets the lock go, so the two kinds cannot drift.
*   This is the exact shared timer: it keeps timer.h's whole range and its
* closed intervals apart from its open one, which timer_atomic.h's folded word
* cannot. It costs a lock per call, and needs no atomic of the timer's width.
*   Set up, then share; stop sharing, then destroy. init creates the mutex and
* can fail; destroy releases it. Neither is thread-safe.
*
*   Merging two shared timers. A merge reads its source's time under the
* source's lock and adds it to its destination under the destination's, one lock
* at a time, so two threads merging two timers into each other cannot deadlock.
*
* HOW TO USE
* ----------
*     struct dj_timer_mutex_ns64 busy;
*
*     if (d_timer_mutex_ns64_init(&busy))
*     {
*         d_timer_mutex_ns64_start(&busy);     // from any thread
*         d_timer_mutex_ns64_stop(&busy);
*         d_timer_mutex_ns64_destroy(&busy);
*     }
*
*   d_timer_mutex_<t>_snapshot copies it into a plain timer under one lock;
* d_timer_mutex_<t>_ref makes it any timer.
*
* OPTIONS
* -------
*   A timer's width and unit, chosen by the struct; a limited timer's limit,
* given to its init. The clock is each call's, as in timer.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/timer/timer_mutex.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The guarded timers
    2.  The limited guarded timers
    3.  The kind's table (timer_mutex.c)
2.  THE TYPED FUNCTIONS (timer_mutex.c)
    -----------------------------------
    1.  Plain
    2.  Limited
*/

#ifndef DJINTERP_C_UTIL_TIMER_MUTEX_H
#define DJINTERP_C_UTIL_TIMER_MUTEX_H 1

// djinterp
#include "../../djinterp.h"     // framework root
#include "../../sync/dmutex.h"  // dj_mutex_t
#include "./timer.h"            // the timers, D_TIMER_TYPES
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The guarded timers
//------------------------------------------------------------------------------
//   timer.h's timer, the mutex that guards it, and whether that mutex was
// created. Touch `timer` only through the functions below once the timer is
// shared.

// dj_timer_mutex_us32
//   struct: a timer of microseconds in 32 bits, guarded by a mutex.
struct dj_timer_mutex_us32
{
    struct dj_timer_us32 timer;  // the guarded timer
    dj_mutex_t           lock;   // held for every operation
    bool                 ready;  // whether `lock` was created
};

// dj_timer_mutex_ns64
//   struct: a timer of nanoseconds in 64 bits, guarded by a mutex.
struct dj_timer_mutex_ns64
{
    struct dj_timer_ns64 timer;
    dj_mutex_t           lock;
    bool                 ready;
};

// 1.2    The limited guarded timers
//------------------------------------------------------------------------------
//   as timer.h's: every other function works on `base`, and `limit_gap` is how
// far the limit sits below the width's maximum. It is set by init and never
// changes, so it needs no lock.

// dj_timer_mutex_us32_limited
//   struct: a limited timer of microseconds in 32 bits, guarded by a mutex.
struct dj_timer_mutex_us32_limited
{
    struct dj_timer_mutex_us32 base;
    uint32_t                   limit_gap;
};

// dj_timer_mutex_ns64_limited
//   struct: a limited timer of nanoseconds in 64 bits, guarded by a mutex.
struct dj_timer_mutex_ns64_limited
{
    struct dj_timer_mutex_ns64 base;
    uint64_t                   limit_gap;
};

// 1.3    The kind's table (timer_mutex.c)
//------------------------------------------------------------------------------
// dj_timer_mutex_ops
//   constant: the guarded timers' operations; a limited timer's reference uses
// them on its base.
extern const struct dj_timer_ops dj_timer_mutex_ops;


//==============================================================================
// 2.  THE TYPED FUNCTIONS (timer_mutex.c)
//==============================================================================
//   declared from D_TIMER_TYPES, for each timer <t>: us32 and ns64. timer.h's
// contracts, function for function: NULL is accepted everywhere, an operation
// on NULL does nothing and fails, and a query answers 0. A timer whose init
// failed, or that was destroyed, is not ready, and is treated as NULL. init
// and destroy are not thread-safe; every other function is.

// 2.1    Plain
//------------------------------------------------------------------------------
//   d_timer_mutex_<t>_init(timer)                stopped at zero, and create
//                                                the lock; false when it
//                                                could not be created
//   d_timer_mutex_<t>_destroy(timer)             release the lock
//   d_timer_mutex_<t>_start, _start_at, _stop, _stop_at, _elapsed,
//   _elapsed_at, _running, _add, _sub, _reset, _compare
//                                                timer.h's, under the lock
//   d_timer_mutex_<t>_merge(timer, source), _merge_at(timer, source, now)
//                                                a guarded source's time
//   d_timer_mutex_<t>_merge_timer(timer, source),
//   _merge_timer_at(timer, source, now)          a plain timer's time
//   d_timer_mutex_<t>_compare_at(a, b, now)      compare, at one reading
//   d_timer_mutex_<t>_snapshot(timer, out)       a plain copy, under one lock;
//                                                false, and a stopped zero
//                                                copy, for NULL
//   d_timer_mutex_<t>_ref(timer)                 any-timer reference

// D_INTERNAL_TIMER_MUTEX_DECLARE
//   macro: declares the plain functions above for one row of
// D_TIMER_TYPES.
#define D_INTERNAL_TIMER_MUTEX_DECLARE(SFX, U, TYPE, CLASS, CLOCK)            \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_init(                                               \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_destroy(                                            \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_start_at(                                           \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _now                                     \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_start(                                              \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_stop_at(                                            \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _now                                     \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_stop(                                               \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_elapsed_at(                                         \
        const struct dj_timer_mutex_##SFX* _timer,                            \
        U                                  _now                               \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_elapsed(                                            \
        const struct dj_timer_mutex_##SFX* _timer                             \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_running(                                            \
        const struct dj_timer_mutex_##SFX* _timer                             \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_add(                                                \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _amount                                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_sub(                                                \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _amount                                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge(                                              \
        struct dj_timer_mutex_##SFX*       _destination,                      \
        const struct dj_timer_mutex_##SFX* _source                            \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_timer(                                        \
        struct dj_timer_mutex_##SFX* _destination,                            \
        const struct dj_timer_##SFX* _source                                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_at(                                           \
        struct dj_timer_mutex_##SFX*       _destination,                      \
        const struct dj_timer_mutex_##SFX* _source,                           \
        U                                  _now                               \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_timer_at(                                     \
        struct dj_timer_mutex_##SFX* _destination,                            \
        const struct dj_timer_##SFX* _source,                                 \
        U                            _now                                     \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_timer_mutex_##SFX##_compare_at(                                         \
        const struct dj_timer_mutex_##SFX* _a,                                \
        const struct dj_timer_mutex_##SFX* _b,                                \
        U                                  _now                               \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_reset(                                              \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_timer_mutex_##SFX##_compare(                                            \
        const struct dj_timer_mutex_##SFX* _a,                                \
        const struct dj_timer_mutex_##SFX* _b                                 \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_snapshot(                                           \
        const struct dj_timer_mutex_##SFX* _timer,                            \
        struct dj_timer_##SFX*             _out                               \
    );                                                                        \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_mutex_##SFX##_ref(                                                \
        struct dj_timer_mutex_##SFX* _timer                                   \
    );

// 2.2    Limited
//------------------------------------------------------------------------------
//   d_timer_mutex_<t>_limited_init(timer, limit)
//                                    stopped at zero, with a limit, and create
//                                    the base's lock; false when it could not
//                                    be created
//   d_timer_mutex_<t>_limited_destroy(timer)
//                                    release the base's lock
//   d_timer_mutex_<t>_limited_limit, _expired, _expired_at, _remaining,
//   _remaining_at                    as timer.h's
//   d_timer_mutex_<t>_limited_ref(timer)
//                                    any-timer reference, to the base

// D_INTERNAL_TIMER_MUTEX_DECLARE_LIMITED
//   macro: declares the limited functions above for one row of
// D_TIMER_TYPES.
#define D_INTERNAL_TIMER_MUTEX_DECLARE_LIMITED(SFX, U, TYPE, CLASS, CLOCK)    \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_init(                                       \
        struct dj_timer_mutex_##SFX##_limited* _timer,                        \
        U                                      _limit                         \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_limited_destroy(                                    \
        struct dj_timer_mutex_##SFX##_limited* _timer                         \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_limit(                                      \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_expired_at(                                 \
        const struct dj_timer_mutex_##SFX##_limited* _timer,                  \
        U                                            _now                     \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_expired(                                    \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_remaining_at(                               \
        const struct dj_timer_mutex_##SFX##_limited* _timer,                  \
        U                                            _now                     \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_remaining(                                  \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    );                                                                        \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_mutex_##SFX##_limited_ref(                                        \
        struct dj_timer_mutex_##SFX##_limited* _timer                         \
    );

D_TIMER_TYPES(D_INTERNAL_TIMER_MUTEX_DECLARE)
D_TIMER_TYPES(D_INTERNAL_TIMER_MUTEX_DECLARE_LIMITED)

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_TIMER_MUTEX_H
