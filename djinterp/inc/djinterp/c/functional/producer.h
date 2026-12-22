/*******************************************************************************
* djinterp [functional]                                               producer.h
*
* Pull-based producers: a state struct plus a `next` step.
*   A producer is the dual of a consumer. Where a consumer absorbs elements one
* at a time, a producer emits them one at a time on demand: `next` writes the
* next value into a caller-supplied buffer and reports whether there was one.
* That single operation is the whole protocol, and it is what lets a producer
* stand in for an array anywhere a reducer is driven.
*   C++ spells the emitted type as a template parameter; C cannot, so a producer
* carries `value_size` and writes bytes. Integer ranges therefore emit
* `intmax_t`: it is the widest lowering of `DRangeHelper<Int>` that does not
* fork the type per width, and narrowing is the caller's business.
*   Producers are stateful and one-shot: pulling consumes. Every state struct
* here is caller-owned, so nothing in this header allocates. Adapters
* (`take_n`, `filter`, `transform`, `concat`, …) borrow their inner producer by
* pointer, which must outlive the adapter.
*   Many producers are notionally infinite (`repeat`, `generate`, `iterate`) and
* become finite only when bounded by `take_n`. Draining an unbounded producer
* does not return.
*
* HOW TO USE
* ----------
*   Include producer.h to pull elements one at a time: d_producer_empty,
* d_producer_range, d_producer_repeat_n and the array and generator producers
* make a source; d_producer_take_n, d_producer_filter and the other adapters
* reshape it; d_producer_drive and d_producer_fold consume it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer type
* and compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/functional/producer.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRODUCER
    --------
    1.  Functions
         1.  fn_producer_next
         2.  dj_producer
         3.  dj_producer_step
         4.  dj_producer_array_state
         5.  dj_producer_range_state
         6.  dj_producer_repeat_state
         7.  dj_producer_generate_state
         8.  dj_producer_iterate_state
         9.  dj_producer_take_state
         10. dj_producer_drop_state
         11. dj_producer_concat_state
         12. dj_producer_filter_state
         13. dj_producer_transform_state
    2.  Macros
         1.  D_PRODUCER_UNBOUNDED
         2.  D_PRODUCER_STEP_NONE
    3.  Construction
         1.  d_producer_make
         2.  d_producer_is_valid
    4.  Sources
         1.  d_producer_empty
         2.  d_producer_single
         3.  d_producer_from_array
         4.  d_producer_range
         5.  d_producer_iota
         6.  d_producer_repeat
         7.  d_producer_repeat_n
         8.  d_producer_generate
         9.  d_producer_iterate
    5.  Adapters
         1.  d_producer_take_n
         2.  d_producer_drop_n
         3.  d_producer_concat
         4.  d_producer_filter
         5.  d_producer_transform
    6.  Pulling
         1.  d_producer_pull
    7.  Drivers
         1.  d_producer_drive
         2.  d_producer_collect
         3.  d_producer_for_each
         4.  d_producer_fold
    8.  Sequence algebra
         1.  d_producer_alt
         2.  d_producer_aempty
    9.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_PRODUCER_H
#define DJINTERP_C_FUNCTIONAL_PRODUCER_H 1

// std
#include <stddef.h>  // size_t, NULL, offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, size_t, fn_producer
#include "./reducer.h"            // bool, dj_reducer, dj_reducing_state
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // intmax_t


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  PRODUCER
//==============================================================================

// 1.1    Functions
//------------------------------------------------------------------------------
// 1.1.1
// fn_producer_next
//   function pointer: emits the next value of a producer.
// Writes into `_out` and returns whether a value was produced. Once it returns
// false it must keep returning false.
typedef bool (*fn_producer_next)(void* _state,
                                 void* _out);

// 1.1.2
// dj_producer
//   struct: a pull-based source, being a state struct plus a `next` step.
// `state` is caller-owned and specific to the `next` implementation.
// `value_size` is the byte size of the values written into the out buffer.
struct dj_producer
{
    fn_producer_next next;          // the pull step
    void*            state;         // caller-owned producer state
    size_t           value_size;    // byte size of each emitted value
};

// 1.1.3
// dj_producer_step
//   struct: the result of one pull.
// `value` points at the caller's out buffer when `has_value` is true, and is
// NULL when the producer is exhausted.
struct dj_producer_step
{
    bool  has_value;    // whether a value was produced
    void* value;        // the out buffer, or NULL on exhaustion
};

// 1.1.4
// dj_producer_array_state
//   struct: state for a producer over a contiguous array.
struct dj_producer_array_state
{
    const unsigned char* cursor;        // next element to emit
    size_t               remaining;     // elements left to emit
    size_t               element_size;  // stride between elements
};

// 1.1.5
// dj_producer_range_state
//   struct: state for a half-open integer range emitting `intmax_t`.
// The range is [current, end) when `step` is positive and (end, current] when
// negative; a zero step emits nothing.
struct dj_producer_range_state
{
    intmax_t current;   // next value to emit
    intmax_t end;       // exclusive bound
    intmax_t step;      // increment; may be negative
};

// 1.1.6
// dj_producer_repeat_state
//   struct: state for a producer repeating one borrowed value.
// A `remaining` of `D_PRODUCER_UNBOUNDED` repeats forever.
struct dj_producer_repeat_state
{
    const void* value;       // borrowed value, copied out on each pull
    size_t      value_size;  // byte size of `value`
    size_t      remaining;   // pulls left, or D_PRODUCER_UNBOUNDED
};

// 1.1.7
// dj_producer_generate_state
//   struct: state for a producer driven by an `fn_producer` callback.
struct dj_producer_generate_state
{
    fn_producer generate;   // callback writing the next value
    void*       context;    // context forwarded to `generate`; may be NULL
};

// 1.1.8
// dj_producer_iterate_state
//   struct: state for `x, f(x), f(f(x)), ...` over a borrowed seed buffer.
// `current` is caller-owned scratch holding the value emitted next.
struct dj_producer_iterate_state
{
    void*          current;     // caller-owned buffer holding the next value
    size_t         value_size;  // byte size of the value
    fn_transformer step;        // advances `current` to its successor
    void*          context;     // context forwarded to `step`; may be NULL
    bool           primed;      // whether the seed has been emitted yet
};

// 1.1.9
// dj_producer_take_state
//   struct: state bounding an inner producer to at most `remaining` values.
struct dj_producer_take_state
{
    struct dj_producer* inner;      // borrowed inner producer
    size_t              remaining;  // values left to pass through
};

// 1.1.10
// dj_producer_drop_state
//   struct: state skipping the first `remaining` values of an inner producer.
struct dj_producer_drop_state
{
    struct dj_producer* inner;      // borrowed inner producer
    size_t              remaining;  // values left to discard
};

// 1.1.11
// dj_producer_concat_state
//   struct: state emitting all of `first`, then all of `second`.
struct dj_producer_concat_state
{
    struct dj_producer* first;       // borrowed first producer
    struct dj_producer* second;      // borrowed second producer
    bool                first_done;  // whether `first` is exhausted
};

// 1.1.12
// dj_producer_filter_state
//   struct: state passing through only the values a predicate admits.
struct dj_producer_filter_state
{
    struct dj_producer* inner;      // borrowed inner producer
    fn_predicate        predicate;  // admission test
    void*               context;    // context for `predicate`; may be NULL
};

// 1.1.13
// dj_producer_transform_state
//   struct: state mapping each value of an inner producer.
// `scratch` is caller-owned storage for the inner producer's value; it must be
// at least `inner->value_size` bytes.
struct dj_producer_transform_state
{
    struct dj_producer* inner;      // borrowed inner producer
    fn_transformer      transform;  // the mapping
    void*               context;    // context for `transform`; may be NULL
    void*               scratch;    // buffer for the inner value
};

// 1.2    Macros
//------------------------------------------------------------------------------
// 1.2.1
// D_PRODUCER_UNBOUNDED
//   constant: sentinel `remaining` marking a producer that never exhausts.
#define D_PRODUCER_UNBOUNDED    ((size_t)-1)

// D_PRODUCER_STEP_NONE uses a compound literal, which is C-only; under C++ it
// is absent rather than ill-formed. A zero-initialised `dj_producer_step` is
// the cross-dialect equivalent.
#if !defined(__cplusplus)

// 1.2.2
// D_PRODUCER_STEP_NONE
//   macro: builds the exhausted `dj_producer_step`.
#define D_PRODUCER_STEP_NONE                                                   \
    ( (struct dj_producer_step){ false,                                        \
                                NULL } )

#endif  // !defined(__cplusplus)

// 1.3    Construction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Builds a producer from a pull step, its state, and the emitted value
 *        size.
 *
 * @param[in]     _next        the pull step; may be NULL, yielding an invalid
 *                             producer.
 * @param[in,out] _state       caller-owned producer state; may be NULL for
 *                             stateless steps.
 * @param[in]     _value_size  byte size of each emitted value.
 * @return A producer by value.
 */
struct dj_producer
d_producer_make(
    fn_producer_next _next,
    void*            _state,
    size_t           _value_size
);

// 1.3.2
/**
 * @brief Reports whether a producer carries a callable pull step.
 *
 * @param[in] _producer  the producer to inspect; may be NULL.
 * @return `true` if the producer is non-NULL and its step is set, `false`
 *         otherwise.
 */
bool
d_producer_is_valid(
    const struct dj_producer* _producer
);

// 1.4    Sources
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Builds the producer that emits nothing. It is the identity of `concat`
 *        and the `aempty` of the sequence Alternative.
 *
 * @param[in] _value_size  byte size the producer would have emitted.
 * @return A producer by value that always reports exhaustion.
 */
struct dj_producer
d_producer_empty(
    size_t _value_size
);

// 1.4.2
/**
 * @brief Builds a producer emitting one borrowed value exactly once.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in]     _value       the borrowed value to emit.
 * @param[in]     _value_size  byte size of `_value`.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_single(
    struct dj_producer_repeat_state* _state,
    const void*                      _value,
    size_t                           _value_size
);

// 1.4.3
/**
 * @brief Builds a finite producer over a contiguous array. The array is
 *        borrowed and must outlive the producer.
 *
 * @param[in,out] _state         caller-owned state to initialise; must outlive
 *                               the producer.
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to emit.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_from_array(
    struct dj_producer_array_state* _state,
    const void*                     _elements,
    size_t                          _count,
    size_t                          _element_size
);

// 1.4.4
/**
 * @brief Builds a producer over the half-open integer range from `_start` to
 *        `_end`, advancing by `_step`. Emits `intmax_t`.
 *
 * @param[in,out] _state  caller-owned state to initialise; must outlive the
 *                        producer.
 * @param[in]     _start  the first value emitted.
 * @param[in]     _end    the exclusive bound.
 * @param[in]     _step   the increment; may be negative, and a zero step emits
 *                        nothing.
 * @return A producer by value; the empty producer if `_state` is NULL.
 */
struct dj_producer
d_producer_range(
    struct dj_producer_range_state* _state,
    intmax_t                        _start,
    intmax_t                        _end,
    intmax_t                        _step
);

// 1.4.5
/**
 * @brief Builds an ascending unit-step range from `_start` to `_end`.
 *
 * @param[in,out] _state  caller-owned state to initialise; must outlive the
 *                        producer.
 * @param[in]     _start  the first value emitted.
 * @param[in]     _end    the exclusive bound.
 * @return A producer by value.
 */
struct dj_producer
d_producer_iota(
    struct dj_producer_range_state* _state,
    intmax_t                        _start,
    intmax_t                        _end
);

// 1.4.6
/**
 * @brief Builds an unbounded producer emitting one borrowed value forever. It
 *        must be bounded, by `d_producer_take_n` or a short-circuiting reducer,
 *        before it is drained.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in]     _value       the borrowed value to emit.
 * @param[in]     _value_size  byte size of `_value`.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_repeat(
    struct dj_producer_repeat_state* _state,
    const void*                      _value,
    size_t                           _value_size
);

// 1.4.7
/**
 * @brief Builds a producer emitting one borrowed value a bounded number of
 *        times.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in]     _value       the borrowed value to emit.
 * @param[in]     _value_size  byte size of `_value`; must be non-zero.
 * @param[in]     _count       how many times to emit it, or
 *                             D_PRODUCER_UNBOUNDED.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_repeat_n(
    struct dj_producer_repeat_state* _state,
    const void*                      _value,
    size_t                           _value_size,
    size_t                           _count
);

// 1.4.8
/**
 * @brief Builds a producer driven by an `fn_producer` callback, which ends the
 *        sequence by returning false.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in]     _generate    the callback writing each value.
 * @param[in,out] _context     context forwarded to `_generate`; may be NULL.
 * @param[in]     _value_size  byte size of each emitted value.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_generate(
    struct dj_producer_generate_state* _state,
    fn_producer                        _generate,
    void*                              _context,
    size_t                             _value_size
);

// 1.4.9
/**
 * @brief Builds the unbounded producer `seed, step(seed), step(step(seed)),
 *        ...`. The seed buffer is caller-owned and is overwritten as the
 *        sequence advances.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in,out] _seed        caller-owned buffer holding the first value;
 *                             overwritten.
 * @param[in]     _value_size  byte size of the value; must be non-zero.
 * @param[in]     _step        the successor transform.
 * @param[in,out] _context     context forwarded to `_step`; may be NULL.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_iterate(
    struct dj_producer_iterate_state* _state,
    void*                             _seed,
    size_t                            _value_size,
    fn_transformer                    _step,
    void*                             _context
);

// 1.5    Adapters
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Bounds an inner producer to at most `_count` values. This is what
 *        makes an infinite producer drainable.
 *
 * @param[in,out] _state  caller-owned state to initialise; must outlive the
 *                        producer.
 * @param[in,out] _inner  the borrowed inner producer; must outlive the result.
 * @param[in]     _count  the maximum number of values to pass through.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_take_n(
    struct dj_producer_take_state* _state,
    struct dj_producer*            _inner,
    size_t                         _count
);

// 1.5.2
/**
 * @brief Skips the first `_count` values of an inner producer.
 *
 * @param[in,out] _state  caller-owned state to initialise; must outlive the
 *                        producer.
 * @param[in,out] _inner  the borrowed inner producer; must outlive the result.
 * @param[in]     _count  the number of leading values to discard.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_drop_n(
    struct dj_producer_drop_state* _state,
    struct dj_producer*            _inner,
    size_t                         _count
);

// 1.5.3
/**
 * @brief Sequences two producers, emitting all of the first and then all of the
 *        second. Both must emit the same value size.
 *
 * @param[in,out] _state   caller-owned state to initialise; must outlive the
 *                         producer.
 * @param[in,out] _first   the borrowed first producer; must outlive the result.
 * @param[in,out] _second  the borrowed second producer; must outlive the
 *                         result.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable or the value sizes disagree.
 */
struct dj_producer
d_producer_concat(
    struct dj_producer_concat_state* _state,
    struct dj_producer*              _first,
    struct dj_producer*              _second
);

// 1.5.4
/**
 * @brief Passes through only the values of an inner producer that a predicate
 *        admits.
 *
 * @param[in,out] _state      caller-owned state to initialise; must outlive the
 *                            producer.
 * @param[in,out] _inner      the borrowed inner producer; must outlive the
 *                            result.
 * @param[in]     _predicate  the admission test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_filter(
    struct dj_producer_filter_state* _state,
    struct dj_producer*              _inner,
    fn_predicate                     _predicate,
    void*                            _context
);

// 1.5.5
/**
 * @brief Maps every value of an inner producer through a transform.
 *
 * @param[in,out] _state       caller-owned state to initialise; must outlive
 *                             the producer.
 * @param[in,out] _inner       the borrowed inner producer; must outlive the
 *                             result.
 * @param[in]     _transform   the mapping applied to each value.
 * @param[in,out] _context     context forwarded to `_transform`; may be NULL.
 * @param[in,out] _scratch     caller-owned buffer of at least
 *                             `_inner->value_size` bytes.
 * @param[in]     _value_size  byte size of the mapped values.
 * @return A producer by value; the empty producer if the parameters are
 *         unusable.
 */
struct dj_producer
d_producer_transform(
    struct dj_producer_transform_state* _state,
    struct dj_producer*                 _inner,
    fn_transformer                      _transform,
    void*                               _context,
    void*                               _scratch,
    size_t                              _value_size
);

// 1.6    Pulling
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Pulls one value from a producer into a caller-supplied buffer.
 *
 * @param[in,out] _producer  the producer to pull from.
 * @param[out]    _out       destination buffer of at least
 *                           `_producer->value_size` bytes.
 * @return A `dj_producer_step` whose `has_value` reports whether a value was
 *         written and whose `value` aliases `_out` when it was.
 */
struct dj_producer_step
d_producer_pull(
    struct dj_producer* _producer,
    void*               _out
);

// 1.7    Drivers
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Pushes every value of a producer through a reducer, stopping when the
 *        producer exhausts or the reducing state latches. This is the bridge
 *        that lets one reducer serve both arrays and producers.
 *
 * @param[in,out] _producer  the producer to drain.
 * @param[in]     _reducer   the reducer to fold each value into.
 * @param[in,out] _state     the reducing state.
 * @param[in,out] _scratch   caller-owned buffer of at least
 *                           `_producer->value_size` bytes.
 * @return The number of values delivered to the reducer.
 */
size_t
d_producer_drive(
    struct dj_producer*       _producer,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    void*                     _scratch
);

// 1.7.2
/**
 * @brief Drains a producer into a contiguous array, stopping at the array's
 *        capacity. The producer must be finite or bounded, or the capacity will
 *        bound it.
 *
 * @param[in,out] _producer   the producer to drain.
 * @param[out]    _out_array  destination array of at least `_capacity` values.
 * @param[in]     _capacity   the number of values the array can hold.
 * @return The number of values written to `_out_array`.
 */
size_t
d_producer_collect(
    struct dj_producer* _producer,
    void*               _out_array,
    size_t              _capacity
);

// 1.7.3
/**
 * @brief Drains a producer into a consumer.
 *
 * @param[in,out] _producer  the producer to drain.
 * @param[in]     _consume   the sink applied to each value.
 * @param[in,out] _context   context forwarded to `_consume`; may be NULL.
 * @param[in,out] _scratch   caller-owned buffer of at least
 *                           `_producer->value_size` bytes.
 * @return The number of values handed to the consumer.
 */
size_t
d_producer_for_each(
    struct dj_producer* _producer,
    fn_consumer_const   _consume,
    void*               _context,
    void*               _scratch
);

// 1.7.4
/**
 * @brief Drains a producer through a plain fold step.
 *
 * @param[in,out] _producer     the producer to drain.
 * @param[in,out] _accumulator  caller-owned accumulator storage.
 * @param[in]     _step         the fold step.
 * @param[in,out] _context      context forwarded to `_step`; may be NULL.
 * @param[in,out] _scratch      caller-owned buffer of at least
 *                              `_producer->value_size` bytes.
 * @return The number of values folded.
 */
size_t
d_producer_fold(
    struct dj_producer* _producer,
    void*               _accumulator,
    fn_fold             _step,
    void*               _context,
    void*               _scratch
);

// 1.8    Sequence algebra
//------------------------------------------------------------------------------
//   table 7.2 of functional_types.tex lists the sequence carriers as instances
// of Semigroup, and Table 7.3 lists them as instances of Alternative. C has no
// trait specialization to register an instance with, so the registration is
// these two names: concatenation is the associative combine, and the empty
// producer is the identity. `d_producer_alt` and `d_producer_concat` are the
// same operation under the two vocabularies, and `d_producer_aempty` and
// `d_producer_empty` likewise.

// 1.8.1
/**
 * @brief The Alternative choice over the sequence carrier, and equally the
 *        Semigroup combine: concatenation. Named for the protocol vocabulary of
 *        functional_types.tex Table 7.3; `d_producer_concat` is the same
 *        operation named for what it does.
 *
 * @param[in,out] _state   caller-owned state to initialise; must outlive the
 *                         producer.
 * @param[in,out] _first   the borrowed first producer; must outlive the result.
 * @param[in,out] _second  the borrowed second producer; must outlive the
 *                         result.
 * @return A producer by value emitting all of `_first` then all of `_second`.
 */
struct dj_producer
d_producer_alt(
    struct dj_producer_concat_state* _state,
    struct dj_producer*              _first,
    struct dj_producer*              _second
);

// 1.8.2
/**
 * @brief The Alternative identity over the sequence carrier: the empty
 *        sequence. It is the two-sided identity of `d_producer_alt`, which is
 *        what makes the sequence carrier a monoid and not merely a semigroup.
 *
 * @param[in] _value_size  byte size the producer would have emitted.
 * @return A producer by value that always reports exhaustion.
 */
struct dj_producer
d_producer_aempty(
    size_t _value_size
);

// 1.9    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_producer,
                         state) == sizeof(fn_producer_next),
                "dj_producer layout drift");
D_STATIC_ASSERT(sizeof(struct dj_producer) >=
                    (sizeof(fn_producer_next) + sizeof(void*) + sizeof(size_t)),
                "dj_producer layout drift");

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_PRODUCER_H
