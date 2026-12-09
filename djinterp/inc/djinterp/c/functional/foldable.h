/*******************************************************************************
* djinterp [c][functional]                                            foldable.h
*
* Tier 3, first instalment: Foldable and Alternative as runtime dictionaries.
*   `parity_functional_types.md` frames the tier-3 choice as (a) macro
* monomorphisation or (b) a dictionary of function pointers over `void*`, and
* recommends both at different layers. It also names the right place to start:
* "Alternative and Foldable are the easy members here - `alt` never changes
* `A`, and `fold_left`'s result leaves `F` entirely - so they are the right two
* to build first as proof." This header is that proof, in encoding (b).
*
*   Why these two are easy, precisely. The obstruction at kind `* -> *` is
* having to name `F<A>` and `F<B>` in one signature. Foldable never does:
* `fold_left` returns an `Acc` that has left the carrier entirely, so the
* dictionary needs one operation over one carrier type. Alternative never does
* either: `alt` is `F<A> x F<A> -> F<A>`, so `A` is fixed throughout. Functor,
* Applicative and Monad all change `A`, which is why they are not here - they
* need the second carrier type named, and that is the decision this instalment
* is meant to inform rather than pre-empt.
*
*   One operation is enough for foldable, because tier 1 already supplies the
* driver. A `dj_foldable` says only how to push a carrier's elements at a
* `dj_reducer`; everything else - folds, quantifiers, monoid summaries - is the
* tier 1 spine applied through that one call. So `d_foldable_mconcat` folds ANY
* carrier under ANY monoid, and neither the carrier nor the monoid knows about
* the other. That is the payoff of the whole three-tier arrangement, and the
* conformance suite asserts it across four carriers.
*
*   The carrier is always a `const void*`, and what it points at is fixed per
* instance: `d_foldable_array` takes a `dj_array_carrier`, `d_foldable_maybe` a
* `struct dj_maybe`, and so on. That pairing is unchecked, which is the price of
* encoding (b) and the reason the assessment recommends monomorphisation for the
* closed set of carriers and dictionaries only at the boundary.
*
* HOW TO USE
* ----------
*   Include foldable.h to fold any carrier through one dictionary:
* d_foldable_array, d_foldable_maybe, d_foldable_result and d_foldable_producer
* make the dictionary for a carrier; d_foldable_fold, d_foldable_length,
* d_foldable_any, d_foldable_all and d_foldable_mconcat use it.
* d_alternative_alt and d_alternative_aempty do the same for Alternative.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it. The header needs a 64-bit integer type and
* compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* path:      /inc/djinterp/c/functional/foldable.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FOLDABLE
    --------
    1.  Functions
         1.  fn_foldable_drive
         2.  dj_foldable
         3.  fn_alt
         4.  fn_aempty
         5.  dj_alternative
         6.  dj_array_carrier
         7.  dj_producer_carrier
    2.  Foldable instances
         1.  d_foldable_array
         2.  d_foldable_maybe
         3.  d_foldable_result
         4.  d_foldable_producer
         5.  d_foldable_is_valid
    3.  Generic operations over any Foldable
         1.  d_foldable_drive
         2.  d_foldable_length
         3.  d_foldable_is_empty
         4.  d_foldable_fold
         5.  d_foldable_any
         6.  d_foldable_all
         7.  d_foldable_mconcat
    4.  Alternative instances
         1.  d_alternative_maybe
         2.  d_alternative_is_valid
    5.  Generic operations over any Alternative
         1.  d_alternative_alt
         2.  d_alternative_aempty
    6.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_FOLDABLE_H
#define DJINTERP_C_FUNCTIONAL_FOLDABLE_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // size_t, bool, fn_predicate
#include "./reducer.h"            // dj_reducer, dj_reducing_state, bool
#include "./producer.h"           // bool, dj_producer, D_STATIC_ASSERT
#include "./maybe.h"              // D_STATIC_ASSERT
#include "./result.h"             // D_STATIC_ASSERT
#include "./monoid.h"             // dj_monoid, D_STATIC_ASSERT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FOLDABLE
//==============================================================================


// 1.1    Functions
//------------------------------------------------------------------------------
// 1.1.1
// fn_foldable_drive
//   function pointer: pushes a carrier's elements at a reducer.
// Returns how many were delivered, which may be fewer than the carrier holds if
// the reducing state latched.
typedef size_t (*fn_foldable_drive)(const void*               _carrier,
                                    const struct dj_reducer*  _reducer,
                                    struct dj_reducing_state* _state);

// 1.1.2
// dj_foldable
//   struct: the Foldable dictionary for one carrier.
// `element_size` is the width of the elements the carrier yields, which the
// generic operations need in order to size accumulators and scratch.
struct dj_foldable
{
    fn_foldable_drive drive;         // how to push the carrier's elements
    size_t            element_size;  // width of a yielded element
};

// 1.1.3
// fn_alt
//   function pointer: the Alternative choice `F<A> x F<A> -> F<A>`.
typedef bool (*fn_alt)(const void* _first,
                       const void* _second,
                       void*       _out);

// 1.1.4
// fn_aempty
//   function pointer: the Alternative identity.
typedef bool (*fn_aempty)(void* _out);

// 1.1.5
// dj_alternative
//   struct: the Alternative dictionary for one carrier.
struct dj_alternative
{
    fn_alt    alt;      // the choice
    fn_aempty aempty;   // its two-sided identity
};

// 1.1.6
// dj_array_carrier
//   struct: the carrier a plain array presents to a Foldable dictionary.
// An array is three facts, not one pointer, so the instance needs somewhere to
// keep them.
struct dj_array_carrier
{
    const void* elements;      // the first element
    size_t      count;         // how many
    size_t      element_size;  // stride between them
};

// 1.1.7
// dj_producer_carrier
//   struct: the carrier a producer presents to a Foldable dictionary.
// A producer needs scratch to pull into, and the dictionary's one `void*` has
// nowhere else to keep it.
struct dj_producer_carrier
{
    struct dj_producer* producer;  // the borrowed source
    void*               scratch;   // buffer of at least `value_size` bytes
};

// 1.2    Foldable instances
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The Foldable dictionary for a plain array. Its carrier is a
 *        `dj_array_carrier`.
 *
 * @param[in] _element_size  the width of a yielded element.
 * @return A dictionary by value.
 */
struct dj_foldable
d_foldable_array(
    size_t _element_size
);

// 1.2.2
/**
 * @brief The Foldable dictionary for `maybe`. Its carrier is a `struct
 *        dj_maybe`.
 *
 * @param[in] _element_size  the width of a yielded element.
 * @return A dictionary by value.
 */
struct dj_foldable
d_foldable_maybe(
    size_t _element_size
);

// 1.2.3
/**
 * @brief The Foldable dictionary for `result`. Its carrier is a `struct
 *        dj_result`, and it yields the success arm only - an error is an empty
 *        sequence, not a failure.
 *
 * @param[in] _element_size  the width of a yielded element.
 * @return A dictionary by value.
 */
struct dj_foldable
d_foldable_result(
    size_t _element_size
);

// 1.2.4
/**
 * @brief The Foldable dictionary for a producer. Its carrier is a
 *        `dj_producer_carrier`, and folding it consumes it.
 *
 * @param[in] _element_size  the width of a yielded element.
 * @return A dictionary by value.
 */
struct dj_foldable
d_foldable_producer(
    size_t _element_size
);

// 1.2.5
/**
 * @brief Reports whether a dictionary carries a usable drive.
 *
 * @param[in] _foldable  the dictionary to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the drive is set
 *         and the element width is non-zero, or - false, otherwise.
 */
bool
d_foldable_is_valid(
    const struct dj_foldable* _foldable
);

// 1.3    Generic operations over any Foldable
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Pushes a carrier's elements at a reducer through its dictionary. Every
 *        other operation in this header is this call plus a tier 1 reducer.
 *
 * @param[in]     _foldable  the carrier's dictionary.
 * @param[in]     _carrier   the carrier, of whatever type the dictionary
 *                           expects.
 * @param[in]     _reducer   the reducer to fold into.
 * @param[in,out] _state     the reducing state.
 * @return The number of elements delivered.
 */
size_t
d_foldable_drive(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
);

// 1.3.2
/**
 * @brief Counts a carrier's elements, as a fold. For a producer this drains it.
 *
 * @param[in] _foldable  the carrier's dictionary.
 * @param[in] _carrier   the carrier.
 * @return The number of elements the carrier yielded.
 */
size_t
d_foldable_length(
    const struct dj_foldable* _foldable,
    const void*               _carrier
);

// 1.3.3
/**
 * @brief Reports whether a carrier yields no elements, latching on the first
 *        one so a long or unbounded carrier is not drained to answer.
 *
 * @param[in] _foldable  the carrier's dictionary.
 * @param[in] _carrier   the carrier.
 * @return A boolean value corresponding to either: - true, if the carrier
 *         yielded nothing, or - false, if it yielded at least one element.
 */
bool
d_foldable_is_empty(
    const struct dj_foldable* _foldable,
    const void*               _carrier
);

// 1.3.4
/**
 * @brief Folds a carrier through a plain fold step.
 *
 * @param[in]     _foldable     the carrier's dictionary.
 * @param[in]     _carrier      the carrier.
 * @param[in,out] _accumulator  caller-owned accumulator storage.
 * @param[in]     _step         the fold step.
 * @param[in,out] _context      context forwarded to `_step`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the fold ran, or
 *         - false, if the parameters were unusable.
 */
bool
d_foldable_fold(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    void*                     _accumulator,
    fn_fold                   _step,
    void*                     _context
);

// 1.3.5
/**
 * @brief Reports whether any element of a carrier satisfies a predicate,
 *        short-circuit included: the quantifier's latch stops the carrier's own
 *        drive.
 *
 * @param[in]     _foldable   the carrier's dictionary.
 * @param[in]     _carrier    the carrier.
 * @param[in]     _predicate  the test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to whether some element satisfied the
 *         predicate.
 */
bool
d_foldable_any(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    fn_predicate              _predicate,
    void*                     _context
);

// 1.3.6
/**
 * @brief Reports whether every element of a carrier satisfies a predicate.
 *        Vacuously true over an empty carrier.
 *
 * @param[in]     _foldable   the carrier's dictionary.
 * @param[in]     _carrier    the carrier.
 * @param[in]     _predicate  the test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to whether every element satisfied the
 *         predicate.
 */
bool
d_foldable_all(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    fn_predicate              _predicate,
    void*                     _context
);

// 1.3.7
/**
 * @brief Folds a carrier under a monoid. This is the join of all three tiers:
 *        the carrier comes from tier 2, the monoid from tier 1, the dictionary
 *        from tier 3, and none of them knows about the others.
 *
 * @param[in]  _foldable  the carrier's dictionary.
 * @param[in]  _carrier   the carrier.
 * @param[in]  _monoid    the monoid supplying the combine and the identity.
 * @param[out] _out       destination of the monoid's `value_size` bytes.
 * @return A boolean value corresponding to either: - true, if the combination
 *         (or the identity) was written, or - false, if the parameters were
 *         unusable.
 */
bool
d_foldable_mconcat(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    const struct dj_monoid*   _monoid,
    void*                     _out
);

// 1.4    Alternative instances
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief The Alternative dictionary for `maybe`, whose carrier is a `struct
 *        dj_maybe`.
 *
 * @note `producer` is an Alternative too but has no instance here:
 *       d_producer_alt needs caller-owned concat state, which a signature of
 *       three `void*` has nowhere to carry.
 *
 * @return A dictionary by value.
 */
struct dj_alternative
d_alternative_maybe(void);

// 1.4.2
/**
 * @brief Reports whether a dictionary carries both operations.
 *
 * @param[in] _alternative  the dictionary to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if both operations
 *         are set, or - false, otherwise.
 */
bool
d_alternative_is_valid(
    const struct dj_alternative* _alternative
);

// 1.5    Generic operations over any Alternative
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief The Alternative choice, through a dictionary.
 *
 * @param[in]  _alternative  the carrier's dictionary.
 * @param[in]  _first        the preferred carrier.
 * @param[in]  _second       the fallback carrier.
 * @param[out] _out          the destination carrier.
 * @return A boolean value corresponding to whether the result holds a value.
 */
bool
d_alternative_alt(
    const struct dj_alternative* _alternative,
    const void*                  _first,
    const void*                  _second,
    void*                        _out
);

// 1.5.2
/**
 * @brief The Alternative identity, through a dictionary.
 *
 * @param[in]  _alternative  the carrier's dictionary.
 * @param[out] _out          the destination carrier.
 * @return A boolean value corresponding to whether the identity was written.
 */
bool
d_alternative_aempty(
    const struct dj_alternative* _alternative,
    void*                        _out
);

// 1.6    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_foldable,
                         element_size) ==
                    sizeof(fn_foldable_drive),
                "dj_foldable layout drift");
D_STATIC_ASSERT(offsetof(struct dj_alternative,
                         aempty) == sizeof(fn_alt),
                "dj_alternative layout drift");
D_STATIC_ASSERT(offsetof(struct dj_array_carrier,
                         count) == sizeof(void*),
                "dj_array_carrier layout drift");

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_FUNCTIONAL_FOLDABLE_H
