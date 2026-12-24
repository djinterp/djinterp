/*******************************************************************************
* djinterp [functional]                                              semigroup.h
*
* The semigroup protocol: one associative binary combine, and no identity.
*   A semigroup is a value type together with an associative operation
* `T x T -> T`. Where the fold unified "collapse a sequence" and the transducer
* unified "reshape a stream", the semigroup unifies the *combine*: numeric
* addition, taking a maximum, keeping the first of two values, and appending one
* buffer to another are all one operation under different names.
*   The operation is spelled `mappend` rather than `combine`, matching the C++
* face, because `combine` is already taken by the accumulator family's variadic
* parallel folds. Associativity is the only law, and it is the caller's promise:
* nothing here can check it, so test_functional_laws.c asserts it per instance.
*
*   Three departures from a bare `void (*)(void*, const void*, const void*)`,
* each forced by C lacking the C++ face's template parameter:
*   1. `mappend` takes the semigroup as its first parameter. A C combine works
*      in bytes, so it needs the width, and the width cannot be a template
*      argument. Passing the receiver is how `fn_transducer_step` already
*      solves the same problem, and it lets `first` and `last` be genuinely
*      size-generic. The rejected alternative was a file-static width, which
*      two widths in one program would clobber.
*   2. `dj_semigroup` carries `value_size`, for the same reason. This is the
*      framework's byte-level determinacy requirement, not a convenience.
*   3. `_result` is permitted to alias `_left`. That is what makes a semigroup
*      step *be* a fold step: `mappend(sg, acc, acc, x)` is exactly
*      `fn_fold(acc, x)`, so `d_semigroup_reducer` needs no scratch buffer and
*      no per-element copy. Every instance here honours it, and any new
*      instance must.
*
*   Identity-bearing semigroups (monoids) and the standard numeric and boolean
* instances live in monoid.h. `first` and `last` are provided here because they
* are the canonical semigroups that have *no* identity, and the conformance
* tests use them to pin that distinction down.
*
* HOW TO USE
* ----------
*   Include semigroup.h to combine values with an associative operation:
* d_semigroup_make builds one, d_mappend combines two values, d_semigroup_reduce
* folds a non-empty array, and d_semigroup_reducer makes it a reducer.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/functional/semigroup.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SEMIGROUP
    ---------
    1.  Types
         1.  dj_semigroup
         2.  fn_mappend
         3.  dj_semigroup
    2.  Construction
         1.  d_semigroup_make
         2.  d_semigroup_is_valid
    3.  Operations
         1.  d_mappend
         2.  d_semigroup_reduce
    4.  Reducer conversion
         1.  d_semigroup_reducer
    5.  Size-generic instances having no identity
         1.  d_semigroup_first
         2.  d_semigroup_last
    6.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_SEMIGROUP_H
#define DJINTERP_C_FUNCTIONAL_SEMIGROUP_H 1

// std
#include <stddef.h>  // size_t, offsetof
#include <string.h>  // memcpy (the source's)
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // size_t, bool
#include "./reducer.h"            // bool, dj_reducer, D_STATIC_ASSERT


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SEMIGROUP
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_semigroup
//   struct: forward declaration.
// The combine typedef below names this type, and a struct first named inside a
// parameter list would be a distinct, file-local type.
// forward declarations
struct dj_semigroup;

// 1.1.2
// fn_mappend
//   function pointer: the associative combine of a semigroup.
// Writes the combination of `_left` and `_right` into `_result`, reading the
// width and any instance configuration from `_semigroup`. `_result` is
// permitted to alias `_left`, and every implementation must support that.
typedef void (*fn_mappend)(const struct dj_semigroup* _semigroup,
                           void*                      _result,
                           const void*                _left,
                           const void*                _right);

// 1.1.3
// dj_semigroup
//   struct: an associative combine, its configuration, and its width.
// A semigroup makes no claim about an identity element; see `dj_monoid`.
// `context` is for instances needing configuration beyond the width; an
// instance wanting a callable should point it at a caller-owned struct holding
// that callable, since C does not guarantee a function pointer survives a round
// trip through `void*`.
struct dj_semigroup
{
    fn_mappend mappend;     // the associative combine
    void*      context;     // instance configuration; may be NULL
    size_t     value_size;  // byte size of the values combined
};

// 1.2    Construction
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Builds a semigroup from a combine, its configuration, and its width.
 *
 * @param[in]     _mappend     the associative combine; may be NULL, yielding an
 *                             invalid semigroup.
 * @param[in,out] _context     instance configuration; may be NULL.
 * @param[in]     _value_size  byte size of the values combined; must be
 *                             non-zero to be valid.
 * @return A semigroup by value.
 */
struct dj_semigroup
d_semigroup_make(
    fn_mappend _mappend,
    void*      _context,
    size_t     _value_size
);

// 1.2.2
/**
 * @brief Reports whether a semigroup carries a callable combine over a non-zero
 *        width.
 *
 * @param[in] _semigroup  the semigroup to inspect; may be NULL.
 * @return `true` if the combine is set and the width is non-zero, `false`
 *         otherwise.
 */
bool
d_semigroup_is_valid(
    const struct dj_semigroup* _semigroup
);

// 1.3    Operations
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Combines two values through a semigroup. This is Haskell's `<>`, and
 *        the free function the C++ face exposes under the same name.
 *
 * @param[in]     _semigroup  the semigroup supplying the combine.
 * @param[in,out] _result     destination for the combination; may alias
 *                            `_left`.
 * @param[in]     _left       the left operand.
 * @param[in]     _right      the right operand.
 * @return `true` if the combination was written; `false` if the parameters were
 *         unusable.
 */
bool
d_mappend(
    const struct dj_semigroup* _semigroup,
    void*                      _result,
    const void*                _left,
    const void*                _right
);

// 1.3.2
/**
 * @brief Combines a non-empty array left to right, seeding the accumulator from
 *        the first element. A semigroup has no identity, so an empty array has
 *        no result and is reported as a failure rather than given one. This is
 *        the operational difference from `d_mconcat`, which answers `mempty` on
 *        an empty array.
 *
 * @param[in]     _semigroup    the semigroup supplying the combine.
 * @param[in]     _elements     the base of the array.
 * @param[in]     _count        the number of elements; must be at least 1.
 * @param[in,out] _accumulator  destination for the combination, of `value_size`
 *                              bytes.
 * @return `true` if the array was combined into `_accumulator`; `false` if the
 *         array was empty or the parameters were unusable.
 */
bool
d_semigroup_reduce(
    const struct dj_semigroup* _semigroup,
    const void*                _elements,
    size_t                     _count,
    void*                      _accumulator
);

// 1.4    Reducer conversion
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Lifts a semigroup into a reducer whose accumulator is combined in
 *        place. The semigroup is borrowed, not copied, and must outlive the
 *        reducer. Because the result is an ordinary `dj_reducer`, a semigroup
 *        fold is drivable by every driver in the subframework: over an array,
 *        over a producer, or as the sink of a transducer chain.
 *
 * @param[in] _semigroup  the borrowed semigroup; may be NULL.
 * @return A reducer by value; an invalid reducer if the semigroup is unusable.
 */
struct dj_reducer
d_semigroup_reducer(
    const struct dj_semigroup* _semigroup
);

// 1.5    Size-generic instances having no identity
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief The semigroup that keeps the left operand. Size-generic, and
 *        deliberately without an identity: it is a semigroup and not a monoid,
 *        which is the distinction the two protocols exist to separate.
 *
 * @param[in] _value_size  byte size of the values combined; must be non-zero.
 * @return A semigroup by value; an invalid semigroup if `_value_size` is 0.
 */
struct dj_semigroup
d_semigroup_first(
    size_t _value_size
);

// 1.5.2
/**
 * @brief The semigroup that keeps the right operand. Size-generic, and likewise
 *        without an identity.
 *
 * @param[in] _value_size  byte size of the values combined; must be non-zero.
 * @return A semigroup by value; an invalid semigroup if `_value_size` is 0.
 */
struct dj_semigroup
d_semigroup_last(
    size_t _value_size
);

// 1.6    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_semigroup,
                         context) == sizeof(fn_mappend),
                "dj_semigroup layout drift");
D_STATIC_ASSERT(offsetof(struct dj_semigroup,
                         value_size) ==
                    (sizeof(fn_mappend) + sizeof(void*)),
                "dj_semigroup layout drift");

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_SEMIGROUP_H
