/*******************************************************************************
* djinterp [utility]                                                   counter.h
*
* The counters: a count in one integer type, signed or unsigned, 8, 16, 32 or
* 64 bits. An unbounded counter is held only by its type's limits; a bounded
* counter is also held within a closed range of its own. A step saturates,
* never wraps, and reports whether it applied in full.
*   A counter knows nothing about what it counts, nor about events: every
* counter is used by calling its functions. Its thread-safe kinds are
* counter_atomic.h (lock-free) and counter_mutex.h (locked); counter_event.h
* moves any counter when an event fires. DTest's test_counter.h builds its
* tallies from it.
*
*   One master, typed wrappers. Each operation is written once, as a master that
* takes the counter's type as an argument. Every public function is a one-line
* static inline wrapper that passes its type as a constant, so the compiler
* folds the master down to that type's arithmetic. The masters come in two
* arithmetic classes: one computes in 32 bits for the 8-, 16- and 32-bit types,
* the other in 64 bits for the 64-bit types, so a 32-bit target never does
* 64-bit arithmetic for a small counter.
*
*   Signed counters share the unsigned arithmetic. A master reads a signed
* counter through its unsigned type and flips the sign bit. That maps MIN..MAX
* onto 0..UMAX in order, so saturating at UMAX is saturating at MAX, and
* saturating at 0 is saturating at MIN. Nothing in it is implementation-defined:
* the exact-width signed types are two's complement with no padding, and C lets
* an object be read and written through its unsigned type.
*
*   Amounts are magnitudes. An amount is of the counter's unsigned type, and the
* function gives the direction: _add moves up, _sub moves down. An int8_t
* counter can move by up to 255, from -128 to 127, and a uint8_t amount holds
* every such step.
*
*   A bounded counter has only its own functions. A bounded counter has no
* unbounded counter inside it to call the unbounded functions on, so its bounds
* hold on every call that compiles. It has its own full set of functions, and
* merges from either kind; an unbounded counter merges a bounded one with
* d_counter_<t>_merge_bounded.
*
*   Zero is a counter. A zero-filled counter of any type is a valid counter at
* 0. A zero-filled bounded counter spans its type's whole range: it stores its
* bounds as gaps from the type's limits, and a gap of zero is no bound.
*
*   The layout is regular. Every field of a counter is its own type's width: an
* unbounded counter is {initial, value}, a bounded one {initial, value,
* lower_gap, upper_gap}. There is no padding and no flag, and a field's offset
* follows from the type alone, which is how a struct dj_counter_ref reaches any
* counter with one table per kind.
*
*   Any counter. A struct dj_counter_ref is any counter of any type and kind:
* its kind's table, the counter, and its type. d_counter_<t>_ref and the other
* kinds' _ref functions make one, and the d_counter_ref_* functions work on it,
* so code written once - counter_event.h's handler, for one - serves every
* counter.
*
* HOW TO USE
* ----------
*   A zero-filled counter is ready to use; call its type's functions on it.
*
*     struct dj_counter_u16         hits = { 0 };
*     struct dj_counter_i8_bounded  temp;
*
*     d_counter_u16_add(&hits, 1);
*     d_counter_i8_bounded_init(&temp, 20, -40, 85);
*     d_counter_i8_bounded_add(&temp, 100);     // false: it stops at 85
*     d_counter_i8_bounded_value(&temp);        // 85
*
*   Code that serves any counter takes a struct dj_counter_ref:
*
*     d_counter_ref_add(d_counter_u16_ref(&hits), 1);
*
* OPTIONS
* -------
*   A counter's type, chosen by the struct; a bounded counter's range, given
* once to its init. Nothing else is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/counter/counter.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The types a counter counts in
         1.  dj_counter_type
         2.  D_COUNTER_TYPES
    2.  The unbounded counters
    3.  The bounded counters
    4.  Any counter
         1.  dj_count
         2.  dj_counter_ops
         3.  dj_counter_ref
         4.  D_COUNTER_REF_NONE
         5.  The plain kind's tables
2.  THE MASTERS (internal)
    ----------------------
    1.  What a type implies
    2.  Loading and storing, biased
    3.  The operations, 32-bit class
    4.  The operations, 64-bit class
3.  THE TYPED FUNCTIONS
    -------------------
    1.  Unbounded
    2.  Bounded
4.  ANY COUNTER
    -----------
*/

#ifndef DJINTERP_C_UTIL_COUNTER_H
#define DJINTERP_C_UTIL_COUNTER_H 1

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int8_t to uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The types a counter counts in
//------------------------------------------------------------------------------
// 1.1.1
// dj_counter_type
//   enum: a counter's value type. Bit 0 is the sign; the bits above it are the
// width, as log2 of its bytes, so the width and sign follow without a table.
enum dj_counter_type
{
    D_COUNTER_U8  = 0,
    D_COUNTER_I8  = 1,
    D_COUNTER_U16 = 2,
    D_COUNTER_I16 = 3,
    D_COUNTER_U32 = 4,
    D_COUNTER_I32 = 5,
    D_COUNTER_U64 = 6,
    D_COUNTER_I64 = 7
};

// 1.1.2
// D_COUNTER_TYPES
//   x-macro: every counter type, a row each: X(suffix, value type, unsigned
// type, type, arithmetic class). The typed functions of section 3, and the
// other kinds' types and functions, are made from it; the structs are written
// out, because their layout is what freezes.
#define D_COUNTER_TYPES(X)                                                    \
    X(u8,  uint8_t,  uint8_t,  D_COUNTER_U8,  32)                             \
    X(i8,  int8_t,   uint8_t,  D_COUNTER_I8,  32)                             \
    X(u16, uint16_t, uint16_t, D_COUNTER_U16, 32)                             \
    X(i16, int16_t,  uint16_t, D_COUNTER_I16, 32)                             \
    X(u32, uint32_t, uint32_t, D_COUNTER_U32, 32)                             \
    X(i32, int32_t,  uint32_t, D_COUNTER_I32, 32)                             \
    X(u64, uint64_t, uint64_t, D_COUNTER_U64, 64)                             \
    X(i64, int64_t,  uint64_t, D_COUNTER_I64, 64)

// 1.2    The unbounded counters
//------------------------------------------------------------------------------
//   `initial` is what reset returns to and what merge measures from: merging
// adds another counter's movement since its own start, not its raw value.

// dj_counter_u8
//   struct: an unbounded counter of uint8_t.
struct dj_counter_u8
{
    uint8_t initial;
    uint8_t value;
};                                                              //  2 bytes

// dj_counter_i8
//   struct: an unbounded counter of int8_t.
struct dj_counter_i8
{
    int8_t initial;
    int8_t value;
};                                                              //  2 bytes

// dj_counter_u16
//   struct: an unbounded counter of uint16_t.
struct dj_counter_u16
{
    uint16_t initial;
    uint16_t value;
};                                                              //  4 bytes

// dj_counter_i16
//   struct: an unbounded counter of int16_t.
struct dj_counter_i16
{
    int16_t initial;
    int16_t value;
};                                                              //  4 bytes

// dj_counter_u32
//   struct: an unbounded counter of uint32_t.
struct dj_counter_u32
{
    uint32_t initial;
    uint32_t value;
};                                                              //  8 bytes

// dj_counter_i32
//   struct: an unbounded counter of int32_t.
struct dj_counter_i32
{
    int32_t initial;
    int32_t value;
};                                                              //  8 bytes

// dj_counter_u64
//   struct: an unbounded counter of uint64_t.
struct dj_counter_u64
{
    uint64_t initial;
    uint64_t value;
};                                                              // 16 bytes

// dj_counter_i64
//   struct: an unbounded counter of int64_t.
struct dj_counter_i64
{
    int64_t initial;
    int64_t value;
};                                                              // 16 bytes

// 1.3    The bounded counters
//------------------------------------------------------------------------------
//   `lower_gap` is how far the lower bound sits above the type's minimum, and
// `upper_gap` how far the upper bound sits below its maximum; zero is no bound.
// Each gap is of the type's unsigned type.

// dj_counter_u8_bounded
//   struct: a bounded counter of uint8_t.
struct dj_counter_u8_bounded
{
    uint8_t initial;
    uint8_t value;
    uint8_t lower_gap;
    uint8_t upper_gap;
};                                                              //  4 bytes

// dj_counter_i8_bounded
//   struct: a bounded counter of int8_t.
struct dj_counter_i8_bounded
{
    int8_t  initial;
    int8_t  value;
    uint8_t lower_gap;
    uint8_t upper_gap;
};                                                              //  4 bytes

// dj_counter_u16_bounded
//   struct: a bounded counter of uint16_t.
struct dj_counter_u16_bounded
{
    uint16_t initial;
    uint16_t value;
    uint16_t lower_gap;
    uint16_t upper_gap;
};                                                              //  8 bytes

// dj_counter_i16_bounded
//   struct: a bounded counter of int16_t.
struct dj_counter_i16_bounded
{
    int16_t  initial;
    int16_t  value;
    uint16_t lower_gap;
    uint16_t upper_gap;
};                                                              //  8 bytes

// dj_counter_u32_bounded
//   struct: a bounded counter of uint32_t.
struct dj_counter_u32_bounded
{
    uint32_t initial;
    uint32_t value;
    uint32_t lower_gap;
    uint32_t upper_gap;
};                                                              // 16 bytes

// dj_counter_i32_bounded
//   struct: a bounded counter of int32_t.
struct dj_counter_i32_bounded
{
    int32_t  initial;
    int32_t  value;
    uint32_t lower_gap;
    uint32_t upper_gap;
};                                                              // 16 bytes

// dj_counter_u64_bounded
//   struct: a bounded counter of uint64_t.
struct dj_counter_u64_bounded
{
    uint64_t initial;
    uint64_t value;
    uint64_t lower_gap;
    uint64_t upper_gap;
};                                                              // 32 bytes

// dj_counter_i64_bounded
//   struct: a bounded counter of int64_t.
struct dj_counter_i64_bounded
{
    int64_t  initial;
    int64_t  value;
    uint64_t lower_gap;
    uint64_t upper_gap;
};                                                              // 32 bytes

// 1.4    Any counter
//------------------------------------------------------------------------------
// 1.4.1
// dj_count
//   struct: a value of any counter type, exactly, as a sign and a magnitude.
// INT64_MIN is { 2^63, true }; UINT64_MAX is { UINT64_MAX, false }; zero is
// never negative.
struct dj_count
{
    uint64_t magnitude;
    bool     negative;
};

// 1.4.2
// dj_counter_ops
//   struct: one kind's operations, for every type of that kind. A kind keeps
// one constant table - the plain and bounded kinds here, the atomic and mutex
// kinds in their own headers - and the type travels in the reference. Every
// slot is set; each does what the kind's typed function of the same name does,
// with the amount as a magnitude in 64 bits that the type's own amounts cut
// short at its limits.
struct dj_counter_ops
{
    bool            (*add)(void*                _counter,
                           enum dj_counter_type _type,
                           uint64_t             _amount);
    bool            (*sub)(void*                _counter,
                           enum dj_counter_type _type,
                           uint64_t             _amount);
    void            (*reset)(void*                _counter,
                             enum dj_counter_type _type);
    struct dj_count (*value)(const void*          _counter,
                             enum dj_counter_type _type);
    struct dj_count (*initial)(const void*          _counter,
                               enum dj_counter_type _type);
};

// 1.4.3
// dj_counter_ref
//   struct: any counter: its kind's table, the counter, and its type. Copied
// by value; the counter stays the caller's, and must outlive every reference
// to it. A zero-filled reference is no counter: its operations do nothing and
// fail, and its value is 0.
struct dj_counter_ref
{
    const struct dj_counter_ops* ops;      // the kind's operations
    void*                        counter;  // the counter they act on
    unsigned char                type;     // its enum dj_counter_type
};

// 1.4.4
// D_COUNTER_REF_NONE
//   constant: an initializer for a reference to no counter.
#define D_COUNTER_REF_NONE  { NULL, NULL, 0 }

// 1.4.5    The plain kind's tables (counter.c)
//------------------------------------------------------------------------------
// dj_counter_plain_ops
//   constant: the unbounded counters' operations.
extern const struct dj_counter_ops dj_counter_plain_ops;

// dj_counter_bounded_ops
//   constant: the bounded counters' operations.
extern const struct dj_counter_ops dj_counter_bounded_ops;


//==============================================================================
// 2.  THE MASTERS (internal)
//==============================================================================
//   each operation once per arithmetic class. A master acts on a value through
// its address, so counters, timers and the other kinds share them. Values
// here are biased: the stored bits with the sign bit flipped for a signed
// type, so that every type orders as its unsigned type does.

// 2.1    What a type implies
//------------------------------------------------------------------------------
/**
 * @brief Gives the type's width in bits.
 *
 * @param[in] _type  the counter's type.
 * @return the width: 8, 16, 32 or 64.
 */
D_STATIC_INLINE
unsigned
d_internal_counter_bits(
    enum dj_counter_type _type
)
{
    return 8u << ((unsigned)_type >> 1);
}

/**
 * @brief Gives the type's unsigned maximum, for the 32-bit class.
 *
 * @param[in] _type  the counter's type.
 * @return the maximum of the type with its width and no sign.
 */
D_STATIC_INLINE
uint32_t
d_internal_counter_umax32(
    enum dj_counter_type _type
)
{
    return UINT32_MAX >> (32u - d_internal_counter_bits(_type));
}

/**
 * @brief Gives the type's unsigned maximum, for the 64-bit class.
 *
 * @param[in] _type  the counter's type.
 * @return the maximum of the type with its width and no sign.
 */
D_STATIC_INLINE
uint64_t
d_internal_counter_umax64(
    enum dj_counter_type _type
)
{
    return UINT64_MAX >> (64u - d_internal_counter_bits(_type));
}

/**
 * @brief Gives the type's sign bit, for the 32-bit class.
 *
 * @param[in] _type  the counter's type.
 * @return the sign bit, or 0 for an unsigned type.
 */
D_STATIC_INLINE
uint32_t
d_internal_counter_sign32(
    enum dj_counter_type _type
)
{
    return (uint32_t)((unsigned)_type & 1u)
               << (d_internal_counter_bits(_type) - 1u);
}

/**
 * @brief Gives the type's sign bit, for the 64-bit class.
 *
 * @param[in] _type  the counter's type.
 * @return the sign bit, or 0 for an unsigned type.
 */
D_STATIC_INLINE
uint64_t
d_internal_counter_sign64(
    enum dj_counter_type _type
)
{
    return (uint64_t)((unsigned)_type & 1u)
               << (d_internal_counter_bits(_type) - 1u);
}

// 2.2    Loading and storing, biased
//------------------------------------------------------------------------------
/**
 * @brief Reads a value of a type of the 32-bit class, biased.
 *
 * @param[in] _value  the value's address.
 * @param[in] _type   the counter's type.
 * @return the value with its sign bit flipped, so that it orders as its
 *         unsigned type does.
 */
D_STATIC_INLINE
uint32_t
d_internal_counter_load32(
    const void*          _value,
    enum dj_counter_type _type
)
{
    uint32_t bits = 0u;

    // the value's own width
    switch (d_internal_counter_bits(_type))
    {
        case 8:
            bits = *(const uint8_t*)_value;
            break;

        case 16:
            bits = *(const uint16_t*)_value;
            break;

        default:
            bits = *(const uint32_t*)_value;
            break;
    }

    return bits ^ d_internal_counter_sign32(_type);
}

/**
 * @brief Writes a biased value of a type of the 32-bit class.
 *
 * @param[out] _value   the value's address.
 * @param[in]  _type    the counter's type.
 * @param[in]  _biased  the value, biased.
 */
D_STATIC_INLINE
void
d_internal_counter_store32(
    void*                _value,
    enum dj_counter_type _type,
    uint32_t             _biased
)
{
    const uint32_t bits = _biased ^ d_internal_counter_sign32(_type);

    // the value's own width
    switch (d_internal_counter_bits(_type))
    {
        case 8:
            *(uint8_t*)_value = (uint8_t)bits;
            break;

        case 16:
            *(uint16_t*)_value = (uint16_t)bits;
            break;

        default:
            *(uint32_t*)_value = bits;
            break;
    }

    return;
}

/**
 * @brief Reads a value of a type of any width, biased.
 *
 * @param[in] _value  the value's address.
 * @param[in] _type   the counter's type.
 * @return the value with its sign bit flipped, so that it orders as its
 *         unsigned type does.
 */
D_STATIC_INLINE
uint64_t
d_internal_counter_load64(
    const void*          _value,
    enum dj_counter_type _type
)
{
    uint64_t bits = 0u;

    // the value's own width
    switch (d_internal_counter_bits(_type))
    {
        case 8:
            bits = *(const uint8_t*)_value;
            break;

        case 16:
            bits = *(const uint16_t*)_value;
            break;

        case 32:
            bits = *(const uint32_t*)_value;
            break;

        default:
            bits = *(const uint64_t*)_value;
            break;
    }

    return bits ^ d_internal_counter_sign64(_type);
}

/**
 * @brief Writes a biased value of a type of any width.
 *
 * @param[out] _value   the value's address.
 * @param[in]  _type    the counter's type.
 * @param[in]  _biased  the value, biased.
 */
D_STATIC_INLINE
void
d_internal_counter_store64(
    void*                _value,
    enum dj_counter_type _type,
    uint64_t             _biased
)
{
    const uint64_t bits = _biased ^ d_internal_counter_sign64(_type);

    // the value's own width
    switch (d_internal_counter_bits(_type))
    {
        case 8:
            *(uint8_t*)_value = (uint8_t)bits;
            break;

        case 16:
            *(uint16_t*)_value = (uint16_t)bits;
            break;

        case 32:
            *(uint32_t*)_value = (uint32_t)bits;
            break;

        default:
            *(uint64_t*)_value = bits;
            break;
    }

    return;
}

/**
 * @brief Gives a biased value as a struct dj_count.
 *
 * @param[in] _type    the counter's type.
 * @param[in] _biased  the value, biased.
 * @return its sign and its magnitude.
 */
D_STATIC_INLINE
struct dj_count
d_internal_counter_count64(
    enum dj_counter_type _type,
    uint64_t             _biased
)
{
    const uint64_t  zero  = d_internal_counter_sign64(_type);
    struct dj_count count = { 0u, false };

    count.negative  = (_biased < zero);
    count.magnitude = count.negative ? (zero - _biased) : (_biased - zero);

    return count;
}

// 2.3    The operations, 32-bit class
//------------------------------------------------------------------------------
//   A value outside its bounds can be made only by writing the fields by hand;
// a step from one does not move it, and fails.

/**
 * @brief Moves a biased value up or down by an amount, held within its bounds;
 *        32-bit class.
 *
 * @param[in]  _type       the counter's type.
 * @param[in]  _value      the value, biased.
 * @param[in]  _is_up      `true` to move up, `false` to move down.
 * @param[in]  _amount     the amount, a magnitude.
 * @param[in]  _lower_gap  the lower bound, biased: its distance above the
 *                         type's minimum; 0 for none.
 * @param[in]  _upper_gap  the upper bound's distance below the type's maximum;
 *                         0 for none.
 * @param[out] _is_whole   set to whether the whole amount applied.
 * @return the value moved, or the bound it stopped at; a value outside its
 *         bounds as it is, with `*_is_whole` false.
 */
D_STATIC_INLINE
uint32_t
d_internal_counter_step32(
    enum dj_counter_type _type,
    uint32_t             _value,
    bool                 _is_up,
    uint32_t             _amount,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap,
    bool*                _is_whole
)
{
    const uint32_t ceiling = d_internal_counter_umax32(_type) - _upper_gap;

    // a value outside its bounds does not move
    if ( (_value > ceiling) ||
         (_value < _lower_gap) )
    {
        *_is_whole = false;

        return _value;
    }

    // up, at most to the ceiling
    if (_is_up)
    {
        *_is_whole = (_amount <= ceiling - _value);

        return *_is_whole ? (_value + _amount) : ceiling;
    }

    *_is_whole = (_amount <= _value - _lower_gap);

    return *_is_whole ? (_value - _amount) : _lower_gap;
}

/**
 * @brief Moves a value up by an amount, at most to its upper bound; 32-bit
 *        class.
 *
 * @param[in,out] _value      the value's address.
 * @param[in]     _type       the counter's type.
 * @param[in]     _amount     the amount, a magnitude.
 * @param[in]     _lower_gap  the lower bound, biased: its distance above the
 *                            type's minimum; 0 for none.
 * @param[in]     _upper_gap  the upper bound's distance below the type's
 *                            maximum; 0 for none.
 * @return `true` when it moved by the whole amount.
 */
D_STATIC_INLINE
bool
d_internal_counter_add32(
    void*                _value,
    enum dj_counter_type _type,
    uint32_t             _amount,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap
)
{
    bool           whole = false;
    const uint32_t moved =
        d_internal_counter_step32(_type,
                                  d_internal_counter_load32(_value,
                                                            _type),
                                  true,
                                  _amount,
                                  _lower_gap,
                                  _upper_gap,
                                  &whole);

    d_internal_counter_store32(_value,
                               _type,
                               moved);

    return whole;
}

/**
 * @brief Moves a value down by an amount, at most to its lower bound; 32-bit
 *        class.
 *
 * @param[in,out] _value      the value's address.
 * @param[in]     _type       the counter's type.
 * @param[in]     _amount     the amount, a magnitude.
 * @param[in]     _lower_gap  the lower bound, biased: its distance above the
 *                            type's minimum; 0 for none.
 * @param[in]     _upper_gap  the upper bound's distance below the type's
 *                            maximum; 0 for none.
 * @return `true` when it moved by the whole amount.
 */
D_STATIC_INLINE
bool
d_internal_counter_sub32(
    void*                _value,
    enum dj_counter_type _type,
    uint32_t             _amount,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap
)
{
    bool           whole = false;
    const uint32_t moved =
        d_internal_counter_step32(_type,
                                  d_internal_counter_load32(_value,
                                                            _type),
                                  false,
                                  _amount,
                                  _lower_gap,
                                  _upper_gap,
                                  &whole);

    d_internal_counter_store32(_value,
                               _type,
                               moved);

    return whole;
}

/**
 * @brief Gives a value less its initial value; 32-bit class.
 *
 * @param[in] _value    the value's address.
 * @param[in] _initial  the initial value's address.
 * @param[in] _type     the counter's type.
 * @return the difference, exact: every difference in the class fits in 64 bits.
 */
D_STATIC_INLINE
int64_t
d_internal_counter_delta32(
    const void*          _value,
    const void*          _initial,
    enum dj_counter_type _type
)
{
    return (int64_t)d_internal_counter_load32(_value,
                                              _type)
         - (int64_t)d_internal_counter_load32(_initial,
                                              _type);
}

/**
 * @brief Adds a source's movement since its start to a value; 32-bit class.
 *
 * @param[in,out] _value           the value's address.
 * @param[in]     _type            the counter's type.
 * @param[in]     _source_value    the source's value's address.
 * @param[in]     _source_initial  the source's initial value's address.
 * @param[in]     _lower_gap       the lower bound, biased: its distance above
 *                                 the type's minimum; 0 for none.
 * @param[in]     _upper_gap       the upper bound's distance below the type's
 *                                 maximum; 0 for none.
 * @return `true` when the whole movement applied.
 *
 * The source is read before the value is written, so a counter merged into
 * itself adds its own movement once.
 */
D_STATIC_INLINE
bool
d_internal_counter_merge32(
    void*                _value,
    enum dj_counter_type _type,
    const void*          _source_value,
    const void*          _source_initial,
    uint32_t             _lower_gap,
    uint32_t             _upper_gap
)
{
    const uint32_t now   = d_internal_counter_load32(_source_value,
                                                     _type);
    const uint32_t start = d_internal_counter_load32(_source_initial,
                                                     _type);

    return (now >= start)
        ? d_internal_counter_add32(_value,
                                   _type,
                                   now - start,
                                   _lower_gap,
                                   _upper_gap)
        : d_internal_counter_sub32(_value,
                                   _type,
                                   start - now,
                                   _lower_gap,
                                   _upper_gap);
}

/**
 * @brief Says whether a value sits on its lower bound; 32-bit class.
 *
 * @param[in] _value      the value's address.
 * @param[in] _type       the counter's type.
 * @param[in] _lower_gap  the lower bound, biased: its distance above the type's
 *                        minimum; 0 for none.
 * @return `true` when it does.
 */
D_STATIC_INLINE
bool
d_internal_counter_at_min32(
    const void*          _value,
    enum dj_counter_type _type,
    uint32_t             _lower_gap
)
{
    return d_internal_counter_load32(_value,
                                     _type) == _lower_gap;
}

/**
 * @brief Says whether a value sits on its upper bound; 32-bit class.
 *
 * @param[in] _value      the value's address.
 * @param[in] _type       the counter's type.
 * @param[in] _upper_gap  the upper bound's distance below the type's maximum; 0
 *                        for none.
 * @return `true` when it does.
 */
D_STATIC_INLINE
bool
d_internal_counter_at_max32(
    const void*          _value,
    enum dj_counter_type _type,
    uint32_t             _upper_gap
)
{
    return d_internal_counter_load32(_value,
                                     _type)
        == d_internal_counter_umax32(_type) - _upper_gap;
}

// 2.4    The operations, 64-bit class
//------------------------------------------------------------------------------
//   the same operations, line for line. They serve every width, so the
// reference layer (counter.c) and the other kinds use them for any type.

/**
 * @brief d_internal_counter_step32, in 64 bits.
 *
 * @param[in]  _type       the counter's type.
 * @param[in]  _value      the value, biased.
 * @param[in]  _is_up      `true` to move up, `false` to move down.
 * @param[in]  _amount     the amount, a magnitude.
 * @param[in]  _lower_gap  the lower bound, biased: its distance above the
 *                         type's minimum; 0 for none.
 * @param[in]  _upper_gap  the upper bound's distance below the type's maximum;
 *                         0 for none.
 * @param[out] _is_whole   set to whether the whole amount applied.
 * @return the value moved, or the bound it stopped at; a value outside its
 *         bounds as it is, with `*_is_whole` false.
 */
D_STATIC_INLINE
uint64_t
d_internal_counter_step64(
    enum dj_counter_type _type,
    uint64_t             _value,
    bool                 _is_up,
    uint64_t             _amount,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap,
    bool*                _is_whole
)
{
    const uint64_t ceiling = d_internal_counter_umax64(_type) - _upper_gap;

    // a value outside its bounds does not move
    if ( (_value > ceiling) ||
         (_value < _lower_gap) )
    {
        *_is_whole = false;

        return _value;
    }

    // up, at most to the ceiling
    if (_is_up)
    {
        *_is_whole = (_amount <= ceiling - _value);

        return *_is_whole ? (_value + _amount) : ceiling;
    }

    *_is_whole = (_amount <= _value - _lower_gap);

    return *_is_whole ? (_value - _amount) : _lower_gap;
}

/**
 * @brief d_internal_counter_add32, in 64 bits.
 *
 * @param[in,out] _value      the value's address.
 * @param[in]     _type       the counter's type.
 * @param[in]     _amount     the amount, a magnitude.
 * @param[in]     _lower_gap  the lower bound, biased: its distance above the
 *                            type's minimum; 0 for none.
 * @param[in]     _upper_gap  the upper bound's distance below the type's
 *                            maximum; 0 for none.
 * @return `true` when it moved by the whole amount.
 */
D_STATIC_INLINE
bool
d_internal_counter_add64(
    void*                _value,
    enum dj_counter_type _type,
    uint64_t             _amount,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap
)
{
    bool           whole = false;
    const uint64_t moved =
        d_internal_counter_step64(_type,
                                  d_internal_counter_load64(_value,
                                                            _type),
                                  true,
                                  _amount,
                                  _lower_gap,
                                  _upper_gap,
                                  &whole);

    d_internal_counter_store64(_value,
                               _type,
                               moved);

    return whole;
}

/**
 * @brief d_internal_counter_sub32, in 64 bits.
 *
 * @param[in,out] _value      the value's address.
 * @param[in]     _type       the counter's type.
 * @param[in]     _amount     the amount, a magnitude.
 * @param[in]     _lower_gap  the lower bound, biased: its distance above the
 *                            type's minimum; 0 for none.
 * @param[in]     _upper_gap  the upper bound's distance below the type's
 *                            maximum; 0 for none.
 * @return `true` when it moved by the whole amount.
 */
D_STATIC_INLINE
bool
d_internal_counter_sub64(
    void*                _value,
    enum dj_counter_type _type,
    uint64_t             _amount,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap
)
{
    bool           whole = false;
    const uint64_t moved =
        d_internal_counter_step64(_type,
                                  d_internal_counter_load64(_value,
                                                            _type),
                                  false,
                                  _amount,
                                  _lower_gap,
                                  _upper_gap,
                                  &whole);

    d_internal_counter_store64(_value,
                               _type,
                               moved);

    return whole;
}

/**
 * @brief Gives a value less its initial value, of a type of any width.
 *
 * @param[in] _value    the value's address.
 * @param[in] _initial  the initial value's address.
 * @param[in] _type     the counter's type.
 * @return the difference, saturated at the int64_t range.
 */
D_STATIC_INLINE
int64_t
d_internal_counter_delta64(
    const void*          _value,
    const void*          _initial,
    enum dj_counter_type _type
)
{
    const uint64_t now   = d_internal_counter_load64(_value,
                                                     _type);
    const uint64_t start = d_internal_counter_load64(_initial,
                                                     _type);

    // a rise: the gap up, at most INT64_MAX
    if (now >= start)
    {
        const uint64_t rise = now - start;

        return (rise > (uint64_t)INT64_MAX) ? INT64_MAX : (int64_t)rise;
    }

    const uint64_t fall = start - now;

    // -(fall - 1) - 1 reaches INT64_MIN without overflowing
    return (fall > (uint64_t)INT64_MAX) ? INT64_MIN
                                        : -(int64_t)(fall - 1u) - 1;
}

/**
 * @brief d_internal_counter_merge32, in 64 bits.
 *
 * @param[in,out] _value           the value's address.
 * @param[in]     _type            the counter's type.
 * @param[in]     _source_value    the source's value's address.
 * @param[in]     _source_initial  the source's initial value's address.
 * @param[in]     _lower_gap       the lower bound, biased: its distance above
 *                                 the type's minimum; 0 for none.
 * @param[in]     _upper_gap       the upper bound's distance below the type's
 *                                 maximum; 0 for none.
 * @return `true` when the whole movement applied.
 */
D_STATIC_INLINE
bool
d_internal_counter_merge64(
    void*                _value,
    enum dj_counter_type _type,
    const void*          _source_value,
    const void*          _source_initial,
    uint64_t             _lower_gap,
    uint64_t             _upper_gap
)
{
    const uint64_t now   = d_internal_counter_load64(_source_value,
                                                     _type);
    const uint64_t start = d_internal_counter_load64(_source_initial,
                                                     _type);

    return (now >= start)
        ? d_internal_counter_add64(_value,
                                   _type,
                                   now - start,
                                   _lower_gap,
                                   _upper_gap)
        : d_internal_counter_sub64(_value,
                                   _type,
                                   start - now,
                                   _lower_gap,
                                   _upper_gap);
}

/**
 * @brief d_internal_counter_at_min32, in 64 bits.
 *
 * @param[in] _value      the value's address.
 * @param[in] _type       the counter's type.
 * @param[in] _lower_gap  the lower bound, biased: its distance above the type's
 *                        minimum; 0 for none.
 * @return `true` when the value sits on its lower bound.
 */
D_STATIC_INLINE
bool
d_internal_counter_at_min64(
    const void*          _value,
    enum dj_counter_type _type,
    uint64_t             _lower_gap
)
{
    return d_internal_counter_load64(_value,
                                     _type) == _lower_gap;
}

/**
 * @brief d_internal_counter_at_max32, in 64 bits.
 *
 * @param[in] _value      the value's address.
 * @param[in] _type       the counter's type.
 * @param[in] _upper_gap  the upper bound's distance below the type's maximum; 0
 *                        for none.
 * @return `true` when the value sits on its upper bound.
 */
D_STATIC_INLINE
bool
d_internal_counter_at_max64(
    const void*          _value,
    enum dj_counter_type _type,
    uint64_t             _upper_gap
)
{
    return d_internal_counter_load64(_value,
                                     _type)
        == d_internal_counter_umax64(_type) - _upper_gap;
}


//==============================================================================
// 3.  THE TYPED FUNCTIONS
//==============================================================================
//   made from D_COUNTER_TYPES, for each type <t>: u8, i8, u16, i16, u32, i32,
// u64 and i64. Every function accepts NULL: an operation on NULL does nothing
// and fails, and a query answers as a zero-filled counter would. For the u16
// counter, the first add below comes out as:
//
//     D_STATIC_INLINE
//     bool
//     d_counter_u16_add(
//         struct dj_counter_u16* _counter,
//         uint16_t               _amount
//     )
//     {
//         return ( (_counter != NULL) &&
//                  (d_internal_counter_add32(&_counter->value,
//                                            D_COUNTER_U16,
//                                            _amount,
//                                            0,
//                                            0)) );
//     }

// 3.1    Unbounded
//------------------------------------------------------------------------------
//   d_counter_<t>_init(counter, initial)          set at `initial`
//   d_counter_<t>_add(counter, amount)            up; false when cut short
//   d_counter_<t>_sub(counter, amount)            down; false when cut short
//   d_counter_<t>_merge(counter, source)          adds the source's movement
//   d_counter_<t>_merge_bounded(counter, source)  the same, from a bounded one
//   d_counter_<t>_reset(counter)                  back to `initial`
//   d_counter_<t>_value(counter)                  the count
//   d_counter_<t>_delta(counter)                  value - initial, in int64_t
//   d_counter_<t>_compare(a, b)                   -1, 0 or 1, by value
//   d_counter_<t>_at_min(counter)                 on the type's minimum
//   d_counter_<t>_at_max(counter)                 on the type's maximum
//   d_counter_<t>_ref(counter)                    any-counter reference

// D_INTERNAL_COUNTER_UNBOUNDED
//   macro: defines the unbounded functions above for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_UNBOUNDED(SFX, T, U, TYPE, CLASS)                  \
                                                                              \
    D_STATIC_INLINE                                                           \
    void                                                                      \
    d_counter_##SFX##_init(                                                   \
        struct dj_counter_##SFX* _counter,                                    \
        T                        _initial                                     \
    )                                                                         \
    {                                                                         \
        if (_counter != NULL)                                                 \
        {                                                                     \
            _counter->initial = _initial;                                     \
            _counter->value   = _initial;                                     \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_add(                                                    \
        struct dj_counter_##SFX* _counter,                                    \
        U                        _amount                                      \
    )                                                                         \
    {                                                                         \
        return ( (_counter != NULL) &&                                        \
                 (d_internal_counter_add##CLASS(&_counter->value,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                0,                            \
                                                0)) );                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_sub(                                                    \
        struct dj_counter_##SFX* _counter,                                    \
        U                        _amount                                      \
    )                                                                         \
    {                                                                         \
        return ( (_counter != NULL) &&                                        \
                 (d_internal_counter_sub##CLASS(&_counter->value,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                0,                            \
                                                0)) );                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_merge(                                                  \
        struct dj_counter_##SFX*       _destination,                          \
        const struct dj_counter_##SFX* _source                                \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_internal_counter_merge##CLASS(&_destination->value,       \
                                                  TYPE,                       \
                                                  &_source->value,            \
                                                  &_source->initial,          \
                                                  0,                          \
                                                  0)) );                      \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_merge_bounded(                                          \
        struct dj_counter_##SFX*                 _destination,                \
        const struct dj_counter_##SFX##_bounded* _source                      \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_internal_counter_merge##CLASS(&_destination->value,       \
                                                  TYPE,                       \
                                                  &_source->value,            \
                                                  &_source->initial,          \
                                                  0,                          \
                                                  0)) );                      \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    void                                                                      \
    d_counter_##SFX##_reset(                                                  \
        struct dj_counter_##SFX* _counter                                     \
    )                                                                         \
    {                                                                         \
        if (_counter != NULL)                                                 \
        {                                                                     \
            _counter->value = _counter->initial;                              \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    T                                                                         \
    d_counter_##SFX##_value(                                                  \
        const struct dj_counter_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        return (_counter != NULL) ? _counter->value : (T)0;                   \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int64_t                                                                   \
    d_counter_##SFX##_delta(                                                  \
        const struct dj_counter_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        return (_counter != NULL)                                             \
            ? d_internal_counter_delta##CLASS(&_counter->value,               \
                                              &_counter->initial,             \
                                              TYPE)                           \
            : 0;                                                              \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int                                                                       \
    d_counter_##SFX##_compare(                                                \
        const struct dj_counter_##SFX* _a,                                    \
        const struct dj_counter_##SFX* _b                                     \
    )                                                                         \
    {                                                                         \
        T a = (_a != NULL) ? _a->value : (T)0;                                \
        T b = (_b != NULL) ? _b->value : (T)0;                                \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_at_min(                                                 \
        const struct dj_counter_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        const T zero = 0;                                                     \
                                                                              \
        return d_internal_counter_at_min##CLASS(                              \
                   (_counter != NULL) ? &_counter->value : &zero,             \
                   TYPE,                                                      \
                   0);                                                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_at_max(                                                 \
        const struct dj_counter_##SFX* _counter                               \
    )                                                                         \
    {                                                                         \
        const T zero = 0;                                                     \
                                                                              \
        return d_internal_counter_at_max##CLASS(                              \
                   (_counter != NULL) ? &_counter->value : &zero,             \
                   TYPE,                                                      \
                   0);                                                        \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    struct dj_counter_ref                                                     \
    d_counter_##SFX##_ref(                                                    \
        struct dj_counter_##SFX* _counter                                     \
    )                                                                         \
    {                                                                         \
        struct dj_counter_ref ref = D_COUNTER_REF_NONE;                       \
                                                                              \
        ref.ops     = (_counter != NULL) ? &dj_counter_plain_ops : NULL;       \
        ref.counter = _counter;                                               \
        ref.type    = (unsigned char)TYPE;                                    \
                                                                              \
        return ref;                                                           \
    }

// 3.2    Bounded
//------------------------------------------------------------------------------
//   d_counter_<t>_bounded_init(counter, initial, lower, upper)
//                                                  set, held in [lower, upper]
//   d_counter_<t>_bounded_add(counter, amount)     up, at most to upper
//   d_counter_<t>_bounded_sub(counter, amount)     down, at least to lower
//   d_counter_<t>_bounded_merge(counter, source)   from a bounded source
//   d_counter_<t>_bounded_merge_unbounded(counter, source)
//                                                  from an unbounded source
//   d_counter_<t>_bounded_reset(counter)           back to `initial`
//   d_counter_<t>_bounded_value(counter)           the count
//   d_counter_<t>_bounded_delta(counter)           value - initial, in int64_t
//   d_counter_<t>_bounded_compare(a, b)            -1, 0 or 1, by value
//   d_counter_<t>_bounded_at_min(counter)          on its lower bound
//   d_counter_<t>_bounded_at_max(counter)          on its upper bound
//   d_counter_<t>_bounded_lower(counter)           the lower bound
//   d_counter_<t>_bounded_upper(counter)           the upper bound
//   d_counter_<t>_bounded_ref(counter)             any-counter reference
//
//   init refuses a range that is empty or does not hold `initial`, and then
// leaves the counter zero-filled, at 0 over the whole range, so it is never
// left unset. A merge moves by the source's movement since its start, held in
// the destination's bounds.

// D_INTERNAL_COUNTER_BOUNDED
//   macro: defines the bounded functions above for one row of
// D_COUNTER_TYPES.
#define D_INTERNAL_COUNTER_BOUNDED(SFX, T, U, TYPE, CLASS)                    \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_init(                                           \
        struct dj_counter_##SFX##_bounded* _counter,                          \
        T                                  _initial,                          \
        T                                  _lower,                            \
        T                                  _upper                             \
    )                                                                         \
    {                                                                         \
        if (_counter == NULL)                                                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
                                                                              \
        if ( (_lower > _upper)    ||                                          \
             (_initial < _lower)  ||                                          \
             (_initial > _upper) )                                            \
        {                                                                     \
            _counter->initial   = 0;                                          \
            _counter->value     = 0;                                          \
            _counter->lower_gap = 0;                                          \
            _counter->upper_gap = 0;                                          \
                                                                              \
            return false;                                                     \
        }                                                                     \
                                                                              \
        /* the bounds, biased: each gap is a distance in the unsigned type */ \
        const U sign  = (U)d_internal_counter_sign##CLASS(TYPE);              \
        const U most  = (U)d_internal_counter_umax##CLASS(TYPE);              \
        const U lower = (U)((U)_lower ^ sign);                                \
        const U upper = (U)((U)_upper ^ sign);                                \
                                                                              \
        _counter->initial   = _initial;                                       \
        _counter->value     = _initial;                                       \
        _counter->lower_gap = lower;                                          \
        _counter->upper_gap = (U)(most - upper);                              \
                                                                              \
        return true;                                                          \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_add(                                            \
        struct dj_counter_##SFX##_bounded* _counter,                          \
        U                                  _amount                            \
    )                                                                         \
    {                                                                         \
        return ( (_counter != NULL) &&                                        \
                 (d_internal_counter_add##CLASS(&_counter->value,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                _counter->lower_gap,          \
                                                _counter->upper_gap)) );      \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_sub(                                            \
        struct dj_counter_##SFX##_bounded* _counter,                          \
        U                                  _amount                            \
    )                                                                         \
    {                                                                         \
        return ( (_counter != NULL) &&                                        \
                 (d_internal_counter_sub##CLASS(&_counter->value,             \
                                                TYPE,                         \
                                                _amount,                      \
                                                _counter->lower_gap,          \
                                                _counter->upper_gap)) );      \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_merge(                                          \
        struct dj_counter_##SFX##_bounded*       _destination,                \
        const struct dj_counter_##SFX##_bounded* _source                      \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_internal_counter_merge##CLASS(                            \
                      &_destination->value,                                   \
                      TYPE,                                                   \
                      &_source->value,                                        \
                      &_source->initial,                                      \
                      _destination->lower_gap,                                \
                      _destination->upper_gap)) );                            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_merge_unbounded(                                \
        struct dj_counter_##SFX##_bounded* _destination,                      \
        const struct dj_counter_##SFX*     _source                            \
    )                                                                         \
    {                                                                         \
        return ( (_destination != NULL)  &&                                   \
                 (_source != NULL)       &&                                   \
                 (d_internal_counter_merge##CLASS(                            \
                      &_destination->value,                                   \
                      TYPE,                                                   \
                      &_source->value,                                        \
                      &_source->initial,                                      \
                      _destination->lower_gap,                                \
                      _destination->upper_gap)) );                            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    void                                                                      \
    d_counter_##SFX##_bounded_reset(                                          \
        struct dj_counter_##SFX##_bounded* _counter                           \
    )                                                                         \
    {                                                                         \
        if (_counter != NULL)                                                 \
        {                                                                     \
            _counter->value = _counter->initial;                              \
        }                                                                     \
                                                                              \
        return;                                                               \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    T                                                                         \
    d_counter_##SFX##_bounded_value(                                          \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        return (_counter != NULL) ? _counter->value : (T)0;                   \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int64_t                                                                   \
    d_counter_##SFX##_bounded_delta(                                          \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        return (_counter != NULL)                                             \
            ? d_internal_counter_delta##CLASS(&_counter->value,               \
                                              &_counter->initial,             \
                                              TYPE)                           \
            : 0;                                                              \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    int                                                                       \
    d_counter_##SFX##_bounded_compare(                                        \
                                                                              \
                                                                              \
                                                                              \
                                                                              \
        const struct dj_counter_##SFX##_bounded* _a,                          \
        const struct dj_counter_##SFX##_bounded* _b                           \
    )                                                                         \
    {                                                                         \
        T a = (_a != NULL) ? _a->value : (T)0;                                \
        T b = (_b != NULL) ? _b->value : (T)0;                                \
                                                                              \
        return (a > b) - (a < b);                                             \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_at_min(                                         \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        const T zero = 0;                                                     \
                                                                              \
        return (_counter != NULL)                                             \
            ? d_internal_counter_at_min##CLASS(&_counter->value,              \
                                               TYPE,                          \
                                               _counter->lower_gap)           \
            : d_internal_counter_at_min##CLASS(&zero,                         \
                                               TYPE,                          \
                                               0);                            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    bool                                                                      \
    d_counter_##SFX##_bounded_at_max(                                         \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        const T zero = 0;                                                     \
                                                                              \
        return (_counter != NULL)                                             \
            ? d_internal_counter_at_max##CLASS(&_counter->value,              \
                                               TYPE,                          \
                                               _counter->upper_gap)           \
            : d_internal_counter_at_max##CLASS(&zero,                         \
                                               TYPE,                          \
                                               0);                            \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    T                                                                         \
    d_counter_##SFX##_bounded_lower(                                          \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        const U gap   = (_counter != NULL) ? _counter->lower_gap : (U)0;      \
        T       bound = 0;                                                    \
                                                                              \
        d_internal_counter_store##CLASS(&bound,                               \
                                        TYPE,                                 \
                                        gap);                                 \
                                                                              \
        return bound;                                                         \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    T                                                                         \
    d_counter_##SFX##_bounded_upper(                                          \
        const struct dj_counter_##SFX##_bounded* _counter                     \
    )                                                                         \
    {                                                                         \
        const U gap   = (_counter != NULL) ? _counter->upper_gap : (U)0;      \
        const U most  = (U)d_internal_counter_umax##CLASS(TYPE);              \
        T       bound = 0;                                                    \
                                                                              \
        d_internal_counter_store##CLASS(&bound,                               \
                                        TYPE,                                 \
                                        (U)(most - gap));                     \
                                                                              \
        return bound;                                                         \
    }                                                                         \
                                                                              \
    D_STATIC_INLINE                                                           \
    struct dj_counter_ref                                                     \
    d_counter_##SFX##_bounded_ref(                                            \
        struct dj_counter_##SFX##_bounded* _counter                           \
    )                                                                         \
    {                                                                         \
        struct dj_counter_ref ref = D_COUNTER_REF_NONE;                       \
                                                                              \
        ref.ops     = (_counter != NULL) ? &dj_counter_bounded_ops : NULL;     \
        ref.counter = _counter;                                               \
        ref.type    = (unsigned char)TYPE;                                    \
                                                                              \
        return ref;                                                           \
    }

D_COUNTER_TYPES(D_INTERNAL_COUNTER_UNBOUNDED)
D_COUNTER_TYPES(D_INTERNAL_COUNTER_BOUNDED)


//==============================================================================
// 4.  ANY COUNTER
//==============================================================================
//   through the kind's table, with the type from the reference; each costs a
// call and a switch on the type, paid only by code that uses a reference. An
// amount is a magnitude in 64 bits; a type narrower than that moves at most
// to its limit, and reports the cut.

/**
 * @brief Moves the referenced counter up by `_amount`.
 *
 * @param[in] _ref     the counter; a reference to none fails.
 * @param[in] _amount  how far.
 * @return `true` when the whole amount applied; `false` when it was cut short
 *         at a limit or a bound, or `_ref` is no counter.
 */
bool
d_counter_ref_add(
    struct dj_counter_ref _ref,
    uint64_t              _amount
);

/**
 * @brief Moves the referenced counter down by `_amount`.
 *
 * @param[in] _ref     the counter; a reference to none fails.
 * @param[in] _amount  how far.
 * @return as d_counter_ref_add.
 */
bool
d_counter_ref_sub(
    struct dj_counter_ref _ref,
    uint64_t              _amount
);

/**
 * @brief Moves the referenced counter by a signed `_amount`: up when it is
 *        positive, down when it is negative.
 *
 * @param[in] _ref     the counter; a reference to none fails.
 * @param[in] _amount  how far, and which way.
 * @return as d_counter_ref_add.
 */
bool
d_counter_ref_step(
    struct dj_counter_ref _ref,
    int64_t               _amount
);

/**
 * @brief Returns the referenced counter to its start.
 *
 * @param[in] _ref  the counter; a reference to none is ignored.
 */
void
d_counter_ref_reset(
    struct dj_counter_ref _ref
);

/**
 * @brief The referenced counter's value, exactly.
 *
 * @param[in] _ref  the counter.
 * @return its value; zero for a reference to none.
 */
struct dj_count
d_counter_ref_value(
    struct dj_counter_ref _ref
);

/**
 * @brief The referenced counter's start, exactly.
 *
 * @param[in] _ref  the counter.
 * @return its start; zero for a reference to none.
 */
struct dj_count
d_counter_ref_initial(
    struct dj_counter_ref _ref
);

/**
 * @brief The referenced counter's value as an int64_t, held in its range.
 *
 * @param[in] _ref  the counter.
 * @return its value, INT64_MAX for a uint64_t value above it, and 0 for a
 *         reference to none.
 */
int64_t
d_counter_ref_value_i64(
    struct dj_counter_ref _ref
);

/**
 * @brief Adds one counter's movement since its start to another, of any type
 *        and kind.
 *
 * @note The source's value and start are read once each, so a source still
 *       being counted contributes what it held then. The movement is exact in
 *       64 bits; a destination of a narrower type moves at most to its limit.
 *       A counter merged into itself adds its movement once.
 *
 * @param[in] _destination  the counter that gains the movement.
 * @param[in] _source       the counter whose movement is added.
 * @return `true` when the whole movement applied; `false` when it was cut
 *         short, or either reference is no counter.
 */
bool
d_counter_ref_merge(
    struct dj_counter_ref _destination,
    struct dj_counter_ref _source
);

/**
 * @brief Whether `_ref` refers to a counter.
 *
 * @param[in] _ref  the reference.
 * @return `true` when it has a table, a counter and a known type.
 */
bool
d_counter_ref_is_valid(
    struct dj_counter_ref _ref
);

/**
 * @brief The struct dj_count of a signed value.
 *
 * @param[in] _value  the value.
 * @return it, as a sign and a magnitude.
 */
struct dj_count
d_count_of_i64(
    int64_t _value
);

/**
 * @brief Orders two counts.
 *
 * @param[in] _a  one count.
 * @param[in] _b  the other.
 * @return -1, 0 or 1 as `_a` is less than, equal to or greater than `_b`.
 */
int
d_count_compare(
    struct dj_count _a,
    struct dj_count _b
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COUNTER_H
