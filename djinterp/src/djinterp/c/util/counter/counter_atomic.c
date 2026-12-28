/*******************************************************************************
* djinterp [utility]                                            counter_atomic.c
*
* The atomic counters' masters, one compare-and-swap loop per arithmetic class,
* and the kind's tables for struct dj_counter_ref.
*   A master switches on the type's width to reach datomic.h's function of that
* width; a typed wrapper passes its type as a constant, so only one branch is
* ever taken for it. The tables call the typed functions through a switch on
* the type, so the arithmetic is the typed functions' own.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/counter/counter_atomic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"      // framework root
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_type
#include "../../../../../inc/djinterp/c/sync/datomic.h"  // d_atomic_init_uint8
#include "../../../../../inc/djinterp/env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE MASTERS
//==============================================================================

// D_INTERNAL_COUNTER_ATOMIC_LOOP
//   macro: the CAS loop for one width: load the bits, step them as counter.h
// steps a biased value, and publish the result if no other thread moved the
// value first; otherwise retry from what that thread left. A step that leaves
// the value as it was publishes nothing.
#define D_INTERNAL_COUNTER_ATOMIC_LOOP(SFX, BITS, CLASS)                      \
    {                                                                         \
        dj_atomic_##SFX* object = (dj_atomic_##SFX*)_value;                   \
        BITS             seen   = d_atomic_load_##SFX(object);                \
                                                                              \
        for (;;)                                                              \
        {                                                                     \
            const uint##CLASS##_t step = d_internal_counter_step##CLASS(      \
                                             _type,                           \
                                             (uint##CLASS##_t)(seen ^ sign),  \
                                             _is_up,                          \
                                             _amount,                         \
                                             _lower_gap,                      \
                                             _upper_gap,                      \
                                             &whole);                         \
            const BITS            moved = (BITS)(step ^ sign);                \
                                                                              \
            if ( (moved == seen) ||                                           \
                 (d_atomic_compare_exchange_weak_##SFX(object,                \
                                                       &seen,                 \
                                                       moved)) )              \
            {                                                                 \
                return whole;                                                 \
            }                                                                 \
        }                                                                     \
    }

// 1.1    The 32-bit class
//------------------------------------------------------------------------------
/*
d_internal_counter_atomic_init32
  The biased value unbiased to its bits and set through the width's atomic init,
which is not itself atomic.
*/
void
d_internal_counter_atomic_init32(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint32_t             _biased
)
{
    uint32_t bits = _biased ^ d_internal_counter_sign32(_type);

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            d_atomic_init_uint8((dj_atomic_uint8*)_value,
                                (uint8_t)bits);
            break;

        case 16:
            d_atomic_init_uint16((dj_atomic_uint16*)_value,
                                 (uint16_t)bits);
            break;

        default:
            d_atomic_init_uint32((dj_atomic_uint32*)_value,
                                 bits);
            break;
    }

    return;
}

/*
d_internal_counter_atomic_load32
  One atomic load of the width's bits, then biased: the sign bit flipped so the
bits order as the unsigned type does.
*/
uint32_t
d_internal_counter_atomic_load32(
    const volatile void* _value,
    enum dj_counter_type _type
)
{
    uint32_t bits = 0;

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            bits = d_atomic_load_uint8((const dj_atomic_uint8*)_value);
            break;

        case 16:
            bits = d_atomic_load_uint16((const dj_atomic_uint16*)_value);
            break;

        default:
            bits = d_atomic_load_uint32((const dj_atomic_uint32*)_value);
            break;
    }

    return bits ^ d_internal_counter_sign32(_type);
}

/*
d_internal_counter_atomic_store32
  The biased value unbiased to its bits, in one atomic store of the width.
*/
void
d_internal_counter_atomic_store32(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint32_t             _biased
)
{
    uint32_t bits = _biased ^ d_internal_counter_sign32(_type);

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            d_atomic_store_uint8((dj_atomic_uint8*)_value,
                                 (uint8_t)bits);
            break;

        case 16:
            d_atomic_store_uint16((dj_atomic_uint16*)_value,
                                  (uint16_t)bits);
            break;

        default:
            d_atomic_store_uint32((dj_atomic_uint32*)_value,
                                  bits);
            break;
    }

    return;
}

/*
d_internal_counter_atomic_move32
  D_INTERNAL_COUNTER_ATOMIC_LOOP for the value's width: the step is counter.h's,
taken on the bits as last seen, and published by one compare-and-swap. A failed
swap leaves in `seen` what another thread wrote, and the step is taken again
from there.
*/
bool
d_internal_counter_atomic_move32(
    volatile void*       _value,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint32_t             _amount,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap
)
{
    const uint32_t sign  = d_internal_counter_sign32(_type);
    bool           whole = false;

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint8,
                                           uint8_t,
                                           32)

        case 16:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint16,
                                           uint16_t,
                                           32)

        default:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint32,
                                           uint32_t,
                                           32)
    }
}

// 1.2    The 64-bit class
//------------------------------------------------------------------------------
#if D_ENV_HAS_LONG_LONG

/*
d_internal_counter_atomic_init64
  d_internal_counter_atomic_init32's mechanism, in 64 bits, for every width.
*/
void
d_internal_counter_atomic_init64(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint64_t             _biased
)
{
    uint64_t bits = _biased ^ d_internal_counter_sign64(_type);

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            d_atomic_init_uint8((dj_atomic_uint8*)_value,
                                (uint8_t)bits);
            break;

        case 16:
            d_atomic_init_uint16((dj_atomic_uint16*)_value,
                                 (uint16_t)bits);
            break;

        case 32:
            d_atomic_init_uint32((dj_atomic_uint32*)_value,
                                 (uint32_t)bits);
            break;

        default:
            d_atomic_init_uint64((dj_atomic_uint64*)_value,
                                 bits);
            break;
    }

    return;
}

/*
d_internal_counter_atomic_load64
  d_internal_counter_atomic_load32's mechanism, in 64 bits, for every width.
*/
uint64_t
d_internal_counter_atomic_load64(
    const volatile void* _value,
    enum dj_counter_type _type
)
{
    uint64_t bits = 0;

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            bits = d_atomic_load_uint8((const dj_atomic_uint8*)_value);
            break;

        case 16:
            bits = d_atomic_load_uint16((const dj_atomic_uint16*)_value);
            break;

        case 32:
            bits = d_atomic_load_uint32((const dj_atomic_uint32*)_value);
            break;

        default:
            bits = d_atomic_load_uint64((const dj_atomic_uint64*)_value);
            break;
    }

    return bits ^ d_internal_counter_sign64(_type);
}

/*
d_internal_counter_atomic_store64
  d_internal_counter_atomic_store32's mechanism, in 64 bits, for every width.
*/
void
d_internal_counter_atomic_store64(
    volatile void*       _value,
    enum dj_counter_type _type,
    uint64_t             _biased
)
{
    uint64_t bits = _biased ^ d_internal_counter_sign64(_type);

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            d_atomic_store_uint8((dj_atomic_uint8*)_value,
                                 (uint8_t)bits);
            break;

        case 16:
            d_atomic_store_uint16((dj_atomic_uint16*)_value,
                                  (uint16_t)bits);
            break;

        case 32:
            d_atomic_store_uint32((dj_atomic_uint32*)_value,
                                  (uint32_t)bits);
            break;

        default:
            d_atomic_store_uint64((dj_atomic_uint64*)_value,
                                  bits);
            break;
    }

    return;
}

/*
d_internal_counter_atomic_move64
  d_internal_counter_atomic_move32's mechanism, in 64 bits, for every width.
*/
bool
d_internal_counter_atomic_move64(
    volatile void*       _value,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint64_t             _amount,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap
)
{
    const uint64_t sign  = d_internal_counter_sign64(_type);
    bool           whole = false;

    switch (d_internal_counter_bits(_type))
    {
        case 8:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint8,
                                           uint8_t,
                                           64)

        case 16:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint16,
                                           uint16_t,
                                           64)

        case 32:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint32,
                                           uint32_t,
                                           64)

        default:
            D_INTERNAL_COUNTER_ATOMIC_LOOP(uint64,
                                           uint64_t,
                                           64)
    }
}

#endif  // D_ENV_HAS_LONG_LONG


//==============================================================================
// 2.  THE TABLES
//==============================================================================
//   each slot switches on the type to the typed function, the 64-bit amount
// cut to the type's maximum first; a type this build has no atomic for, or
// one outside the enum, does nothing and fails.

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
d_internal_counter_atomic_amount(
    enum dj_counter_type _type,
    uint64_t             _amount,
    bool*                _is_whole
)
{
    uint64_t most = d_internal_counter_umax64(_type);

    *_is_whole = (_amount <= most);

    return (*_is_whole) ? _amount : most;
}

/**
 * @brief The unbounded kind's add and sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _is_up    `true` for add, `false` for sub.
 * @param[in]     _amount   how far.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_ops_move(
    void*                _counter,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint64_t             _amount
)
{
    bool           whole  = false;
    const uint64_t amount = d_internal_counter_atomic_amount(_type,
                                                             _amount,
                                                             &whole);
    bool           moved  = false;

    // D_INTERNAL_CASE
    //   macro: one type's case: its add or its sub, on the amount cut
    // to the type.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
        moved = _is_up                                                        \
            ? d_counter_atomic_##SFX##_add(                                   \
                  (struct dj_counter_atomic_##SFX*)_counter,                  \
                  (U)amount)                                                  \
            : d_counter_atomic_##SFX##_sub(                                   \
                  (struct dj_counter_atomic_##SFX*)_counter,                  \
                  (U)amount);                                                 \
        break;

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        // a type this build has no atomic for
        default:
            return false;
    }

#undef D_INTERNAL_CASE

    return ( (moved) &&
             (whole) );
}

/**
 * @brief The unbounded atomic kind's add.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far up.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_ops_add(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_counter_atomic_ops_move(_counter,
                                              _type,
                                              true,
                                              _amount);
}

/**
 * @brief The unbounded atomic kind's sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far down.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_ops_sub(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_counter_atomic_ops_move(_counter,
                                              _type,
                                              false,
                                              _amount);
}

/**
 * @brief The unbounded atomic kind's reset.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 */
static
void
d_internal_counter_atomic_ops_reset(
    void*                _counter,
    enum dj_counter_type _type
)
{
    // D_INTERNAL_CASE
    //   macro: one type's case: its reset.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
        d_counter_atomic_##SFX##_reset(                                       \
            (struct dj_counter_atomic_##SFX*)_counter);                       \
        break;

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        default:
            break;
    }

#undef D_INTERNAL_CASE

    return;
}

/**
 * @brief The unbounded kind's value or start, as a struct dj_count.
 *
 * @param[in] _counter     the counter; not `NULL`.
 * @param[in] _type        its type.
 * @param[in] _is_initial  `true` for the start, `false` for the value.
 * @return it; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_ops_read(
    const void*          _counter,
    enum dj_counter_type _type,
    bool                 _is_initial
)
{
    struct dj_count none = { 0u, false };

    // D_INTERNAL_CASE
    //   macro: one type's case: its value or its start, read from a
    // snapshot.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
    {                                                                         \
        struct dj_counter_##SFX copy = { 0, 0 };                              \
                                                                              \
        (void)d_counter_atomic_##SFX##_snapshot(                              \
            (const struct dj_counter_atomic_##SFX*)_counter,                  \
            &copy);                                                           \
                                                                              \
        return d_internal_counter_count64(                                    \
                   TYPE,                                                      \
                   d_internal_counter_load64(                                 \
                       _is_initial ? (const void*)&copy.initial               \
                                   : (const void*)&copy.value,                \
                       TYPE));                                                \
    }

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        default:
            return none;
    }

#undef D_INTERNAL_CASE
}

/**
 * @brief The unbounded atomic kind's value.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return the value; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_ops_value(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_atomic_ops_read(_counter,
                                              _type,
                                              false);
}

/**
 * @brief The unbounded atomic kind's start.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return the start; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_ops_initial(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_atomic_ops_read(_counter,
                                              _type,
                                              true);
}

const struct dj_counter_ops dj_counter_atomic_ops =
{
    d_internal_counter_atomic_ops_add,
    d_internal_counter_atomic_ops_sub,
    d_internal_counter_atomic_ops_reset,
    d_internal_counter_atomic_ops_value,
    d_internal_counter_atomic_ops_initial
};

/**
 * @brief The bounded kind's add and sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _is_up    `true` for add, `false` for sub.
 * @param[in]     _amount   how far.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_bounded_ops_move(
    void*                _counter,
    enum dj_counter_type _type,
    bool                 _is_up,
    uint64_t             _amount
)
{
    bool           whole  = false;
    const uint64_t amount = d_internal_counter_atomic_amount(_type,
                                                             _amount,
                                                             &whole);
    bool           moved  = false;

    // D_INTERNAL_CASE
    //   macro: one type's case: its add or its sub, on the amount cut
    // to the type.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
        moved = _is_up                                                        \
            ? d_counter_atomic_##SFX##_bounded_add(                           \
                  (struct dj_counter_atomic_##SFX##_bounded*)_counter,        \
                  (U)amount)                                                  \
            : d_counter_atomic_##SFX##_bounded_sub(                           \
                  (struct dj_counter_atomic_##SFX##_bounded*)_counter,        \
                  (U)amount);                                                 \
        break;

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        // a type this build has no atomic for
        default:
            return false;
    }

#undef D_INTERNAL_CASE

    return ( (moved) &&
             (whole) );
}

/**
 * @brief The bounded atomic kind's add.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far up.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_bounded_ops_add(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_counter_atomic_bounded_ops_move(_counter,
                                                      _type,
                                                      true,
                                                      _amount);
}

/**
 * @brief The bounded atomic kind's sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far down.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_counter_atomic_bounded_ops_sub(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    return d_internal_counter_atomic_bounded_ops_move(_counter,
                                                      _type,
                                                      false,
                                                      _amount);
}

/**
 * @brief The bounded atomic kind's reset.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 */
static
void
d_internal_counter_atomic_bounded_ops_reset(
    void*                _counter,
    enum dj_counter_type _type
)
{
    // D_INTERNAL_CASE
    //   macro: one type's case: its reset.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
        d_counter_atomic_##SFX##_bounded_reset(                               \
            (struct dj_counter_atomic_##SFX##_bounded*)_counter);             \
        break;

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        default:
            break;
    }

#undef D_INTERNAL_CASE

    return;
}

/**
 * @brief The bounded kind's value or start, as a struct dj_count.
 *
 * @param[in] _counter     the counter; not `NULL`.
 * @param[in] _type        its type.
 * @param[in] _is_initial  `true` for the start, `false` for the value.
 * @return it; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_bounded_ops_read(
    const void*          _counter,
    enum dj_counter_type _type,
    bool                 _is_initial
)
{
    struct dj_count none = { 0u, false };

    // D_INTERNAL_CASE
    //   macro: one type's case: its value or its start, read from a
    // snapshot.
#define D_INTERNAL_CASE(SFX, T, U, TYPE, CLASS)                               \
    case TYPE:                                                                \
    {                                                                         \
        struct dj_counter_##SFX##_bounded copy = { 0, 0, 0, 0 };              \
                                                                              \
        (void)d_counter_atomic_##SFX##_bounded_snapshot(                      \
            (const struct dj_counter_atomic_##SFX##_bounded*)_counter,        \
            &copy);                                                           \
                                                                              \
        return d_internal_counter_count64(                                    \
                   TYPE,                                                      \
                   d_internal_counter_load64(                                 \
                       _is_initial ? (const void*)&copy.initial               \
                                   : (const void*)&copy.value,                \
                       TYPE));                                                \
    }

    switch (_type)
    {
        D_COUNTER_ATOMIC_TYPES(D_INTERNAL_CASE)

        default:
            return none;
    }

#undef D_INTERNAL_CASE
}

/**
 * @brief The bounded atomic kind's value.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return the value; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_bounded_ops_value(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_atomic_bounded_ops_read(_counter,
                                                      _type,
                                                      false);
}

/**
 * @brief The bounded atomic kind's start.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return the start; 0 for a type this build has no atomic for.
 */
static
struct dj_count
d_internal_counter_atomic_bounded_ops_initial(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_atomic_bounded_ops_read(_counter,
                                                      _type,
                                                      true);
}

const struct dj_counter_ops dj_counter_atomic_bounded_ops =
{
    d_internal_counter_atomic_bounded_ops_add,
    d_internal_counter_atomic_bounded_ops_sub,
    d_internal_counter_atomic_bounded_ops_reset,
    d_internal_counter_atomic_bounded_ops_value,
    d_internal_counter_atomic_bounded_ops_initial
};
