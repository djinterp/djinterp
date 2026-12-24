/*******************************************************************************
* djinterp [utility]                                              timer_atomic.c
*
* The atomic timers. Every change is a loop: load the state word, work out the
* next one, and publish it with one compare-and-swap, retrying from whatever
* another thread left. A change that leaves the word as it was publishes
* nothing. The arithmetic is modulo the half range, in the timer's own
* unsigned type, so the readings may wrap as the plain timers' do.
*   A plain start or stop reads the clock inside its loop, after the load the
* swap compares, and again after a failed swap: a reading taken before the
* load could be older than an interval another thread opened since, and
* closing that interval at it would wrap the time by nearly the half range.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/timer/timer_atomic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/timer/timer_atomic.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ref
#include "../../../../../inc/djinterp/env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_type
#include "../../../../../inc/djinterp/c/sync/datomic.h"  // d_atomic_compare_exchange_weak_uint32
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t,
                                                          // UINT32_MAX


//==============================================================================
// 1.  THE TYPED FUNCTIONS
//==============================================================================
//   in a state word `seen`, bit 0 is whether the timer runs and the bits above
// it are v; MOST is the most v holds, and the mask that takes a sum or a
// difference modulo the half range.

// 1.1    Plain
//------------------------------------------------------------------------------
// D_INTERNAL_TIMER_ATOMIC_DEFINE
//   macro: defines the atomic timer functions for one row of
// D_TIMER_ATOMIC_TYPES.
#define D_INTERNAL_TIMER_ATOMIC_DEFINE(SFX, U, TYPE, CLASS, CLOCK, MOST)      \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_init(                                              \
        struct dj_timer_atomic_##SFX* _timer                                  \
    )                                                                         \
    {                                                                         \
        if (_timer)                                                           \
        {                                                                     \
            d_atomic_init_uint##CLASS(&_timer->state,                         \
                                      (U)0);                                  \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    /* opens an interval: at `_now`, or with `_read` at the clock */          \
    static                                                                    \
    bool                                                                      \
    d_internal_timer_atomic_##SFX##_open(                                     \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        bool                          _read,                                  \
        U                             _now                                    \
    )                                                                         \
    {                                                                         \
        U next = 0;                                                           \
        U now  = 0;                                                           \
                                                                              \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        do                                                                    \
        {                                                                     \
            /* already running: a second start is a no-op, and fails */       \
            if (seen & 1u)                                                    \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
                                                                              \
            /* the reading, after the load; again after each failed swap */   \
            now = (_read) ? (U)CLOCK() : _now;                                \
                                                                              \
            /* v becomes the time so far less the reading */                  \
            next = (U)((U)((U)((U)(seen >> 1) - now) & MOST) << 1) | (U)1u;   \
        } while (!d_atomic_compare_exchange_weak_uint##CLASS(&_timer->state,  \
                                                             &seen,           \
                                                             next));          \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    /* the interval closed, its reading taken as the opening's is */          \
    static                                                                    \
    bool                                                                      \
    d_internal_timer_atomic_##SFX##_close(                                    \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        bool                          _read,                                  \
        U                             _now                                    \
    )                                                                         \
    {                                                                         \
        U next = 0;                                                           \
        U now  = 0;                                                           \
                                                                              \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        do                                                                    \
        {                                                                     \
            /* not running: nothing to close */                               \
            if (!(seen & 1u))                                                 \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
                                                                              \
            /* the reading, after the load; again after each failed swap */   \
            now = (_read) ? (U)CLOCK() : _now;                                \
                                                                              \
            /* v becomes the time so far: v plus the reading */               \
            next = (U)((U)((U)((U)(seen >> 1) + now) & MOST) << 1);           \
        } while (!d_atomic_compare_exchange_weak_uint##CLASS(&_timer->state,  \
                                                             &seen,           \
                                                             next));          \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_start_at(                                          \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _now                                    \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (d_internal_timer_atomic_##SFX##_open(_timer,                \
                                                       false,                 \
                                                       _now)) );              \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_start(                                             \
        struct dj_timer_atomic_##SFX* _timer                                  \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (d_internal_timer_atomic_##SFX##_open(_timer,                \
                                                       true,                  \
                                                       (U)0)) );              \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_stop_at(                                           \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _now                                    \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (d_internal_timer_atomic_##SFX##_close(_timer,               \
                                                        false,                \
                                                        _now)) );             \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_stop(                                              \
        struct dj_timer_atomic_##SFX* _timer                                  \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (d_internal_timer_atomic_##SFX##_close(_timer,               \
                                                        true,                 \
                                                        (U)0)) );             \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_elapsed_at(                                        \
        const struct dj_timer_atomic_##SFX* _timer,                           \
        U                                   _now                              \
    )                                                                         \
    {                                                                         \
        if (!_timer)                                                          \
        {                                                                     \
            return 0;                                                         \
        }                                                                     \
                                                                              \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        return (seen & 1u) ? (U)((U)((U)(seen >> 1) + _now) & MOST)           \
                           : (U)(seen >> 1);                                  \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_elapsed(                                           \
        const struct dj_timer_atomic_##SFX* _timer                            \
    )                                                                         \
    {                                                                         \
        if (!_timer)                                                          \
        {                                                                     \
            return 0;                                                         \
        }                                                                     \
                                                                              \
        /* one load; the clock only when an interval is open */               \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        return (seen & 1u) ? (U)((U)((U)(seen >> 1) + (U)CLOCK()) & MOST)     \
                           : (U)(seen >> 1);                                  \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_running(                                           \
        const struct dj_timer_atomic_##SFX* _timer                            \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 ((d_atomic_load_uint##CLASS(&_timer->state) & 1u) != 0u) );  \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_add(                                               \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _amount                                 \
    )                                                                         \
    {                                                                         \
        const U amount = (_amount <= MOST) ? _amount : MOST;                  \
        U       next   = 0;                                                   \
        bool    whole  = false;                                               \
                                                                              \
        if (!_timer)                                                          \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        for (;;)                                                              \
        {                                                                     \
            U v = (U)(seen >> 1);                                             \
                                                                              \
            whole = (_amount <= MOST);                                        \
                                                                              \
            if (seen & 1u)                                                    \
            {                                                                 \
                /* running: the whole moves, modulo the range */              \
                next = (U)((U)((U)(v + amount) & MOST) << 1) | (U)1u;         \
            }                                                                 \
            else if (amount <= (U)(MOST - v))                                 \
            {                                                                 \
                next = (U)((U)(v + amount) << 1);                             \
            }                                                                 \
            else                                                              \
            {                                                                 \
                /* stopped: held at the most it holds */                      \
                next  = (U)((U)MOST << 1);                                    \
                whole = false;                                                \
            }                                                                 \
                                                                              \
            if ( (next == seen) ||                                            \
                 d_atomic_compare_exchange_weak_uint##CLASS(&_timer->state,   \
                                                            &seen,            \
                                                            next) )           \
            {                                                                 \
                return whole;                                                 \
            }                                                                 \
        }                                                                     \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_sub(                                               \
        struct dj_timer_atomic_##SFX* _timer,                                 \
        U                             _amount                                 \
    )                                                                         \
    {                                                                         \
        const U amount = (_amount <= MOST) ? _amount : MOST;                  \
        U       next   = 0;                                                   \
        bool    whole  = false;                                               \
                                                                              \
        if (!_timer)                                                          \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        U seen = d_atomic_load_uint##CLASS(&_timer->state);                   \
                                                                              \
        for (;;)                                                              \
        {                                                                     \
            U v = (U)(seen >> 1);                                             \
                                                                              \
            whole = (_amount <= MOST);                                        \
                                                                              \
            if (seen & 1u)                                                    \
            {                                                                 \
                /* running: the whole moves, modulo the range */              \
                next = (U)((U)((U)(v - amount) & MOST) << 1) | (U)1u;         \
            }                                                                 \
            else if (amount <= v)                                             \
            {                                                                 \
                next = (U)((U)(v - amount) << 1);                             \
            }                                                                 \
            else                                                              \
            {                                                                 \
                /* stopped: held at zero */                                   \
                next  = 0;                                                    \
                whole = false;                                                \
            }                                                                 \
                                                                              \
            if ( (next == seen) ||                                            \
                 d_atomic_compare_exchange_weak_uint##CLASS(&_timer->state,   \
                                                            &seen,            \
                                                            next) )           \
            {                                                                 \
                return whole;                                                 \
            }                                                                 \
        }                                                                     \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge(                                             \
        struct dj_timer_atomic_##SFX*       _destination,                     \
        const struct dj_timer_atomic_##SFX* _source                           \
    )                                                                         \
    {                                                                         \
        /* the source is read once, before the destination moves */           \
        return ( (_destination)  &&                                           \
                 (_source)       &&                                           \
                 (d_timer_atomic_##SFX##_add(                                 \
                      _destination,                                           \
                      d_timer_atomic_##SFX##_elapsed(_source))) );            \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_timer(                                       \
        struct dj_timer_atomic_##SFX* _destination,                           \
        const struct dj_timer_##SFX*  _source                                 \
    )                                                                         \
    {                                                                         \
        return ( (_destination)  &&                                           \
                 (_source)       &&                                           \
                 (d_timer_atomic_##SFX##_add(                                 \
                      _destination,                                           \
                      d_timer_##SFX##_elapsed(_source))) );                   \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_at(                                          \
        struct dj_timer_atomic_##SFX*       _destination,                     \
        const struct dj_timer_atomic_##SFX* _source,                          \
        U                                   _now                              \
    )                                                                         \
    {                                                                         \
        return ( (_destination)  &&                                           \
                 (_source)       &&                                           \
                 (d_timer_atomic_##SFX##_add(                                 \
                      _destination,                                           \
                      d_timer_atomic_##SFX##_elapsed_at(_source,              \
                                                        _now))) );            \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_merge_timer_at(                                    \
        struct dj_timer_atomic_##SFX* _destination,                           \
        const struct dj_timer_##SFX*  _source,                                \
        U                             _now                                    \
    )                                                                         \
    {                                                                         \
        return ( (_destination)  &&                                           \
                 (_source)       &&                                           \
                 (d_timer_atomic_##SFX##_add(                                 \
                      _destination,                                           \
                      d_timer_##SFX##_elapsed_at(_source,                     \
                                                 _now))) );                   \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_timer_atomic_##SFX##_compare_at(                                        \
        const struct dj_timer_atomic_##SFX* _a,                               \
        const struct dj_timer_atomic_##SFX* _b,                               \
        U                                   _now                              \
    )                                                                         \
    {                                                                         \
        U a = d_timer_atomic_##SFX##_elapsed_at(_a,                           \
                                                _now);                        \
        U b = d_timer_atomic_##SFX##_elapsed_at(_b,                           \
                                                _now);                        \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_reset(                                             \
        struct dj_timer_atomic_##SFX* _timer                                  \
    )                                                                         \
    {                                                                         \
        if (_timer)                                                           \
        {                                                                     \
            d_atomic_store_uint##CLASS(&_timer->state,                        \
                                       (U)0);                                 \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_timer_atomic_##SFX##_compare(                                           \
        const struct dj_timer_atomic_##SFX* _a,                               \
        const struct dj_timer_atomic_##SFX* _b                                \
    )                                                                         \
    {                                                                         \
        U a = d_timer_atomic_##SFX##_elapsed(_a);                             \
        U b = d_timer_atomic_##SFX##_elapsed(_b);                             \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_atomic_##SFX##_ref(                                               \
        struct dj_timer_atomic_##SFX* _timer                                  \
    )                                                                         \
    {                                                                         \
        struct dj_timer_ref ref = D_TIMER_REF_NONE;                           \
                                                                              \
        ref.ops   = (_timer) ? &dj_timer_atomic_ops : NULL;                    \
        ref.timer = _timer;                                                   \
        ref.type  = (unsigned char)TYPE;                                      \
                                                                              \
        return ref;                                                           \
    }

// 1.2    Limited
//------------------------------------------------------------------------------
// D_INTERNAL_TIMER_ATOMIC_DEFINE_LIMITED
//   macro: defines the limited atomic timer functions for one row of
// D_TIMER_ATOMIC_TYPES.
#define D_INTERNAL_TIMER_ATOMIC_DEFINE_LIMITED(SFX, U, TYPE, CLASS, CLOCK,    \
                                               MOST)                          \
                                                                              \
    void                                                                      \
    d_timer_atomic_##SFX##_limited_init(                                      \
        struct dj_timer_atomic_##SFX##_limited* _timer,                       \
        U                                       _limit                        \
    )                                                                         \
    {                                                                         \
        if (_timer)                                                           \
        {                                                                     \
            d_timer_atomic_##SFX##_init(&_timer->base);                       \
            _timer->limit_gap = (_limit <= MOST) ? (U)(MOST - _limit) : (U)0; \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_limit(                                     \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    )                                                                         \
    {                                                                         \
        return (U)(MOST - ((_timer) ? _timer->limit_gap : (U)0));             \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_limited_expired_at(                                \
        const struct dj_timer_atomic_##SFX##_limited* _timer,                 \
        U                                             _now                    \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (( d_timer_atomic_##SFX##_elapsed_at(&_timer->base,          \
                                                      _now)                   \
                    >= d_timer_atomic_##SFX##_limited_limit(_timer) )) );     \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_timer_atomic_##SFX##_limited_expired(                                   \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    )                                                                         \
    {                                                                         \
        return ( (_timer) &&                                                  \
                 (( d_timer_atomic_##SFX##_elapsed(&_timer->base)             \
                    >= d_timer_atomic_##SFX##_limited_limit(_timer) )) );     \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_remaining_at(                              \
        const struct dj_timer_atomic_##SFX##_limited* _timer,                 \
        U                                             _now                    \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_atomic_##SFX##_limited_limit(_timer);             \
        U elapsed = (_timer)                                                  \
                        ? d_timer_atomic_##SFX##_elapsed_at(&_timer->base,    \
                                                            _now)             \
                        : (U)0;                                               \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    U                                                                         \
    d_timer_atomic_##SFX##_limited_remaining(                                 \
        const struct dj_timer_atomic_##SFX##_limited* _timer                  \
    )                                                                         \
    {                                                                         \
        U limit   = d_timer_atomic_##SFX##_limited_limit(_timer);             \
        U elapsed = (_timer) ? d_timer_atomic_##SFX##_elapsed(&_timer->base)  \
                             : (U)0;                                          \
                                                                              \
        return (elapsed < limit) ? (U)(limit - elapsed) : (U)0;               \
    }                                                                         \
                                                                              \
    struct dj_timer_ref                                                       \
    d_timer_atomic_##SFX##_limited_ref(                                       \
        struct dj_timer_atomic_##SFX##_limited* _timer                        \
    )                                                                         \
    {                                                                         \
        return d_timer_atomic_##SFX##_ref((_timer) ? &_timer->base : NULL);   \
    }

D_TIMER_ATOMIC_TYPES(D_INTERNAL_TIMER_ATOMIC_DEFINE)
D_TIMER_ATOMIC_TYPES(D_INTERNAL_TIMER_ATOMIC_DEFINE_LIMITED)


//==============================================================================
// 2.  THE TABLE
//==============================================================================
//   each slot calls the typed function of the reference's width; a width this
// build has no atomic for does nothing and fails. A 64-bit amount is cut to
// the width's maximum first, and the cut reported. The plain forms' slots
// read the clock inside the compare-and-swap loop, as the typed functions do.

// D_INTERNAL_TIMER_ATOMIC_NS64
//   macro: EXPR where this build has the ns64 atomic timer, NONE where it
// does not.
#if D_ENV_HAS_LONG_LONG
    #define D_INTERNAL_TIMER_ATOMIC_NS64(EXPR, NONE)  EXPR
#else
    #define D_INTERNAL_TIMER_ATOMIC_NS64(EXPR, NONE)  NONE
#endif

/**
 * @brief The atomic kind's start_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _now    a reading of the timer's clock.
 * @return `true` when it started; `false` when already running.
 *
 * A width this build has no atomic for does nothing and fails.
 */
static
bool
d_internal_timer_atomic_ops_start_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_start_at(
                   (struct dj_timer_atomic_us32*)_timer,
                   (uint32_t)_now);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_start_at(
                   (struct dj_timer_atomic_ns64*)_timer,
                   _now),
               ((void)_timer, (void)_now, false));
}

/**
 * @brief The atomic kind's stop_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _now    a reading of the timer's clock.
 * @return `true` when it stopped; `false` when not running.
 *
 * A width this build has no atomic for does nothing and fails.
 */
static
bool
d_internal_timer_atomic_ops_stop_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_stop_at(
                   (struct dj_timer_atomic_us32*)_timer,
                   (uint32_t)_now);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_stop_at(
                   (struct dj_timer_atomic_ns64*)_timer,
                   _now),
               ((void)_timer, (void)_now, false));
}

/**
 * @brief The atomic kind's elapsed_at.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in] _now    a reading of the timer's clock.
 * @return the time so far, the open interval to `_now` included.
 */
static
uint64_t
d_internal_timer_atomic_ops_elapsed_at(
    const void*          _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_elapsed_at(
                   (const struct dj_timer_atomic_us32*)_timer,
                   (uint32_t)_now);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_elapsed_at(
                   (const struct dj_timer_atomic_ns64*)_timer,
                   _now),
               ((void)_timer, (void)_now, 0u));
}

/**
 * @brief The atomic kind's running.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return whether an interval is open.
 */
static
bool
d_internal_timer_atomic_ops_running(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_running(
                   (const struct dj_timer_atomic_us32*)_timer);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_running(
                   (const struct dj_timer_atomic_ns64*)_timer),
               ((void)_timer, false));
}

/**
 * @brief The atomic kind's add and sub.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _is_up   `true` for add, `false` for sub.
 * @param[in]     _amount  the time to add or remove.
 * @return whether the whole amount applied.
 *
 * An amount past a us32 timer's maximum is cut to it, and the cut reported.
 */
static
bool
d_internal_timer_atomic_ops_move(
    void*                _timer,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint64_t             _amount
)
{
    if (_type == D_COUNTER_U32)
    {
        const bool     whole  = (_amount <= UINT32_MAX);
        const uint32_t amount = whole ? (uint32_t)_amount : UINT32_MAX;

        const bool moved = ( _is_up
                             ? d_timer_atomic_us32_add(
                                   (struct dj_timer_atomic_us32*)_timer,
                                   amount)
                             : d_timer_atomic_us32_sub(
                                   (struct dj_timer_atomic_us32*)_timer,
                                   amount) );

        return ( (moved) &&
                 (whole) );
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               ( _is_up
                 ? d_timer_atomic_ns64_add(
                       (struct dj_timer_atomic_ns64*)_timer,
                       _amount)
                 : d_timer_atomic_ns64_sub(
                       (struct dj_timer_atomic_ns64*)_timer,
                       _amount) ),
               ((void)_timer, (void)_is_up, (void)_amount, false));
}

/**
 * @brief The atomic kind's add.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _amount  the time to add.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_timer_atomic_ops_add(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_timer_atomic_ops_move(_timer,
                                            _type,
                                            true,
                                            _amount);
}

/**
 * @brief The atomic kind's sub.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @param[in]     _amount  the time to remove.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_timer_atomic_ops_sub(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_timer_atomic_ops_move(_timer,
                                            _type,
                                            false,
                                            _amount);
}

/**
 * @brief The atomic kind's reset.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 */
static
void
d_internal_timer_atomic_ops_reset(
    void*                _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        d_timer_atomic_us32_reset((struct dj_timer_atomic_us32*)_timer);

        return;
    }

    D_INTERNAL_TIMER_ATOMIC_NS64(
        d_timer_atomic_ns64_reset((struct dj_timer_atomic_ns64*)_timer),
        (void)_timer);

    return;
}

/**
 * @brief The atomic kind's start, on its default clock.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return `true` when it started; `false` when already running.
 *
 * The typed function reads the clock, inside its compare-and-swap loop.
 */
static
bool
d_internal_timer_atomic_ops_start(
    void*                _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_start(
                   (struct dj_timer_atomic_us32*)_timer);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_start(
                   (struct dj_timer_atomic_ns64*)_timer),
               ((void)_timer, false));
}

/**
 * @brief The atomic kind's stop, on its default clock.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return `true` when it stopped; `false` when not running.
 *
 * The typed function reads the clock, inside its compare-and-swap loop.
 */
static
bool
d_internal_timer_atomic_ops_stop(
    void*                _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_stop(
                   (struct dj_timer_atomic_us32*)_timer);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_stop(
                   (struct dj_timer_atomic_ns64*)_timer),
               ((void)_timer, false));
}

/**
 * @brief The atomic kind's elapsed, on its default clock.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width: D_COUNTER_U32 or D_COUNTER_U64.
 * @return the time so far.
 */
static
uint64_t
d_internal_timer_atomic_ops_elapsed(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        return d_timer_atomic_us32_elapsed(
                   (const struct dj_timer_atomic_us32*)_timer);
    }

    return D_INTERNAL_TIMER_ATOMIC_NS64(
               d_timer_atomic_ns64_elapsed(
                   (const struct dj_timer_atomic_ns64*)_timer),
               ((void)_timer, 0u));
}

const struct dj_timer_ops dj_timer_atomic_ops =
{
    d_internal_timer_atomic_ops_start_at,
    d_internal_timer_atomic_ops_stop_at,
    d_internal_timer_atomic_ops_elapsed_at,
    d_internal_timer_atomic_ops_running,
    d_internal_timer_atomic_ops_add,
    d_internal_timer_atomic_ops_sub,
    d_internal_timer_atomic_ops_reset,
    d_internal_timer_atomic_ops_start,
    d_internal_timer_atomic_ops_stop,
    d_internal_timer_atomic_ops_elapsed
};
