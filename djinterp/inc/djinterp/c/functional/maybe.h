/*******************************************************************************
* djinterp [c][functional]                                               maybe.h
*
* The `maybe` carrier: nothing, or exactly one value.
*   Table 7.2 of functional_types.tex gives `maybe<T>` as a kind `* -> *`
* carrier holding 0--1 elements, modelling Functor, Applicative, Monad,
* Foldable, Traversable and Alternative. This header supplies the carrier and
* the instances that do not require naming a type constructor generically; see
* the note on kinds below for what is deliberately absent.
*
*   Storage and views. C++ spells the element type as a template parameter, so a
* `maybe<T>` holds its T by value. C cannot, so the two halves are separated:
*   - `D_MAYBE_DECLARE(name, type)` emits a struct holding the tag and the value
*     BY VALUE, so a maybe cell is byte-determinate and has a known `sizeof`,
*     as goal 4 requires.
*   - `struct dj_maybe` is a type-erased VIEW onto such a cell: three words
*     pointing at the tag, the value slot, and the slot's width. Every generic
*     operation takes a view, so there is exactly one implementation of `map`
*     rather than one per element type.
* A view borrows; it never owns. The cell must outlive every view onto it.
*
*   On kinds, and what is not here. The parity assessment places Functor,
* Applicative, Monad, Foldable and Alternative at tier 3 because C cannot name
* `F<A>` and `F<B>` generically. That is a statement about code generic over the
* CARRIER. Over a KNOWN carrier the operations are ordinary: `d_maybe_map` takes
* two views whose widths differ and a transform between them, and nothing
* higher-kinded is required. So the instances here are concrete instances, not a
* Functor protocol - a `struct dj_functor` that any carrier could implement is
* the tier-3 work and is not attempted here.
*   `traverse` is absent for the reason the parity assessment gives: it composes
* two constructors, and the corpus needs only a narrow slice of it. That slice
* has not yet been scoped in the .tex, so scoping it is a prerequisite rather
* than something to guess at.
*
*   Foldable is the tier 1 spine. a maybe is a sequence of 0 or 1 elements, so
* its Foldable instance is not new machinery: `d_maybe_drive` pushes the cell
* through an ordinary `dj_reducer`, and `d_maybe_producer` presents it as an
* ordinary `dj_producer`. Any fold, quantifier or transducer chain already
* written against those works on a maybe unchanged.
*
* HOW TO USE
* ----------
*   Include maybe.h for a value that may be absent: d_maybe_just and
* d_maybe_nothing make one, d_maybe_is_just and d_maybe_is_nothing test it, and
* d_maybe_map, d_maybe_bind and d_maybe_producer carry it through the module's
* protocols. D_MAYBE_FIELDS declares a typed maybe's members.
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
* path:      /inc/djinterp/c/functional/maybe.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAYBE
    -----
    1.  Types
         1.  dj_maybe
    2.  Macros
         1.  D_MAYBE_FIELDS
         2.  D_MAYBE_DECLARE
         3.  D_MAYBE_VIEW
    3.  Construction
         1.  d_maybe_view
         2.  d_maybe_is_valid
    4.  Introduction (the `unit` of Table 7.2)
         1.  d_maybe_just
         2.  d_maybe_nothing
    5.  Inspection
         1.  d_maybe_is_just
         2.  d_maybe_is_nothing
         3.  d_maybe_value_or
    6.  Functor and Monad, over this carrier
         1.  d_maybe_map
         2.  d_maybe_bind
         3.  d_maybe_filter
    7.  Alternative
         1.  d_maybe_alt
         2.  d_maybe_aempty
    8.  Foldable, via the tier 1 spine
         1.  d_maybe_drive
         2.  d_maybe_fold
         3.  d_maybe_producer
    9.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_MAYBE_H
#define DJINTERP_C_FUNCTIONAL_MAYBE_H 1

// std
#include <stddef.h>  // size_t, offsetof
#include <string.h>  // memcpy (the source's)
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, size_t, fn_transformer
#include "./reducer.h"            // bool, fn_kleisli, dj_reducer
#include "./producer.h"           // bool, dj_producer, dj_producer_array_state
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  MAYBE
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_maybe
//   struct: a borrowed, type-erased view onto a maybe cell.
// `has_value` and `value` point into a cell declared with D_MAYBE_DECLARE (or
// any equivalent caller-owned storage). The view owns nothing.
struct dj_maybe
{
    bool*  has_value;   // the cell's tag
    void*  value;       // the cell's value slot
    size_t value_size;  // byte width of the value slot
};

// 1.2    Macros
//------------------------------------------------------------------------------
// 1.2.1
// D_MAYBE_FIELDS
//   macro: THE declaration of a maybe cell's layout, and the only one.
// Goal 4 requires a shared type to be declared once and compiled by both
// languages. A C++ face cannot reuse `D_MAYBE_DECLARE` inside a template -
// the macro names the struct - so the FIELDS are factored out here, and both
// the C macro below and the C++ template in functional_face.hpp expand this
// same text. Neither language restates the members.
#define D_MAYBE_FIELDS(type)                                                   \
    bool has_value;                                                            \
    type value;

// 1.2.2
// D_MAYBE_DECLARE
//   macro: declares a maybe cell type holding `type` by value.
// Use it at file or block scope:  D_MAYBE_DECLARE(maybe_int, int);
#define D_MAYBE_DECLARE(name,                                                  \
                        type)                                                  \
    struct name                                                                \
    {                                                                          \
        D_MAYBE_FIELDS(type)                                                   \
    }

// 1.2.3
// D_MAYBE_VIEW
//   macro: builds a view onto a cell declared with D_MAYBE_DECLARE.
// The width is taken from the cell's own value member, so the view can never
// disagree with the storage it describes.
#define D_MAYBE_VIEW(cell)                                                     \
    d_maybe_view(&(cell).has_value,                                            \
                 &(cell).value,                                                \
                 sizeof((cell).value))

// 1.3    Construction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Builds a borrowed view onto a caller-owned maybe cell.
 *
 * @param[in,out] _has_value   the cell's tag; may be NULL, yielding an invalid
 *                             view.
 * @param[in,out] _value       the cell's value slot; may be NULL, yielding an
 *                             invalid view.
 * @param[in]     _value_size  byte width of the value slot; must be non-zero to
 *                             be valid.
 * @return A view by value.
 */
struct dj_maybe
d_maybe_view(
    bool*  _has_value,
    void*  _value,
    size_t _value_size
);

// 1.3.2
/**
 * @brief Reports whether a view describes usable storage.
 *
 * @param[in] _maybe  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the view points
 *         at a tag and a slot of non-zero width, or - false, otherwise.
 */
bool
d_maybe_is_valid(
    const struct dj_maybe* _maybe
);

// 1.4    Introduction (the `unit` of Table 7.2)
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Stores a value into the cell and marks it present. This is the `unit`
 *        of the carrier: the introduction form `A -> maybe<A>`.
 *
 * @param[in,out] _maybe  the view to write through.
 * @param[in]     _value  the value to copy in, of `value_size` bytes.
 * @return A boolean value corresponding to either: - true, if the value was
 *         stored, or - false, if the parameters were unusable.
 */
bool
d_maybe_just(
    struct dj_maybe* _maybe,
    const void*      _value
);

// 1.4.2
/**
 * @brief Marks the cell empty. The value slot is left untouched rather than
 *        cleared, since an absent value has no bytes worth reading.
 *
 * @param[in,out] _maybe  the view to write through.
 * @return A boolean value corresponding to either: - true, if the cell was
 *         marked empty, or - false, if the view was unusable.
 */
bool
d_maybe_nothing(
    struct dj_maybe* _maybe
);

// 1.5    Inspection
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Reports whether the cell holds a value.
 *
 * @param[in] _maybe  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the cell holds a
 *         value, or - false, if it is empty or the view was unusable.
 */
bool
d_maybe_is_just(
    const struct dj_maybe* _maybe
);

// 1.5.2
/**
 * @brief Reports whether the cell is empty. An unusable view reads as empty, so
 *        this is not simply the negation of `d_maybe_is_just` for a NULL
 *        argument - both answer in the direction that avoids reading an absent
 *        value.
 *
 * @param[in] _maybe  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the cell is empty
 *         or the view was unusable, or - false, if it holds a value.
 */
bool
d_maybe_is_nothing(
    const struct dj_maybe* _maybe
);

// 1.5.3
/**
 * @brief Writes the held value, or a fallback when the cell is empty. This is
 *        the elimination form that makes a maybe total.
 *
 * @param[in]  _maybe     the view to read.
 * @param[out] _out       destination of `value_size` bytes.
 * @param[in]  _fallback  the value written when the cell is empty.
 * @return A boolean value corresponding to either: - true, if the held value
 *         was written, or - false, if the fallback was written or the
 *         parameters were unusable.
 */
bool
d_maybe_value_or(
    const struct dj_maybe* _maybe,
    void*                  _out,
    const void*            _fallback
);

// 1.6    Functor and Monad, over this carrier
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief The Functor instance: applies a transform under the carrier, leaving
 *        an empty cell empty. The input and output widths may differ, which is
 *        what makes this `map : (A -> B) -> maybe<A> -> maybe<B>` rather than
 *        an in-place update. A transform that reports failure yields nothing,
 *        so a partial function maps a just into a nothing rather than into an
 *        undefined value.
 *
 * @param[in]     _in         the source view.
 * @param[out]    _out        the destination view; may alias neither `_in`'s
 *                            tag nor its slot.
 * @param[in]     _transform  the mapping applied to a held value.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the output cell
 *         was left definite, or - false, if the parameters were unusable.
 */
bool
d_maybe_map(
    const struct dj_maybe* _in,
    struct dj_maybe*       _out,
    fn_transformer         _transform,
    void*                  _context
);

// 1.6.2
/**
 * @brief The Monad instance: applies a Kleisli arrow `A -> maybe<B>` to a held
 *        value and flattens, leaving an empty cell empty. The arrow writes
 *        through the output view itself, which is how C returns a carrier
 *        without a template parameter.
 *
 * @param[in]     _in       the source view.
 * @param[out]    _out      the destination view, handed to the arrow.
 * @param[in]     _arrow    the Kleisli arrow.
 * @param[in,out] _context  context forwarded to `_arrow`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the output cell
 *         was left definite, or - false, if the parameters were unusable.
 */
bool
d_maybe_bind(
    const struct dj_maybe* _in,
    struct dj_maybe*       _out,
    fn_kleisli             _arrow,
    void*                  _context
);

// 1.6.3
/**
 * @brief Empties the cell when a held value fails a predicate. This is the
 *        maybe spelling of the Filter/slice shape: 0--1 elements in, 0--1 out,
 *        never more.
 *
 * @param[in,out] _maybe      the view to filter in place.
 * @param[in]     _predicate  the admission test.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @return A boolean value corresponding to either: - true, if a value was held
 *         and admitted, or - false, otherwise.
 */
bool
d_maybe_filter(
    struct dj_maybe* _maybe,
    fn_predicate     _predicate,
    void*            _context
);

// 1.7    Alternative
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief The Alternative choice: the first cell if it holds a value, otherwise
 *        the second. `d_maybe_aempty` is its two-sided identity.
 *
 * @param[in]  _first   the preferred view.
 * @param[in]  _second  the fallback view.
 * @param[out] _out     the destination view.
 * @return A boolean value corresponding to either: - true, if the result holds
 *         a value, or - false, if both alternatives were empty or the
 *         parameters were unusable.
 */
bool
d_maybe_alt(
    const struct dj_maybe* _first,
    const struct dj_maybe* _second,
    struct dj_maybe*       _out
);

// 1.7.2
/**
 * @brief The Alternative identity: the empty cell.
 *
 * @param[out] _out  the destination view.
 * @return A boolean value corresponding to either: - true, if the cell was
 *         marked empty, or - false, if the view was unusable.
 */
bool
d_maybe_aempty(
    struct dj_maybe* _out
);

// 1.8    Foldable, via the tier 1 spine
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief The Foldable instance, expressed over the tier 1 spine: pushes the
 *        cell's 0 or 1 elements through an ordinary reducer. Every fold,
 *        quantifier and transducer chain already written against `dj_reducer`
 *        therefore works on a maybe without modification.
 *
 * @param[in]     _maybe    the view to drain.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return The number of elements delivered: 1 for a held value, 0 otherwise.
 */
size_t
d_maybe_drive(
    const struct dj_maybe*    _maybe,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
);

// 1.8.2
/**
 * @brief Folds the cell's 0 or 1 elements through a plain fold step.
 *
 * @param[in]     _maybe        the view to drain.
 * @param[in,out] _accumulator  caller-owned accumulator storage.
 * @param[in]     _step         the fold step.
 * @param[in,out] _context      context forwarded to `_step`; may be NULL.
 * @return A boolean value corresponding to either: - true, if a held value was
 *         folded, or - false, if the cell was empty or the parameters were
 *         unusable.
 */
bool
d_maybe_fold(
    const struct dj_maybe* _maybe,
    void*                  _accumulator,
    fn_fold                _step,
    void*                  _context
);

// 1.8.3
/**
 * @brief Presents the cell as a producer of 0 or 1 values, which is the bridge
 *        Table 7.2 asks for between the maybe carrier and the sequence
 *        carriers.
 *
 * @param[in,out] _state  caller-owned producer state; must outlive the
 *                        producer.
 * @param[in]     _maybe  the view to present. The cell must outlive the
 *                        producer.
 * @return A producer by value; the empty producer if the cell is empty or
 *         unusable.
 */
struct dj_producer
d_maybe_producer(
    struct dj_producer_array_state* _state,
    const struct dj_maybe*          _maybe
);

// 1.9    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_maybe,
                         value) == sizeof(bool*),
                "dj_maybe layout drift");
D_STATIC_ASSERT(offsetof(struct dj_maybe,
                         value_size) ==
                    (sizeof(bool*) + sizeof(void*)),
                "dj_maybe layout drift");

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_FUNCTIONAL_MAYBE_H
