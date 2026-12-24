/*******************************************************************************
* djinterp [functional]                                                 monoid.h
*
* The monoid protocol: a semigroup with a two-sided identity, its
* identity-aware operations, and the standard numeric and boolean instances.
*   A monoid is a semigroup `T` carrying a distinguished `mempty` such that
* `mappend(mempty, x) == mappend(x, mempty) == x`. The identity is what makes an
* *empty* fold answerable: `d_semigroup_reduce` fails on an empty array because
* there is nothing to return, while `d_mconcat` answers `mempty`.
*   The relation "a monoid is a semigroup plus an identity" is expressed here as
* layout, not as documentation: `dj_monoid` *contains* a `dj_semigroup` as its
* first and only decorated member, at offset 0, so the forgetful map down to the
* semigroup is a cast and costs nothing. `d_monoid_semigroup` performs it, and
* the assertions at the foot of this header pin the cost: containment adds
* exactly one function pointer and no padding.
*
*   Instance widths. C++ spells these as `monoids::sum<T>`. C has no template
* parameter, so each instance names its width, and the widths provided are the
* two that do not lose information: `intmax_t` and `double`. This is the same
* choice `d_producer_range` makes in emitting `intmax_t`, and narrowing is the
* caller's business. A scalar is a monoid in more than one way, so — exactly as
* in the C++ `monoids` namespace — the instance name states which one is meant.
*
*   Not provided, and why. `std::string` and `std::vector<T>` concatenation are
* monoid instances in the C++ face and are absent here: the C fork has no
* `dj_string` and no `dj_vector`, and inventing one for this header would be the
* wrong place to introduce it. Concatenation instances are blocked on the
* container substrate, not overlooked. `d_semigroup_first`/`_last` in
* semigroup.h are the deliberate counterexamples: associative, size-generic, and
* with no identity, so they are semigroups and never monoids.
*
* HOW TO USE
* ----------
*   Include monoid.h to combine values with an identity: d_monoid_make builds a
* monoid from a semigroup and its identity, d_mconcat folds an array with it,
* d_monoid_reducer makes it a reducer, and the d_monoid_ instances (sum,
* product, min, max, all, any over the common types) are ready to use.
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
* path:      /inc/djinterp/c/functional/monoid.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MONOID
    ------
    1.  Types
         1.  dj_monoid
         2.  fn_mempty
         3.  dj_monoid
    2.  Construction
         1.  d_monoid_make
         2.  d_monoid_is_valid
    3.  Forgetful map
         1.  d_monoid_semigroup
    4.  Operations
         1.  d_mempty
         2.  d_mconcat
         3.  d_mconcat_producer
         4.  d_fold_monoid
    5.  Reducer conversion
         1.  d_monoid_reducer
    6.  Integer instances (intmax_t)
         1.  d_monoid_sum_intmax
         2.  d_monoid_product_intmax
         3.  d_monoid_min_intmax
         4.  d_monoid_max_intmax
    7.  Floating-point instances (double)
         1.  d_monoid_sum_double
         2.  d_monoid_product_double
         3.  d_monoid_min_double
         4.  d_monoid_max_double
    8.  Boolean instances
         1.  d_monoid_all
         2.  d_monoid_any
    9.  Layout and cost assertions (Layout law and Cost law)
*/

#ifndef DJINTERP_C_FUNCTIONAL_MONOID_H
#define DJINTERP_C_FUNCTIONAL_MONOID_H 1

// std
#include <float.h>   // DBL_MAX (the source's)
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, size_t, fn_transformer
#include "./reducer.h"            // bool, dj_reducer, D_STATIC_ASSERT
#include "./producer.h"           // bool, dj_producer, D_STATIC_ASSERT
#include "./semigroup.h"          // dj_semigroup, D_STATIC_ASSERT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // fixed-width types, for users


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  MONOID
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_monoid
//   struct: forward declaration.
// The identity typedef below names this type, and a struct first named inside a
// parameter list would be a distinct, file-local type.
// forward declarations
struct dj_monoid;

// 1.1.2
// fn_mempty
//   function pointer: writes the identity element of a monoid.
// Fills `_identity` with `value_size` bytes, reading any instance
// configuration from `_monoid`.
typedef void (*fn_mempty)(const struct dj_monoid* _monoid,
                          void*                   _identity);

// 1.1.3
// dj_monoid
//   struct: a semigroup decorated with a two-sided identity.
// The contained semigroup is the first member, so the forgetful map to it is a
// cast at offset 0 and a monoid may be passed wherever a semigroup is wanted.
struct dj_monoid
{
    struct dj_semigroup semigroup;  // the underlying combine, at offset 0
    fn_mempty           mempty;     // writes the identity element
};

// 1.2    Construction
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Builds a monoid by decorating a semigroup with an identity.
 *
 * @param[in] _semigroup  the underlying associative combine.
 * @param[in] _mempty     writes the identity element; may be NULL, yielding an
 *                        invalid monoid.
 * @return A monoid by value.
 */
struct dj_monoid
d_monoid_make(
    struct dj_semigroup _semigroup,
    fn_mempty           _mempty
);

// 1.2.2
/**
 * @brief Reports whether a monoid carries both a usable semigroup and an
 *        identity.
 *
 * @param[in] _monoid  the monoid to inspect; may be NULL.
 * @return `true` if the contained semigroup is valid and the identity is set,
 *         `false` otherwise.
 */
bool
d_monoid_is_valid(
    const struct dj_monoid* _monoid
);

// 1.3    Forgetful map
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The forgetful map: reads a monoid as the semigroup it decorates. Free,
 *        since the semigroup is the first member.
 *
 * @param[in] _monoid  the monoid to forget; may be NULL.
 * @return A pointer to the contained semigroup, or NULL if `_monoid` is NULL.
 */
const struct dj_semigroup*
d_monoid_semigroup(
    const struct dj_monoid* _monoid
);

// 1.4    Operations
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Writes the identity element of a monoid. `T` is explicit in the C++
 *        face; here the width travels in the monoid and the destination is the
 *        caller's.
 *
 * @param[in]     _monoid    the monoid supplying the identity.
 * @param[in,out] _identity  destination of at least `value_size` bytes.
 * @return `true` if the identity was written; `false` if the parameters were
 *         unusable.
 */
bool
d_mempty(
    const struct dj_monoid* _monoid,
    void*                   _identity
);

// 1.4.2
/**
 * @brief Combines every element of an array under a monoid. An empty array
 *        answers the identity rather than failing, which is the whole
 *        operational difference from `d_semigroup_reduce`.
 *
 * @param[in]  _monoid    the monoid supplying the combine and the identity.
 * @param[in]  _elements  the base of the array; may be NULL only if `_count` is
 *                        0.
 * @param[in]  _count     the number of elements to combine.
 * @param[out] _out       destination of at least `value_size` bytes.
 * @return `true` if the combination (or the identity) was written; `false` if
 *         the parameters were unusable.
 */
bool
d_mconcat(
    const struct dj_monoid* _monoid,
    const void*             _elements,
    size_t                  _count,
    void*                   _out
);

// 1.4.3
/**
 * @brief Combines every value of a producer under a monoid. The producer must
 *        be finite or bounded; an unbounded one will not return.
 *
 * @param[in]     _monoid    the monoid supplying the combine and the identity.
 * @param[in,out] _producer  the source to drain.
 * @param[out]    _out       destination of at least `value_size` bytes.
 * @param[in,out] _scratch   caller-owned buffer of at least
 *                           `_producer->value_size` bytes.
 * @return `true` if the combination (or the identity) was written; `false` if
 *         the parameters were unusable.
 */
bool
d_mconcat_producer(
    const struct dj_monoid* _monoid,
    struct dj_producer*     _producer,
    void*                   _out,
    void*                   _scratch
);

// 1.4.4
/**
 * @brief Maps every element of an array into a monoid value and combines them.
 *        This is the protocol-driven counterpart of an explicit-monoid
 *        `fold_map`: the identity and the combine both come from `_monoid`, so
 *        only the mapping is supplied here. The same result is obtainable by
 *        composing a `d_transducer_map` stage onto a monoid sink; this function
 *        is the direct spelling.
 *
 * @param[in]     _monoid        the monoid the elements are mapped into.
 * @param[in]     _elements      the base of the array; may be NULL only if
 *                               `_count` is 0.
 * @param[in]     _count         the number of elements to map and combine.
 * @param[in]     _element_size  the stride between source elements in bytes;
 *                               must be non-zero.
 * @param[in]     _to_monoid     the mapping from source element to monoid
 *                               value.
 * @param[in,out] _context       context forwarded to `_to_monoid`; may be NULL.
 * @param[out]    _out           destination of at least `value_size` bytes.
 * @param[in,out] _scratch       caller-owned buffer of at least `value_size`
 *                               bytes.
 * @return `true` if the combination (or the identity) was written; `false` if
 *         the parameters were unusable.
 */
bool
d_fold_monoid(
    const struct dj_monoid* _monoid,
    const void*             _elements,
    size_t                  _count,
    size_t                  _element_size,
    fn_transformer          _to_monoid,
    void*                   _context,
    void*                   _out,
    void*                   _scratch
);

// 1.5    Reducer conversion
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Lifts a monoid into a reducer, by forgetting to its semigroup. The
 *        caller seeds the accumulator with `d_mempty` before driving, which is
 *        what makes the fold total over an empty source.
 *
 * @param[in] _monoid  the borrowed monoid; must outlive the reducer.
 * @return A reducer by value; an invalid reducer if the monoid is unusable.
 */
struct dj_reducer
d_monoid_reducer(
    const struct dj_monoid* _monoid
);

// 1.6    Integer instances (intmax_t)
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Integer addition, with identity 0.
 *
 * @return A monoid by value over `intmax_t`.
 */
struct dj_monoid
d_monoid_sum_intmax(void);

// 1.6.2
/**
 * @brief Integer multiplication, with identity 1.
 *
 * @return A monoid by value over `intmax_t`.
 */
struct dj_monoid
d_monoid_product_intmax(void);

// 1.6.3
/**
 * @brief Integer minimum, with identity INTMAX_MAX.
 *
 * @return A monoid by value over `intmax_t`.
 */
struct dj_monoid
d_monoid_min_intmax(void);

// 1.6.4
/**
 * @brief Integer maximum, with identity INTMAX_MIN.
 *
 * @return A monoid by value over `intmax_t`.
 */
struct dj_monoid
d_monoid_max_intmax(void);

// 1.7    Floating-point instances (double)
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Floating-point addition, with identity 0.0.
 *
 * @note Floating-point addition is associative only up to rounding, so this
 *       instance satisfies the monoid laws only up to rounding.
 *
 * @return A monoid by value over `double`.
 */
struct dj_monoid
d_monoid_sum_double(void);

// 1.7.2
/**
 * @brief Floating-point multiplication, with identity 1.0.
 *
 * @note Floating-point multiplication is associative only up to rounding, so
 *       this instance satisfies the monoid laws only up to rounding.
 *
 * @return A monoid by value over `double`.
 */
struct dj_monoid
d_monoid_product_double(void);

// 1.7.3
/**
 * @brief Floating-point minimum, with identity DBL_MAX.
 *
 * @return A monoid by value over `double`.
 */
struct dj_monoid
d_monoid_min_double(void);

// 1.7.4
/**
 * @brief Floating-point maximum, with identity -DBL_MAX.
 *
 * @note The identity is the lowest double, as numeric_limits<double>::lowest()
 *       in the C++ face, not the smallest positive one.
 *
 * @return A monoid by value over `double`.
 */
struct dj_monoid
d_monoid_max_double(void);

// 1.8    Boolean instances
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Boolean conjunction, with identity true.
 *
 * @return A monoid by value over `bool`.
 */
struct dj_monoid
d_monoid_all(void);

// 1.8.2
/**
 * @brief Boolean disjunction, with identity false.
 *
 * @return A monoid by value over `bool`.
 */
struct dj_monoid
d_monoid_any(void);

// 1.9    Layout and cost assertions (Layout law and Cost law)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_monoid,
                         semigroup) == 0,
                "a monoid must forget to its semigroup at offset 0");
D_STATIC_ASSERT(offsetof(struct dj_monoid,
                         mempty) == sizeof(struct dj_semigroup),
                "dj_monoid layout drift");
D_STATIC_ASSERT(sizeof(struct dj_monoid) ==
                    (sizeof(struct dj_semigroup) + sizeof(fn_mempty)),
                "decorating a semigroup must cost exactly one pointer");

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_MONOID_H
