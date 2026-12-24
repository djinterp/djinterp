/*******************************************************************************
* djinterp [functional]                                             transducer.h
*
* Transducers: source-agnostic and sink-agnostic reducer transformers.
*   A transducer is a function from one reducer to another. Because the reducer
* it produces is still just a reducer, one `map | filter | take` chain runs over
* an array, over a producer, or over anything else a driver can push, and lands
* in any sink. That is the whole point of the shape: the pipeline is written
* once and is independent of both ends.
*   C++ builds the composition out of nested closures. C has no closures, so the
* chain is an explicit array of stages and the composition is index arithmetic:
* stage `i` hands its output to `d_transducer_emit(t, i + 1, ...)`, and the emit
* past the last stage is the sink. `d_transducer_into_reducer` collapses the
* whole chain back into a single `dj_reducer`, which is the C spelling of
* `into_reducer(xform, downstream)` and the reason nothing here allocates.
*   Stages carry mutable per-run state (`take`'s counter, `drop_while`'s latch),
* so a chain is not reentrant and must be handed to `d_transducer_reset` before
* it is driven a second time.
*   Reading order follows the C++ `compose`: `stages[0]` sees each value first.
* A `filter` stage never grows the stream, so a filtered chain satisfies
* `output_count <= input_count`; a `take(n)` chain satisfies
* `output_count <= n`.
*
* HOW TO USE
* ----------
*   Include transducer.h to transform a reducer independently of its source and
* sink: d_transducer_map, d_transducer_take, d_transducer_drop_while and the
* other stages build a chain; d_transduce_producer runs it over a producer, and
* d_reducer_from_array_sink and d_filter_into_array collect into an array.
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
* path:      /inc/djinterp/c/functional/transducer.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSDUCER
    ----------
    1.  Types
         1.  dj_transducer
         2.  dj_transducer_callable
         3.  fn_transducer_step
         4.  dj_transducer_stage
         5.  dj_transducer
         6.  dj_array_sink
    2.  Stage factories
         1.  d_transducer_map
         2.  d_transducer_filter
         3.  d_transducer_filter_not
         4.  d_transducer_take
         5.  d_transducer_drop
         6.  d_transducer_take_while
         7.  d_transducer_drop_while
         8.  d_transducer_tap
    3.  Chain construction
         1.  d_transducer_init
         2.  d_transducer_reset
         3.  d_transducer_is_valid
    4.  Reducer conversion
         1.  d_transducer_into_reducer
         2.  d_transducer_emit
    5.  Array sink
         1.  d_reducer_from_array_sink
         2.  d_array_sink_init
    6.  Drivers
         1.  d_transduce_array
         2.  d_transduce_producer
         3.  d_transduce_into_array
         4.  d_transduce_producer_to_consumer
    7.  Filter, as predicate plus sink
         1.  d_filter_into_array
         2.  d_filter_to_consumer
    8.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_TRANSDUCER_H
#define DJINTERP_C_FUNCTIONAL_TRANSDUCER_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // fn_predicate, fn_transformer
#include "./reducer.h"            // dj_reducing_state, bool, dj_reducer
#include "./producer.h"           // bool, dj_producer, D_STATIC_ASSERT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  TRANSDUCER
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_transducer
//   struct: forward declaration.
// The step typedef below names this type, and a struct first named inside a
// parameter list would be a distinct, file-local type. Declaring it here is
// what makes `fn_transducer_step` refer to the real chain.
// forward declarations
struct dj_transducer;

// 1.1.2
// dj_transducer_callable
//   union: the leaf callable a stage applies to each value.
// A union of function pointers rather than a `void*`, because C does not
// guarantee that a function pointer survives a round trip through an object
// pointer.
union dj_transducer_callable
{
    fn_predicate      predicate;  // filter, filter_not, take_while, drop_while
    fn_transformer    transform;  // map
    fn_consumer_const consume;    // tap
};

// 1.1.3
// fn_transducer_step
//   function pointer: applies one stage of a chain to one value.
// The stage emits downstream with `d_transducer_emit(_transducer, _index + 1,
// ...)`, or emits nothing at all to drop the value.
typedef void (*fn_transducer_step)(struct dj_transducer*     _transducer,
                                   size_t                    _index,
                                   struct dj_reducing_state* _state,
                                   const void*               _element);

// 1.1.4
// dj_transducer_stage
//   struct: one stage of a transducer chain.
// `seen` and `latched` are mutable run state, not configuration; they are
// cleared by `d_transducer_reset`. `scratch` is caller-owned output storage
// used only by mapping stages, and must be at least as large as the mapped
// value.
struct dj_transducer_stage
{
    fn_transducer_step           step;      // the stage behaviour
    union dj_transducer_callable callable;  // the leaf callable, if any
    void*                        context;   // context for the callable
    void*                        scratch;   // mapped-value buffer, if any
    size_t                       bound;     // n for take and drop
    size_t                       seen;      // mutable: values seen by the stage
    bool                         latched;   // mutable: drop_while latch
};

// 1.1.5
// dj_transducer
//   struct: a stage chain terminating in a sink.
// `stages` is a caller-owned array of `count` stages, applied in index order.
// The sink receives whatever survives the chain.
struct dj_transducer
{
    struct dj_transducer_stage* stages;    // caller-owned stage array
    size_t                      count;     // number of stages
    struct dj_reducer           sink;      // terminal reducer
};

// 1.1.6
// dj_array_sink
//   struct: sink state appending values into a bounded contiguous array.
// Values arriving after the array is full are counted in `overflow` and
// discarded, so a full sink is not an error but a reported condition.
struct dj_array_sink
{
    unsigned char* cursor;        // next write position
    size_t         remaining;     // free slots left
    size_t         element_size;  // stride between slots
    size_t         written;       // slots filled so far
    size_t         overflow;      // values dropped for want of space
};

// 1.2    Stage factories
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Builds a mapping stage.
 *
 * @param[in]     _transform  the mapping applied to each value.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @param[in,out] _scratch    caller-owned buffer for the mapped value; must be
 *                            at least as large as the transform's output and
 *                            must outlive the chain.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_map(
    fn_transformer _transform,
    void*          _context,
    void*          _scratch
);

// 1.2.2
/**
 * @brief Builds a stage passing through only the values a predicate admits.
 *
 * @param[in]     _predicate  the admission test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_filter(
    fn_predicate _predicate,
    void*        _context
);

// 1.2.3
/**
 * @brief Builds a stage passing through only the values a predicate rejects.
 *
 * @param[in]     _predicate  the rejection test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_filter_not(
    fn_predicate _predicate,
    void*        _context
);

// 1.2.4
/**
 * @brief Builds a stage bounding the stream to its first `_count` values. A
 *        bound of 0 emits nothing and stops the drive at the first value.
 *
 * @param[in] _count  the maximum number of values to pass through.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_take(
    size_t _count
);

// 1.2.5
/**
 * @brief Builds a stage discarding the first `_count` values of the stream.
 *
 * @param[in] _count  the number of leading values to discard.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_drop(
    size_t _count
);

// 1.2.6
/**
 * @brief Builds a stage passing values through until the predicate first fails.
 *
 * @param[in]     _predicate  the continuation test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_take_while(
    fn_predicate _predicate,
    void*        _context
);

// 1.2.7
/**
 * @brief Builds a stage discarding values until the predicate first fails.
 *
 * @param[in]     _predicate  the discard test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_drop_while(
    fn_predicate _predicate,
    void*        _context
);

// 1.2.8
/**
 * @brief Builds a stage that observes each value and forwards it unchanged.
 *
 * @param[in]     _consume  the side effect applied to each value.
 * @param[in,out] _context  context forwarded to `_consume`; may be NULL.
 * @return A stage by value.
 */
struct dj_transducer_stage
d_transducer_tap(
    fn_consumer_const _consume,
    void*             _context
);

// 1.3    Chain construction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Composes a stage array into a chain terminating in a sink, and clears
 *        the mutable run state of every stage.
 *
 * @param[in,out] _transducer  the chain to initialise.
 * @param[in,out] _stages      caller-owned stage array; may be NULL only if
 *                             `_count` is 0.
 * @param[in]     _count       the number of stages; 0 makes the chain the
 *                             identity.
 * @param[in]     _sink        the terminal reducer.
 * @return `true` if the chain was initialised; `false` if the parameters were
 *         unusable.
 */
bool
d_transducer_init(
    struct dj_transducer*       _transducer,
    struct dj_transducer_stage* _stages,
    size_t                      _count,
    struct dj_reducer           _sink
);

// 1.3.2
/**
 * @brief Clears the mutable per-run state of every stage, making the chain
 *        drivable again. Configuration is untouched.
 *
 * @param[in,out] _transducer  the chain to reset; ignored if NULL.
 */
void
d_transducer_reset(
    struct dj_transducer* _transducer
);

// 1.3.3
/**
 * @brief Reports whether a chain is drivable: it must have a sink, and every
 *        stage it claims must carry a step.
 *
 * @param[in] _transducer  the chain to inspect; may be NULL.
 * @return `true` if the chain is drivable, `false` otherwise.
 */
bool
d_transducer_is_valid(
    const struct dj_transducer* _transducer
);

// 1.4    Reducer conversion
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Collapses a whole chain into a single reducer. The returned reducer
 *        borrows the chain, which must outlive it.
 *
 * @param[in,out] _transducer  the chain to wrap; may be NULL.
 * @return A reducer by value; an invalid reducer if `_transducer` is NULL.
 */
struct dj_reducer
d_transducer_into_reducer(
    struct dj_transducer* _transducer
);

// 1.4.2
/**
 * @brief Hands a value to stage `_index` of a chain, or to the sink when the
 *        index is past the last stage. Stages call this to pass values
 *        downstream; drivers do not call it directly.
 *
 * @param[in,out] _transducer  the chain being run.
 * @param[in]     _index       the stage to receive the value.
 * @param[in,out] _state       the reducing state.
 * @param[in]     _element     the value to hand on.
 */
void
d_transducer_emit(
    struct dj_transducer*     _transducer,
    size_t                    _index,
    struct dj_reducing_state* _state,
    const void*               _element
);

// 1.5    Array sink
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Lifts an array sink into a reducer. The sink is borrowed, not copied.
 *
 * @param[in,out] _sink  the caller-owned sink state; may be NULL.
 * @return A reducer by value; an invalid reducer if `_sink` is NULL.
 */
struct dj_reducer
d_reducer_from_array_sink(
    struct dj_array_sink* _sink
);

// 1.5.2
/**
 * @brief Initialises an array sink over caller-owned storage.
 *
 * @param[in,out] _sink          the sink state to initialise.
 * @param[out]    _out_array     the destination array; may be NULL only if
 *                               `_capacity` is 0.
 * @param[in]     _capacity      the number of values the array can hold.
 * @param[in]     _element_size  the stride between slots in bytes; must be
 *                               non-zero.
 * @return `true` if the sink was initialised; `false` if the parameters were
 *         unusable.
 */
bool
d_array_sink_init(
    struct dj_array_sink* _sink,
    void*                 _out_array,
    size_t                _capacity,
    size_t                _element_size
);

// 1.6    Drivers
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Pushes a contiguous array through a chain.
 *
 * @param[in,out] _transducer    the chain to drive.
 * @param[in,out] _state         the reducing state.
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to deliver.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @return The number of input elements delivered to the chain, which may be
 *         fewer than `_count` if a stage latched termination.
 */
size_t
d_transduce_array(
    struct dj_transducer*     _transducer,
    struct dj_reducing_state* _state,
    const void*               _elements,
    size_t                    _count,
    size_t                    _element_size
);

// 1.6.2
/**
 * @brief Pushes every value of a producer through a chain. The same chain would
 *        serve an array without modification; only the driver differs.
 *
 * @param[in,out] _transducer  the chain to drive.
 * @param[in,out] _producer    the source to drain.
 * @param[in,out] _state       the reducing state.
 * @param[in,out] _scratch     caller-owned buffer of at least
 *                             `_producer->value_size` bytes.
 * @return The number of values pulled from the producer.
 */
size_t
d_transduce_producer(
    struct dj_transducer*     _transducer,
    struct dj_producer*       _producer,
    struct dj_reducing_state* _state,
    void*                     _scratch
);

// 1.6.3
/**
 * @brief Runs a stage array over a contiguous input and collects the surviving
 *        values into a bounded output array.
 *
 * @param[in,out] _stages        caller-owned stage array; may be NULL only if
 *                               count is 0.
 * @param[in]     _stage_count   the number of stages.
 * @param[in]     _elements      the base of the input array.
 * @param[in]     _count         the number of input elements.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[out]    _out_array     the destination array.
 * @param[in]     _capacity      the number of values the destination can hold.
 * @param[out]    _out_written   receives the number of values written; may be
 *                               NULL.
 * @return The number of input elements consumed.
 */
size_t
d_transduce_into_array(
    struct dj_transducer_stage* _stages,
    size_t                      _stage_count,
    const void*                 _elements,
    size_t                      _count,
    size_t                      _element_size,
    void*                       _out_array,
    size_t                      _capacity,
    size_t*                     _out_written
);

// 1.6.4
/**
 * @brief Runs a chain from a producer straight into a consumer, with no
 *        intermediate storage for the stream itself.
 *
 * @param[in,out] _transducer  the chain to drive.
 * @param[in,out] _producer    the source to drain.
 * @param[in]     _consume     the sink applied to each surviving value.
 * @param[in,out] _context     context forwarded to `_consume`; may be NULL.
 * @param[in,out] _scratch     caller-owned buffer of at least
 *                             `_producer->value_size` bytes.
 * @return The number of values pulled from the producer.
 */
size_t
d_transduce_producer_to_consumer(
    struct dj_transducer* _transducer,
    struct dj_producer*   _producer,
    fn_consumer_const     _consume,
    void*                 _context,
    void*                 _scratch
);

// 1.7    Filter, as predicate plus sink
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Filters a contiguous array into a bounded output array. This is the
 *        whole of "a filter is a predicate plus a sink": one filter stage, one
 *        array sink.
 *
 * @param[in]     _elements      the base of the input array.
 * @param[in]     _count         the number of input elements.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in]     _predicate     the admission test.
 * @param[in,out] _context       context forwarded to `_predicate`; may be NULL.
 * @param[out]    _out_array     the destination array.
 * @param[in]     _capacity      the number of values the destination can hold.
 * @return The number of values written to `_out_array`, which never exceeds the
 *         lesser of `_count` and `_capacity`.
 */
size_t
d_filter_into_array(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _predicate,
    void*        _context,
    void*        _out_array,
    size_t       _capacity
);

// 1.7.2
/**
 * @brief Filters a contiguous array straight into a consumer, with no
 *        intermediate storage.
 *
 * @param[in]     _elements           the base of the input array.
 * @param[in]     _count              the number of input elements.
 * @param[in]     _element_size       the stride between elements in bytes; must
 *                                    be non-zero.
 * @param[in]     _predicate          the admission test.
 * @param[in,out] _predicate_context  context forwarded to `_predicate`; may be
 *                                    NULL.
 * @param[in]     _consume            the sink applied to each admitted value.
 * @param[in,out] _consumer_context   context forwarded to `_consume`; may be
 *                                    NULL.
 * @return The number of input elements consumed.
 */
size_t
d_filter_to_consumer(
    const void*       _elements,
    size_t            _count,
    size_t            _element_size,
    fn_predicate      _predicate,
    void*             _predicate_context,
    fn_consumer_const _consume,
    void*             _consumer_context
);

// 1.8    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_transducer,
                         count) == sizeof(void*),
                "dj_transducer layout drift");
D_STATIC_ASSERT(offsetof(struct dj_transducer_stage,
                         callable) ==
                    sizeof(fn_transducer_step),
                "dj_transducer_stage layout drift");
D_STATIC_ASSERT(sizeof(union dj_transducer_callable) == sizeof(fn_predicate),
                "dj_transducer_callable must not exceed one function pointer");

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_TRANSDUCER_H
