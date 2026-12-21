/*******************************************************************************
* djinterp [utility]                                             counter_mutex.h
*
* The guarded counters: counter.h's counters, of every type and both forms,
* each behind a mutex. Every function takes the lock, calls counter.h's
* function of the same name on the guarded counter, and lets the lock go, so
* the two kinds cannot drift.
*   counter_atomic.h is the lock-free kind, and the one to reach for first. A
* mutex costs a lock per step but needs no atomic of the type's width, so this
* kind has every type wherever dmutex.h exists; and a caller that must hold a
* counter still across several steps can take a snapshot under one lock.
*   Set up, then share; stop sharing, then destroy. init creates the mutex and
* can fail; destroy releases it. Neither is thread-safe.
*
*   Merging two shared counters. A merge reads its source under the source's
* lock and adds to its destination under the destination's, one lock at a time,
* so two threads merging two counters into each other cannot deadlock, and a
* counter merged into itself adds its movement once.
*
* HOW TO USE
* ----------
*   Set it up, use it from any thread, and destroy it; setting up creates the
* lock and can fail.
*
*     struct dj_counter_mutex_i64 balance;
*
*     if (d_counter_mutex_i64_init(&balance, 0))
*     {
*         d_counter_mutex_i64_sub(&balance, 25);   // from any thread
*         d_counter_mutex_i64_destroy(&balance);
*     }
*
*   d_counter_mutex_<t>_snapshot copies it into a plain counter;
* d_counter_mutex_<t>_ref makes it any counter.
*
* OPTIONS
* -------
*   A counter's type, chosen by the struct; a bounded counter's range, given
* once to its init.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/counter/counter_mutex.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The unbounded guarded counters
    2.  The bounded guarded counters
    3.  The kind's tables (counter_mutex.c)
2.  THE TYPED FUNCTIONS (counter_mutex.c)
    -------------------------------------
    1.  Unbounded
    2.  Bounded
*/

#ifndef DJINTERP_C_UTIL_COUNTER_MUTEX_H
#define DJINTERP_C_UTIL_COUNTER_MUTEX_H 1

// djinterp
#include "../../djinterp.h"     // framework root
#include "../../sync/dmutex.h"  // dj_mutex_t
#include "./counter.h"          // the counters, D_COUNTER_TYPES
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int8_t to uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================
//   A guarded counter is counter.h's counter, the mutex that guards it, and
// whether that mutex was created. Touch `counter` only through the functions
// below once the counter is shared.

// 1.1    The unbounded guarded counters
//------------------------------------------------------------------------------
// dj_counter_mutex_u8
//   struct: an unbounded counter of uint8_t, guarded by a mutex.
struct dj_counter_mutex_u8
{
    struct dj_counter_u8  counter;  // the guarded counter
    dj_mutex_t            lock;     // held for every operation
    bool                  ready;    // whether `lock` was created
};

// dj_counter_mutex_i8
//   struct: an unbounded counter of int8_t, guarded by a mutex.
struct dj_counter_mutex_i8
{
    struct dj_counter_i8  counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_u16
//   struct: an unbounded counter of uint16_t, guarded by a mutex.
struct dj_counter_mutex_u16
{
    struct dj_counter_u16 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_i16
//   struct: an unbounded counter of int16_t, guarded by a mutex.
struct dj_counter_mutex_i16
{
    struct dj_counter_i16 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_u32
//   struct: an unbounded counter of uint32_t, guarded by a mutex.
struct dj_counter_mutex_u32
{
    struct dj_counter_u32 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_i32
//   struct: an unbounded counter of int32_t, guarded by a mutex.
struct dj_counter_mutex_i32
{
    struct dj_counter_i32 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_u64
//   struct: an unbounded counter of uint64_t, guarded by a mutex.
struct dj_counter_mutex_u64
{
    struct dj_counter_u64 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// dj_counter_mutex_i64
//   struct: an unbounded counter of int64_t, guarded by a mutex.
struct dj_counter_mutex_i64
{
    struct dj_counter_i64 counter;
    dj_mutex_t            lock;
    bool                  ready;
};

// 1.2    The bounded guarded counters
//------------------------------------------------------------------------------
// dj_counter_mutex_u8_bounded
//   struct: a bounded counter of uint8_t, guarded by a mutex.
struct dj_counter_mutex_u8_bounded
{
    struct dj_counter_u8_bounded  counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_i8_bounded
//   struct: a bounded counter of int8_t, guarded by a mutex.
struct dj_counter_mutex_i8_bounded
{
    struct dj_counter_i8_bounded  counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_u16_bounded
//   struct: a bounded counter of uint16_t, guarded by a mutex.
struct dj_counter_mutex_u16_bounded
{
    struct dj_counter_u16_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_i16_bounded
//   struct: a bounded counter of int16_t, guarded by a mutex.
struct dj_counter_mutex_i16_bounded
{
    struct dj_counter_i16_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_u32_bounded
//   struct: a bounded counter of uint32_t, guarded by a mutex.
struct dj_counter_mutex_u32_bounded
{
    struct dj_counter_u32_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_i32_bounded
//   struct: a bounded counter of int32_t, guarded by a mutex.
struct dj_counter_mutex_i32_bounded
{
    struct dj_counter_i32_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_u64_bounded
//   struct: a bounded counter of uint64_t, guarded by a mutex.
struct dj_counter_mutex_u64_bounded
{
    struct dj_counter_u64_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// dj_counter_mutex_i64_bounded
//   struct: a bounded counter of int64_t, guarded by a mutex.
struct dj_counter_mutex_i64_bounded
{
    struct dj_counter_i64_bounded counter;
    dj_mutex_t                    lock;
    bool                          ready;
};

// 1.3    The kind's tables (counter_mutex.c)
//------------------------------------------------------------------------------
// dj_counter_mutex_ops
//   constant: the unbounded guarded counters' operations.
extern const struct dj_counter_ops dj_counter_mutex_ops;

// dj_counter_mutex_bounded_ops
//   constant: the bounded guarded counters' operations.
extern const struct dj_counter_ops dj_counter_mutex_bounded_ops;


//==============================================================================
// 2.  THE TYPED FUNCTIONS (counter_mutex.c)
//==============================================================================
//   declared from D_COUNTER_TYPES, for each type <t>. counter.h's contracts,
// function for function: NULL is accepted everywhere, an operation on NULL
// does nothing and fails, and a query answers as a zero-filled counter would.
// A counter whose init failed, or that was destroyed, is not ready, and is
// treated as NULL. init and destroy are not thread-safe; every other function
// is.

// 2.1    Unbounded
//------------------------------------------------------------------------------
//   d_counter_mutex_<t>_init(counter, initial)  set at `initial`, and create
//                                               the lock; false when it could
//                                               not be created
//   d_counter_mutex_<t>_destroy(counter)        release the lock
//   d_counter_mutex_<t>_add, _sub, _reset, _value, _delta, _compare, _at_min,
//   _at_max                                     counter.h's, under the lock
//   d_counter_mutex_<t>_merge(counter, source)  a guarded source's movement
//   d_counter_mutex_<t>_merge_bounded(counter, source)
//                                               a bounded guarded one's
//   d_counter_mutex_<t>_merge_counter(counter, source)
//                                               a plain counter's
//   d_counter_mutex_<t>_snapshot(counter, out)  a plain copy, under one lock;
//                                               false, and a zero-filled
//                                               copy, for NULL
//   d_counter_mutex_<t>_ref(counter)            any-counter reference

// D_INTERNAL_COUNTER_MUTEX_DECLARE_UNBOUNDED
//   macro: declares the unbounded functions above for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_MUTEX_DECLARE_UNBOUNDED(SFX, T, U, TYPE, CLASS)    \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_init(                                             \
        struct dj_counter_mutex_##SFX* _counter,                              \
        T                              _initial                               \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_destroy(                                          \
        struct dj_counter_mutex_##SFX* _counter                               \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_add(                                              \
        struct dj_counter_mutex_##SFX* _counter,                              \
        U                              _amount                                \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_sub(                                              \
        struct dj_counter_mutex_##SFX* _counter,                              \
        U                              _amount                                \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge(                                            \
        struct dj_counter_mutex_##SFX*       _destination,                    \
        const struct dj_counter_mutex_##SFX* _source                          \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge_bounded(                                    \
        struct dj_counter_mutex_##SFX*                 _destination,          \
        const struct dj_counter_mutex_##SFX##_bounded* _source                \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_merge_counter(                                    \
        struct dj_counter_mutex_##SFX* _destination,                          \
        const struct dj_counter_##SFX* _source                                \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_reset(                                            \
        struct dj_counter_mutex_##SFX* _counter                               \
    );                                                                        \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_value(                                            \
        const struct dj_counter_mutex_##SFX* _counter                         \
    );                                                                        \
                                                                              \
    int64_t                                                                   \
    d_counter_mutex_##SFX##_delta(                                            \
        const struct dj_counter_mutex_##SFX* _counter                         \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_counter_mutex_##SFX##_compare(                                          \
        const struct dj_counter_mutex_##SFX* _a,                              \
        const struct dj_counter_mutex_##SFX* _b                               \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_at_min(                                           \
        const struct dj_counter_mutex_##SFX* _counter                         \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_at_max(                                           \
        const struct dj_counter_mutex_##SFX* _counter                         \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_snapshot(                                         \
        const struct dj_counter_mutex_##SFX* _counter,                        \
        struct dj_counter_##SFX*             _out                             \
    );                                                                        \
                                                                              \
    struct dj_counter_ref                                                     \
    d_counter_mutex_##SFX##_ref(                                              \
        struct dj_counter_mutex_##SFX* _counter                               \
    );

// 2.2    Bounded
//------------------------------------------------------------------------------
//   d_counter_mutex_<t>_bounded_init(counter, initial, lower, upper)
//                                    set, held in [lower, upper], and create
//                                    the lock; false when counter.h's bounded
//                                    init refuses the range, or the lock could
//                                    not be created
//   d_counter_mutex_<t>_bounded_destroy, _add, _sub, _reset, _value, _delta,
//   _compare, _at_min, _at_max, _lower, _upper, _snapshot, _ref
//                                    as the unbounded, on counter.h's bounded
//                                    counter
//   d_counter_mutex_<t>_bounded_merge(counter, source)
//                                    a bounded guarded source's movement
//   d_counter_mutex_<t>_bounded_merge_unbounded(counter, source)
//                                    an unbounded guarded one's
//   d_counter_mutex_<t>_bounded_merge_counter(counter, source)
//                                    a plain unbounded counter's

// D_INTERNAL_COUNTER_MUTEX_DECLARE_BOUNDED
//   macro: declares the bounded functions above for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_MUTEX_DECLARE_BOUNDED(SFX, T, U, TYPE, CLASS)      \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_init(                                     \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        T                                        _initial,                    \
        T                                        _lower,                      \
        T                                        _upper                       \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_bounded_destroy(                                  \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_add(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        U                                        _amount                      \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_sub(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter,                    \
        U                                        _amount                      \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge(                                    \
        struct dj_counter_mutex_##SFX##_bounded*       _destination,          \
        const struct dj_counter_mutex_##SFX##_bounded* _source                \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge_unbounded(                          \
        struct dj_counter_mutex_##SFX##_bounded* _destination,                \
        const struct dj_counter_mutex_##SFX*     _source                      \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_merge_counter(                            \
        struct dj_counter_mutex_##SFX##_bounded* _destination,                \
        const struct dj_counter_##SFX*           _source                      \
    );                                                                        \
                                                                              \
    void                                                                      \
    d_counter_mutex_##SFX##_bounded_reset(                                    \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    );                                                                        \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_value(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    int64_t                                                                   \
    d_counter_mutex_##SFX##_bounded_delta(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    int                                                                       \
    d_counter_mutex_##SFX##_bounded_compare(                                  \
        const struct dj_counter_mutex_##SFX##_bounded* _a,                    \
        const struct dj_counter_mutex_##SFX##_bounded* _b                     \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_at_min(                                   \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_at_max(                                   \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_lower(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    T                                                                         \
    d_counter_mutex_##SFX##_bounded_upper(                                    \
        const struct dj_counter_mutex_##SFX##_bounded* _counter               \
    );                                                                        \
                                                                              \
    bool                                                                      \
    d_counter_mutex_##SFX##_bounded_snapshot(                                 \
        const struct dj_counter_mutex_##SFX##_bounded* _counter,              \
        struct dj_counter_##SFX##_bounded*             _out                   \
    );                                                                        \
                                                                              \
    struct dj_counter_ref                                                     \
    d_counter_mutex_##SFX##_bounded_ref(                                      \
        struct dj_counter_mutex_##SFX##_bounded* _counter                     \
    );

D_COUNTER_TYPES(D_INTERNAL_COUNTER_MUTEX_DECLARE_UNBOUNDED)
D_COUNTER_TYPES(D_INTERNAL_COUNTER_MUTEX_DECLARE_BOUNDED)

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COUNTER_MUTEX_H
