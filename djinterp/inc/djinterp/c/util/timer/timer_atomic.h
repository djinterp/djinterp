/*******************************************************************************
* djinterp [utility]                                              timer_atomic.h
*
* The atomic timers: timer.h's two timers, safe to share between threads
* without a lock. A timer's whole state is one atomic word of its width,
* changed by compare-and-swap, so a start, a stop or a step is one CAS.
*   A timer's state is two things - the time so far, and whether an interval
* is open - and timer.h keeps them in three fields. Here they are folded into
* one word, as the C++ atomic_timer folds them:
*
*     state = 2 * v + running
*
* where, stopped, v is the time so far and, running, v is the time so far less
* the reading when the interval opened, modulo the word's half range, so that
* the time now is v plus the reading now.
*
*   What the folding costs:
*   - the time holds half the width's range: a us32 timer to 2^31 - 1
*     microseconds, about 35.8 minutes (D_TIMER_ATOMIC_US32_MAX), and an ns64
*     timer to 2^63 - 1 nanoseconds, about 292 years (D_TIMER_ATOMIC_NS64_MAX);
*     and an interval is measured modulo that range, as a us32 plain timer
*     measures one modulo 2^32;
*   - a stopped timer saturates at the most it holds and at zero, as a plain
*     one does; a running one cannot, since it no longer keeps its closed
*     intervals apart from its open one: add and sub on a running timer move
*     the whole, open interval included, modulo the range;
*   - there is no plain copy of a running atomic timer, since it no longer
*     knows when its interval opened; elapsed is what it can say;
*   - a reading older than the interval it closes wraps the time by nearly
*     the half range, since the word cannot tell it from a long interval.
*     The plain forms, here and through a struct dj_timer_ref, read the
*     clock after the word they change is loaded, so threads that start and
*     stop one timer at once never meet this. An _at form's reading is the
*     caller's: one taken before another thread may have reopened the timer
*     is the plain forms' work, not an _at form's;
*   - a stop delayed between its reading and its swap, while other threads
*     stop the timer and start it again at one tick of the clock, finds the
*     word as it was, so its swap succeeds and it closes at its reading: the
*     timer loses the delay, the time from that reading to the swap. It never
*     gains and never wraps. On a microsecond clock a stop and a start at one
*     tick are common, so a us32 timer that threads stop and start in quick
*     succession loses such delays readily; on a nanosecond clock they all
*     but never meet. Choose an ns64 timer for a timer stopped and started in
*     quick succession, and timer_mutex.h where every tick must count.
*   timer_mutex.h is the exact kind, at a lock per call.
*
* HOW TO USE
* ----------
*   Set it up, then share it:
*
*     struct dj_timer_atomic_ns64 busy;
*
*     d_timer_atomic_ns64_init(&busy);
*     d_timer_atomic_ns64_start(&busy);        // from any thread
*     d_timer_atomic_ns64_stop(&busy);
*
*   A timer of static storage is zero-filled, and so stopped at zero already.
* A thread may time its own work with a plain timer and merge it in once
* (d_timer_atomic_<t>_merge_timer).
*
* OPTIONS
* -------
*   A timer's width and unit, chosen by the struct; a limited timer's limit,
* given to its init. The clock is each call's, as in timer.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The ns64 timers need long long
* (D_ENV_HAS_LONG_LONG), as dj_atomic_uint64 does, and are absent without it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/timer/timer_atomic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The types an atomic timer keeps time in
    2.  The most an atomic timer holds
    3.  The atomic timers
    4.  The limited atomic timers
    5.  The kind's table (timer_atomic.c)
2.  THE TYPED FUNCTIONS (timer_atomic.c)
    ------------------------------------
    1.  Plain
    2.  Limited
*/

#ifndef DJINTERP_C_UTIL_TIMER_ATOMIC_H
#define DJINTERP_C_UTIL_TIMER_ATOMIC_H 1

// djinterp
#include "../../djinterp.h"                // framework root
#include "../../../env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
#include "../../sync/datomic.h"            // dj_atomic_uint32, _uint64
#include "./timer.h"                       // the timers, dj_timer_ref
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The types an atomic timer keeps time in
//------------------------------------------------------------------------------
// D_INTERNAL_TIMER_ATOMIC_TYPES_64
//   X-macro: the 64-bit rows, where long long exists; empty where it does
// not.
#if D_ENV_HAS_LONG_LONG
    #define D_INTERNAL_TIMER_ATOMIC_TYPES_64(X)                               \
        X(ns64, uint64_t, D_COUNTER_U64, 64, d_clock_ns,                      \
          D_TIMER_ATOMIC_NS64_MAX)
#else
    #define D_INTERNAL_TIMER_ATOMIC_TYPES_64(X)
#endif

// D_TIMER_ATOMIC_TYPES
//   X-macro: D_TIMER_TYPES's rows for which this build has an atomic, as
// (suffix, tick type, the counter type of its time, arithmetic class, default
// clock, the most it holds).
#define D_TIMER_ATOMIC_TYPES(X)                                               \
    X(us32, uint32_t, D_COUNTER_U32, 32, d_clock_us,                          \
      D_TIMER_ATOMIC_US32_MAX)                                                \
    D_INTERNAL_TIMER_ATOMIC_TYPES_64(X)

// 1.2    The most an atomic timer holds
//------------------------------------------------------------------------------
// D_TIMER_ATOMIC_US32_MAX
//   constant: 2^31 - 1 microseconds, about 35.8 minutes.
#define D_TIMER_ATOMIC_US32_MAX  ((uint32_t)0x7FFFFFFFu)

// D_TIMER_ATOMIC_NS64_MAX
//   constant: 2^63 - 1 nanoseconds, about 292 years.
#define D_TIMER_ATOMIC_NS64_MAX  (UINT64_MAX >> 1)

// 1.3    The atomic timers
//------------------------------------------------------------------------------
// dj_timer_atomic_us32
//   struct: an atomic timer of microseconds in 32 bits.
struct dj_timer_atomic_us32
{
    dj_atomic_uint32 state;  // 2 * v + running; see the file's banner
};

#if D_ENV_HAS_LONG_LONG

// dj_timer_atomic_ns64
//   struct: an atomic timer of nanoseconds in 64 bits.
struct dj_timer_atomic_ns64
{
    dj_atomic_uint64 state;  // 2 * v + running; see the file's banner
};

#endif  // D_ENV_HAS_LONG_LONG

// 1.4    The limited atomic timers
//------------------------------------------------------------------------------
//   as timer.h's: every other function works on `base`, and `limit_gap` is how
// far the limit sits below the most the timer holds. It is set by init and
// never changes.

// dj_timer_atomic_us32_limited
//   struct: a limited atomic timer of microseconds in 32 bits.
struct dj_timer_atomic_us32_limited
{
    struct dj_timer_atomic_us32 base;
    uint32_t                    limit_gap;
};

#if D_ENV_HAS_LONG_LONG

// dj_timer_atomic_ns64_limited
//   struct: a limited atomic timer of nanoseconds in 64 bits.
struct dj_timer_atomic_ns64_limited
{
    struct dj_timer_atomic_ns64 base;
    uint64_t                    limit_gap;
};

#endif  // D_ENV_HAS_LONG_LONG

// 1.5    The kind's table (timer_atomic.c)
//------------------------------------------------------------------------------
// dj_timer_atomic_ops
//   constant: the atomic timers' operations; a limited timer's reference uses
// them on its base.
extern const struct dj_timer_ops dj_timer_atomic_ops;


//==============================================================================
// 2.  THE TYPED FUNCTIONS (timer_atomic.c)
//==============================================================================
//   declared from D_TIMER_ATOMIC_TYPES, for each timer <t>. timer.h's
// contracts, function for function, within what the banner says the folding
// costs: NULL is accepted everywhere, an operation on NULL does nothing and
// fails, and a query answers 0. init is not thread-safe; every other function
// is. A form without _at reads the default clock only when it needs a
// reading.

// 2.1    Plain
//------------------------------------------------------------------------------
//   d_timer_atomic_<t>_init(timer)                stopped at zero
//   d_timer_atomic_<t>_start, _start_at, _stop, _stop_at, _elapsed,
//   _elapsed_at, _running, _add, _sub, _reset, _compare
//                                                 as timer.h's
//   d_timer_atomic_<t>_merge(timer, source), _merge_at(timer, source, now)
//                                                 an atomic source's time
//   d_timer_atomic_<t>_merge_timer(timer, source),
//   _merge_timer_at(timer, source, now)           a plain timer's time
//   d_timer_atomic_<t>_compare_at(a, b, now)      compare, at one reading
//   d_timer_atomic_<t>_ref(timer)                 any-timer reference

// D_INTERNAL_TIMER_ATOMIC_DECLARE
//   macro: declares the plain functions above for one row of
// D_TIMER_ATOMIC_TYPES.
#define D_INTERNAL_TIMER_ATOMIC_DECLARE(SFX, U, TYPE, CLASS, CLOCK, MOST)     \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_init(                                              \
        struct dj_timer_atomic_##SFX* _timer                                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_start_at(                                          \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _now                                    \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_start(                                             \
        struct dj_timer_atomic_##SFX* _timer                                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_stop_at(                                           \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _now                                    \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_stop(                                              \
        struct dj_timer_atomic_##SFX* _timer                                  \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_elapsed_at(                                        \
        const struct dj_timer_atomic_##SFX* _timer,                           \
        U                                   _now                              \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_elapsed(                                           \
        const struct dj_timer_atomic_##SFX* _timer                            \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_running(                                           \
        const struct dj_timer_atomic_##SFX* _timer                            \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_add(                                               \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _amount                                 \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_sub(                                               \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _amount                                 \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge(                                             \
        struct dj_timer_atomic_##SFX*       _destination,                     \
        const struct dj_timer_atomic_##SFX* _source                           \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_timer(                                       \
        struct dj_timer_atomic_##SFX* _destination,                           \
        const struct dj_timer_##SFX*  _source                                 \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_at(                                          \
        struct dj_timer_atomic_##SFX*       _destination,                     \
        const struct dj_timer_atomic_##SFX* _source,                          \
        U                                   _now                              \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_timer_at(                                    \
        struct dj_timer_atomic_##SFX* _destination,                           \
        const struct dj_timer_##SFX*  _source,                                \
        U                             _now                                    \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_timer_atomic_##SFX##_compare_at(                                        \
        const struct dj_timer_atomic_##SFX* _a,                               \
        const struct dj_timer_atomic_##SFX* _b,                               \
        U                                   _now                              \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_reset(                                             \
        struct dj_timer_atomic_##SFX* _timer                                  \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_timer_atomic_##SFX##_compare(                                           \
        const struct dj_timer_atomic_##SFX* _a,                               \
        const struct dj_timer_atomic_##SFX* _b                                \
    );                                                                        \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_atomic_##SFX##_ref(                                               \
        struct dj_timer_atomic_##SFX* _timer                                  \
    );

// 2.2    Limited
//------------------------------------------------------------------------------
//   d_timer_atomic_<t>_limited_init(timer, limit)
//                                    stopped at zero, with a limit; a limit
//                                    above the most the timer holds is that
//                                    most
//   d_timer_atomic_<t>_limited_limit, _expired, _expired_at, _remaining,
//   _remaining_at                    as timer.h's
//   d_timer_atomic_<t>_limited_ref(timer)
//                                    any-timer reference, to the base

// D_INTERNAL_TIMER_ATOMIC_DECLARE_LIMITED
//   macro: declares the limited functions above for one row of
// D_TIMER_ATOMIC_TYPES.
#define D_INTERNAL_TIMER_ATOMIC_DECLARE_LIMITED(SFX, U, TYPE, CLASS, CLOCK,   \
                                                MOST)                         \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_limited_init(                                      \
        struct dj_timer_atomic_##SFX##_limited* _timer,                       \
        U                                       _limit                        \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_limit(                                     \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_limited_expired_at(                                \
        const struct dj_timer_atomic_##SFX##_limited* _timer,                 \
        U                                             _now                    \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_limited_expired(                                   \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_remaining_at(                              \
        const struct dj_timer_atomic_##SFX##_limited* _timer,                 \
        U                                             _now                    \
    );                                                                        \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_remaining(                                 \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    );                                                                        \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_atomic_##SFX##_limited_ref(                                       \
        struct dj_timer_atomic_##SFX##_limited* _timer                        \
    );

D_TIMER_ATOMIC_TYPES(D_INTERNAL_TIMER_ATOMIC_DECLARE)
D_TIMER_ATOMIC_TYPES(D_INTERNAL_TIMER_ATOMIC_DECLARE_LIMITED)

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_TIMER_ATOMIC_H
