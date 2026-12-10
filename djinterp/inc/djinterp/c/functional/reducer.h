/*******************************************************************************
* djinterp [c][functional]                                             reducer.h
*
* The reducer spine: accumulator state, the reducing step, and its drivers.
*   Every dataflow shape in this subframework is one of three things: a reducer
* (a step that folds one element into an accumulator), something that turns a
* reducer into another reducer (a transducer), or a driver that pushes a source
* through a reducer. This header defines the reducer and the drivers; producer.h
* defines the sources, transducer.h defines the reducer-to-reducer morphisms.
*   `dj_reducing_state` carries the accumulator together with an
* early-termination latch, which is what makes a short-circuiting fold
* expressible: a quantifier is a fold whose step sets `done`. Drivers stop as
* soon as the latch is set.
*   All drivers are allocation-free. The caller owns the accumulator, the state,
* and every binding struct passed in here.
*
* HOW TO USE
* ----------
*   Include reducer.h for the reducing step every dataflow shape is built from:
* d_reducer_make (or D_REDUCER_INIT) makes a reducer, d_reducer_drive_array and
* its kin run one over a source, and a step marks early termination with
* d_reducing_state_mark_done.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/functional/reducer.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REDUCER
    -------
    1.  Types
         1.  dj_reducing_state
         2.  fn_reducer_step
         3.  dj_reducer
         4.  fn_fold
         5.  fn_zipper
         6.  fn_kleisli
         7.  dj_fold_binding
         8.  dj_consumer_binding
         9.  dj_quantifier_kind
         10. dj_quantifier
    2.  Macros
         1.  D_REDUCER_INIT
         2.  D_REDUCING_STATE_INIT
    3.  Reducing state
         1.  d_reducing_state_init
         2.  d_reducing_state_mark_done
         3.  d_reducing_state_is_done
         4.  d_reducing_state_accumulator
    4.  Reducer construction
         1.  d_reducer_make
         2.  d_reducer_from_fold
         3.  d_reducer_from_consumer
         4.  d_reducer_from_quantifier
         5.  d_reducer_is_valid
    5.  Single-element application
         1.  d_reducer_step_once
    6.  Drivers
         1.  d_reducer_drive_array
         2.  d_reducer_drive_array_reverse
    7.  Eager folds
         1.  d_fold_left
         2.  d_fold_right
    8.  Quantifiers
         1.  d_quantifier_seed
         2.  d_reducer_any
         3.  d_reducer_all
         4.  d_reducer_none
         5.  d_reducer_count_if
    9.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_REDUCER_H
#define DJINTERP_C_FUNCTIONAL_REDUCER_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, fn_consumer_const, fn_predicate


//==============================================================================
// 1.  REDUCER
//==============================================================================


// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_reducing_state
//   struct: an accumulator paired with an early-termination latch.
// `accumulator` is caller-owned storage of whatever type the reducer folds
// into; the reducer and the accumulator must agree on that type. `done` is
// set by a step to ask the driver to stop; drivers must honour it and must
// never clear it.
struct dj_reducing_state
{
    void* accumulator;      // caller-owned accumulator storage
    bool  done;             // early-termination latch; set by a step
};

// 1.1.2
// fn_reducer_step
//   function pointer: folds one element into a reducing state.
// The step may set `_state->done` to terminate the drive early.
// Note: `_context` may be NULL.
typedef void (*fn_reducer_step)(struct dj_reducing_state* _state,
                                const void*               _element,
                                void*                     _context);

// 1.1.3
// dj_reducer
//   struct: a reducing step together with its bound context.
// This is the unit that drivers consume and that transducers transform. It is
// deliberately two words wide so it can be passed and returned by value.
struct dj_reducer
{
    fn_reducer_step step;     // the folding step
    void*           context;  // bound context for `step`; may be NULL
};

// 1.1.4
// fn_fold
//   function pointer: the plain fold step, `(Acc x A) -> Acc`.
// Writes the combined result back through `_accumulator`. This is the pure
// shape, with no access to the termination latch; lift it with
// `d_reducer_from_fold` to obtain a `dj_reducer`.
// Note: `_context` may be NULL.
typedef void (*fn_fold)(void*       _accumulator,
                        const void* _element,
                        void*       _context);

// 1.1.5
// fn_zipper
//   function pointer: combines one element of each of two sources into one
// output. Returns whether an output was produced.
// Declared here, in the substrate, because three modules need this shape and
// three declarations of one shape is the failure mode goal 4 exists to prevent.
// Note: `_context` may be NULL.
typedef bool (*fn_zipper)(const void* _left,
                          const void* _right,
                          void*       _output,
                          void*       _context);

// 1.1.6
// fn_kleisli
//   function pointer: the arrow `A -> M<B>` of any monadic carrier.
// Writes through the output carrier, which is how C returns a carrier without a
// template parameter; the callee knows which carrier `_out_carrier` points at.
// It must leave that carrier definite.
// Note: `_context` may be NULL.
typedef void (*fn_kleisli)(const void* _value,
                           void*       _out_carrier,
                           void*       _context);

// 1.1.7
// dj_fold_binding
//   struct: binds an `fn_fold` to its context so it can become a reducer.
// Caller-owned; must outlive every reducer derived from it.
struct dj_fold_binding
{
    fn_fold step;           // the plain fold step
    void*   context;        // context forwarded to `step`; may be NULL
};

// 1.1.8
// dj_consumer_binding
//   struct: binds an `fn_consumer_const` to its context so it can be a sink.
// A consumer is a reducer over the unit accumulator: it ignores the
// accumulator entirely and never terminates early.
struct dj_consumer_binding
{
    fn_consumer_const consume;  // the sink
    void*             context;  // context forwarded to `consume`; may be NULL
};

// 1.1.9
// dj_quantifier_kind
//   enum: which quantifier a `dj_quantifier` folds.
enum dj_quantifier_kind
{
    D_QUANTIFIER_ANY  = 0,  // exists an element satisfying the predicate
    D_QUANTIFIER_ALL  = 1,  // every element satisfies it (vacuously true)
    D_QUANTIFIER_NONE = 2   // no element satisfies it (vacuously true)
};

// 1.1.10
// dj_quantifier
//   struct: a predicate plus the quantifier to fold it under.
// Caller-owned; must outlive every reducer derived from it. The accumulator
// of the derived reducer is a `bool`, which `d_quantifier_seed` initialises.
struct dj_quantifier
{
    fn_predicate            predicate;  // the test applied to each element
    void*                   context;    // context for `predicate`; may be NULL
    enum dj_quantifier_kind kind;       // which quantifier to fold
};

// the two initialiser macros below use compound literals, which are C-only: ISO
// C++ forbids them, so under a C++ compiler they are absent rather than
// ill-formed. `d_reducer_make` and `d_reducing_state_init` are the
// cross-dialect path and are available in both. (The same applies to the
// existing predicate.h combinator macros, which currently lack this guard.)
#if !defined(__cplusplus)

// 1.2    Macros
//------------------------------------------------------------------------------
// 1.2.1
// D_REDUCER_INIT
//   macro: builds a `dj_reducer` from a step and a context.
#define D_REDUCER_INIT(step,                                                   \
                       context)                                                \
    ( (struct dj_reducer){ (step),                                             \
                          (context) } )

// 1.2.2
// D_REDUCING_STATE_INIT
//   macro: builds a fresh, not-yet-terminated `dj_reducing_state`.
#define D_REDUCING_STATE_INIT(accumulator)                                     \
    ( (struct dj_reducing_state){ (accumulator),                               \
                                 false } )

#endif  // !defined(__cplusplus)

// 1.3    Reducing state
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Initialises a reducing state over a caller-owned accumulator, clearing
 *        the termination latch.
 *
 * @param[in,out] _state        the state to initialise; ignored if NULL.
 * @param[in,out] _accumulator  caller-owned accumulator storage; may be NULL
 *                              for sinks.
 */
void
d_reducing_state_init(
    struct dj_reducing_state* _state,
    void*                     _accumulator
);

// 1.3.2
/**
 * @brief Sets the termination latch, asking the driver to stop after this step.
 *
 * @param[in,out] _state  the state to latch; ignored if NULL.
 */
void
d_reducing_state_mark_done(
    struct dj_reducing_state* _state
);

// 1.3.3
/**
 * @brief Reports whether the termination latch is set.
 *
 * @param[in] _state  the state to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the state is
 *         non-NULL and its latch is set, or - false, otherwise.
 */
bool
d_reducing_state_is_done(
    const struct dj_reducing_state* _state
);

// 1.3.4
/**
 * @brief Returns the accumulator storage carried by a reducing state.
 *
 * @param[in] _state  the state to inspect; may be NULL.
 * @return The accumulator pointer, or NULL if `_state` is NULL.
 */
void*
d_reducing_state_accumulator(
    const struct dj_reducing_state* _state
);

// 1.4    Reducer construction
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Builds a reducer from a step and a bound context.
 *
 * @param[in]     _step     the folding step; may be NULL, yielding an invalid
 *                          reducer.
 * @param[in,out] _context  context forwarded to `_step`; may be NULL.
 * @return A reducer by value.
 */
struct dj_reducer
d_reducer_make(
    fn_reducer_step _step,
    void*           _context
);

// 1.4.2
/**
 * @brief Lifts a plain fold step into a reducer. The binding is borrowed, not
 *        copied, so it must outlive every reducer derived from it.
 *
 * @param[in,out] _binding  the caller-owned fold binding; may be NULL.
 * @return A reducer by value; an invalid reducer if `_binding` is NULL.
 */
struct dj_reducer
d_reducer_from_fold(
    struct dj_fold_binding* _binding
);

// 1.4.3
/**
 * @brief Lifts a consumer into a reducer, giving the canonical sink. The
 *        binding is borrowed, not copied.
 *
 * @param[in,out] _binding  the caller-owned consumer binding; may be NULL.
 * @return A reducer by value; an invalid reducer if `_binding` is NULL.
 */
struct dj_reducer
d_reducer_from_consumer(
    struct dj_consumer_binding* _binding
);

// 1.4.4
/**
 * @brief Lifts a quantifier into a short-circuiting reducer whose accumulator
 *        is a `bool`. The quantifier is borrowed, not copied.
 *
 * @param[in,out] _quantifier  the caller-owned quantifier; may be NULL.
 * @return A reducer by value; an invalid reducer if `_quantifier` is NULL.
 */
struct dj_reducer
d_reducer_from_quantifier(
    struct dj_quantifier* _quantifier
);

// 1.4.5
/**
 * @brief Reports whether a reducer carries a callable step.
 *
 * @param[in] _reducer  the reducer to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the reducer is
 *         non-NULL and its step is set, or - false, otherwise.
 */
bool
d_reducer_is_valid(
    const struct dj_reducer* _reducer
);

// 1.5    Single-element application
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Applies a reducer to a single element. Does nothing once the state's
 *        latch is set, so callers may step unconditionally.
 *
 * @param[in]     _reducer  the reducer to apply.
 * @param[in,out] _state    the reducing state to fold into.
 * @param[in]     _element  the element to fold.
 */
void
d_reducer_step_once(
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    const void*               _element
);

// 1.6    Drivers
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Pushes a contiguous array through a reducer in ascending order,
 *        stopping as soon as the reducing state latches.
 *
 * @param[in]     _reducer       the reducer to drive.
 * @param[in,out] _state         the reducing state to fold into.
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to deliver.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @return The number of elements delivered to the reducer. A result less than
 *         `_count` means the drive short-circuited or the parameters were
 *         unusable.
 */
size_t
d_reducer_drive_array(
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    const void*               _elements,
    size_t                    _count,
    size_t                    _element_size
);

// 1.6.2
/**
 * @brief Pushes a contiguous array through a reducer in descending order,
 *        stopping as soon as the reducing state latches. This is the driver a
 *        right fold uses.
 *
 * @param[in]     _reducer       the reducer to drive.
 * @param[in,out] _state         the reducing state to fold into.
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to deliver.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @return The number of elements delivered to the reducer.
 */
size_t
d_reducer_drive_array_reverse(
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    const void*               _elements,
    size_t                    _count,
    size_t                    _element_size
);

// 1.7    Eager folds
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Folds an array left-to-right through a plain fold step.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to fold.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in,out] _accumulator   caller-owned accumulator storage.
 * @param[in]     _step          the fold step.
 * @param[in,out] _context       context forwarded to `_step`; may be NULL.
 * @return A boolean value corresponding to either: - true, if every element was
 *         folded, or - false, if the parameters were unusable.
 */
bool
d_fold_left(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void*       _accumulator,
    fn_fold     _step,
    void*       _context
);

// 1.7.2
/**
 * @brief Folds an array right-to-left through a plain fold step. The step still
 *        receives the accumulator first; only the visitation order is reversed.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to fold.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in,out] _accumulator   caller-owned accumulator storage.
 * @param[in]     _step          the fold step.
 * @param[in,out] _context       context forwarded to `_step`; may be NULL.
 * @return A boolean value corresponding to either: - true, if every element was
 *         folded, or - false, if the parameters were unusable.
 */
bool
d_fold_right(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void*       _accumulator,
    fn_fold     _step,
    void*       _context
);

// 1.8    Quantifiers
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Returns the vacuous answer for a quantifier, which is also the value
 *        its accumulator must start from.
 *
 * @param[in] _kind  the quantifier kind.
 * @return A boolean value corresponding to either: - false, for
 *         D_QUANTIFIER_ANY, or - true, for D_QUANTIFIER_ALL and
 *         D_QUANTIFIER_NONE.
 */
bool
d_quantifier_seed(
    enum dj_quantifier_kind _kind
);

// 1.8.2
/**
 * @brief Reports whether any element of an array satisfies a predicate. Folds
 *        with short-circuit: stops at the first satisfying element.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to test.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in]     _predicate     the test applied to each element.
 * @param[in,out] _context       context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to either: - true, if some element
 *         satisfied the predicate, or - false, if none did or the parameters
 *         were unusable.
 */
bool
d_reducer_any(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _predicate,
    void*        _context
);

// 1.8.3
/**
 * @brief Reports whether every element of an array satisfies a predicate.
 *        Vacuously true over an empty array; stops at the first counterexample.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to test.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in]     _predicate     the test applied to each element.
 * @param[in,out] _context       context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to either: - true, if every element
 *         satisfied the predicate or the array was empty, or - false, if some
 *         element did not.
 */
bool
d_reducer_all(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _predicate,
    void*        _context
);

// 1.8.4
/**
 * @brief Reports whether no element of an array satisfies a predicate.
 *        Vacuously true over an empty array; stops at the first satisfying
 *        element.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to test.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in]     _predicate     the test applied to each element.
 * @param[in,out] _context       context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to either: - true, if no element
 *         satisfied the predicate, or - false, if some element did.
 */
bool
d_reducer_none(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _predicate,
    void*        _context
);

// 1.8.5
/**
 * @brief Counts the elements of an array satisfying a predicate. Runs to
 *        exhaustion, since a count has no decidable early answer.
 *
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to test.
 * @param[in]     _element_size  the stride between elements in bytes; must be
 *                               non-zero.
 * @param[in]     _predicate     the test selecting countable elements.
 * @param[in,out] _context       context forwarded to `_predicate`; may be NULL.
 * @return The number of satisfying elements, or 0 if the parameters were
 *         unusable.
 */
size_t
d_reducer_count_if(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _predicate,
    void*        _context
);

// 1.9    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_reducer,
                         context) ==
                    sizeof(fn_reducer_step),
                "dj_reducer layout drift");
D_STATIC_ASSERT(offsetof(struct dj_fold_binding,
                         context) == sizeof(fn_fold),
                "dj_fold_binding layout drift");
D_STATIC_ASSERT(sizeof(struct dj_reducing_state) >= sizeof(void*),
                "dj_reducing_state layout drift");

#endif  // DJINTERP_C_FUNCTIONAL_REDUCER_H
