/*******************************************************************************
* djinterp [c][functional]                                              result.h
*
* The `result` carrier: one value, or one error, never both and never neither.
*   Table 7.2 gives `result<T,E>` as a kind `* -> * -> *` carrier modelling
* Functor, Applicative, Monad, Foldable, Traversable and Bifunctor - and
* explicitly NOT Alternative. That exclusion is a stated non-property and is
* honoured here: this header supplies no `alt` and no `aempty`, because there
* is no way to choose between two errors without inventing one.
*
*   STORAGE. As with maybe.h, the typed cell and the generic view are separate:
*   - `D_RESULT_DECLARE(name, vtype, etype)` emits a tag plus a UNION of the two
*     payloads, which is the faithful lowering of "value xor error" and keeps
*     `sizeof` at the larger arm rather than their sum.
*   - `struct dj_result` is a borrowed view onto such a cell, carrying both
*     widths so one implementation of `map` and `map_err` serves every
*     instantiation.
* A view borrows; the cell must outlive it.
*
*   The union is why widths travel in pairs. Writing an error overwrites the
* value slot and vice versa, so every operation has to know which arm it is
* touching and how wide that arm is. A single `payload_size` would be enough to
* copy bytes but not enough to reject a mismatched destination, which is the
* error worth catching.
*
*   Bifunctor is available here, the protocol is not. `d_result_bimap` maps both
* arms of THIS carrier and needs nothing higher-kinded. A `struct d_bifunctor`
* that any two-parameter carrier could implement is kind `* -> * -> *` work and
* is deliberately not attempted; the parity assessment recommends declaring the
* Bifunctor and Profunctor PROTOCOLS C++-only, which this header does not
* contradict.
*
* HOW TO USE
* ----------
*   Include result.h for a value or an error: d_result_ok and d_result_err make
* one, d_result_is_ok and d_result_is_err test it, and d_result_map,
* d_result_bind and d_result_fold carry it on. D_RESULT_FIELDS declares a typed
* result's members.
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
* path:      /inc/djinterp/c/functional/result.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULT
    ------
    1.  Types
         1.  dj_result
    2.  Macros
         1.  D_RESULT_FIELDS
         2.  D_RESULT_DECLARE
         3.  D_RESULT_VIEW
    3.  Construction
         1.  d_result_view
         2.  d_result_is_valid
    4.  Introduction
         1.  d_result_ok
         2.  d_result_err
    5.  Inspection
         1.  d_result_is_ok
         2.  d_result_is_err
         3.  d_result_value_or
         4.  d_result_error
    6.  Functor, Bifunctor and Monad, over this carrier
         1.  d_result_map
         2.  d_result_map_err
         3.  d_result_bimap
         4.  d_result_bind
    7.  Conversion to maybe (forgets the error)
         1.  d_result_to_maybe
    8.  Foldable, via the tier 1 spine
         1.  d_result_drive
         2.  d_result_fold
         3.  d_result_producer
    9.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_RESULT_H
#define DJINTERP_C_FUNCTIONAL_RESULT_H 1

// std
#include <stddef.h>  // size_t, offsetof
#include <string.h>  // memcpy (the source's)
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, size_t, fn_transformer
#include "./reducer.h"            // bool, fn_kleisli, dj_reducer
#include "./producer.h"           // bool, dj_producer, dj_producer_array_state
#include "./maybe.h"              // dj_maybe, D_STATIC_ASSERT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  RESULT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_result
//   struct: a borrowed, type-erased view onto a result cell.
// `payload` points at the union slot shared by the two arms; which arm is live
// is decided by `is_ok`.
struct dj_result
{
    bool*  is_ok;       // the cell's tag
    void*  payload;     // the cell's union slot
    size_t value_size;  // byte width of the success arm
    size_t error_size;  // byte width of the error arm
};

// 1.2    Macros
//------------------------------------------------------------------------------
// 1.2.1
// D_RESULT_FIELDS
//   macro: THE declaration of a result cell's layout, and the only one. See the
// note on D_MAYBE_FIELDS: the C macro below and the C++ template in
// functional_face.hpp both expand this text, so neither restates the members.
// The union is the point: a result is value XOR error, so the arms share
// storage.
#define D_RESULT_FIELDS(vtype,                                                 \
                        etype)                                                 \
    bool is_ok;                                                                \
    union                                                                      \
    {                                                                          \
        vtype value;                                                           \
        etype error;                                                           \
    } payload;

// 1.2.2
// D_RESULT_DECLARE
//   macro: declares a result cell holding either arm by value.
#define D_RESULT_DECLARE(name,                                                 \
                         vtype,                                                \
                         etype)                                                \
    struct name                                                                \
    {                                                                          \
        D_RESULT_FIELDS(vtype, etype)                                          \
    }

// 1.2.3
// D_RESULT_VIEW
//   macro: builds a view onto a cell declared with D_RESULT_DECLARE.
// Both widths are read from the cell's own union members, so a view can never
// disagree with the storage it describes.
#define D_RESULT_VIEW(cell)                                                    \
    d_result_view(&(cell).is_ok,                                               \
                  &(cell).payload,                                             \
                  sizeof((cell).payload.value),                                \
                  sizeof((cell).payload.error))

// 1.3    Construction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Builds a borrowed view onto a caller-owned result cell.
 *
 * @param[in,out] _is_ok       the cell's tag; may be NULL, yielding an invalid
 *                             view.
 * @param[in,out] _payload     the cell's union slot; may be NULL, yielding an
 *                             invalid view.
 * @param[in]     _value_size  byte width of the success arm.
 * @param[in]     _error_size  byte width of the error arm.
 * @return A view by value.
 */
struct dj_result
d_result_view(
    bool*  _is_ok,
    void*  _payload,
    size_t _value_size,
    size_t _error_size
);

// 1.3.2
/**
 * @brief Reports whether a view describes usable storage. Both arms must have a
 *        non-zero width, since either may become the live one.
 *
 * @param[in] _result  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the view is
 *         usable, or - false, otherwise.
 */
bool
d_result_is_valid(
    const struct dj_result* _result
);

// 1.4    Introduction
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Stores a success value, making the success arm live.
 *
 * @param[in,out] _result  the view to write through.
 * @param[in]     _value   the value to copy in, of `value_size` bytes.
 * @return A boolean value corresponding to either: - true, if the value was
 *         stored, or - false, if the parameters were unusable.
 */
bool
d_result_ok(
    struct dj_result* _result,
    const void*       _value
);

// 1.4.2
/**
 * @brief Stores an error, making the error arm live. This overwrites the value
 *        slot, which is what the union means.
 *
 * @param[in,out] _result  the view to write through.
 * @param[in]     _error   the error to copy in, of `error_size` bytes.
 * @return A boolean value corresponding to either: - true, if the error was
 *         stored, or - false, if the parameters were unusable.
 */
bool
d_result_err(
    struct dj_result* _result,
    const void*       _error
);

// 1.5    Inspection
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Reports whether the success arm is live.
 *
 * @param[in] _result  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the success arm
 *         is live, or - false, if the error arm is live or the view was
 *         unusable.
 */
bool
d_result_is_ok(
    const struct dj_result* _result
);

// 1.5.2
/**
 * @brief Reports whether the error arm is live. An unusable view reads as an
 *        error rather than as a success, so callers fail toward the cautious
 *        branch.
 *
 * @param[in] _result  the view to inspect; may be NULL.
 * @return A boolean value corresponding to either: - true, if the error arm is
 *         live or the view was unusable, or - false, if the success arm is
 *         live.
 */
bool
d_result_is_err(
    const struct dj_result* _result
);

// 1.5.3
/**
 * @brief Writes the success value, or a fallback when the error arm is live.
 *
 * @param[in]  _result    the view to read.
 * @param[out] _out       destination of `value_size` bytes.
 * @param[in]  _fallback  the value written when the error arm is live.
 * @return A boolean value corresponding to either: - true, if the success value
 *         was written, or - false, if the fallback was written or the
 *         parameters were unusable.
 */
bool
d_result_value_or(
    const struct dj_result* _result,
    void*                   _out,
    const void*             _fallback
);

// 1.5.4
/**
 * @brief Writes the error when the error arm is live.
 *
 * @param[in]  _result  the view to read.
 * @param[out] _out     destination of `error_size` bytes.
 * @return A boolean value corresponding to either: - true, if the error was
 *         written, or - false, if the success arm was live or the parameters
 *         were unusable.
 */
bool
d_result_error(
    const struct dj_result* _result,
    void*                   _out
);

// 1.6    Functor, Bifunctor and Monad, over this carrier
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief The Functor instance over the success arm: an error passes through
 *        untouched, which is what makes a chain of maps short-circuit on the
 *        first failure. A transform that reports failure leaves the
 *        destination's success arm live but holding whatever the transform
 *        wrote, so a transform used here must be total on the success arm; use
 *        `d_result_bind` when the mapping can itself fail.
 *
 * @param[in]     _in         the source view.
 * @param[out]    _out        the destination view.
 * @param[in]     _transform  the mapping applied to a success value.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the destination
 *         was left definite, or - false, if the parameters were unusable or the
 *         transform failed.
 */
bool
d_result_map(
    const struct dj_result* _in,
    struct dj_result*       _out,
    fn_transformer          _transform,
    void*                   _context
);

// 1.6.2
/**
 * @brief The Functor instance over the error arm: a success passes through
 *        untouched. This is the half of Bifunctor that error-translation
 *        actually uses.
 *
 * @param[in]     _in         the source view.
 * @param[out]    _out        the destination view.
 * @param[in]     _transform  the mapping applied to an error.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the destination
 *         was left definite, or - false, if the parameters were unusable or the
 *         transform failed.
 */
bool
d_result_map_err(
    const struct dj_result* _in,
    struct dj_result*       _out,
    fn_transformer          _transform,
    void*                   _context
);

// 1.6.3
/**
 * @brief The Bifunctor instance over this carrier: maps whichever arm is live.
 *        Exactly one of the two transforms runs, which is the property that
 *        distinguishes bimap from applying map and map_err in sequence.
 *
 * @param[in]     _in        the source view.
 * @param[out]    _out       the destination view.
 * @param[in]     _on_value  the mapping applied to a success value.
 * @param[in]     _on_error  the mapping applied to an error.
 * @param[in,out] _context   context forwarded to whichever mapping runs; may be
 *                           NULL.
 * @return A boolean value corresponding to either: - true, if the destination
 *         was left definite, or - false, if the parameters were unusable or the
 *         mapping failed.
 */
bool
d_result_bimap(
    const struct dj_result* _in,
    struct dj_result*       _out,
    fn_transformer          _on_value,
    fn_transformer          _on_error,
    void*                   _context
);

// 1.6.4
/**
 * @brief The Monad instance: applies a Kleisli arrow to a success value and
 *        flattens. An error short-circuits without calling the arrow.
 *
 * @param[in]     _in       the source view.
 * @param[out]    _out      the destination view, handed to the arrow.
 * @param[in]     _arrow    the Kleisli arrow.
 * @param[in,out] _context  context forwarded to `_arrow`; may be NULL.
 * @return A boolean value corresponding to either: - true, if the destination
 *         was left definite, or - false, if the parameters were unusable.
 */
bool
d_result_bind(
    const struct dj_result* _in,
    struct dj_result*       _out,
    fn_kleisli              _arrow,
    void*                   _context
);

// 1.7    Conversion to maybe (forgets the error)
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Forgets the error, giving the success value as a maybe. This is the
 *        forgetful map between the two carriers, and it is one-way: a maybe
 *        cannot recover the error a result discarded.
 *
 * @param[in]  _result  the view to convert.
 * @param[out] _out     the destination maybe view; its width must match the
 *                      success arm.
 * @return A boolean value corresponding to either: - true, if a success value
 *         was written, or - false, if the error arm was live or the parameters
 *         were unusable.
 */
bool
d_result_to_maybe(
    const struct dj_result* _result,
    struct dj_maybe*        _out
);

// 1.8    Foldable, via the tier 1 spine
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief The Foldable instance, expressed over the tier 1 spine: a result is a
 *        sequence of one element when the success arm is live and of none when
 *        it is not.
 *
 * @param[in]     _result   the view to drain.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return The number of elements delivered: 1 for a success, 0 for an error.
 */
size_t
d_result_drive(
    const struct dj_result*   _result,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
);

// 1.8.2
/**
 * @brief Folds the result's 0 or 1 success elements through a plain fold step.
 *
 * @param[in]     _result       the view to drain.
 * @param[in,out] _accumulator  caller-owned accumulator storage.
 * @param[in]     _step         the fold step.
 * @param[in,out] _context      context forwarded to `_step`; may be NULL.
 * @return A boolean value corresponding to either: - true, if a success value
 *         was folded, or - false, if the error arm was live or the parameters
 *         were unusable.
 */
bool
d_result_fold(
    const struct dj_result* _result,
    void*                   _accumulator,
    fn_fold                 _step,
    void*                   _context
);

// 1.8.3
/**
 * @brief Presents the result as a producer of 0 or 1 success values.
 *
 * @param[in,out] _state   caller-owned producer state; must outlive the
 *                         producer.
 * @param[in]     _result  the view to present. The cell must outlive the
 *                         producer.
 * @return A producer by value; the empty producer if the error arm is live.
 */
struct dj_producer
d_result_producer(
    struct dj_producer_array_state* _state,
    const struct dj_result*         _result
);

// 1.9    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_result,
                         payload) == sizeof(bool*),
                "dj_result layout drift");
D_STATIC_ASSERT(offsetof(struct dj_result,
                         error_size) ==
                    (sizeof(bool*) + sizeof(void*) + sizeof(size_t)),
                "dj_result layout drift");

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_FUNCTIONAL_RESULT_H
