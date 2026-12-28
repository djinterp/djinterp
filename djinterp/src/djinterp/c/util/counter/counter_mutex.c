/*******************************************************************************
* djinterp [utility]                                             counter_mutex.c
*
* The guarded counters: each function locks, calls counter.h's function of the
* same name, and unlocks; a query copies the counter under the lock and
* answers from the copy. A query takes a const counter, but locking writes the
* mutex, so the lock is reached through a cast: the mutex is the counter's
* bookkeeping, not its value, and a guarded counter is never itself defined
* const.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/counter/counter_mutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/counter/counter_mutex.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"     // framework root
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // dj_mutex_t
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_ref
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// 1.  THE LOCK
//==============================================================================

/**
 * @brief Takes a guarded counter's lock, if it has one.
 *
 * @param[in] _lock   the counter's mutex; `NULL` takes nothing.
 * @param[in] _ready  whether that mutex was created.
 * @return the mutex, locked, or `NULL` when there is none to take or taking
 *         it failed; a `NULL` return holds no lock.
 */
static
dj_mutex_t*
d_internal_counter_mutex_take(
    const dj_mutex_t* _lock,
    bool              _ready
)
{
    dj_mutex_t* lock = (dj_mutex_t*)_lock;

    // only a ready counter has a lock to take
    if ( (!lock)    ||
         (!_ready)  ||
         (d_mutex_lock(lock) != D_MUTEX_SUCCESS) )
    {
        return NULL;
    }

    return lock;
}

// D_INTERNAL_COUNTER_MUTEX_TAKE
//   macro: the lock of a guarded counter that may be NULL.
#define D_INTERNAL_COUNTER_MUTEX_TAKE(COUNTER)                                \
    ( ((COUNTER) != NULL)                                                     \
      ? d_internal_counter_mutex_take(&(COUNTER)->lock,                       \
                                      (COUNTER)->ready)                       \
      : NULL )


//==============================================================================
// 2.  THE TYPED FUNCTIONS
//==============================================================================
//   init sets the counter before it makes the mutex, and `ready` last, so a
// failed init leaves a counter every function treats as not ready. destroy
// clears `ready` first, so nothing locks a mutex being destroyed by a caller
// who broke the precondition; that is a mitigation, not a guarantee.

// 2.1    Unbounded
//------------------------------------------------------------------------------
// D_INTERNAL_COUNTER_MUTEX_DEFINE_UNBOUNDED
//   macro: defines the unbounded mutex counter functions for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_MUTEX_DEFINE_UNBOUNDED(SFX, T, U, TYPE, CLASS)     \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_init(                                             \
        struct dj_counter_mutex_##SFX* _counter,                              \
        T                              _initial                               \
    )                                                                         \
    {                                                                         \
        if (!_counter)                                                        \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _counter->ready = false;                                              \
        d_counter_##SFX##_init(&_counter->counter,                            \
                               _initial);                                     \
                                                                              \
        /* the mutex last: it is the step that can fail */                    \
        if (d_mutex_init(&_counter->lock) != D_MUTEX_SUCCESS)                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _counter->ready = true;                                               \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_destroy(                                          \
        struct dj_counter_mutex_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        if ( (!_counter) ||                                                   \
             (!_counter->ready) )                                             \
        {                                                                     \
            return;                                                           \
        }                                                                     \
                                                                              \
        _counter->ready = false;                                              \
        (void)d_mutex_destroy(&_counter->lock);                               \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_add(                                              \
        struct dj_counter_mutex_##SFX* _counter,                              \
        U                              _amount                                \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_add(&_counter->counter,                \
                                           _amount);                          \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_sub(                                              \
        struct dj_counter_mutex_##SFX* _counter,                              \
        U                              _amount                                \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_sub(&_counter->counter,                \
                                           _amount);                          \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_snapshot(                                         \
        const struct dj_counter_mutex_##SFX* _counter,                        \
        struct dj_counter_##SFX*             _out                             \
    )                                                                         \
    {                                                                         \
        if (!_out)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            _out->initial = 0;                                                \
            _out->value   = 0;                                                \
                                                                              \
            return false;                                                     \
        }                                                                     \
                                                                              \
        *_out = _counter->counter;                                            \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge_counter(                                    \
        struct dj_counter_mutex_##SFX* _destination,                          \
        const struct dj_counter_##SFX* _source                                \
    )                                                                         \
    {                                                                         \
        if (!_source)                                                         \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_destination);       \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_merge(&_destination->counter,          \
                                             _source);                        \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge(                                            \
        struct dj_counter_mutex_##SFX*       _destination,                    \
        const struct dj_counter_mutex_##SFX* _source                          \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        /* the source under its lock, then the destination under its own */   \
        return ( (d_counter_mutex_##SFX##_snapshot(_source,                   \
                                                   &copy)) &&                 \
                 (d_counter_mutex_##SFX##_merge_counter(_destination,         \
                                                        &copy)) );            \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge_bounded(                                    \
        struct dj_counter_mutex_##SFX*                 _destination,          \
        const struct dj_counter_mutex_##SFX##_bounded* _source                \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        if (!d_counter_mutex_##SFX##_bounded_snapshot(_source,                \
                                                      &copy))                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_destination);       \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_merge_bounded(&_destination->counter,  \
                                                     &copy);                  \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_reset(                                            \
        struct dj_counter_mutex_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (lock)                                                             \
        {                                                                     \
            d_counter_##SFX##_reset(&_counter->counter);                      \
            (void)d_mutex_unlock(lock);                                       \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_value(                                            \
        const struct dj_counter_mutex_##SFX* _counter                         \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_mutex_##SFX##_snapshot(_counter,                      \
                                               &copy);                        \
                                                                              \
        return d_counter_##SFX##_value(&copy);                                \
    }                                                                         \
                                                                              \
    int64_t                                                                   \
    d_counter_mutex_##SFX##_delta(                                            \
        const struct dj_counter_mutex_##SFX* _counter                         \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_mutex_##SFX##_snapshot(_counter,                      \
                                               &copy);                        \
                                                                              \
        return d_counter_##SFX##_delta(&copy);                                \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_counter_mutex_##SFX##_compare(                                          \
        const struct dj_counter_mutex_##SFX* _a,                              \
        const struct dj_counter_mutex_##SFX* _b                               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX a = { 0, 0 };                                 \
        struct dj_counter_##SFX b = { 0, 0 };                                 \
                                                                              \
        /* one lock at a time */                                              \
        (void)d_counter_mutex_##SFX##_snapshot(_a,                            \
                                               &a);                           \
        (void)d_counter_mutex_##SFX##_snapshot(_b,                            \
                                               &b);                           \
                                                                              \
        return d_counter_##SFX##_compare(&a,                                  \
                                         &b);                                 \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_at_min(                                           \
        const struct dj_counter_mutex_##SFX* _counter                         \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_mutex_##SFX##_snapshot(_counter,                      \
                                               &copy);                        \
                                                                              \
        return d_counter_##SFX##_at_min(&copy);                               \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_at_max(                                           \
        const struct dj_counter_mutex_##SFX* _counter                         \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_mutex_##SFX##_snapshot(_counter,                      \
                                               &copy);                        \
                                                                              \
        return d_counter_##SFX##_at_max(&copy);                               \
    }                                                                         \
                                                                              \
    struct dj_counter_ref                                                     \
    d_counter_mutex_##SFX##_ref(                                              \
        struct dj_counter_mutex_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_ref ref = D_COUNTER_REF_NONE;                       \
                                                                              \
        ref.ops     = (_counter) ? &dj_counter_mutex_ops : NULL;               \
        ref.counter = _counter;                                               \
        ref.type    = (unsigned char)TYPE;                                    \
                                                                              \
        return ref;                                                           \
    }

// 2.2    Bounded
//------------------------------------------------------------------------------
//   A range counter.h's bounded init refuses leaves the counter zero-filled
// and not ready: there is nothing to guard, so no mutex is made.

// D_INTERNAL_COUNTER_MUTEX_DEFINE_BOUNDED
//   macro: defines the bounded mutex counter functions for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_MUTEX_DEFINE_BOUNDED(SFX, T, U, TYPE, CLASS)       \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_init(                                     \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        T                                        _initial,                    \
        T                                        _lower,                      \
        T                                        _upper                       \
    )                                                                         \
    {                                                                         \
        if (!_counter)                                                        \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _counter->ready = false;                                              \
                                                                              \
        if (!d_counter_##SFX##_bounded_init(&_counter->counter,               \
                                            _initial,                         \
                                            _lower,                           \
                                            _upper))                          \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        /* the mutex last: it is the step that can fail */                    \
        if (d_mutex_init(&_counter->lock) != D_MUTEX_SUCCESS)                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        _counter->ready = true;                                               \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_bounded_destroy(                                  \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        if ( (!_counter) ||                                                   \
             (!_counter->ready) )                                             \
        {                                                                     \
            return;                                                           \
        }                                                                     \
                                                                              \
        _counter->ready = false;                                              \
        (void)d_mutex_destroy(&_counter->lock);                               \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_add(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        U                                        _amount                      \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_bounded_add(&_counter->counter,        \
                                                   _amount);                  \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_sub(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        U                                        _amount                      \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_bounded_sub(&_counter->counter,        \
                                                   _amount);                  \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_snapshot(                                 \
        const struct dj_counter_mutex_##SFX##_bounded* _counter,              \
        struct dj_counter_##SFX##_bounded*             _out                   \
    )                                                                         \
    {                                                                         \
        if (!_out)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            _out->initial   = 0;                                              \
            _out->value     = 0;                                              \
            _out->lower_gap = 0;                                              \
            _out->upper_gap = 0;                                              \
                                                                              \
            return false;                                                     \
        }                                                                     \
                                                                              \
        *_out = _counter->counter;                                            \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge_counter(                            \
        struct dj_counter_mutex_##SFX##_bounded* _destination,                \
        const struct dj_counter_##SFX*           _source                      \
    )                                                                         \
    {                                                                         \
        if (!_source)                                                         \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_destination);       \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_bounded_merge_unbounded(               \
                         &_destination->counter,                              \
                         _source);                                            \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge(                                    \
        struct dj_counter_mutex_##SFX##_bounded*       _destination,          \
        const struct dj_counter_mutex_##SFX##_bounded* _source                \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        if (!d_counter_mutex_##SFX##_bounded_snapshot(_source,                \
                                                      &copy))                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_destination);       \
                                                                              \
        if (!lock)                                                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        bool whole = d_counter_##SFX##_bounded_merge(&_destination->counter,  \
                                                     &copy);                  \
        (void)d_mutex_unlock(lock);                                           \
                                                                              \
        return whole;                                                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge_unbounded(                          \
        struct dj_counter_mutex_##SFX##_bounded* _destination,                \
        const struct dj_counter_mutex_##SFX*     _source                      \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        return ( (d_counter_mutex_##SFX##_snapshot(_source,                   \
                                                   &copy)) &&                 \
                 (d_counter_mutex_##SFX##_bounded_merge_counter(_destination, \
                                                                &copy)) );    \
    }                                                                         \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_bounded_reset(                                    \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        dj_mutex_t* lock = D_INTERNAL_COUNTER_MUTEX_TAKE(_counter);           \
                                                                              \
        if (lock)                                                             \
        {                                                                     \
            d_counter_##SFX##_bounded_reset(&_counter->counter);              \
            (void)d_mutex_unlock(lock);                                       \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_value(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_value(&copy);                        \
    }                                                                         \
                                                                              \
    int64_t                                                                   \
    d_counter_mutex_##SFX##_bounded_delta(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_delta(&copy);                        \
    }                                                                         \
                                                                              \
    int                                                                       \
    d_counter_mutex_##SFX##_bounded_compare(                                  \
        const struct dj_counter_mutex_##SFX##_bounded* _a,                    \
        const struct dj_counter_mutex_##SFX##_bounded* _b                     \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded a = { 0, 0, 0, 0 };                 \
        struct dj_counter_##SFX##_bounded b = { 0, 0, 0, 0 };                 \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_a,                    \
                                                       &a);                   \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_b,                    \
                                                       &b);                   \
                                                                              \
        return d_counter_##SFX##_bounded_compare(&a,                          \
                                                 &b);                         \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_at_min(                                   \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_at_min(&copy);                       \
    }                                                                         \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_at_max(                                   \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_at_max(&copy);                       \
    }                                                                         \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_lower(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_lower(&copy);                        \
    }                                                                         \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_upper(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    )                                                                         \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(_counter,              \
                                                       &copy);                \
                                                                              \
        return d_counter_##SFX##_bounded_upper(&copy);                        \
    }                                                                         \
                                                                              \
    struct dj_counter_ref                                                     \
    d_counter_mutex_##SFX##_bounded_ref(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        struct dj_counter_ref ref = D_COUNTER_REF_NONE;                       \
                                                                              \
        ref.ops     = (_counter) ? &dj_counter_mutex_bounded_ops : NULL;       \
        ref.counter = _counter;                                               \
        ref.type    = (unsigned char)TYPE;                                    \
                                                                              \
        return ref;                                                           \
    }

D_COUNTER_TYPES(D_INTERNAL_COUNTER_MUTEX_DEFINE_UNBOUNDED)
D_COUNTER_TYPES(D_INTERNAL_COUNTER_MUTEX_DEFINE_BOUNDED)


//==============================================================================
// 3.  THE TABLES
//==============================================================================
//   each slot switches on the type to the typed function, the 64-bit amount
// cut to the type's maximum first; a type outside the enum does nothing and
// fails.

/**
 * @brief Cuts a 64-bit amount to the type's unsigned maximum.
 *
 * @param[in]  _type      the counter's type.
 * @param[in]  _amount    the amount.
 * @param[out] _is_whole  set to `false` when the amount was cut; not `NULL`.
 * @return the amount, at most the type's maximum.
 */
static
uint64_t
d_internal_counter_mutex_amount(
    enum dj_counter_type _type,
    uint64_t             _amount,
    bool*                _is_whole
)
{
    uint64_t most = d_internal_counter_umax64(_type);

    *_is_whole = (_amount <= most);

    return (*_is_whole) ? _amount : most;
}

// D_INTERNAL_COUNTER_MUTEX_TABLE
//   macro: one form's table, named TABLE, its functions named from NAME, and
// its switches' cases made by the MOVE, RESET and READ case macros.
#define D_INTERNAL_COUNTER_MUTEX_TABLE(NAME, TABLE, MOVE, RESET, READ)        \
                                                                              \
    static                                                                    \
    bool                                                                      \
    d_internal_counter_##NAME##_ops_move(                                     \
        void*                _counter,                                        \
        enum dj_counter_type _type,                                           \
        bool                 _is_up,                                          \
        uint64_t             _amount                                          \
    )                                                                         \
    {                                                                         \
        bool           whole  = false;                                        \
        const uint64_t amount = d_internal_counter_mutex_amount(_type,        \
                                                                _amount,      \
                                                                &whole);      \
        bool           moved  = false;                                        \
                                                                              \
        switch (_type)                                                        \
        {                                                                     \
            D_COUNTER_TYPES(MOVE)                                             \
                                                                              \
            default:                                                          \
                return false;                                                 \
        }                                                                     \
                                                                              \
        return ( (moved) &&                                                   \
                 (whole) );                                                   \
    }                                                                         \
                                                                              \
    static                                                                    \
    bool                                                                      \
    d_internal_counter_##NAME##_ops_add(                                      \
        void*                _counter,                                        \
        enum dj_counter_type _type,                                           \
        uint64_t             _amount                                          \
    )                                                                         \
    {                                                                         \
        return d_internal_counter_##NAME##_ops_move(_counter,                 \
                                                    _type,                    \
                                                    true,                     \
                                                    _amount);                 \
    }                                                                         \
                                                                              \
    static                                                                    \
    bool                                                                      \
    d_internal_counter_##NAME##_ops_sub(                                      \
        void*                _counter,                                        \
        enum dj_counter_type _type,                                           \
        uint64_t             _amount                                          \
    )                                                                         \
    {                                                                         \
        return d_internal_counter_##NAME##_ops_move(_counter,                 \
                                                    _type,                    \
                                                    false,                    \
                                                    _amount);                 \
    }                                                                         \
                                                                              \
    static                                                                    \
    void                                                                      \
    d_internal_counter_##NAME##_ops_reset(                                    \
        void*                _counter,                                        \
        enum dj_counter_type _type                                            \
    )                                                                         \
    {                                                                         \
        switch (_type)                                                        \
        {                                                                     \
            D_COUNTER_TYPES(RESET)                                            \
                                                                              \
            default:                                                          \
                break;                                                        \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    static                                                                    \
    struct dj_count                                                           \
    d_internal_counter_##NAME##_ops_read(                                     \
        const void*          _counter,                                        \
        enum dj_counter_type _type,                                           \
        bool                 _is_initial                                      \
    )                                                                         \
    {                                                                         \
        struct dj_count none = { 0u, false };                                 \
                                                                              \
        switch (_type)                                                        \
        {                                                                     \
            D_COUNTER_TYPES(READ)                                             \
                                                                              \
            default:                                                          \
                return none;                                                  \
        }                                                                     \
    }                                                                         \
                                                                              \
    static                                                                    \
    struct dj_count                                                           \
    d_internal_counter_##NAME##_ops_value(                                    \
        const void*          _counter,                                        \
        enum dj_counter_type _type                                            \
    )                                                                         \
    {                                                                         \
        return d_internal_counter_##NAME##_ops_read(_counter,                 \
                                                    _type,                    \
                                                    false);                   \
    }                                                                         \
                                                                              \
    static                                                                    \
    struct dj_count                                                           \
    d_internal_counter_##NAME##_ops_initial(                                  \
        const void*          _counter,                                        \
        enum dj_counter_type _type                                            \
    )                                                                         \
    {                                                                         \
        return d_internal_counter_##NAME##_ops_read(_counter,                 \
                                                    _type,                    \
                                                    true);                    \
    }                                                                         \
                                                                              \
    const struct dj_counter_ops TABLE =                                       \
    {                                                                         \
        d_internal_counter_##NAME##_ops_add,                                  \
        d_internal_counter_##NAME##_ops_sub,                                  \
        d_internal_counter_##NAME##_ops_reset,                                \
        d_internal_counter_##NAME##_ops_value,                                \
        d_internal_counter_##NAME##_ops_initial                               \
    };

// D_INTERNAL_COUNTER_MUTEX_CASE_MOVE
//   macro: an unbounded type's case of the move: its add or its sub.
#define D_INTERNAL_COUNTER_MUTEX_CASE_MOVE(SFX, T, U, TYPE, CLASS)            \
    case TYPE:                                                                \
        moved = _is_up                                                        \
            ? d_counter_mutex_##SFX##_add(                                    \
                  (struct dj_counter_mutex_##SFX*)_counter,                   \
                  (U)amount)                                                  \
            : d_counter_mutex_##SFX##_sub(                                    \
                  (struct dj_counter_mutex_##SFX*)_counter,                   \
                  (U)amount);                                                 \
        break;

// D_INTERNAL_COUNTER_MUTEX_CASE_RESET
//   macro: an unbounded type's case of the reset.
#define D_INTERNAL_COUNTER_MUTEX_CASE_RESET(SFX, T, U, TYPE, CLASS)           \
    case TYPE:                                                                \
        d_counter_mutex_##SFX##_reset(                                        \
            (struct dj_counter_mutex_##SFX*)_counter);                        \
        break;

// D_INTERNAL_COUNTER_MUTEX_CASE_READ
//   macro: an unbounded type's case of the read: its value or its
// start, from a snapshot taken under the lock.
#define D_INTERNAL_COUNTER_MUTEX_CASE_READ(SFX, T, U, TYPE, CLASS)            \
    case TYPE:                                                                \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_mutex_##SFX##_snapshot(                               \
            (const struct dj_counter_mutex_##SFX*)_counter,                   \
            &copy);                                                           \
                                                                              \
        return d_internal_counter_count64(                                    \
                   TYPE,                                                      \
                   d_internal_counter_load64(                                 \
                       _is_initial ? (const void*)&copy.initial               \
                                   : (const void*)&copy.value,                \
                       TYPE));                                                \
    }

// D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_MOVE
//   macro: a bounded type's case of the move: its add or its sub.
#define D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_MOVE(SFX, T, U, TYPE, CLASS)    \
    case TYPE:                                                                \
        moved = _is_up                                                        \
            ? d_counter_mutex_##SFX##_bounded_add(                            \
                  (struct dj_counter_mutex_##SFX##_bounded*)_counter,         \
                  (U)amount)                                                  \
            : d_counter_mutex_##SFX##_bounded_sub(                            \
                  (struct dj_counter_mutex_##SFX##_bounded*)_counter,         \
                  (U)amount);                                                 \
        break;

// D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_RESET
//   macro: a bounded type's case of the reset.
#define D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_RESET(SFX, T, U, TYPE, CLASS)   \
    case TYPE:                                                                \
        d_counter_mutex_##SFX##_bounded_reset(                                \
            (struct dj_counter_mutex_##SFX##_bounded*)_counter);              \
        break;

// D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_READ
//   macro: a bounded type's case of the read: its value or its start,
// from a snapshot taken under the lock.
#define D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_READ(SFX, T, U, TYPE, CLASS)    \
    case TYPE:                                                                \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_mutex_##SFX##_bounded_snapshot(                       \
            (const struct dj_counter_mutex_##SFX##_bounded*)_counter,         \
            &copy);                                                           \
                                                                              \
        return d_internal_counter_count64(                                    \
                   TYPE,                                                      \
                   d_internal_counter_load64(                                 \
                       _is_initial ? (const void*)&copy.initial               \
                                   : (const void*)&copy.value,                \
                       TYPE));                                                \
    }

D_INTERNAL_COUNTER_MUTEX_TABLE(mutex,
                               dj_counter_mutex_ops,
                               D_INTERNAL_COUNTER_MUTEX_CASE_MOVE,
                               D_INTERNAL_COUNTER_MUTEX_CASE_RESET,
                               D_INTERNAL_COUNTER_MUTEX_CASE_READ)
D_INTERNAL_COUNTER_MUTEX_TABLE(mutex_bounded,
                               dj_counter_mutex_bounded_ops,
                               D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_MOVE,
                               D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_RESET,
                               D_INTERNAL_COUNTER_MUTEX_BOUNDED_CASE_READ)
