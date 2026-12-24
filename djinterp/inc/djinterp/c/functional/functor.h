/*******************************************************************************
* djinterp [functional]                                                functor.h
*
* Tier 3, completed: Functor, Applicative and Monad as runtime dictionaries.
*
*   A finding that changes the TIER-3 estimate. `parity_functional_types.md`
* rates these three harder than Foldable and Alternative because `map` "must
* name `F<A>`, `F<B>` generically". That is true of the C++ representation,
* where the element type is a template parameter and `DMaybe<int>` and
* `DMaybe<char>` are different types. It is NOT true of the representation tier
* 2 actually built: a `struct dj_maybe` is a VIEW carrying its element width at
* runtime, so `F<A>` and `F<B>` are the same C type holding different widths,
* and `map` is `(const struct dj_maybe*, struct dj_maybe*, fn_transformer,
* void*)` - which is the shape `d_maybe_map` already had.
*   So Functor, Applicative and Monad cost the same as Foldable here, and the
* macro monomorphisation the assessment offers as encoding (a) is not needed for
* them. What is genuinely lost is static type safety: nothing checks that the
* carrier handed to a dictionary is the one the dictionary expects. That cost is
* uniform across all five protocols and is stated once, here, rather than being
* discovered per-protocol.
*   The practical consequence is that `DFree<F,A>` is NOT blocked on an unmade
* encoding decision. It needs a functor, and a functor is a dictionary.
*
*   Applicative supplies `pure` and `map2`, not `ap`. Table 7.3 gives the
* operations as `pure` and `ap : F<A->B> -> F<A> -> F<B>`. The literal `ap`
* needs a carrier holding a FUNCTION, which C can express - a `dj_maybe` over an
* `fn_transformer` - but which no caller wants to build. `map2` (`F<A> x F<B> ->
* F<C>`, Haskell's `liftA2`) is interdefinable with `ap` given Functor, is what
* applicative style is actually used for, and needs no carrier of function
* pointers. The deviation is in the presentation, not the algebra.
*
* HOW TO USE
* ----------
*   Include functor.h to map, apply and bind through a carrier's dictionary:
* d_functor_maybe, d_applicative_result and their kin make one; d_functor_map,
* d_applicative_pure, d_applicative_map2, d_monad_unit and d_monad_bind use it.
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
* path:      /inc/djinterp/c/functional/functor.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FUNCTOR
    -------
    1.  Functions
         1.  fn_functor_map
         2.  dj_functor
         3.  fn_applicative_pure
         4.  fn_applicative_map2
         5.  dj_applicative
         6.  fn_monad_bind
         7.  dj_monad
    2.  Functor instances
         1.  d_functor_maybe
         2.  d_functor_result
         3.  d_functor_is_valid
    3.  Applicative instances
         1.  d_applicative_maybe
         2.  d_applicative_result
         3.  d_applicative_is_valid
    4.  Monad instances
         1.  d_monad_maybe
         2.  d_monad_result
         3.  d_monad_is_valid
    5.  Generic operations
         1.  d_functor_map
         2.  d_applicative_pure
         3.  d_applicative_map2
         4.  d_monad_unit
         5.  d_monad_bind
    6.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_FUNCTOR_H
#define DJINTERP_C_FUNCTIONAL_FUNCTOR_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, fn_transformer
#include "./reducer.h"            // bool, fn_zipper, fn_kleisli
#include "./maybe.h"              // D_STATIC_ASSERT
#include "./result.h"             // D_STATIC_ASSERT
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
// 1.  FUNCTOR
//==============================================================================

// 1.1    Functions
//------------------------------------------------------------------------------
// 1.1.1
// fn_functor_map
//   function pointer: `map : (A -> B) -> F<A> -> F<B>` for one carrier.
// The input and output carriers are the same C type holding different widths.
typedef bool (*fn_functor_map)(const void*    _in,
                               void*          _out,
                               fn_transformer _transform,
                               void*          _context);

// 1.1.2
// dj_functor
//   struct: the Functor dictionary for one carrier.
struct dj_functor
{
    fn_functor_map map;     // the structure-preserving mapping
};

// 1.1.3
// fn_applicative_pure
//   function pointer: `pure : A -> F<A>`, the minimal embedding.
typedef bool (*fn_applicative_pure)(void*       _out,
                                    const void* _value);

// 1.1.4
// fn_applicative_map2
//   function pointer: `map2 : F<A> x F<B> -> F<C>` under a binary function.
// The zipper runs only when both carriers hold a value; otherwise the result is
// whatever the carrier's own notion of absence is.
typedef bool (*fn_applicative_map2)(const void* _first,
                                    const void* _second,
                                    void*       _out,
                                    fn_zipper   _combine,
                                    void*       _context);

// 1.1.5
// dj_applicative
//   struct: the Applicative dictionary for one carrier.
struct dj_applicative
{
    fn_applicative_pure pure;   // the minimal embedding
    fn_applicative_map2 map2;   // the binary lift
};

// 1.1.6
// fn_monad_bind
//   function pointer: `bind : M<A> -> (A -> M<B>) -> M<B>` for one carrier.
typedef bool (*fn_monad_bind)(const void* _in,
                              void*       _out,
                              fn_kleisli  _arrow,
                              void*       _context);

// 1.1.7
// dj_monad
//   struct: the Monad dictionary for one carrier.
// `unit` is the same operation as Applicative's `pure`; it is repeated here so
// a Monad is usable without also fetching the Applicative dictionary, which is
// the C spelling of the superclass relation C++ states with inheritance.
struct dj_monad
{
    fn_applicative_pure unit;   // `A -> M<A>`
    fn_monad_bind       bind;   // sequencing
};

// 1.2    Functor instances
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The Functor dictionary for `maybe`, whose carriers are `struct
 *        dj_maybe`.
 *
 * @return A dictionary by value.
 */
struct dj_functor
d_functor_maybe(void);

// 1.2.2
/**
 * @brief The Functor dictionary for `result`, whose carriers are `struct
 *        dj_result`.
 *
 * @note The mapping touches the success arm only.
 *
 * @return A dictionary by value.
 */
struct dj_functor
d_functor_result(void);

// 1.2.3
/**
 * @brief Reports whether a Functor dictionary carries a mapping.
 *
 * @param[in] _functor  the dictionary to inspect; may be NULL.
 * @return A boolean value corresponding to whether the mapping is set.
 */
bool
d_functor_is_valid(
    const struct dj_functor* _functor
);

// 1.3    Applicative instances
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The Applicative dictionary for `maybe`.
 *
 * @return A dictionary by value.
 */
struct dj_applicative
d_applicative_maybe(void);

// 1.3.2
/**
 * @brief The Applicative dictionary for `result`.
 *
 * @note Error selection is left-biased: when both operands failed, the first
 *       one's error is kept.
 *
 * @return A dictionary by value.
 */
struct dj_applicative
d_applicative_result(void);

// 1.3.3
/**
 * @brief Reports whether an Applicative dictionary carries both operations.
 *
 * @param[in] _applicative  the dictionary to inspect; may be NULL.
 * @return A boolean value corresponding to whether both operations are set.
 */
bool
d_applicative_is_valid(
    const struct dj_applicative* _applicative
);

// 1.4    Monad instances
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief The Monad dictionary for `maybe`.
 *
 * @return A dictionary by value.
 */
struct dj_monad
d_monad_maybe(void);

// 1.4.2
/**
 * @brief The Monad dictionary for `result`.
 *
 * @return A dictionary by value.
 */
struct dj_monad
d_monad_result(void);

// 1.4.3
/**
 * @brief Reports whether a Monad dictionary carries both operations.
 *
 * @param[in] _monad  the dictionary to inspect; may be NULL.
 * @return A boolean value corresponding to whether both operations are set.
 */
bool
d_monad_is_valid(
    const struct dj_monad* _monad
);

// 1.5    Generic operations
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Applies a Functor's mapping through its dictionary.
 *
 * @param[in]     _functor    the carrier's dictionary.
 * @param[in]     _in         the input carrier.
 * @param[out]    _out        the output carrier.
 * @param[in]     _transform  the mapping.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
bool
d_functor_map(
    const struct dj_functor* _functor,
    const void*              _in,
    void*                    _out,
    fn_transformer           _transform,
    void*                    _context
);

// 1.5.2
/**
 * @brief Embeds a value through an Applicative's dictionary.
 *
 * @param[in]  _applicative  the carrier's dictionary.
 * @param[out] _out          the output carrier.
 * @param[in]  _value        the value to embed.
 * @return A boolean value corresponding to whether the value was embedded.
 */
bool
d_applicative_pure(
    const struct dj_applicative* _applicative,
    void*                        _out,
    const void*                  _value
);

// 1.5.3
/**
 * @brief Lifts a binary function over two carriers through an Applicative's
 *        dictionary.
 *
 * @param[in]     _applicative  the carrier's dictionary.
 * @param[in]     _first        the first carrier.
 * @param[in]     _second       the second carrier.
 * @param[out]    _out          the output carrier.
 * @param[in]     _combine      the binary function.
 * @param[in,out] _context      context forwarded to `_combine`; may be NULL.
 * @return A boolean value corresponding to whether the output holds a value.
 */
bool
d_applicative_map2(
    const struct dj_applicative* _applicative,
    const void*                  _first,
    const void*                  _second,
    void*                        _out,
    fn_zipper                    _combine,
    void*                        _context
);

// 1.5.4
/**
 * @brief Embeds a value through a Monad's dictionary. The same operation as
 *        `d_applicative_pure`, reachable without the Applicative dictionary.
 *
 * @param[in]  _monad  the carrier's dictionary.
 * @param[out] _out    the output carrier.
 * @param[in]  _value  the value to embed.
 * @return A boolean value corresponding to whether the value was embedded.
 */
bool
d_monad_unit(
    const struct dj_monad* _monad,
    void*                  _out,
    const void*            _value
);

// 1.5.5
/**
 * @brief Sequences a Kleisli arrow through a Monad's dictionary.
 *
 * @param[in]     _monad    the carrier's dictionary.
 * @param[in]     _in       the input carrier.
 * @param[out]    _out      the output carrier.
 * @param[in]     _arrow    the Kleisli arrow.
 * @param[in,out] _context  context forwarded to `_arrow`; may be NULL.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
bool
d_monad_bind(
    const struct dj_monad* _monad,
    const void*            _in,
    void*                  _out,
    fn_kleisli             _arrow,
    void*                  _context
);

// 1.6    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(sizeof(struct dj_functor) == sizeof(fn_functor_map),
                "dj_functor layout drift");
D_STATIC_ASSERT(offsetof(struct dj_applicative,
                         map2) ==
                    sizeof(fn_applicative_pure),
                "dj_applicative layout drift");
D_STATIC_ASSERT(offsetof(struct dj_monad,
                         bind) == sizeof(fn_applicative_pure),
                "dj_monad layout drift");

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_FUNCTOR_H
