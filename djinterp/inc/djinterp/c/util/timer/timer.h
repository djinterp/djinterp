/*******************************************************************************
* djinterp [utility]                                                     timer.h
*
* The timers: they add up a clock's ticks over the intervals they run, and come
* in two widths, each named by its unit. A struct dj_timer_ns64 counts
* nanoseconds in 64 bits, to about 584 years; a struct dj_timer_us32 counts
* microseconds in 32, to about 71.6 minutes. Elapsed time saturates at the
* width's maximum, through counter.h's masters, the way a counter does.
*   A timer knows nothing about events. Its thread-safe kinds are
* timer_atomic.h (lock-free) and timer_mutex.h (locked); timer_event.h acts on
* any timer when an event fires. DTest's test_timer.h wraps one.
*
*   The clock is an argument. Every function that reads the clock has an _at
* form that takes the reading instead. A test drives a timer with readings of
* its own and gets exact, repeatable times; a microcontroller drives it with its
* own tick. The plain forms read the timer's default clock: d_clock_ns for ns64
* and d_clock_us for us32. A timer stores no clock, so it costs no bytes for
* one.
*
*   A 32-bit timer's readings wrap. A us32 timer keeps only the low 32 bits of a
* reading and measures an interval modulo 2^32, so a microsecond clock that
* wraps every 71 minutes still measures each interval shorter than that exactly.
* An ns64 timer takes a reading earlier than its start as no time passing.
*
*   Zero is a timer. A zero-filled timer is stopped at zero. A zero-filled
* limited timer's limit is the width's maximum: it stores the limit as a gap
* below the maximum, as a bounded counter stores its bounds.
*
*   Any timer. A struct dj_timer_ref is any timer of either width and any kind:
* its kind's table, the timer, and its width. The d_timer_ref_* functions work
* on it, so timer_event.h's handler serves every timer. Through a reference,
* times are in the timer's own unit.
*
* HOW TO USE
* ----------
*   A zero-filled timer is ready to use.
*
*     struct dj_timer_ns64 span = { 0 };
*
*     d_timer_ns64_start(&span);
*     // the work
*     d_timer_ns64_stop(&span);
*     d_timer_ns64_elapsed(&span);             // nanoseconds
*
*   A test passes the readings itself:
*
*     d_timer_us32_start_at(&t, 100);
*     d_timer_us32_stop_at(&t, 350);           // 250 microseconds
*
* OPTIONS
* -------
*   A timer's width and unit, chosen by the struct; a limited timer's limit,
* given to its init. The clock is each call's: a plain form reads the default
* clock, an _at form takes the reading.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/timer/timer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  D_TIMER_TYPES
    2.  The timers
    3.  The limited timers
    4.  Any timer
2.  THE DEFAULT CLOCKS (timer.c)
    ----------------------------
3.  THE MASTER (internal)
    ---------------------
4.  THE TYPED FUNCTIONS
    -------------------
    1.  Plain
    2.  Limited
5.  ANY TIMER
    ---------
*/

#ifndef DJINTERP_C_UTIL_TIMER_H
#define DJINTERP_C_UTIL_TIMER_H 1

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../djinterp.h"      // framework root
#include "../counter/counter.h"  // the masters, enum dj_counter_type
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1
// D_TIMER_TYPES
//   x-macro: every timer type, a row each: X(suffix, tick type, the counter
// type of its elapsed time, arithmetic class, default clock).
#define D_TIMER_TYPES(X)                                                      \
    X(us32, uint32_t, D_COUNTER_U32, 32, d_clock_us)                          \
    X(ns64, uint64_t, D_COUNTER_U64, 64, d_clock_ns)

// 1.2    The timers
//------------------------------------------------------------------------------
// dj_timer_us32
//   struct: microseconds in 32 bits.
struct dj_timer_us32
{
    uint32_t elapsed;   // ticks over closed intervals
    uint32_t started;   // the reading when last started
    bool     running;   // whether an interval is open
};                      // 12 bytes

// dj_timer_ns64
//   struct: nanoseconds in 64 bits.
struct dj_timer_ns64
{
    uint64_t elapsed;   // ticks over closed intervals
    uint64_t started;   // the reading when last started
    bool     running;   // whether an interval is open
};                      // 24 bytes

// 1.3    The limited timers
//------------------------------------------------------------------------------
//   A limit is not a bound: time goes on past it, and the limited forms say
// whether it has. Every other function works on `base`. `limit_gap` is how far
// the limit sits below the width's maximum.

// dj_timer_us32_limited
//   struct: a limited timer of microseconds in 32 bits.
struct dj_timer_us32_limited
{
    struct dj_timer_us32 base;
    uint32_t             limit_gap;
};                      // 16 bytes

// dj_timer_ns64_limited
//   struct: a limited timer of nanoseconds in 64 bits.
struct dj_timer_ns64_limited
{
    struct dj_timer_ns64 base;
    uint64_t             limit_gap;
};                      // 32 bytes

// 1.4    Any timer
//------------------------------------------------------------------------------
// dj_timer_ops
//   struct: one kind's operations, for both widths. Times are in the timer's
// own unit, widened to 64 bits; a reading is taken modulo 2^32 by a us32
// timer. The last three are the plain forms, which read the default clock
// themselves: a kind reads it after whatever keeps the reading from being
// older than the interval it closes - its lock, or the load its
// compare-and-swap compares - so a timer that threads share is never closed
// at a reading taken before another thread reopened it.
struct dj_timer_ops
{
    bool     (*start_at)(void*                _timer,
                         enum dj_counter_type _type,
                         uint64_t             _now);
    bool     (*stop_at)(void*                _timer,
                        enum dj_counter_type _type,
                        uint64_t             _now);
    uint64_t (*elapsed_at)(const void*          _timer,
                           enum dj_counter_type _type,
                           uint64_t             _now);
    bool     (*running)(const void*          _timer,
                        enum dj_counter_type _type);
    bool     (*add)(void*                _timer,
                    enum dj_counter_type _type,
                    uint64_t             _amount);
    bool     (*sub)(void*                _timer,
                    enum dj_counter_type _type,
                    uint64_t             _amount);
    void     (*reset)(void*                _timer,
                      enum dj_counter_type _type);
    bool     (*start)(void*                _timer,
                      enum dj_counter_type _type);
    bool     (*stop)(void*                _timer,
                     enum dj_counter_type _type);
    uint64_t (*elapsed)(const void*          _timer,
                        enum dj_counter_type _type);
};

// dj_timer_ref
//   struct: any timer: its kind's table, the timer, and its width as
// D_COUNTER_U32 (us32) or D_COUNTER_U64 (ns64). A zero-filled reference is no
// timer: its operations do nothing and fail, and its times are 0.
struct dj_timer_ref
{
    const struct dj_timer_ops* ops;    // the kind's operations
    void*                      timer;  // the timer they act on
    unsigned char              type;   // D_COUNTER_U32 or D_COUNTER_U64
};

// D_TIMER_REF_NONE
//   constant: an initializer for a reference to no timer.
#define D_TIMER_REF_NONE  { NULL, NULL, 0 }

// dj_timer_plain_ops
//   constant: the plain timers' operations; a limited timer's reference uses
// them on its base.
extern const struct dj_timer_ops dj_timer_plain_ops;


//==============================================================================
// 2.  THE DEFAULT CLOCKS (timer.c)
//==============================================================================

/**
 * @brief The monotonic clock, in nanoseconds from a fixed origin.
 *
 * @return the reading; 0 where no monotonic clock can be read.
 */
uint64_t
d_clock_ns(void);

/**
 * @brief The monotonic clock, in microseconds from a fixed origin.
 *
 * @return d_clock_ns, in microseconds.
 */
uint64_t
d_clock_us(void);


//==============================================================================
// 3.  THE MASTER (internal)
//==============================================================================

/**
 * @brief Gives the ticks between two clock readings.
 *
 * @param[in] _type     the timer's tick type: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in] _started  the reading the interval opened at.
 * @param[in] _now      the reading it closes at.
 * @return the difference, modulo 2^32 for a us32 timer; for an ns64 timer, 0
 *         when `_now` is earlier than `_started`.
 */
D_STATIC_INLINE
uint64_t
d_internal_timer_interval(
    enum dj_counter_type _type,
    uint64_t             _started,
    uint64_t             _now
)
{
    // a us32 timer's ticks wrap at 2^32
    if (_type == D_COUNTER_U32)
    {
        return (uint32_t)((uint32_t)_now - (uint32_t)_started);
    }

    return (_now >= _started) ? (_now - _started) : 0u;
}


//==============================================================================
// 4.  THE TYPED FUNCTIONS
//==============================================================================
//   made from D_TIMER_TYPES, for each timer <t>: us32 and ns64. Every function
// accepts NULL, as the counters' do.

// 4.1    Plain
//------------------------------------------------------------------------------
//   d_timer_<t>_start(timer), _start_at(timer, now)
//                                     open an interval; false when running
//   d_timer_<t>_stop(timer), _stop_at(timer, now)
//                                     close it; false when not running
//   d_timer_<t>_elapsed(timer), _elapsed_at(timer, now)
//                                     the time so far, the open interval in
//   d_timer_<t>_running(timer)        whether an interval is open
//   d_timer_<t>_add(timer, amount)    more time; false when cut at the maximum
//   d_timer_<t>_sub(timer, amount)    less time; false when cut at zero
//   d_timer_<t>_merge(timer, source), _merge_at(timer, source, now)
//                                     adds the source's time so far
//   d_timer_<t>_reset(timer)          stopped at zero
//   d_timer_<t>_compare(a, b), _compare_at(a, b, now)
//                                     -1, 0 or 1, by time so far
//   d_timer_<t>_ref(timer)            any-timer reference
//
//   A plain form reads the clock only when it needs a reading.

// D_INTERNAL_TIMER_PLAIN
//   macro: defines the plain functions above for one row of
// D_TIMER_TYPES.
#define D_INTERNAL_TIMER_PLAIN(SFX, U, TYPE, CLASS, CLOCK)                    \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_start_at(                                                 \
        struct dj_timer_##SFX* _timer,                                        \
        U                      _now                                           \
    )                                                                         \
    {                                                                         \
        if ( (_timer == NULL) ||                                              \
             (_timer->running) )                                              \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _timer->started = _now;                                               \
        _timer->running = true;                                               \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_start(                                                    \
        struct dj_timer_##SFX* _timer                                         \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL)    &&                                       \
                 (!_timer->running)  &&                                       \
                 (d_timer_##SFX##_start_at(_timer,                            \
                                           (U)CLOCK())) );                    \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_stop_at(                                                  \
        struct dj_timer_##SFX* _timer,                                        \
        U                      _now                                           \
    )                                                                         \
    {                                                                         \
        if ( (_timer == NULL) ||                                              \
             (!_timer->running) )                                             \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        (void)d_internal_counter_add##CLASS(                                  \
            &_timer->elapsed,                                                 \
            TYPE,                                                             \
            (U)d_internal_timer_interval(TYPE,                                \
                                         _timer->started,                     \
                                         _now),                               \
            0,                                                                \
            0);                                                               \
        _timer->running = false;                                              \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_stop(                                                     \
        struct dj_timer_##SFX* _timer                                         \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL)   &&                                        \
                 (_timer->running)  &&                                        \
                 (d_timer_##SFX##_stop_at(_timer,                             \
                                          (U)CLOCK())) );                     \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    U                                                                         \
    d_timer_##SFX##_elapsed_at(                                               \
        const struct dj_timer_##SFX* _timer,                                  \
        U                            _now                                     \
    )                                                                         \
    {                                                                         \
        if (_timer == NULL)                                                   \
        {                                                                     \
            return 0;                                                         \
        }                                                                     \
                                                                              \
        U total = _timer->elapsed;                                            \
                                                                              \
        if (_timer->running)                                                  \
        {                                                                     \
            (void)d_internal_counter_add##CLASS(                              \
                &total,                                                       \
                TYPE,                                                         \
                (U)d_internal_timer_interval(TYPE,                            \
                                             _timer->started,                 \
                                             _now),                           \
                0,                                                            \
                0);                                                           \
        }                                                                     \
                                                                              \
        return total;                                                         \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    U                                                                         \
    d_timer_##SFX##_elapsed(                                                  \
        const struct dj_timer_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        if (_timer == NULL)                                                   \
        {                                                                     \
            return 0;                                                         \
        }                                                                     \
                                                                              \
        return _timer->running ? d_timer_##SFX##_elapsed_at(_timer,           \
                                                            (U)CLOCK())       \
                               : _timer->elapsed;                             \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_running(                                                  \
        const struct dj_timer_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL) &&                                          \
                 (_timer->running) );                                         \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_add(                                                      \
        struct dj_timer_##SFX* _timer,                                        \
        U                      _amount                                        \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL) &&                                          \
                 (d_internal_counter_add##CLASS(&_timer->elapsed,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                0,                            \
                                                0)) );                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_sub(                                                      \
        struct dj_timer_##SFX* _timer,                                        \
        U                      _amount                                        \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL) &&                                          \
                 (d_internal_counter_sub##CLASS(&_timer->elapsed,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                0,                            \
                                                0)) );                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_merge_at(                                                 \
        struct dj_timer_##SFX*       _destination,                            \
        const struct dj_timer_##SFX* _source,                                 \
        U                            _now                                     \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_timer_##SFX##_add(_destination,                           \
                                      d_timer_##SFX##_elapsed_at(_source,     \
                                                                 _now))) );   \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_merge(                                                    \
        struct dj_timer_##SFX*       _destination,                            \
        const struct dj_timer_##SFX* _source                                  \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_timer_##SFX##_add(_destination,                           \
                                      d_timer_##SFX##_elapsed(_source))) );   \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    void                                                                      \
    d_timer_##SFX##_reset(                                                    \
        struct dj_timer_##SFX* _timer                                         \
    )                                                                         \
    {                                                                         \
        if (_timer != NULL)                                                   \
        {                                                                     \
            _timer->elapsed = 0;                                              \
            _timer->started = 0;                                              \
            _timer->running = false;                                          \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int                                                                       \
    d_timer_##SFX##_compare_at(                                               \
        const struct dj_timer_##SFX* _a,                                      \
        const struct dj_timer_##SFX* _b,                                      \
        U                            _now                                     \
    )                                                                         \
    {                                                                         \
        U a = d_timer_##SFX##_elapsed_at(_a,                                  \
                                         _now);                               \
        U b = d_timer_##SFX##_elapsed_at(_b,                                  \
                                         _now);                               \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int                                                                       \
    d_timer_##SFX##_compare(                                                  \
        const struct dj_timer_##SFX* _a,                                      \
        const struct dj_timer_##SFX* _b                                       \
    )                                                                         \
    {                                                                         \
        U a = d_timer_##SFX##_elapsed(_a);                                    \
        U b = d_timer_##SFX##_elapsed(_b);                                    \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    struct dj_timer_ref                                                       \
    d_timer_##SFX##_ref(                                                      \
        struct dj_timer_##SFX* _timer                                         \
    )                                                                         \
    {                                                                         \
        struct dj_timer_ref ref = D_TIMER_REF_NONE;                           \
                                                                              \
        ref.ops   = (_timer != NULL) ? &dj_timer_plain_ops : NULL;             \
        ref.timer = _timer;                                                   \
        ref.type  = (unsigned char)TYPE;                                      \
                                                                              \
        return ref;                                                           \
    }

// 4.2    Limited
//------------------------------------------------------------------------------
//   d_timer_<t>_limited_init(timer, limit)  stopped at zero, with a limit
//   d_timer_<t>_limited_limit(timer)        the limit
//   d_timer_<t>_limited_expired(timer), _expired_at(timer, now)
//                                           whether the time has reached it
//   d_timer_<t>_limited_remaining(timer), _remaining_at(timer, now)
//                                           the time left before it, or 0
//   d_timer_<t>_limited_ref(timer)          any-timer reference, to the base
//
//   Every other function works on `base`. A limit of zero is met at once.

// D_INTERNAL_TIMER_LIMITED
//   macro: defines the limited functions above for one row of
// D_TIMER_TYPES.
#define D_INTERNAL_TIMER_LIMITED(SFX, U, TYPE, CLASS, CLOCK)                  \
                                                                              \
    D_STATIC_INLINE                                                           \
    void                                                                      \
    d_timer_##SFX##_limited_init(                                             \
        struct dj_timer_##SFX##_limited* _timer,                              \
        U                                _limit                               \
    )                                                                         \
    {                                                                         \
        if (_timer != NULL)                                                   \
        {                                                                     \
            const U most = (U)d_internal_counter_umax##CLASS(TYPE);           \
                                                                              \
            d_timer_##SFX##_reset(&_timer->base);                             \
            _timer->limit_gap = (U)(most - _limit);                           \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    U                                                                         \
    d_timer_##SFX##_limited_limit(                                            \
        const struct dj_timer_##SFX##_limited* _timer                         \
    )                                                                         \
    {                                                                         \
        const U most = (U)d_internal_counter_umax##CLASS(TYPE);               \
        const U gap  = (_timer != NULL) ? _timer->limit_gap : (U)0;           \
                                                                              \
        return (U)(most - gap);                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_limited_expired_at(                                       \
        const struct dj_timer_##SFX##_limited* _timer,                        \
        U                                      _now                           \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL) &&                                          \
                 (( d_timer_##SFX##_elapsed_at(&_timer->base,                 \
                                               _now)                          \
                    >= d_timer_##SFX##_limited_limit(_timer) )) );            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_timer_##SFX##_limited_expired(                                          \
        const struct dj_timer_##SFX##_limited* _timer                         \
    )                                                                         \
    {                                                                         \
        return ( (_timer != NULL) &&                                          \
                 (( d_timer_##SFX##_elapsed(&_timer->base)                    \
                    >= d_timer_##SFX##_limited_limit(_timer) )) );            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    U                                                                         \
    d_timer_##SFX##_limited_remaining_at(                                     \
        const struct dj_timer_##SFX##_limited* _timer,                        \
        U                                      _now                           \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_##SFX##_limited_limit(_timer);                    \
        U elapsed = (_timer != NULL)                                          \
                        ? d_timer_##SFX##_elapsed_at(&_timer->base,           \
                                                     _now)                    \
                        : (U)0;                                               \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    U                                                                         \
    d_timer_##SFX##_limited_remaining(                                        \
        const struct dj_timer_##SFX##_limited* _timer                         \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_##SFX##_limited_limit(_timer);                    \
        U elapsed = (_timer != NULL) ? d_timer_##SFX##_elapsed(&_timer->base) \
                                     : (U)0;                                  \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    struct dj_timer_ref                                                       \
    d_timer_##SFX##_limited_ref(                                              \
        struct dj_timer_##SFX##_limited* _timer                               \
    )                                                                         \
    {                                                                         \
        return d_timer_##SFX##_ref((_timer != NULL) ? &_timer->base : NULL);  \
    }

D_TIMER_TYPES(D_INTERNAL_TIMER_PLAIN)
D_TIMER_TYPES(D_INTERNAL_TIMER_LIMITED)


//==============================================================================
// 5.  ANY TIMER
//==============================================================================
//   through the kind's table. The forms without _at read the default clock of
// the reference's width: d_clock_us for us32, d_clock_ns for ns64.

/**
 * @brief Whether `_ref` refers to a timer.
 *
 * @param[in] _ref  the reference.
 * @return `true` when it has a table, a timer and a width it knows.
 */
bool
d_timer_ref_is_valid(
    struct dj_timer_ref _ref
);

/**
 * @brief The reading of the referenced timer's default clock.
 *
 * @param[in] _ref  the timer.
 * @return d_clock_us for a us32 timer, d_clock_ns otherwise.
 */
uint64_t
d_timer_ref_clock(
    struct dj_timer_ref _ref
);

/**
 * @brief Opens an interval on the referenced timer, at `_now`.
 *
 * @param[in] _ref  the timer.
 * @param[in] _now  the reading, in the timer's unit.
 * @return `false` when it was running or `_ref` is no timer.
 */
bool
d_timer_ref_start_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
);

/**
 * @brief d_timer_ref_start_at at the default clock's reading, which the
 *        timer's kind takes (dj_timer_ops).
 *
 * @param[in] _ref  the timer.
 * @return as d_timer_ref_start_at.
 */
bool
d_timer_ref_start(
    struct dj_timer_ref _ref
);

/**
 * @brief Closes the referenced timer's open interval, at `_now`.
 *
 * @param[in] _ref  the timer.
 * @param[in] _now  the reading, in the timer's unit.
 * @return `false` when it was not running or `_ref` is no timer.
 */
bool
d_timer_ref_stop_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
);

/**
 * @brief d_timer_ref_stop_at at the default clock's reading, which the
 *        timer's kind takes (dj_timer_ops).
 *
 * @param[in] _ref  the timer.
 * @return as d_timer_ref_stop_at.
 */
bool
d_timer_ref_stop(
    struct dj_timer_ref _ref
);

/**
 * @brief The referenced timer's time so far, its open interval to `_now` in.
 *
 * @param[in] _ref  the timer.
 * @param[in] _now  the reading, in the timer's unit.
 * @return the time, in the timer's unit; 0 for a reference to none.
 */
uint64_t
d_timer_ref_elapsed_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
);

/**
 * @brief d_timer_ref_elapsed_at at the default clock's reading, which the
 *        timer's kind takes (dj_timer_ops), and only when it is running.
 *
 * @param[in] _ref  the timer.
 * @return as d_timer_ref_elapsed_at.
 */
uint64_t
d_timer_ref_elapsed(
    struct dj_timer_ref _ref
);

/**
 * @brief Whether the referenced timer has an open interval.
 *
 * @param[in] _ref  the timer.
 * @return `false` for a reference to none.
 */
bool
d_timer_ref_running(
    struct dj_timer_ref _ref
);

/**
 * @brief Adds `_amount` to the referenced timer's time.
 *
 * @param[in] _ref     the timer.
 * @param[in] _amount  the time to add, in the timer's unit.
 * @return `false` when cut at the width's maximum or `_ref` is no timer.
 */
bool
d_timer_ref_add(
    struct dj_timer_ref _ref,
    uint64_t            _amount
);

/**
 * @brief Removes `_amount` from the referenced timer's time.
 *
 * @param[in] _ref     the timer.
 * @param[in] _amount  the time to remove, in the timer's unit.
 * @return `false` when cut at zero or `_ref` is no timer.
 */
bool
d_timer_ref_sub(
    struct dj_timer_ref _ref,
    uint64_t            _amount
);

/**
 * @brief Stops the referenced timer at zero.
 *
 * @param[in] _ref  the timer; a reference to none is ignored.
 */
void
d_timer_ref_reset(
    struct dj_timer_ref _ref
);

/**
 * @brief The number of nanoseconds in one tick of the referenced timer.
 *
 * @param[in] _ref  the timer.
 * @return 1000 for a us32 timer, 1 for an ns64 timer, 0 for none.
 */
uint64_t
d_timer_ref_tick_ns(
    struct dj_timer_ref _ref
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_TIMER_H
