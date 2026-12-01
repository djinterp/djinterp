/*******************************************************************************
* djinterp [c][utility]                                         counter_atomic.h
*
* The atomic counters: counter.h's counters, of the same types and the same
* two forms, safe to share between threads without a lock. The value is held
* in an atomic of the type's width, and every step is one compare-and-swap.
*   The start and a bounded counter's bounds are set by init, before the
* counter is shared; after that only the value moves, which is what lets a
* step be one CAS. A step is counter.h's own arithmetic, so an atomic counter
* saturates exactly as a plain one does. counter_mutex.h is the locked kind,
* for a caller that must hold a counter still across several steps.
*
* ONE MASTER PER CLASS, TYPED WRAPPERS
* ------------------------------------
*   As in counter.h: the compare-and-swap loop is written once per arithmetic
* class, in counter_atomic.c, and each typed function is a static inline
* wrapper that passes its type as a constant. A query copies the counter into
* a plain one with one atomic load, and answers with counter.h's function.
*
* THE LAYOUT IS COUNTER.H'S
* -------------------------
*   An atomic counter is {initial, value} or {initial, value, lower_gap,
* upper_gap}, as a plain one is, with the value an atomic of the type's
* unsigned type. A signed counter's value is stored as its bits, which is how
* counter.h's masters read it too.
*
* MERGING ACROSS THE KINDS
* ------------------------
*   A thread may count in a plain counter and merge it into a shared atomic one
* when it finishes (d_counter_atomic_<t>_merge_counter): one CAS per merge,
* rather than one per count. d_counter_ref_merge merges any counter into any
* other, of any type and kind.
*
* HOW TO USE
* ----------
*   Set it up once, then share it; every step is one compare-and-swap.
*
*     struct dj_counter_atomic_u32 hits;
*
*     d_counter_atomic_u32_init(&hits, 0);
*     d_counter_atomic_u32_add(&hits, 1);      // from any thread
*
*   A counter of static storage is zero-filled, and so at 0 already. A thread
* that counts a lot may keep a plain counter and merge it once:
*
*     struct dj_counter_u32 mine = { 0 };
*
*     d_counter_u32_add(&mine, 1);             // many times, this thread only
*     d_counter_atomic_u32_merge_counter(&hits, &mine);
*
* OPTIONS
* -------
*   A counter's type, chosen by the struct; a bounded counter's range, given
* once to its init.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header. The 64-bit counters need long
* long (D_ENV_HAS_LONG_LONG), as dj_atomic_uint64 does, and are absent without
* it; the 8-, 16- and 32-bit counters are always here.
*
*
* path:      /inc/djinterp/c/util/counter/counter_atomic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.11.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The types an atomic counter counts in
         1.  D_COUNTER_ATOMIC_TYPES
    2.  The unbounded atomic counters
    3.  The bounded atomic counters
    4.  The kind's tables
2.  THE MASTERS (internal)
    ----------------------
    1.  The 32-bit class
    2.  The 64-bit class
3.  THE TYPED FUNCTIONS
    -------------------
    1.  Unbounded
    2.  Bounded
*/

#ifndef DJINTERP_C_UTIL_COUNTER_ATOMIC_H
#define DJINTERP_C_UTIL_COUNTER_ATOMIC_H 1

// djinterp
#include "../../djinterp.h"                    // framework root
#include "../../../env/c/env_long_long.h"      // D_ENV_HAS_LONG_LONG
#include "../../sync/datomic.h"                // dj_atomic_uint8 to _uint64
#include "./counter.h"                         // the counters, the masters
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int8_t to uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================


// 1.1    The types an atomic counter counts in
//------------------------------------------------------------------------------
// 1.1.1
// D_COUNTER_ATOMIC_TYPES
//   X-macro: D_COUNTER_TYPES's rows for which this build has an atomic, as
// (suffix, value type, unsigned type, type, arithmetic class): every row where
// long long exists, and the 8-, 16- and 32-bit rows where it does not.
#if D_ENV_HAS_LONG_LONG
    #define D_INTERNAL_COUNTER_ATOMIC_TYPES_64(X)                             \
        X(u64, uint64_t, uint64_t, D_COUNTER_U64, 64)                         \
        X(i64, int64_t,  uint64_t, D_COUNTER_I64, 64)
#else
    #define D_INTERNAL_COUNTER_ATOMIC_TYPES_64(X)
#endif

#define D_COUNTER_ATOMIC_TYPES(X)                                             \
    X(u8,  uint8_t,  uint8_t,  D_COUNTER_U8,  32)                             \
    X(i8,  int8_t,   uint8_t,  D_COUNTER_I8,  32)                             \
    X(u16, uint16_t, uint16_t, D_COUNTER_U16, 32)                             \
    X(i16, int16_t,  uint16_t, D_COUNTER_I16, 32)                             \
    X(u32, uint32_t, uint32_t, D_COUNTER_U32, 32)                             \
    X(i32, int32_t,  uint32_t, D_COUNTER_I32, 32)                             \
    D_INTERNAL_COUNTER_ATOMIC_TYPES_64(X)

// 1.2    The unbounded atomic counters
//------------------------------------------------------------------------------
//   `initial` is set by init and never changes; `value` is the type's bits, in
// an atomic of its unsigned type.
struct dj_counter_atomic_u8
{
    uint8_t          initial;
    dj_atomic_uint8  value;
};

struct dj_counter_atomic_i8
{
    int8_t           initial;
    dj_atomic_uint8  value;
};

struct dj_counter_atomic_u16
{
    uint16_t         initial;
    dj_atomic_uint16 value;
};

struct dj_counter_atomic_i16
{
    int16_t          initial;
    dj_atomic_uint16 value;
};

struct dj_counter_atomic_u32
{
    uint32_t         initial;
    dj_atomic_uint32 value;
};

struct dj_counter_atomic_i32
{
    int32_t          initial;
    dj_atomic_uint32 value;
};

#if D_ENV_HAS_LONG_LONG

struct dj_counter_atomic_u64
{
    uint64_t         initial;
    dj_atomic_uint64 value;
};

struct dj_counter_atomic_i64
{
    int64_t          initial;
    dj_atomic_uint64 value;
};

#endif  // D_ENV_HAS_LONG_LONG

// 1.3    The bounded atomic counters
//------------------------------------------------------------------------------
//   The gaps are counter.h's: how far each bound sits inside the type's
// limits, zero for none. Set by init and never changed.
struct dj_counter_atomic_u8_bounded
{
    uint8_t          initial;
    dj_atomic_uint8  value;
    uint8_t          lower_gap;
    uint8_t          upper_gap;
};

struct dj_counter_atomic_i8_bounded
{
    int8_t           initial;
    dj_atomic_uint8  value;
    uint8_t          lower_gap;
    uint8_t          upper_gap;
};

struct dj_counter_atomic_u16_bounded
{
    uint16_t         initial;
    dj_atomic_uint16 value;
    uint16_t         lower_gap;
    uint16_t         upper_gap;
};

struct dj_counter_atomic_i16_bounded
{
    int16_t          initial;
    dj_atomic_uint16 value;
    uint16_t         lower_gap;
    uint16_t         upper_gap;
};

struct dj_counter_atomic_u32_bounded
{
    uint32_t         initial;
    dj_atomic_uint32 value;
    uint32_t         lower_gap;
    uint32_t         upper_gap;
};

struct dj_counter_atomic_i32_bounded
{
    int32_t          initial;
    dj_atomic_uint32 value;
    uint32_t         lower_gap;
    uint32_t         upper_gap;
};

#if D_ENV_HAS_LONG_LONG

struct dj_counter_atomic_u64_bounded
{
    uint64_t         initial;
    dj_atomic_uint64 value;
    uint64_t         lower_gap;
    uint64_t         upper_gap;
};

struct dj_counter_atomic_i64_bounded
{
    int64_t          initial;
    dj_atomic_uint64 value;
    uint64_t         lower_gap;
    uint64_t         upper_gap;
};

#endif  // D_ENV_HAS_LONG_LONG

// 1.4    The kind's tables (counter_atomic.c)
//------------------------------------------------------------------------------
// d_counter_atomic_ops
//   constant: the unbounded atomic counters' operations, for any type
// D_COUNTER_ATOMIC_TYPES has.
extern const struct dj_counter_ops d_counter_atomic_ops;

// d_counter_atomic_bounded_ops
//   constant: the bounded atomic counters' operations.
extern const struct dj_counter_ops d_counter_atomic_bounded_ops;


//==============================================================================
// 2.  THE MASTERS (internal, counter_atomic.c)
//==============================================================================
//   `_value` is the address of a counter's atomic value, of the type's width;
// volatile, since an atomic may be one where the build has no <stdatomic.h>.
// Values are biased, as counter.h's masters' are. None is thread-safe for
// init; the rest are.


// 2.1    The 32-bit class
//------------------------------------------------------------------------------
// d_internal_counter_atomic_init32
//   function: sets the value to the biased `_biased`; not atomic.
void
d_internal_counter_atomic_init32(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint32_t             _biased
);

// d_internal_counter_atomic_load32
//   function: the biased value, in one atomic load.
uint32_t
d_internal_counter_atomic_load32(
    const volatile void* _value,
    enum dj_counter_type _type
);

// d_internal_counter_atomic_store32
//   function: stores the biased `_biased`, in one atomic store.
void
d_internal_counter_atomic_store32(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint32_t             _biased
);

// d_internal_counter_atomic_move32
//   function: counter.h's d_internal_counter_step32, as one successful CAS,
// retried under contention; whether the whole amount applied. A step that
// would not change the value writes nothing.
bool
d_internal_counter_atomic_move32(
    volatile void*       _value,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint32_t             _amount,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap
);

// d_internal_counter_atomic_merge32
//   function: moves the value by `_now` - `_start`, both biased, held within
// the gaps.
D_STATIC_INLINE bool
d_internal_counter_atomic_merge32(volatile void*       _value,
                                  enum dj_counter_type _type,
                                  uint32_t             _now,
                                  uint32_t             _start,
                                  uint32_t             _lower_gap,
                                  uint32_t             _upper_gap)
{
    return (_now >= _start)
        ? d_internal_counter_atomic_move32(_value, _type, true,
                                           _now - _start,
                                           _lower_gap, _upper_gap)
        : d_internal_counter_atomic_move32(_value, _type, false,
                                           _start - _now,
                                           _lower_gap, _upper_gap);
}

// 2.2    The 64-bit class
//------------------------------------------------------------------------------
//   The same, line for line; it serves every width.
#if D_ENV_HAS_LONG_LONG

void
d_internal_counter_atomic_init64(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint64_t             _biased
);

uint64_t
d_internal_counter_atomic_load64(
    const volatile void* _value,
    enum dj_counter_type _type
);

void
d_internal_counter_atomic_store64(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint64_t             _biased
);

bool
d_internal_counter_atomic_move64(
    volatile void*       _value,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint64_t             _amount,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap
);

D_STATIC_INLINE bool
d_internal_counter_atomic_merge64(volatile void*       _value,
                                  enum dj_counter_type _type,
                                  uint64_t             _now,
                                  uint64_t             _start,
                                  uint64_t             _lower_gap,
                                  uint64_t             _upper_gap)
{
    return (_now >= _start)
        ? d_internal_counter_atomic_move64(_value, _type, true,
                                           _now - _start,
                                           _lower_gap, _upper_gap)
        : d_internal_counter_atomic_move64(_value, _type, false,
                                           _start - _now,
                                           _lower_gap, _upper_gap);
}

#endif  // D_ENV_HAS_LONG_LONG


//==============================================================================
// 3.  THE TYPED FUNCTIONS
//==============================================================================
//   Made from D_COUNTER_ATOMIC_TYPES, for each type <t>. counter.h's contracts,
// function for function: NULL is accepted everywhere, an operation on NULL
// does nothing and fails, and a query answers as a zero-filled counter would.
// Init is not thread-safe, and is called before the counter is shared; every
// other function is. A query loads the value once, so what it answers was
// true at one moment.


// 3.1    Unbounded
//------------------------------------------------------------------------------
//   d_counter_atomic_<t>_init(counter, initial)       set at `initial`
//   d_counter_atomic_<t>_add(counter, amount)         up; false if cut short
//   d_counter_atomic_<t>_sub(counter, amount)         down; false if cut
//   d_counter_atomic_<t>_merge(counter, source)       an atomic source's
//                                                     movement
//   d_counter_atomic_<t>_merge_bounded(counter, source)
//                                                     a bounded atomic one's
//   d_counter_atomic_<t>_merge_counter(counter, source)
//                                                     a plain counter's
//   d_counter_atomic_<t>_reset(counter)               back to `initial`
//   d_counter_atomic_<t>_value(counter)               the count
//   d_counter_atomic_<t>_delta(counter)               value - initial, int64_t
//   d_counter_atomic_<t>_compare(a, b)                -1, 0 or 1, by value
//   d_counter_atomic_<t>_at_min(counter)              on the type's minimum
//   d_counter_atomic_<t>_at_max(counter)              on the type's maximum
//   d_counter_atomic_<t>_snapshot(counter, out)       a plain copy; false, and
//                                                     a zero-filled copy, for
//                                                     NULL
//   d_counter_atomic_<t>_ref(counter)                 any-counter reference
#define D_INTERNAL_COUNTER_ATOMIC_UNBOUNDED(SFX, T, U, TYPE, CLASS)           \
                                                                              \
D_STATIC_INLINE void                                                          \
d_counter_atomic_##SFX##_init(struct dj_counter_atomic_##SFX* _counter,       \
                              T                               _initial)       \
{                                                                             \
    if (_counter != NULL)                                                     \
    {                                                                         \
        _counter->initial = _initial;                                         \
        d_internal_counter_atomic_init##CLASS(                                \
            &_counter->value, TYPE,                                           \
            d_internal_counter_load##CLASS(&_counter->initial, TYPE));        \
    }                                                                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_add(struct dj_counter_atomic_##SFX* _counter,        \
                             U                               _amount)         \
{                                                                             \
    return (_counter != NULL)                                                 \
        && d_internal_counter_atomic_move##CLASS(&_counter->value, TYPE,      \
                                                 true, _amount, 0, 0);        \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_sub(struct dj_counter_atomic_##SFX* _counter,        \
                             U                               _amount)         \
{                                                                             \
    return (_counter != NULL)                                                 \
        && d_internal_counter_atomic_move##CLASS(&_counter->value, TYPE,      \
                                                 false, _amount, 0, 0);       \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_snapshot(                                            \
    const struct dj_counter_atomic_##SFX* _counter,                           \
    struct dj_counter_##SFX*              _out)                               \
{                                                                             \
    if (_out == NULL)                                                         \
    {                                                                         \
        return false;                                                         \
    }                                                                         \
                                                                              \
    if (_counter == NULL)                                                     \
    {                                                                         \
        _out->initial = 0;                                                    \
        _out->value   = 0;                                                    \
                                                                              \
        return false;                                                         \
    }                                                                         \
                                                                              \
    _out->initial = _counter->initial;                                        \
    d_internal_counter_store##CLASS(                                          \
        &_out->value, TYPE,                                                   \
        d_internal_counter_atomic_load##CLASS(&_counter->value, TYPE));       \
                                                                              \
    return true;                                                              \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_merge_counter(                                       \
    struct dj_counter_atomic_##SFX* _destination,                             \
    const struct dj_counter_##SFX*  _source)                                  \
{                                                                             \
    return (_destination != NULL) && (_source != NULL)                        \
        && d_internal_counter_atomic_merge##CLASS(                            \
               &_destination->value, TYPE,                                    \
               d_internal_counter_load##CLASS(&_source->value, TYPE),         \
               d_internal_counter_load##CLASS(&_source->initial, TYPE),       \
               0, 0);                                                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_merge(                                               \
    struct dj_counter_atomic_##SFX*       _destination,                       \
    const struct dj_counter_atomic_##SFX* _source)                            \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    return (_destination != NULL)                                             \
        && d_counter_atomic_##SFX##_snapshot(_source, &copy)                  \
        && d_counter_atomic_##SFX##_merge_counter(_destination, &copy);       \
}                                                                             \
                                                                              \
D_STATIC_INLINE void                                                          \
d_counter_atomic_##SFX##_reset(struct dj_counter_atomic_##SFX* _counter)      \
{                                                                             \
    if (_counter != NULL)                                                     \
    {                                                                         \
        d_internal_counter_atomic_store##CLASS(                               \
            &_counter->value, TYPE,                                           \
            d_internal_counter_load##CLASS(&_counter->initial, TYPE));        \
    }                                                                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE T                                                             \
d_counter_atomic_##SFX##_value(                                               \
    const struct dj_counter_atomic_##SFX* _counter)                           \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    (void)d_counter_atomic_##SFX##_snapshot(_counter, &copy);                 \
                                                                              \
    return copy.value;                                                        \
}                                                                             \
                                                                              \
D_STATIC_INLINE int64_t                                                       \
d_counter_atomic_##SFX##_delta(                                               \
    const struct dj_counter_atomic_##SFX* _counter)                           \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    (void)d_counter_atomic_##SFX##_snapshot(_counter, &copy);                 \
                                                                              \
    return d_counter_##SFX##_delta(&copy);                                    \
}                                                                             \
                                                                              \
D_STATIC_INLINE int                                                           \
d_counter_atomic_##SFX##_compare(                                             \
    const struct dj_counter_atomic_##SFX* _a,                                 \
    const struct dj_counter_atomic_##SFX* _b)                                 \
{                                                                             \
    struct dj_counter_##SFX a;                                                \
    struct dj_counter_##SFX b;                                                \
                                                                              \
    (void)d_counter_atomic_##SFX##_snapshot(_a, &a);                          \
    (void)d_counter_atomic_##SFX##_snapshot(_b, &b);                          \
                                                                              \
    return d_counter_##SFX##_compare(&a, &b);                                 \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_at_min(                                              \
    const struct dj_counter_atomic_##SFX* _counter)                           \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    (void)d_counter_atomic_##SFX##_snapshot(_counter, &copy);                 \
                                                                              \
    return d_counter_##SFX##_at_min(&copy);                                   \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_at_max(                                              \
    const struct dj_counter_atomic_##SFX* _counter)                           \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    (void)d_counter_atomic_##SFX##_snapshot(_counter, &copy);                 \
                                                                              \
    return d_counter_##SFX##_at_max(&copy);                                   \
}                                                                             \
                                                                              \
D_STATIC_INLINE struct dj_counter_ref                                         \
d_counter_atomic_##SFX##_ref(struct dj_counter_atomic_##SFX* _counter)        \
{                                                                             \
    struct dj_counter_ref ref;                                                \
                                                                              \
    ref.ops     = (_counter != NULL) ? &d_counter_atomic_ops : NULL;          \
    ref.counter = _counter;                                                   \
    ref.type    = (unsigned char)TYPE;                                        \
                                                                              \
    return ref;                                                               \
}

// 3.2    Bounded
//------------------------------------------------------------------------------
//   d_counter_atomic_<t>_bounded_init(counter, initial, lower, upper)
//                                       set, held in [lower, upper]
//   d_counter_atomic_<t>_bounded_add, _sub, _reset, _value, _delta, _compare,
//   _at_min, _at_max, _lower, _upper, _snapshot, _ref
//                                       as the unbounded and as counter.h's
//                                       bounded counter's
//   d_counter_atomic_<t>_bounded_merge(counter, source)
//                                       a bounded atomic source's movement
//   d_counter_atomic_<t>_bounded_merge_unbounded(counter, source)
//                                       an unbounded atomic one's
//   d_counter_atomic_<t>_bounded_merge_counter(counter, source)
//                                       a plain unbounded counter's
//
//   init refuses what counter.h's bounded init refuses, and then leaves the
// counter at 0 over the type's whole range.
#define D_INTERNAL_COUNTER_ATOMIC_BOUNDED(SFX, T, U, TYPE, CLASS)             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_init(                                        \
    struct dj_counter_atomic_##SFX##_bounded* _counter,                       \
    T                                         _initial,                       \
    T                                         _lower,                         \
    T                                         _upper)                         \
{                                                                             \
    struct dj_counter_##SFX##_bounded plain;                                  \
    bool                              is_set;                                 \
                                                                              \
    if (_counter == NULL)                                                     \
    {                                                                         \
        return false;                                                         \
    }                                                                         \
                                                                              \
    /* counter.h's init decides, and zero-fills what it refuses */            \
    is_set = d_counter_##SFX##_bounded_init(&plain, _initial, _lower,         \
                                            _upper);                          \
                                                                              \
    _counter->initial   = plain.initial;                                      \
    _counter->lower_gap = plain.lower_gap;                                    \
    _counter->upper_gap = plain.upper_gap;                                    \
    d_internal_counter_atomic_init##CLASS(                                    \
        &_counter->value, TYPE,                                               \
        d_internal_counter_load##CLASS(&plain.value, TYPE));                  \
                                                                              \
    return is_set;                                                            \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_add(                                         \
    struct dj_counter_atomic_##SFX##_bounded* _counter,                       \
    U                                         _amount)                        \
{                                                                             \
    return (_counter != NULL)                                                 \
        && d_internal_counter_atomic_move##CLASS(&_counter->value, TYPE,      \
                                                 true, _amount,               \
                                                 _counter->lower_gap,         \
                                                 _counter->upper_gap);        \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_sub(                                         \
    struct dj_counter_atomic_##SFX##_bounded* _counter,                       \
    U                                         _amount)                        \
{                                                                             \
    return (_counter != NULL)                                                 \
        && d_internal_counter_atomic_move##CLASS(&_counter->value, TYPE,      \
                                                 false, _amount,              \
                                                 _counter->lower_gap,         \
                                                 _counter->upper_gap);        \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_snapshot(                                    \
    const struct dj_counter_atomic_##SFX##_bounded* _counter,                 \
    struct dj_counter_##SFX##_bounded*              _out)                     \
{                                                                             \
    if (_out == NULL)                                                         \
    {                                                                         \
        return false;                                                         \
    }                                                                         \
                                                                              \
    if (_counter == NULL)                                                     \
    {                                                                         \
        _out->initial   = 0;                                                  \
        _out->value     = 0;                                                  \
        _out->lower_gap = 0;                                                  \
        _out->upper_gap = 0;                                                  \
                                                                              \
        return false;                                                         \
    }                                                                         \
                                                                              \
    _out->initial   = _counter->initial;                                      \
    _out->lower_gap = _counter->lower_gap;                                    \
    _out->upper_gap = _counter->upper_gap;                                    \
    d_internal_counter_store##CLASS(                                          \
        &_out->value, TYPE,                                                   \
        d_internal_counter_atomic_load##CLASS(&_counter->value, TYPE));       \
                                                                              \
    return true;                                                              \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_merge_counter(                               \
    struct dj_counter_atomic_##SFX##_bounded* _destination,                   \
    const struct dj_counter_##SFX*            _source)                        \
{                                                                             \
    return (_destination != NULL) && (_source != NULL)                        \
        && d_internal_counter_atomic_merge##CLASS(                            \
               &_destination->value, TYPE,                                    \
               d_internal_counter_load##CLASS(&_source->value, TYPE),         \
               d_internal_counter_load##CLASS(&_source->initial, TYPE),       \
               _destination->lower_gap, _destination->upper_gap);             \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_merge(                                       \
    struct dj_counter_atomic_##SFX##_bounded*       _destination,             \
    const struct dj_counter_atomic_##SFX##_bounded* _source)                  \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    return (_destination != NULL)                                             \
        && d_counter_atomic_##SFX##_bounded_snapshot(_source, &copy)          \
        && d_internal_counter_atomic_merge##CLASS(                            \
               &_destination->value, TYPE,                                    \
               d_internal_counter_load##CLASS(&copy.value, TYPE),             \
               d_internal_counter_load##CLASS(&copy.initial, TYPE),           \
               _destination->lower_gap, _destination->upper_gap);             \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_merge_unbounded(                             \
    struct dj_counter_atomic_##SFX##_bounded* _destination,                   \
    const struct dj_counter_atomic_##SFX*     _source)                        \
{                                                                             \
    struct dj_counter_##SFX copy;                                             \
                                                                              \
    return (_destination != NULL)                                             \
        && d_counter_atomic_##SFX##_snapshot(_source, &copy)                  \
        && d_counter_atomic_##SFX##_bounded_merge_counter(_destination,       \
                                                          &copy);             \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_merge_bounded(                                       \
    struct dj_counter_atomic_##SFX*                 _destination,             \
    const struct dj_counter_atomic_##SFX##_bounded* _source)                  \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    return (_destination != NULL)                                             \
        && d_counter_atomic_##SFX##_bounded_snapshot(_source, &copy)          \
        && d_internal_counter_atomic_merge##CLASS(                            \
               &_destination->value, TYPE,                                    \
               d_internal_counter_load##CLASS(&copy.value, TYPE),             \
               d_internal_counter_load##CLASS(&copy.initial, TYPE),           \
               0, 0);                                                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE void                                                          \
d_counter_atomic_##SFX##_bounded_reset(                                       \
    struct dj_counter_atomic_##SFX##_bounded* _counter)                       \
{                                                                             \
    if (_counter != NULL)                                                     \
    {                                                                         \
        d_internal_counter_atomic_store##CLASS(                               \
            &_counter->value, TYPE,                                           \
            d_internal_counter_load##CLASS(&_counter->initial, TYPE));        \
    }                                                                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE T                                                             \
d_counter_atomic_##SFX##_bounded_value(                                       \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return copy.value;                                                        \
}                                                                             \
                                                                              \
D_STATIC_INLINE int64_t                                                       \
d_counter_atomic_##SFX##_bounded_delta(                                       \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return d_counter_##SFX##_bounded_delta(&copy);                            \
}                                                                             \
                                                                              \
D_STATIC_INLINE int                                                           \
d_counter_atomic_##SFX##_bounded_compare(                                     \
    const struct dj_counter_atomic_##SFX##_bounded* _a,                       \
    const struct dj_counter_atomic_##SFX##_bounded* _b)                       \
{                                                                             \
    struct dj_counter_##SFX##_bounded a;                                      \
    struct dj_counter_##SFX##_bounded b;                                      \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_a, &a);                  \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_b, &b);                  \
                                                                              \
    return d_counter_##SFX##_bounded_compare(&a, &b);                         \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_at_min(                                      \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return d_counter_##SFX##_bounded_at_min(&copy);                           \
}                                                                             \
                                                                              \
D_STATIC_INLINE bool                                                          \
d_counter_atomic_##SFX##_bounded_at_max(                                      \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return d_counter_##SFX##_bounded_at_max(&copy);                           \
}                                                                             \
                                                                              \
D_STATIC_INLINE T                                                             \
d_counter_atomic_##SFX##_bounded_lower(                                       \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return d_counter_##SFX##_bounded_lower(&copy);                            \
}                                                                             \
                                                                              \
D_STATIC_INLINE T                                                             \
d_counter_atomic_##SFX##_bounded_upper(                                       \
    const struct dj_counter_atomic_##SFX##_bounded* _counter)                 \
{                                                                             \
    struct dj_counter_##SFX##_bounded copy;                                   \
                                                                              \
    (void)d_counter_atomic_##SFX##_bounded_snapshot(_counter, &copy);         \
                                                                              \
    return d_counter_##SFX##_bounded_upper(&copy);                            \
}                                                                             \
                                                                              \
D_STATIC_INLINE struct dj_counter_ref                                         \
d_counter_atomic_##SFX##_bounded_ref(                                         \
    struct dj_counter_atomic_##SFX##_bounded* _counter)                       \
{                                                                             \
    struct dj_counter_ref ref;                                                \
                                                                              \
    ref.ops     = (_counter != NULL) ? &d_counter_atomic_bounded_ops : NULL;  \
    ref.counter = _counter;                                                   \
    ref.type    = (unsigned char)TYPE;                                        \
                                                                              \
    return ref;                                                               \
}

D_COUNTER_ATOMIC_TYPES(D_INTERNAL_COUNTER_ATOMIC_UNBOUNDED)
D_COUNTER_ATOMIC_TYPES(D_INTERNAL_COUNTER_ATOMIC_BOUNDED)


D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COUNTER_ATOMIC_H
