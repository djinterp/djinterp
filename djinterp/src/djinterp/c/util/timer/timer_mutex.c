/*******************************************************************************
* djinterp [utility]                                               timer_mutex.c
*
* The guarded timers: each function locks, calls timer.h's function of the
* same name, and unlocks. A form without _at reads the clock under the lock,
* so the reading belongs to the moment the timer is changed. A query takes a
* const timer, but locking writes the mutex, so the lock is reached through a
* cast: the mutex is the timer's bookkeeping, not its time, and a guarded
* timer is never itself defined const.
*
*
* path:      /src/djinterp/c/util/timer/timer_mutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.12
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/sync/dmutex.h"       // dj_mutex_t
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ref
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_type
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t,
                                                          // UINT32_MAX


//==============================================================================
// 1.  THE LOCK
//==============================================================================

/**
 * @brief Takes a guarded timer's lock, if it has one.
 *
 * @param[in] _lock   the timer's mutex; `NULL` takes nothing.
 * @param[in] _ready  whether that mutex was created.
 * @return the mutex, locked, or `NULL` when there is none to take or taking
 *         it failed; a `NULL` return holds no lock.
 */
static
dj_mutex_t*
d_internal_timer_mutex_take(
    const dj_mutex_t* _lock,
    bool              _ready
)
{
    dj_mutex_t* lock = (dj_mutex_t*)_lock;

    // only a ready timer has a lock to take
    if ( (!lock)   ||
         (!_ready) ||
         (d_mutex_lock(lock) != D_MUTEX_SUCCESS) )
    {
        return NULL;
    }

    return lock;
}

// D_INTERNAL_TIMER_MUTEX_TAKE
//   macro: the lock of a guarded timer that may be NULL.
#define D_INTERNAL_TIMER_MUTEX_TAKE(TIMER)                                    \
    ( ((TIMER) != NULL)                                                       \
      ? d_internal_timer_mutex_take(&(TIMER)->lock,                           \
                                    (TIMER)->ready)                           \
      : NULL )

// D_INTERNAL_TIMER_MUTEX_CALL
//   macro: a function body that runs `CALL` on the guarded timer under its
// lock and returns what it gives, or `NONE` when the lock cannot be taken.
#define D_INTERNAL_TIMER_MUTEX_CALL(RESULT_TYPE, TIMER, CALL, NONE)           \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_TIMER_MUTEX_TAKE(TIMER);                \
        RESULT_TYPE result;                                                   \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return NONE;                                                      \
        }                                                                     \
                                                                              \
        result = CALL;                                                        \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return result;                                                        \
    }


//==============================================================================
// 2.  THE TYPED FUNCTIONS
//==============================================================================
//   init stops the timer at zero before it makes the mutex, and sets `ready`
// last, so a failed init leaves a timer every function treats as not ready.
// destroy clears `ready` first.

// 2.1    Plain
//------------------------------------------------------------------------------
// D_INTERNAL_TIMER_MUTEX_DEFINE
//   macro: defines the mutex timer functions for one row of D_TIMER_TYPES.
#define D_INTERNAL_TIMER_MUTEX_DEFINE(SFX, U, TYPE, CLASS, CLOCK)             \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_init(                                               \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        if (!_timer)                                                          \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _timer->ready = false;                                                \
        d_timer_##SFX##_reset(&_timer->timer);                                \
                                                                              \
        /* the mutex last: it is the step that can fail */                    \
        if (d_mutex_init(&_timer->lock) != D_MUTEX_SUCCESS)                   \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _timer->ready = true;                                                 \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_destroy(                                            \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        if ( (!_timer) ||                                                     \
             (!_timer->ready) )                                               \
        {                                                                     \
            return;                                                           \
        }                                                                     \
                                                                              \
        _timer->ready = false;                                                \
        (void)d_mutex_destroy(&_timer->lock);                                 \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_start_at(                                           \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _now                                     \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_start_at(&_timer->timer,      \
                                                         _now),               \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_start(                                              \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_start(&_timer->timer),        \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_stop_at(                                            \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _now                                     \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_stop_at(&_timer->timer,       \
                                                        _now),                \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_stop(                                               \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_stop(&_timer->timer),         \
                                false)                                        \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_elapsed_at(                                         \
        const struct dj_timer_mutex_##SFX* _timer,                            \
        U                                  _now                               \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(U,                                            \
                                _timer,                                       \
                                d_timer_##SFX##_elapsed_at(&_timer->timer,    \
                                                           _now),             \
                                0)                                            \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_elapsed(                                            \
        const struct dj_timer_mutex_##SFX* _timer                             \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(U,                                            \
                                _timer,                                       \
                                d_timer_##SFX##_elapsed(&_timer->timer),      \
                                0)                                            \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_running(                                            \
        const struct dj_timer_mutex_##SFX* _timer                             \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_running(&_timer->timer),      \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_add(                                                \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _amount                                  \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_add(&_timer->timer,           \
                                                    _amount),                 \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_sub(                                                \
        struct dj_timer_mutex_##SFX* _timer,                                  \
        U                            _amount                                  \
    )                                                                         \
    D_INTERNAL_TIMER_MUTEX_CALL(bool,                                         \
                                _timer,                                       \
                                d_timer_##SFX##_sub(&_timer->timer,           \
                                                    _amount),                 \
                                false)                                        \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_snapshot(                                           \
        const struct dj_timer_mutex_##SFX* _timer,                            \
        struct dj_timer_##SFX*             _out                               \
    )                                                                         \
    {                                                                         \
        if (!_out)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_TIMER_MUTEX_TAKE(_timer);               \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            d_timer_##SFX##_reset(_out);                                      \
                                                                              \
            return false;                                                     \
        }                                                                     \
                                                                              \
        *_out = _timer->timer;                                                \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_timer(                                        \
        struct dj_timer_mutex_##SFX* _destination,                            \
        const struct dj_timer_##SFX* _source                                  \
    )                                                                         \
    {                                                                         \
        /* the source is the caller's, read before the destination's lock */  \
        return ( (_source) &&                                                 \
                 (d_timer_mutex_##SFX##_add(                                  \
                      _destination,                                           \
                      d_timer_##SFX##_elapsed(_source))) );                   \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge(                                              \
        struct dj_timer_mutex_##SFX*       _destination,                      \
        const struct dj_timer_mutex_##SFX* _source                            \
    )                                                                         \
    {                                                                         \
        struct dj_timer_##SFX copy = { 0, 0, false };                         \
                                                                              \
        /* the source under its lock, then the destination under its own */   \
        return ( (d_timer_mutex_##SFX##_snapshot(_source,                     \
                                                 &copy)) &&                   \
                 (d_timer_mutex_##SFX##_merge_timer(_destination,             \
                                                    &copy)) );                \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_timer_at(                                     \
        struct dj_timer_mutex_##SFX* _destination,                            \
        const struct dj_timer_##SFX* _source,                                 \
        U                            _now                                     \
    )                                                                         \
    {                                                                         \
        return ( (_source) &&                                                 \
                 (d_timer_mutex_##SFX##_add(                                  \
                      _destination,                                           \
                      d_timer_##SFX##_elapsed_at(_source,                     \
                                                 _now))) );                   \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_merge_at(                                           \
        struct dj_timer_mutex_##SFX*       _destination,                      \
        const struct dj_timer_mutex_##SFX* _source,                           \
        U                                  _now                               \
    )                                                                         \
    {                                                                         \
        struct dj_timer_##SFX copy = { 0, 0, false };                         \
                                                                              \
        return ( (d_timer_mutex_##SFX##_snapshot(_source,                     \
                                                 &copy)) &&                   \
                 (d_timer_mutex_##SFX##_merge_timer_at(_destination,          \
                                                       &copy,                 \
                                                       _now)) );              \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_timer_mutex_##SFX##_compare_at(                                         \
        const struct dj_timer_mutex_##SFX* _a,                                \
        const struct dj_timer_mutex_##SFX* _b,                                \
        U                                  _now                               \
    )                                                                         \
    {                                                                         \
        U a = d_timer_mutex_##SFX##_elapsed_at(_a,                            \
                                               _now);                         \
        U b = d_timer_mutex_##SFX##_elapsed_at(_b,                            \
                                               _now);                         \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_reset(                                              \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_TIMER_MUTEX_TAKE(_timer);               \
                                                                              \
        if (lock)                                                             \
        {                                                                     \
            d_timer_##SFX##_reset(&_timer->timer);                            \
            (void)d_mutex_unlock(lock);                                       \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_timer_mutex_##SFX##_compare(                                            \
        const struct dj_timer_mutex_##SFX* _a,                                \
        const struct dj_timer_mutex_##SFX* _b                                 \
    )                                                                         \
    {                                                                         \
        /* one lock at a time */                                              \
        U a = d_timer_mutex_##SFX##_elapsed(_a);                              \
        U b = d_timer_mutex_##SFX##_elapsed(_b);                              \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_mutex_##SFX##_ref(                                                \
        struct dj_timer_mutex_##SFX* _timer                                   \
    )                                                                         \
    {                                                                         \
        struct dj_timer_ref ref = D_TIMER_REF_NONE;                           \
                                                                              \
        ref.ops   = (_timer) ? &dj_timer_mutex_ops : NULL;                     \
        ref.timer = _timer;                                                   \
        ref.type  = (unsigned char)TYPE;                                      \
                                                                              \
        return ref;                                                           \
    }

// 2.2    Limited
//------------------------------------------------------------------------------
// D_INTERNAL_TIMER_MUTEX_DEFINE_LIMITED
//   macro: defines the limited mutex timer functions for one row of
// D_TIMER_TYPES.
#define D_INTERNAL_TIMER_MUTEX_DEFINE_LIMITED(SFX, U, TYPE, CLASS, CLOCK)     \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_init(                                       \
        struct dj_timer_mutex_##SFX##_limited* _timer,                        \
        U                                      _limit                         \
    )                                                                         \
    {                                                                         \
        if (!_timer)                                                          \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        const U most = (U)d_internal_counter_umax##CLASS(TYPE);               \
                                                                              \
        _timer->limit_gap = (U)(most - _limit);                               \
                                                                              \
        return d_timer_mutex_##SFX##_init(&_timer->base);                     \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_timer_mutex_##SFX##_limited_destroy(                                    \
        struct dj_timer_mutex_##SFX##_limited* _timer                         \
    )                                                                         \
    {                                                                         \
        d_timer_mutex_##SFX##_destroy((_timer) ? &_timer->base : NULL);       \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_limit(                                      \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    )                                                                         \
    {                                                                         \
        const U most = (U)d_internal_counter_umax##CLASS(TYPE);               \
        const U gap  = (_timer) ? _timer->limit_gap : (U)0;                   \
                                                                              \
        return (U)(most - gap);                                               \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_expired_at(                                 \
        const struct dj_timer_mutex_##SFX##_limited* _timer,                  \
        U                                            _now                     \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (( d_timer_mutex_##SFX##_elapsed_at(&_timer->base,           \
                                                     _now)                    \
                    >= d_timer_mutex_##SFX##_limited_limit(_timer) )) );      \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_mutex_##SFX##_limited_expired(                                    \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (( d_timer_mutex_##SFX##_elapsed(&_timer->base)              \
                    >= d_timer_mutex_##SFX##_limited_limit(_timer) )) );      \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_remaining_at(                               \
        const struct dj_timer_mutex_##SFX##_limited* _timer,                  \
        U                                            _now                     \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_mutex_##SFX##_limited_limit(_timer);              \
        U elapsed = (_timer)                                                  \
                        ? d_timer_mutex_##SFX##_elapsed_at(&_timer->base,     \
                                                           _now)              \
                        : (U)0;                                               \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_mutex_##SFX##_limited_remaining(                                  \
        const struct dj_timer_mutex_##SFX##_limited* _timer                   \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_mutex_##SFX##_limited_limit(_timer);              \
        U elapsed = (_timer) ? d_timer_mutex_##SFX##_elapsed(&_timer->base)   \
                             : (U)0;                                          \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_mutex_##SFX##_limited_ref(                                        \
        struct dj_timer_mutex_##SFX##_limited* _timer                         \
    )                                                                         \
    {                                                                         \
        return d_timer_mutex_##SFX##_ref((_timer) ? &_timer->base : NULL);    \
    }

D_TIMER_TYPES(D_INTERNAL_TIMER_MUTEX_DEFINE)
D_TIMER_TYPES(D_INTERNAL_TIMER_MUTEX_DEFINE_LIMITED)


//==============================================================================
// 3.  THE TABLE
//==============================================================================
//   each slot calls the typed function of the reference's width. A 64-bit
// amount is cut to a us32 timer's maximum first, and the cut reported. The
// plain forms' slots read the clock under the lock, as the typed functions
// do, so no reading is older than the interval it closes.

/**
 * @brief The mutex kind's start_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _now    a reading of the timer's clock.
 * @return `true` when it started; `false` when already running.
 */
static
bool
d_internal_timer_mutex_ops_start_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_start_at((struct dj_timer_mutex_us32*)_timer,
                                      (uint32_t)_now)
        : d_timer_mutex_ns64_start_at((struct dj_timer_mutex_ns64*)_timer,
                                      _now);
}

/**
 * @brief The mutex kind's stop_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _now    a reading of the timer's clock.
 * @return `true` when it stopped; `false` when not running.
 */
static
bool
d_internal_timer_mutex_ops_stop_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_stop_at((struct dj_timer_mutex_us32*)_timer,
                                     (uint32_t)_now)
        : d_timer_mutex_ns64_stop_at((struct dj_timer_mutex_ns64*)_timer,
                                     _now);
}

/**
 * @brief The mutex kind's elapsed_at.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in] _now    a reading of the timer's clock.
 * @return the time so far, the open interval to `_now` included.
 */
static
uint64_t
d_internal_timer_mutex_ops_elapsed_at(
    const void*          _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_elapsed_at(
              (const struct dj_timer_mutex_us32*)_timer,
              (uint32_t)_now)
        : d_timer_mutex_ns64_elapsed_at(
              (const struct dj_timer_mutex_ns64*)_timer,
              _now);
}

/**
 * @brief The mutex kind's running.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return whether an interval is open.
 */
static
bool
d_internal_timer_mutex_ops_running(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_running(
              (const struct dj_timer_mutex_us32*)_timer)
        : d_timer_mutex_ns64_running(
              (const struct dj_timer_mutex_ns64*)_timer);
}

/**
 * @brief The mutex kind's add.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _amount  the time to add.
 * @return whether the whole amount applied.
 *
 * An amount past a us32 timer's maximum is cut to it, and the cut reported.
 */
static
bool
d_internal_timer_mutex_ops_add(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    if (_type == D_COUNTER_U32)
    {
        const bool whole = (_amount <= UINT32_MAX);

        const bool moved = d_timer_mutex_us32_add(
                               (struct dj_timer_mutex_us32*)_timer,
                               whole ? (uint32_t)_amount : UINT32_MAX);

        return ( (moved) &&
                 (whole) );
    }

    return d_timer_mutex_ns64_add((struct dj_timer_mutex_ns64*)_timer,
                                  _amount);
}

/**
 * @brief The mutex kind's sub.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _amount  the time to remove.
 * @return whether the whole amount applied.
 *
 * An amount past a us32 timer's maximum is cut to it, and the cut reported.
 */
static
bool
d_internal_timer_mutex_ops_sub(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    if (_type == D_COUNTER_U32)
    {
        const bool whole = (_amount <= UINT32_MAX);

        const bool moved = d_timer_mutex_us32_sub(
                               (struct dj_timer_mutex_us32*)_timer,
                               whole ? (uint32_t)_amount : UINT32_MAX);

        return ( (moved) &&
                 (whole) );
    }

    return d_timer_mutex_ns64_sub((struct dj_timer_mutex_ns64*)_timer,
                                  _amount);
}

/**
 * @brief The mutex kind's reset.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 */
static
void
d_internal_timer_mutex_ops_reset(
    void*                _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        d_timer_mutex_us32_reset((struct dj_timer_mutex_us32*)_timer);
    }
    else
    {
        d_timer_mutex_ns64_reset((struct dj_timer_mutex_ns64*)_timer);
    }

    return;
}

/**
 * @brief The mutex kind's start, on its default clock.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return `true` when it started; `false` when already running.
 *
 * The typed function reads the clock, under the lock.
 */
static
bool
d_internal_timer_mutex_ops_start(
    void*                _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_start((struct dj_timer_mutex_us32*)_timer)
        : d_timer_mutex_ns64_start((struct dj_timer_mutex_ns64*)_timer);
}

/**
 * @brief The mutex kind's stop, on its default clock.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return `true` when it stopped; `false` when not running.
 *
 * The typed function reads the clock, under the lock.
 */
static
bool
d_internal_timer_mutex_ops_stop(
    void*                _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_stop((struct dj_timer_mutex_us32*)_timer)
        : d_timer_mutex_ns64_stop((struct dj_timer_mutex_ns64*)_timer);
}

/**
 * @brief The mutex kind's elapsed, on its default clock.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return the time so far.
 */
static
uint64_t
d_internal_timer_mutex_ops_elapsed(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_mutex_us32_elapsed(
              (const struct dj_timer_mutex_us32*)_timer)
        : d_timer_mutex_ns64_elapsed(
              (const struct dj_timer_mutex_ns64*)_timer);
}

const struct dj_timer_ops dj_timer_mutex_ops =
{
    d_internal_timer_mutex_ops_start_at,
    d_internal_timer_mutex_ops_stop_at,
    d_internal_timer_mutex_ops_elapsed_at,
    d_internal_timer_mutex_ops_running,
    d_internal_timer_mutex_ops_add,
    d_internal_timer_mutex_ops_sub,
    d_internal_timer_mutex_ops_reset,
    d_internal_timer_mutex_ops_start,
    d_internal_timer_mutex_ops_stop,
    d_internal_timer_mutex_ops_elapsed
};
