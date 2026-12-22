/*******************************************************************************
* djinterp [functional]                                                compose.h
*
* Function composition and partial application for the functional module.
*   Provides transformer composition, partial application helpers, convenience
* composition macros, and composable function template utilities.
*
* HOW TO USE
* ----------
*   Include compose.h to join two transformers into one, with
* d_functional_compose_new, d_functional_compose_apply and
* d_functional_compose_free, or to fix a consumer's leading argument, with
* d_functional_partial_consumer_new and its apply; D_FUNCTIONAL_THEN and
* D_FUNCTIONAL_AND_THEN write the same inline.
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
* path:      /inc/djinterp/c/functional/compose.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPOSE
    -------
    1.  Macros
         1.  D_FUNCTIONAL_THEN
         2.  D_FUNCTIONAL_AND_THEN
         3.  D_FUNCTIONAL_COMPOSE_FN
         4.  D_FUNCTIONAL_MAP_THEN_FILTER
    2.  Composable function templates
         1.  D_FUNCTIONAL_MAKE_COMPOSABLE
         2.  D_FUNCTIONAL_MAKE_PREDICATE_FROM
         3.  D_FUNCTIONAL_LIFT
         4.  dj_composed_transformer
    3.  Transformer composition
         1.  d_functional_compose_new
         2.  d_functional_compose_apply
         3.  d_functional_compose_free
         4.  dj_partial_consumer
    4.  Partial application operations
         1.  d_functional_partial_consumer_new
         2.  d_functional_partial_consumer_apply
         3.  d_functional_partial_consumer_free
*/

#ifndef DJINTERP_C_FUNCTIONAL_COMPOSE_H
#define DJINTERP_C_FUNCTIONAL_COMPOSE_H 1

// std
#include <stdlib.h>  // NULL, size_t
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, d_functional_map, d_functional_filter


D_EXTERN_C_BEGIN

// convenience composition marcos


//==============================================================================
// 1.  COMPOSE
//==============================================================================

// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_FUNCTIONAL_THEN
//   macro: chains two operations sequentially (left-to-right composition).
// Usage:
//   result = D_FUNCTIONAL_THEN(D_FUNCTIONAL_THEN(func1, func2), f3)(input);
#define D_FUNCTIONAL_THEN(func1, func2)                                        \
    d_functional_compose_##func1##_##func2

// 1.1.2
// D_FUNCTIONAL_AND_THEN
//   macro: alias for D_FUNCTIONAL_THEN for readability.
#define D_FUNCTIONAL_AND_THEN(func1, func2)                                    \
    D_FUNCTIONAL_THEN(func1, func2)

// 1.1.3
// D_FUNCTIONAL_COMPOSE_FN
//   macro: creates a composition function from two transformer functions.
// This is a helper for creating named composition functions.
#define D_FUNCTIONAL_COMPOSE_FN(func_name,                                     \
                                func1,                                         \
                                func2,                                         \
                                type)                                          \
    D_INLINE bool                                                              \
    func_name                                                                  \
    (                                                                          \
        const void* _input,                                                    \
        void*       _output,                                                   \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        type temp;                                                             \
        (void)_context;                                                        \
                                                                               \
        if (!(func1)(_input, &temp, NULL))                                     \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
                                                                               \
        return (func2)(&temp, _output, NULL);                                  \
    }

// 1.1.4
// D_FUNCTIONAL_MAP_THEN_FILTER
//   macro: maps (data) into (output), then filters (output) in place with
// (test), leaving the number kept in *(out_count). An expression: true when
// both succeed.
#define D_FUNCTIONAL_MAP_THEN_FILTER(data,                                     \
                                     count,                                    \
                                     size,                                     \
                                     transform,                                \
                                     test,                                     \
                                     output,                                   \
                                     out_count)                                \
    ( (d_functional_map((data),                                                \
                        (output),                                              \
                        (count),                                               \
                        (size),                                                \
                        (transform),                                           \
                        NULL)) &&                                              \
      (d_functional_filter((output),                                           \
                           (output),                                           \
                           (count),                                            \
                           (size),                                             \
                           (test),                                             \
                           NULL,                                               \
                           (out_count))) )

// 1.2    Composable function templates
//------------------------------------------------------------------------------
// 1.2.1
// D_FUNCTIONAL_MAKE_COMPOSABLE
//   macro: wraps a user function to make it composable.
// Usage: D_FUNCTIONAL_MAKE_COMPOSABLE(my_func, int) creates d_my_func_wrapper.
#define D_FUNCTIONAL_MAKE_COMPOSABLE(func_name,                                \
                                     type)                                     \
    D_INLINE bool                                                              \
    d_##func_name##_wrapper(const void* _input,                                \
                            void*       _output,                               \
                            void*       _context)                              \
    {                                                                          \
        (void)_context;                                                        \
        *(type*)_output = func_name(*(const type*)_input);                     \
                                                                               \
        return true;                                                           \
    }

// 1.2.2
// D_FUNCTIONAL_MAKE_PREDICATE_FROM
//   macro: converts a boolean function to fn_predicate.
#define D_FUNCTIONAL_MAKE_PREDICATE_FROM(func_name,                            \
                                         type)                                 \
    D_INLINE bool                                                              \
    d_##func_name##_predicate                                                  \
    (                                                                          \
        const void* _element,                                                  \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        (void)_context;                                                        \
                                                                               \
        return func_name(*(const type*)_element);                              \
    }

// 1.2.3
// D_FUNCTIONAL_LIFT
//   macro: lifts a typed function into void* space for composition.
// This is the generic version that works with any signature.
#define D_FUNCTIONAL_LIFT(func_name,                                           \
                          wrapper_name)                                        \
    const void* wrapper_name = (const void*)func_name

// 1.2.4
// dj_composed_transformer
//   struct: composition of two transformers (f . g).
// context1 and context2 are forwarded to first and second respectively,
// and may be NULL.
struct dj_composed_transformer
{
    fn_transformer first;      // applied first (g)
    fn_transformer second;     // applied second (f)
    void*          context1;   // context for first transformer
    void*          context2;   // context for second transformer
    size_t         temp_size;  // size of intermediate result
    void*          temp_buf;   // temporary buffer for intermediate result
};

// 1.3    Transformer composition
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Composes _second after _first: applying the composition to x gives
 *        second(first(x)).
 *
 * @note The intermediate value lives in a block of _temp_size bytes the
 *       composition owns, which must hold whatever _first writes.
 *
 * @param[in] _first      the transformer applied first.
 * @param[in] _context1   passed to _first; may be NULL.
 * @param[in] _second     the transformer applied to _first's result.
 * @param[in] _context2   passed to _second; may be NULL.
 * @param[in] _temp_size  the size of the intermediate value, in bytes.
 * @return the composition, to release with d_functional_compose_free, or NULL
 *         if either transformer is NULL, _temp_size is 0 or allocation fails.
 */
struct dj_composed_transformer*
d_functional_compose_new(
    fn_transformer _first,
    void*          _context1,
    fn_transformer _second,
    void*          _context2,
    size_t         _temp_size
);

// 1.3.2
/**
 * @brief Applies a composition to one value.
 *
 * @note _second runs only when _first succeeds.
 *
 * @param[in]  _composed  the composition.
 * @param[in]  _input     the value passed to _first.
 * @param[out] _output    receives _second's result.
 * @return `true` if both transformers succeeded; `false` if they did not, or
 *         any argument is NULL.
 */
bool
d_functional_compose_apply(
    const struct dj_composed_transformer* _composed,
    const void*                           _input,
    void*                                 _output
);

// 1.3.3
/**
 * @brief Releases a composition and its intermediate block.
 *
 * @param[in,out] _composed  the composition; NULL does nothing.
 */
void
d_functional_compose_free(
    struct dj_composed_transformer* _composed
);

// 1.3.4
// dj_partial_consumer
//   struct: partially applied consumer with bound context.
struct dj_partial_consumer
{
    fn_consumer consumer;
    void*       context;
};

// 1.4    Partial application operations
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Binds a context to a consumer, so the pair can be passed as one value.
 *
 * @note The context stays the caller's.
 *
 * @param[in] _consumer  the consumer.
 * @param[in] _context   passed to _consumer on each call; may be NULL.
 * @return the bound consumer, to release with
 *         d_functional_partial_consumer_free, or NULL if _consumer is NULL or
 *         allocation fails.
 */
struct dj_partial_consumer*
d_functional_partial_consumer_new(
    fn_consumer _consumer,
    void*       _context
);

// 1.4.2
/**
 * @brief Calls a bound consumer on one element, with its bound context.
 *
 * @note Does nothing if _partial is NULL.
 *
 * @param[in]     _partial  the bound consumer.
 * @param[in,out] _element  the element, passed to the consumer.
 */
void
d_functional_partial_consumer_apply(
    const struct dj_partial_consumer* _partial,
    void*                             _element
);

// 1.4.3
/**
 * @brief Releases a bound consumer; its context stays the caller's.
 *
 * @param[in,out] _partial  the bound consumer; NULL does nothing.
 */
void
d_functional_partial_consumer_free(
    struct dj_partial_consumer* _partial
);

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_COMPOSE_H
