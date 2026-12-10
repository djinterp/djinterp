/*******************************************************************************
* djinterp [c][functional]                                           extractor.h
*
* Extractors (projections) and the contravariant mapping that consumes them.
*   An extractor reads one feature out of a value: `Source -> Target`. That is
* already `fn_transformer`, so this header adds no new callable shape. What it
* adds is the thing that makes extractors worth naming - CONTRAMAP, which runs
* a projection BEFORE a context instead of after.
*
*   Why this pairs two C++ MODULES. `extractor.hpp` elevates key functions to
* first-class values; `contravariant.hpp` supplies the one operation that
* consumes them. They are the same idea from the two sides: a predicate over
* `Target` plus a projection `Source -> Target` gives a predicate over `Source`,
* and that composition is precisely `contramap`. Splitting them in C would put
* the projection in one header and its only consumer in another.
*
*   Predicates and comparators are contravariant, not covariant. `map` on a
* producer transforms what comes OUT; `contramap` on a predicate transforms what
* goes IN. That is why `sort_by_key` and `filter_by_key` are contramap and not
* map, and why there is no `d_predicate_map`: a predicate produces a `bool` and
* there is nothing useful to do to it afterwards.
*
*   The bindings are caller-owned and carry scratch. Projecting `Source` to
* `Target` needs somewhere to put the `Target`, and a C function pointer has no
* captures. So each binding holds the projection, its context, the downstream
* callable, its context, and a scratch slot - and is itself passed as the `void*
* _context` of an ordinary `fn_predicate` or `fn_binary_predicate`. The result
* drops straight into `d_sorted`, `d_transducer_filter`, or anything else taking
* those types, with no new overloads anywhere.
*   A comparator binding needs TWO scratch slots, because a comparison projects
* both operands before comparing them.
*
* HOW TO USE
* ----------
*   Include extractor.h to read one feature out of a value: d_extractor_make
* wraps a projection, a dj_extractor_chain (d_extractor_chain_init) runs several
* in turn, and dj_contramap_predicate and dj_contramap_comparator apply a
* predicate or a comparator to the feature rather than to the value.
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
* path:      /inc/djinterp/c/functional/extractor.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EXTRACTOR
    ---------
    1.  Types
         1.  dj_extractor
         2.  dj_extractor_chain
         3.  dj_contramap_predicate
         4.  dj_contramap_comparator
    2.  Construction
         1.  d_extractor_make
         2.  d_extractor_is_valid
         3.  d_extractor_chain_init
    3.  Application
         1.  d_extract
         2.  d_extractor_chain_apply
    4.  Contravariant mapping
         1.  d_contramap_predicate_init
         2.  d_contramap_test
         3.  d_contramap_comparator_init
         4.  d_contramap_precedes
    5.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_EXTRACTOR_H
#define DJINTERP_C_FUNCTIONAL_EXTRACTOR_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // fn_transformer, fn_predicate


//==============================================================================
// 1.  EXTRACTOR
//==============================================================================


// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_extractor
//   struct: a projection bound to its context.
// The projection itself is an ordinary `fn_transformer`; this pairs it with the
// context so it can travel as one value.
struct dj_extractor
{
    fn_transformer project;   // `Source -> Target`
    void*          context;   // context for `project`; may be NULL
};

// 1.1.2
// dj_extractor_chain
//   struct: two projections applied in sequence, `Source -> Mid -> Target`.
// `scratch` holds the intermediate `Mid` and must be at least as wide as it.
struct dj_extractor_chain
{
    struct dj_extractor first;    // `Source -> Mid`
    struct dj_extractor second;   // `Mid -> Target`
    void*               scratch;  // caller-owned slot for the intermediate
};

// 1.1.3
// dj_contramap_predicate
//   struct: a predicate over `Target` read as a predicate over `Source`.
// Pass the whole struct as the `void* _context` of `d_contramap_test`, which is
// itself an `fn_predicate`.
struct dj_contramap_predicate
{
    struct dj_extractor extract;    // `Source -> Target`
    fn_predicate        predicate;  // the test over `Target`
    void*               context;    // context for `predicate`; may be NULL
    void*               scratch;    // caller-owned slot for the projected value
};

// 1.1.4
// dj_contramap_comparator
//   struct: an ordering over `Target` read as an ordering over `Source`.
// Two scratch slots, because both operands are projected before comparison.
struct dj_contramap_comparator
{
    struct dj_extractor extract;    // `Source -> Target`
    fn_binary_predicate precedes;   // the ordering over `Target`
    void*               context;    // context for `precedes`; may be NULL
    void*               left;       // caller-owned slot for the left projection
    void*               right;      // caller-owned slot for the right one
};

// 1.2    Construction
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Binds a projection to its context so the pair travels as one value.
 *
 * @param[in]     _project  the projection `Source -> Target`; may be NULL,
 *                          yielding an invalid extractor.
 * @param[in,out] _context  context forwarded to `_project`; may be NULL.
 * @return An extractor by value.
 */
struct dj_extractor
d_extractor_make(
    fn_transformer _project,
    void*          _context
);

// 1.2.2
/**
 * @brief Reports whether an extractor carries a projection.
 *
 * @param[in] _extractor  the extractor to inspect; may be NULL.
 * @return A boolean value corresponding to whether the projection is set.
 */
bool
d_extractor_is_valid(
    const struct dj_extractor* _extractor
);

// 1.2.3
/**
 * @brief Composes two projections into `Source -> Mid -> Target`.
 *
 * @param[in,out] _chain    the chain to initialise.
 * @param[in]     _first    the projection `Source -> Mid`.
 * @param[in]     _second   the projection `Mid -> Target`.
 * @param[in,out] _scratch  caller-owned slot for the intermediate `Mid`.
 * @return A boolean value corresponding to whether the chain was initialised.
 */
bool
d_extractor_chain_init(
    struct dj_extractor_chain* _chain,
    struct dj_extractor        _first,
    struct dj_extractor        _second,
    void*                      _scratch
);

// 1.3    Application
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Applies a projection.
 *
 * @param[in]     _extractor  the projection to apply.
 * @param[in]     _source     the value to read from.
 * @param[in,out] _target     destination for the projected feature.
 * @return A boolean value corresponding to either: - true, if the projection
 *         produced a value, or - false, if it declined or the parameters were
 *         unusable.
 */
bool
d_extract(
    const struct dj_extractor* _extractor,
    const void*                _source,
    void*                      _target
);

// 1.3.2
/**
 * @brief Runs a composed projection. Deliberately shaped as an
 *        `fn_transformer`, so a chain is itself usable anywhere a single
 *        projection is - which is what makes composition associative in
 *        practice rather than only on paper.
 *
 * @param[in]     _source  the value to read from.
 * @param[in,out] _target  destination for the projected feature.
 * @param[in,out] _chain   the `dj_extractor_chain` to run.
 * @return A boolean value corresponding to whether both projections produced a
 *         value.
 */
bool
d_extractor_chain_apply(
    const void* _source,
    void*       _target,
    void*       _chain
);

// 1.4    Contravariant mapping
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Binds a predicate over `Target` to a projection, giving a predicate
 *        over `Source`.
 *
 * @param[in,out] _binding    the binding to initialise.
 * @param[in]     _extract    the projection `Source -> Target`.
 * @param[in]     _predicate  the test over `Target`.
 * @param[in,out] _context    context forwarded to `_predicate`; may be NULL.
 * @param[in,out] _scratch    caller-owned slot for the projected value.
 * @return A boolean value corresponding to whether the binding was initialised.
 */
bool
d_contramap_predicate_init(
    struct dj_contramap_predicate* _binding,
    struct dj_extractor            _extract,
    fn_predicate                   _predicate,
    void*                          _context,
    void*                          _scratch
);

// 1.4.2
/**
 * @brief The contravariantly mapped predicate. Its signature IS `fn_predicate`,
 *        with the binding travelling as the context, so it drops into
 *        `d_transducer_filter`, `d_reducer_any` or anything else taking a
 *        predicate with no new overloads.
 *
 * @param[in]     _element  the `Source` value under test.
 * @param[in,out] _binding  the `dj_contramap_predicate` to run.
 * @return A boolean value corresponding to either: - true, if the projection
 *         succeeded and the predicate admitted it, or - false, otherwise. A
 *         failed projection reads as a rejection, since there is no feature to
 *         test.
 */
bool
d_contramap_test(
    const void* _element,
    void*       _binding
);

// 1.4.3
/**
 * @brief Binds an ordering over `Target` to a projection, giving an ordering
 *        over `Source` - which is what `sort_by_key` is.
 *
 * @param[in,out] _binding   the binding to initialise.
 * @param[in]     _extract   the projection `Source -> Target`.
 * @param[in]     _precedes  the ordering over `Target`.
 * @param[in,out] _context   context forwarded to `_precedes`; may be NULL.
 * @param[in,out] _left      caller-owned slot for the left projection.
 * @param[in,out] _right     caller-owned slot for the right projection.
 * @return A boolean value corresponding to whether the binding was initialised.
 */
bool
d_contramap_comparator_init(
    struct dj_contramap_comparator* _binding,
    struct dj_extractor             _extract,
    fn_binary_predicate             _precedes,
    void*                           _context,
    void*                           _left,
    void*                           _right
);

// 1.4.4
/**
 * @brief The contravariantly mapped ordering. Its signature IS
 *        `fn_binary_predicate`, so it drops straight into `d_sorted` and
 *        `d_is_sorted`.
 *
 * @param[in]     _left     the left `Source` value.
 * @param[in]     _right    the right `Source` value.
 * @param[in,out] _binding  the `dj_contramap_comparator` to run.
 * @return A boolean value corresponding to either: - true, if the left value's
 *         feature strictly precedes the right's, or - false, otherwise. A
 *         failed projection on either side orders neither before the other,
 *         which keeps the ordering strict rather than inventing a rank.
 */
bool
d_contramap_precedes(
    const void* _left,
    const void* _right,
    void*       _binding
);

// 1.5    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_extractor,
                         context) == sizeof(fn_transformer),
                "dj_extractor layout drift");
D_STATIC_ASSERT(offsetof(struct dj_contramap_predicate,
                         predicate) ==
                    sizeof(struct dj_extractor),
                "dj_contramap_predicate layout drift");

#endif  // DJINTERP_C_FUNCTIONAL_EXTRACTOR_H
