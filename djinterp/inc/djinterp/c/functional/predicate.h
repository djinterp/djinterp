/*******************************************************************************
* djinterp [functional]                                              predicate.h
*
* Predicate combinator types and operations for the functional module.
*   Provides structs and functions for combining predicates with logical AND,
* OR, XOR and NOT operations. Each combinator stores fn_predicate function
* pointers with nullable context fields.
*
* HOW TO USE
* ----------
*   Include predicate.h to combine predicates: d_predicate_and_new,
* d_predicate_or_new, d_predicate_xor_new and d_predicate_not_new make a
* combinator, and their _eval forms test a value with it; D_PREDICATE_AND and
* the other macros write the same inline.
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
* path:      /inc/djinterp/c/functional/predicate.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PREDICATE
    ---------
    1.  dj_predicate_and
    2.  dj_predicate_or
    3.  dj_predicate_xor
    4.  dj_predicate_not
    5.  D_PREDICATE_AND
    6.  D_PREDICATE_OR
    7.  D_PREDICATE_XOR
    8.  D_PREDICATE_NOT
    9.  D_PREDICATE_AND_SIMPLE
    10. D_PREDICATE_OR_SIMPLE
    11. D_PREDICATE_XOR_SIMPLE
    12. D_PREDICATE_NOT_SIMPLE
    13. d_predicate_and_new
    14. d_predicate_or_new
    15. d_predicate_xor_new
    16. d_predicate_not_new
    17. d_predicate_and_eval
    18. d_predicate_or_eval
    19. d_predicate_xor_eval
    20. d_predicate_not_eval
*/

#ifndef DJINTERP_C_FUNCTIONAL_PREDICATE_H
#define DJINTERP_C_FUNCTIONAL_PREDICATE_H 1

// std
#include <stdlib.h>  // NULL
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // fn_predicate, bool


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PREDICATE
//==============================================================================

// 1.1
// dj_predicate_and
//   struct: combines two predicates with logical AND.
// context1 and context2 may be NULL if the underlying predicates do not
// require context.
struct dj_predicate_and
{
    fn_predicate predicate1;
    fn_predicate predicate2;
    void*        context1;
    void*        context2;
};

// 1.2
// dj_predicate_or
//   struct: combines two predicates with logical OR.
struct dj_predicate_or
{
    fn_predicate predicate1;
    fn_predicate predicate2;
    void*        context1;
    void*        context2;
};

// 1.3
// dj_predicate_xor
//   struct: combines two predicates with logical XOR.
struct dj_predicate_xor
{
    fn_predicate predicate1;
    fn_predicate predicate2;
    void*        context1;
    void*        context2;
};

// 1.4
// dj_predicate_not
//   struct: negates a predicate.
struct dj_predicate_not
{
    fn_predicate predicate;
    void*        context;
};

// 1.5
// D_PREDICATE_AND
//   macro: creates an AND combinator from two `fn_predicate` with contexts.
#define D_PREDICATE_AND(predicate1,                                            \
                        context1,                                              \
                        predicate2,                                            \
                        context2)                                              \
    ( (struct dj_predicate_and){ (predicate1),                                 \
                                (predicate2),                                  \
                                (context1),                                    \
                                (context2) } )

// 1.6
// D_PREDICATE_OR
//   macro: creates an OR combinator from two `fn_predicate` with contexts.
#define D_PREDICATE_OR(predicate1,                                             \
                       context1,                                               \
                       predicate2,                                             \
                       context2)                                               \
    ( (struct dj_predicate_or){ (predicate1),                                  \
                               (predicate2),                                   \
                               (context1),                                     \
                               (context2) } )

// 1.7
// D_PREDICATE_XOR
//   macro: creates an XOR combinator from two `fn_predicate` with contexts.
#define D_PREDICATE_XOR(predicate1,                                            \
                        context1,                                              \
                        predicate2,                                            \
                        context2)                                              \
    ( (struct dj_predicate_xor){ (predicate1),                                 \
                                (predicate2),                                  \
                                (context1),                                    \
                                (context2) } )

// 1.8
// D_PREDICATE_NOT
//   macro: creates a NOT combinator from a `fn_predicate` with context.
#define D_PREDICATE_NOT(predicate,                                             \
                        context)                                               \
    ( (struct dj_predicate_not){ (predicate),                                  \
                                (context) } )

// 1.9
// D_PREDICATE_AND_SIMPLE
//   macro: creates an AND combinator from two plain `fn_predicate` (no
// context).
#define D_PREDICATE_AND_SIMPLE(predicate1,                                     \
                               predicate2)                                     \
    ( (struct dj_predicate_and){ (predicate1),                                 \
                                (predicate2),                                  \
                                NULL,                                          \
                                NULL } )

// 1.10
// D_PREDICATE_OR_SIMPLE
//   macro: creates an OR combinator from two plain `fn_predicate` (no context).
#define D_PREDICATE_OR_SIMPLE(predicate1,                                      \
                              predicate2)                                      \
    ( (struct dj_predicate_or){ (predicate1),                                  \
                               (predicate2),                                   \
                               NULL,                                           \
                               NULL } )

// 1.11
// D_PREDICATE_XOR_SIMPLE
//   macro: creates an XOR combinator from two plain `fn_predicate` (no
// context).
#define D_PREDICATE_XOR_SIMPLE(predicate1,                                     \
                               predicate2)                                     \
    ( (struct dj_predicate_xor){ (predicate1),                                 \
                                (predicate2),                                  \
                                NULL,                                          \
                                NULL } )

// 1.12
// D_PREDICATE_NOT_SIMPLE
//   macro: creates a NOT combinator from a plain `fn_predicate` (no context).
#define D_PREDICATE_NOT_SIMPLE(predicate)                                      \
    ( (struct dj_predicate_not){ (predicate),                                  \
                                NULL } )

// 1.13
/**
 * @brief Makes a combinator that accepts a value both predicates accept.
 *
 * @note The combinator is the caller's, to release with free(); the contexts
 *       stay the caller's.
 *
 * @param[in] _predicate1  the first predicate.
 * @param[in] _context1    passed to _predicate1; may be NULL.
 * @param[in] _predicate2  the second predicate.
 * @param[in] _context2    passed to _predicate2; may be NULL.
 * @return the combinator, or NULL if either predicate is NULL or allocation
 *         fails.
 */
struct dj_predicate_and*
d_predicate_and_new(
    fn_predicate _predicate1,
    void*        _context1,
    fn_predicate _predicate2,
    void*        _context2
);

// 1.14
/**
 * @brief Makes a combinator that accepts a value either predicate accepts.
 *
 * @note The combinator is the caller's, to release with free(); the contexts
 *       stay the caller's.
 *
 * @param[in] _predicate1  the first predicate.
 * @param[in] _context1    passed to _predicate1; may be NULL.
 * @param[in] _predicate2  the second predicate.
 * @param[in] _context2    passed to _predicate2; may be NULL.
 * @return the combinator, or NULL if either predicate is NULL or allocation
 *         fails.
 */
struct dj_predicate_or*
d_predicate_or_new(
    fn_predicate _predicate1,
    void*        _context1,
    fn_predicate _predicate2,
    void*        _context2
);

// 1.15
/**
 * @brief Makes a combinator that accepts a value exactly one predicate accepts.
 *
 * @note The combinator is the caller's, to release with free(); the contexts
 *       stay the caller's.
 *
 * @param[in] _predicate1  the first predicate.
 * @param[in] _context1    passed to _predicate1; may be NULL.
 * @param[in] _predicate2  the second predicate.
 * @param[in] _context2    passed to _predicate2; may be NULL.
 * @return the combinator, or NULL if either predicate is NULL or allocation
 *         fails.
 */
struct dj_predicate_xor*
d_predicate_xor_new(
    fn_predicate _predicate1,
    void*        _context1,
    fn_predicate _predicate2,
    void*        _context2
);

// 1.16
/**
 * @brief Makes a combinator that accepts a value the predicate rejects.
 *
 * @note The combinator is the caller's, to release with free(); the context
 *       stays the caller's.
 *
 * @param[in] _predicate  the predicate.
 * @param[in] _context    passed to _predicate; may be NULL.
 * @return the combinator, or NULL if _predicate is NULL or allocation fails.
 */
struct dj_predicate_not*
d_predicate_not_new(
    fn_predicate _predicate,
    void*        _context
);

// 1.17
/**
 * @brief Tests a value with an AND combinator.
 *
 * @note The second predicate runs only when the first accepts.
 *
 * @param[in] _combo    the combinator; NULL rejects every value.
 * @param[in] _element  the value, passed to both predicates.
 * @return `true` if both predicates accept the value.
 */
bool
d_predicate_and_eval(
    const struct dj_predicate_and* _combo,
    const void*                    _element
);

// 1.18
/**
 * @brief Tests a value with an OR combinator.
 *
 * @note The second predicate runs only when the first rejects.
 *
 * @param[in] _combo    the combinator; NULL rejects every value.
 * @param[in] _element  the value, passed to both predicates.
 * @return `true` if either predicate accepts the value.
 */
bool
d_predicate_or_eval(
    const struct dj_predicate_or* _combo,
    const void*                   _element
);

// 1.19
/**
 * @brief Tests a value with an XOR combinator.
 *
 * @note Exclusive or has nothing to short-circuit: both predicates always run.
 *
 * @param[in] _combo    the combinator; NULL rejects every value.
 * @param[in] _element  the value, passed to both predicates.
 * @return `true` if exactly one predicate accepts the value.
 */
bool
d_predicate_xor_eval(
    const struct dj_predicate_xor* _combo,
    const void*                    _element
);

// 1.20
/**
 * @brief Tests a value with a NOT combinator.
 *
 * @param[in] _combo    the combinator; NULL rejects every value.
 * @param[in] _element  the value, passed to the predicate.
 * @return `true` if the predicate rejects the value.
 */
bool
d_predicate_not_eval(
    const struct dj_predicate_not* _combo,
    const void*                    _element
);

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_PREDICATE_H
