/*******************************************************************************
* djinterp [c][functional]                                   functional_common.h
*
* Common types, macros, and utilities for the functional programming module.
*   Provides function pointer type definitions (predicates, transformers,
* consumers, producers, comparators, accumulators, reducers, generic
* callbacks), inline/composition macro helpers, type-generic utilities
* (C11+), user-defined typed function wrappers, and commonly used utility
* functions (identity, constant, comparison, null-checking).
*
*   Naming conventions:
*   fn_predicate         - function returning bool, taking one argument
*   fn_transformer       - function transforming input to output
*   fn_consumer          - function consuming value, returning void
*   fn_producer          - function producing value, taking no input
*   fn_comparator        - function comparing two values
*   fn_accumulator       - function combining accumulated value with element
*
* HOW TO USE
* ----------
*   Include functional_common.h for the function-pointer types every other
* header builds on (fn_predicate, fn_transformer, fn_accumulator, fn_consumer
* and the rest) and the plain operations over arrays: d_functional_map,
* d_functional_filter, d_functional_fold_left, d_functional_for_each,
* d_functional_all, d_functional_find_if, with the identity, constant and
* comparison helpers.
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
* path:      /inc/djinterp/c/functional/functional_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.09
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PREDICATES AND COMPARATORS
    --------------------------
    1.  fn_predicate
    2.  fn_binary_predicate
    3.  fn_function_comparator
2.  TRANSFORMERS AND MAPPERS
    ------------------------
    1.  fn_transformer
    2.  dj_mapper
3.  CONSUMERS AND PRODUCERS
    -----------------------
    1.  fn_consumer
    2.  fn_consumer_const
    3.  fn_producer
4.  ACCUMULATORS AND REDUCERS
    -------------------------
    1.  fn_accumulator
    2.  fn_reducer
5.  GENERIC CALLBACKS AND OPERATIONS
    --------------------------------
    1.  fn_unary_operation
    2.  fn_binary_operation
    3.  fn_hasher
    4.  fn_cloner
6.  INLINE AND COMPOSITION MACROS
    -----------------------------
    1.  D_FUNCTIONAL_LAMBDA
    2.  D_FUNCTIONAL_PREDICATE
    3.  D_FUNCTIONAL_TRANSFORMER
    4.  D_FUNCTIONAL_CONSUMER
    5.  D_FUNCTIONAL_COMPOSE
7.  TYPE-GENERIC HELPERS (C11+)
    ---------------------------
    1.  D_FUNCTIONAL_CALL
8.  USER-DEFINED FUNCTION WRAPPERS
    ------------------------------
    1.  D_FUNCTIONAL_DEFINE_PREDICATE
    2.  D_FUNCTIONAL_DEFINE_TRANSFORMER
    3.  D_FUNCTIONAL_DEFINE_CONSUMER
    4.  D_FUNCTIONAL_DEFINE_COMPARATOR
    5.  D_FUNCTIONAL_DEFINE_ACCUMULATOR
9.  UTILITY FUNCTIONS
    -----------------
    1.  Identity functions
         1.  d_functional_identity_transformer
         2.  d_functional_identity_predicate
    2.  Constant functions
         1.  d_functional_constant_true
         2.  d_functional_constant_false
    3.  Comparison utilities
         1.  d_functional_compare_int
         2.  d_functional_compare_size_t
         3.  d_functional_compare_double
         4.  d_functional_equal_int
         5.  d_functional_equal_size_t
    4.  Predicate utilities
         1.  d_functional_is_null
         2.  d_functional_is_not_null
10. HIGHER-ORDER FUNCTIONS
    ----------------------
    1.  Map and filter
         1.  d_functional_map
         2.  d_functional_filter
    2.  Fold
         1.  d_functional_fold_left
         2.  d_functional_fold_right
    3.  Iteration
         1.  d_functional_for_each
         2.  d_functional_for_each_const
    4.  Quantifiers
         1.  d_functional_any
         2.  d_functional_all
         3.  d_functional_none
         4.  d_functional_count_if
         5.  d_functional_find_if
*/

#ifndef DJINTERP_C_FUNCTIONAL_COMMON_H
#define DJINTERP_C_FUNCTIONAL_COMMON_H 1

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcpy, memmove (the source's)
// djinterp
#include "../djinterp.h"  // framework root


//==============================================================================
// 1.  PREDICATES AND COMPARATORS
//==============================================================================


// 1.1
// fn_predicate
//   function pointer: function returning bool for a given element.
// Used for filtering, testing, and boolean operations.
// Note: `_context` may be NULL.
typedef bool (*fn_predicate)(const void* _element,
                             void*       _context);

// 1.2
// fn_binary_predicate
//   function pointer: function returning bool for two elements.
// Used for comparisons, equality checks, and binary tests.
// Note: `_context` may be NULL.
typedef bool (*fn_binary_predicate)(const void* _element1,
                                    const void* _element2,
                                    void*       _context);

// 1.3
// fn_function_comparator
//   function pointer: three-way comparison returning negative/zero/positive.
// Returns <0 if _element1 < _element2, 0 if equal, >0 if greater.
// Note: `_context` may be NULL.
typedef int (*fn_function_comparator)(const void* _element1,
                                      const void* _element2,
                                      void*       _context);


//==============================================================================
// 2.  TRANSFORMERS AND MAPPERS
//==============================================================================


// 2.1
// fn_transformer
//   function pointer: function transforming input to output.
// Output is written to _output parameter. Returns success status.
// Note: `_context` may be NULL.
typedef bool (*fn_transformer)(const void* _input,
                               void*       _output,
                               void*       _context);

// 2.2
// dj_mapper
//   type alias: alias for fn_transformer (common terminology).
typedef fn_transformer dj_mapper;


//==============================================================================
// 3.  CONSUMERS AND PRODUCERS
//==============================================================================


// 3.1
// fn_consumer
//   function pointer: function consuming a value without producing output.
// Used for side-effects like printing, logging, or updating state.
// Note: `_context` may be NULL.
typedef void (*fn_consumer)(void* _element,
                            void* _context);

// 3.2
// fn_consumer_const
//   function pointer: consumer that doesn't modify the element.
// Note: `_context` may be NULL.
typedef void (*fn_consumer_const)(const void* _element,
                                  void*       _context);

// 3.3
// fn_producer
//   function pointer: function producing a value with no input.
// Output is written to _output parameter. Returns success status.
// Note: `_context` may be NULL.
typedef bool (*fn_producer)(void* _output,
                            void* _context);


//==============================================================================
// 4.  ACCUMULATORS AND REDUCERS
//==============================================================================


// 4.1
// fn_accumulator
//   function pointer: function combining accumulated value with new element.
// Used in fold/reduce operations. Output is written to _accumulated.
// Returns success status. _context may be NULL.
typedef bool (*fn_accumulator)(void*       _accumulated,
                               const void* _element,
                               void*       _context);

// 4.2
// fn_reducer
//   function pointer: function combining two elements into one.
// Used for reduction operations. Output is written to _result.
// _context may be NULL.
typedef bool (*fn_reducer)(const void* _element1,
                           const void* _element2,
                           void*       _result,
                           void*       _context);


//==============================================================================
// 5.  GENERIC CALLBACKS AND OPERATIONS
//==============================================================================


// 5.1
// fn_unary_operation
//   function pointer: operation taking one input and producing one output.
// _context may be NULL.
typedef bool (*fn_unary_operation)(const void* _input,
                                   void*       _output,
                                   void*       _context);

// 5.2
// fn_binary_operation
//   function pointer: operation taking two inputs and producing one output.
// _context may be NULL.
typedef bool (*fn_binary_operation)(const void* _input1,
                                    const void* _input2,
                                    void*       _output,
                                    void*       _context);

// 5.3
// fn_hasher
//   function pointer: function computing hash value for an element.
// _context may be NULL.
typedef size_t (*fn_hasher)(const void* _element,
                            void*       _context);

// 5.4
// fn_cloner
//   function pointer: function creating a deep copy of an element.
// Output is written to _destination. Returns success status.
// _context may be NULL.
typedef bool (*fn_cloner)(const void* _source,
                          void*       _destination,
                          void*       _context);


//==============================================================================
// 6.  INLINE AND COMPOSITION MACROS
//==============================================================================


// 6.1
// D_FUNCTIONAL_LAMBDA
//   macro: creates a simple inline function-like expression.
// Note: this is a limited "lambda" that works in C89+.
#define D_FUNCTIONAL_LAMBDA(return_type,                                       \
                            param_type,                                        \
                            param_name,                                        \
                            body)                                              \
    D_INLINE return_type                                                       \
    D_CONCAT(d_lambda_, __LINE__)(param_type param_name)                       \
    body

// 6.2
// D_FUNCTIONAL_PREDICATE
//   macro: creates a simple predicate function.
// The generated function accepts and ignores a void* _context parameter.
#define D_FUNCTIONAL_PREDICATE(name,                                           \
                               param,                                          \
                               condition)                                      \
    D_INLINE bool                                                              \
    name                                                                       \
    (                                                                          \
        const void* param,                                                     \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        (void)_context;                                                        \
                                                                               \
        return (condition);                                                    \
    }

// 6.3
// D_FUNCTIONAL_TRANSFORMER
//   macro: creates a simple transformer function.
// The generated function accepts and ignores a void* _context parameter.
#define D_FUNCTIONAL_TRANSFORMER(name,                                         \
                                 input,                                        \
                                 output,                                       \
                                 body)                                         \
    D_INLINE bool                                                              \
    name                                                                       \
    (                                                                          \
        const void* input,                                                     \
        void*       output,                                                    \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        (void)_context;                                                        \
        body                                                                   \
                                                                               \
        return true;                                                           \
    }

// 6.4
// D_FUNCTIONAL_CONSUMER
//   macro: creates a simple consumer function.
// The generated function accepts and ignores a void* _context parameter.
#define D_FUNCTIONAL_CONSUMER(name,                                            \
                              param,                                           \
                              body)                                            \
    D_INLINE void                                                              \
    name                                                                       \
    (   void* param,                                                           \
        void* _context                                                         \
    )                                                                          \
    {                                                                          \
        (void)_context;                                                        \
                                                                               \
        body                                                                   \
    }

// 6.5
// D_FUNCTIONAL_COMPOSE
//   macro: composes two function calls.
#define D_FUNCTIONAL_COMPOSE(F, G, X) F(G(X))


//==============================================================================
// 7.  TYPE-GENERIC HELPERS (C11+)
//==============================================================================


#if D_ENV_LANG_IS_C11_OR_HIGHER

// 7.1
// D_FUNCTIONAL_CALL
//   macro: type-generic function call wrapper.
// Automatically handles casting for common types. Passes NULL context.
#define D_FUNCTIONAL_CALL(FN, ARG)                                             \
    _Generic((ARG),                                                            \
        int*:          FN((const void*)(ARG), NULL),                           \
        double*:       FN((const void*)(ARG), NULL),                           \
        char*:         FN((const void*)(ARG), NULL),                           \
        void*:         FN((const void*)(ARG), NULL),                           \
        const int*:    FN((const void*)(ARG), NULL),                           \
        const double*: FN((const void*)(ARG), NULL),                           \
        const char*:   FN((const void*)(ARG), NULL),                           \
        const void*:   FN((ARG), NULL),                                        \
        default:       FN((const void*)(ARG), NULL))

#endif  // D_ENV_LANG_IS_C11_OR_HIGHER


//==============================================================================
// 8.  USER-DEFINED FUNCTION WRAPPERS
//==============================================================================


// 8.1
// D_FUNCTIONAL_DEFINE_PREDICATE
//   macro: defines a typed predicate wrapper for user types.
// Creates both a typed version and a void* wrapper for composition.
// The wrapper forwards _context to the typed version.
#define D_FUNCTIONAL_DEFINE_PREDICATE(name,                                    \
                                      type)                                    \
    bool name##_typed(const type* _element,                                    \
                      void*       _context);                                   \
                                                                               \
    D_INLINE bool                                                              \
    name                                                                       \
    (                                                                          \
        const void* _element,                                                  \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        return name##_typed((const type*)_element,                             \
                            _context);                                         \
    }                                                                          \
                                                                               \
    bool name##_typed(const type * _element,                                   \
                      void*       _context)

// 8.2
// D_FUNCTIONAL_DEFINE_TRANSFORMER
//   macro: defines a typed transformer wrapper for user types.
#define D_FUNCTIONAL_DEFINE_TRANSFORMER(name,                                  \
                                        input_type,                            \
                                        output_type)                           \
    bool name##_typed(const input_type* _input,                                \
                      output_type*      _output,                               \
                      void*             _context);                             \
                                                                               \
    D_INLINE bool                                                              \
    name                                                                       \
    (                                                                          \
        const void* _input,                                                    \
        void*       _output,                                                   \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        return name##_typed((const input_type*)_input,                         \
                            (output_type*)_output,                             \
                            _context);                                         \
    }                                                                          \
                                                                               \
    bool name##_typed(const input_type* _input,                                \
                      output_type*      _output,                               \
                      void*             _context)

// 8.3
// D_FUNCTIONAL_DEFINE_CONSUMER
//   macro: defines a typed consumer wrapper for user types.
#define D_FUNCTIONAL_DEFINE_CONSUMER(name,                                     \
                                     type)                                     \
    void name##_typed(type* _element,                                          \
                      void* _context);                                         \
                                                                               \
    D_INLINE void                                                              \
    name                                                                       \
    (                                                                          \
        void* _element,                                                        \
        void* _context                                                         \
    )                                                                          \
    {                                                                          \
        name##_typed((type*)_element, _context);                               \
    }                                                                          \
                                                                               \
    void name##_typed(type* _element,                                          \
                      void* _context)

// 8.4
// D_FUNCTIONAL_DEFINE_COMPARATOR
//   macro: defines a typed comparator wrapper for user types.
#define D_FUNCTIONAL_DEFINE_COMPARATOR(name,                                   \
                                       type)                                   \
    int name##_typed(const type* _a,                                           \
                     const type* _b,                                           \
                     void*       _context);                                    \
                                                                               \
    D_INLINE int                                                               \
    name                                                                       \
    (                                                                          \
        const void* _a,                                                        \
        const void* _b,                                                        \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        return name##_typed((const type*)_a,                                   \
                            (const type*)_b,                                   \
                            _context);                                         \
    }                                                                          \
                                                                               \
    int name##_typed(const type* _a,                                           \
                     const type* _b,                                           \
                     void*       _context)

// 8.5
// D_FUNCTIONAL_DEFINE_ACCUMULATOR
//   macro: defines a typed accumulator wrapper for user types.
#define D_FUNCTIONAL_DEFINE_ACCUMULATOR(name,                                  \
                                        accumulator_type,                      \
                                        element_type)                          \
    bool name##_typed(accumulator_type*   _accumulated,                        \
                      const element_type* _element,                            \
                      void*               _context);                           \
                                                                               \
    D_INLINE bool                                                              \
    name                                                                       \
    (                                                                          \
        void*       _accumulated,                                              \
        const void* _element,                                                  \
        void*       _context                                                   \
    )                                                                          \
    {                                                                          \
        return name##_typed((accumulator_type*)_accumulated,                   \
                            (const element_type*)_element,                     \
                            _context);                                         \
    }                                                                          \
                                                                               \
    bool name##_typed(accumulator_type*   _accumulated,                        \
                      const element_type* _element,                            \
                      void*               _context)


//==============================================================================
// 9.  UTILITY FUNCTIONS
//==============================================================================


// 9.1    Identity functions
//------------------------------------------------------------------------------
// 9.1.1
/**
 * @brief Copies an element unchanged, as a transformer.
 *
 * @note An element's size is not in a transformer's signature, so the size is
 *       read from the context.
 *
 * @param[in]  _input    the element to copy.
 * @param[out] _output   receives the copy.
 * @param[in]  _context  points to a size_t holding the element size.
 * @return `true` if the element was copied, `false` if _context, _input or
 *         _output is NULL.
 */
bool
d_functional_identity_transformer(
    const void* _input,
    void*       _output,
    void*       _context
);

// 9.1.2
/**
 * @brief Reads a bool element as its own truth value, as a predicate.
 *
 * @param[in] _element  the element; NULL counts as missing.
 * @param[in] _context  unused.
 * @return the element's value, or `false` for a missing element.
 */
bool
d_functional_identity_predicate(
    const void* _element,
    void*       _context
);

// 9.2    Constant functions
//------------------------------------------------------------------------------
// 9.2.1
/**
 * @brief Accepts every element, as a predicate.
 *
 * @param[in] _element  the element, which is not read.
 * @param[in] _context  unused.
 * @return `true`.
 */
bool
d_functional_constant_true(
    const void* _element,
    void*       _context
);

// 9.2.2
/**
 * @brief Rejects every element, as a predicate.
 *
 * @param[in] _element  the element, which is not read.
 * @param[in] _context  unused.
 * @return `false`.
 */
bool
d_functional_constant_false(
    const void* _element,
    void*       _context
);

// 9.3    Comparison utilities
//------------------------------------------------------------------------------
// 9.3.1
/**
 * @brief Orders two int elements, as a comparator.
 *
 * @param[in] _a        the first operand; NULL sorts first.
 * @param[in] _b        the second operand; NULL sorts first.
 * @param[in] _context  unused.
 * @return -1, 0 or 1 as _a sorts before, with or after _b; two NULL operands
 *         are equal.
 */
int
d_functional_compare_int(
    const void* _a,
    const void* _b,
    void*       _context
);

// 9.3.2
/**
 * @brief Orders two size_t elements, as a comparator.
 *
 * @param[in] _a        the first operand; NULL sorts first.
 * @param[in] _b        the second operand; NULL sorts first.
 * @param[in] _context  unused.
 * @return -1, 0 or 1 as _a sorts before, with or after _b; two NULL operands
 *         are equal.
 */
int
d_functional_compare_size_t(
    const void* _a,
    const void* _b,
    void*       _context
);

// 9.3.3
/**
 * @brief Orders two double elements in a total order, as a comparator.
 *
 * @note NaN sorts after every number and equals another NaN, so a sort over
 *       doubles that hold NaN still terminates and is deterministic.
 *
 * @param[in] _a        the first operand; NULL sorts first.
 * @param[in] _b        the second operand; NULL sorts first.
 * @param[in] _context  unused.
 * @return -1, 0 or 1 as _a sorts before, with or after _b; two NULL operands
 *         are equal.
 */
int
d_functional_compare_double(
    const void* _a,
    const void* _b,
    void*       _context
);

// 9.3.4
/**
 * @brief Tests two int elements for equality, as an equality test.
 *
 * @param[in] _a        the first operand.
 * @param[in] _b        the second operand.
 * @param[in] _context  unused.
 * @return `true` if d_functional_compare_int finds them equal, two NULL
 *         operands included.
 */
bool
d_functional_equal_int(
    const void* _a,
    const void* _b,
    void*       _context
);

// 9.3.5
/**
 * @brief Tests two size_t elements for equality, as an equality test.
 *
 * @param[in] _a        the first operand.
 * @param[in] _b        the second operand.
 * @param[in] _context  unused.
 * @return `true` if d_functional_compare_size_t finds them equal, two NULL
 *         operands included.
 */
bool
d_functional_equal_size_t(
    const void* _a,
    const void* _b,
    void*       _context
);

// 9.4    Predicate utilities
//------------------------------------------------------------------------------
// 9.4.1
/**
 * @brief Tests whether a pointer element holds NULL, as a predicate.
 *
 * @param[in] _element  the element, a pointer; a missing element counts as
 *                      null.
 * @param[in] _context  unused.
 * @return `true` if the element is missing or holds a NULL pointer.
 */
bool
d_functional_is_null(
    const void* _element,
    void*       _context
);

// 9.4.2
/**
 * @brief Tests whether a pointer element holds a pointer, as a predicate.
 *
 * @param[in] _element  the element, a pointer.
 * @param[in] _context  unused.
 * @return `true` if the element is present and holds a pointer that is not
 *         NULL.
 */
bool
d_functional_is_not_null(
    const void* _element,
    void*       _context
);


//==============================================================================
// 10.  HIGHER-ORDER FUNCTIONS
//==============================================================================


// 10.1   Map and filter
//------------------------------------------------------------------------------
// 10.1.1
/**
 * @brief Applies _transform to each element, in order, writing each result to
 *        the same slot of _output.
 *
 * @note Output elements have the input's size. A transformer that fails stops
 *       the map where it failed, and the elements already written stay written.
 *
 * @param[in]  _input         the array read; may be NULL only when _count is 0.
 * @param[out] _output        room for _count elements; may be NULL only when
 *                            _count is 0.
 * @param[in]  _count         the number of elements in _input.
 * @param[in]  _element_size  the size of each element, in bytes.
 * @param[in]  _transform     the transformer.
 * @param[in]  _context       passed to the callback with each element.
 * @return `true` if every element was mapped, `false` if _transform is NULL, or
 *         _input is NULL or _element_size is 0 while _count is not 0, or
 *         _output is NULL while _count is not 0, or _transform failed.
 */
bool
d_functional_map(
    const void*    _input,
    void*          _output,
    size_t         _count,
    size_t         _element_size,
    fn_transformer _transform,
    void*          _context
);

// 10.1.2
/**
 * @brief Copies the elements _test accepts, in order, packed into _output.
 *
 * @param[in]  _input         the array read; may be NULL only when _count
 *                            is 0.
 * @param[out] _output        room for _count elements; may be _input itself,
 *                            to filter in place.
 * @param[in]  _count         the number of elements in _input.
 * @param[in]  _element_size  the size of each element, in bytes.
 * @param[in]  _test          the predicate; an element it returns true for
 *                            is kept.
 * @param[in]  _context       passed to _test with each element.
 * @param[out] _out_count     the number of elements kept.
 * @return `true` if the filter ran, `false` if _test or _out_count is NULL,
 *         or _input or _output is NULL while _count is not 0, or
 *         _element_size is 0 while _count is not 0; *_out_count is then
 *         untouched.
 */
bool
d_functional_filter(
    const void*  _input,
    void*        _output,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context,
    size_t*      _out_count
);

// 10.2   Fold
//------------------------------------------------------------------------------
// 10.2.1
/**
 * @brief Folds the elements into _accumulator from the first to the last.
 *
 * @param[in]     _input         the array read; may be NULL only when _count is
 *                               0.
 * @param[in]     _count         the number of elements in _input.
 * @param[in]     _element_size  the size of each element, in bytes.
 * @param[in,out] _accumulator   the running result, which holds the starting
 *                               value.
 * @param[in]     _combine       the accumulator function, which folds one
 *                               element in.
 * @param[in]     _context       passed to the callback with each element.
 * @return `true` if every element was folded, `false` if _combine or
 *         _accumulator is NULL, or _input is NULL or _element_size is 0 while
 *         _count is not 0, or _combine failed.
 */
bool
d_functional_fold_left(
    const void*    _input,
    size_t         _count,
    size_t         _element_size,
    void*          _accumulator,
    fn_accumulator _combine,
    void*          _context
);

// 10.2.2
/**
 * @brief Folds the elements into _accumulator from the last to the first.
 *
 * @param[in]     _input         the array read; may be NULL only when _count is
 *                               0.
 * @param[in]     _count         the number of elements in _input.
 * @param[in]     _element_size  the size of each element, in bytes.
 * @param[in,out] _accumulator   the running result, which holds the starting
 *                               value.
 * @param[in]     _combine       the accumulator function, which folds one
 *                               element in.
 * @param[in]     _context       passed to the callback with each element.
 * @return `true` if every element was folded, `false` if _combine or
 *         _accumulator is NULL, or _input is NULL or _element_size is 0 while
 *         _count is not 0, or _combine failed.
 */
bool
d_functional_fold_right(
    const void*    _input,
    size_t         _count,
    size_t         _element_size,
    void*          _accumulator,
    fn_accumulator _combine,
    void*          _context
);

// 10.3   Iteration
//------------------------------------------------------------------------------
// 10.3.1
/**
 * @brief Calls _apply on each element, in order; it may change them.
 *
 * @note Does nothing if _apply is NULL, or _input is NULL or _element_size is 0
 *       while _count is not 0.
 *
 * @param[in,out] _input         the array; may be NULL only when _count is 0.
 * @param[in]     _count         the number of elements in _input.
 * @param[in]     _element_size  the size of each element, in bytes.
 * @param[in]     _apply         the consumer.
 * @param[in]     _context       passed to the callback with each element.
 */
void
d_functional_for_each(
    void*       _input,
    size_t      _count,
    size_t      _element_size,
    fn_consumer _apply,
    void*       _context
);

// 10.3.2
/**
 * @brief Calls _apply on each element, in order, without changing them.
 *
 * @note Does nothing if _apply is NULL, or _input is NULL or _element_size is 0
 *       while _count is not 0.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _apply         the consumer.
 * @param[in] _context       passed to the callback with each element.
 */
void
d_functional_for_each_const(
    const void*       _input,
    size_t            _count,
    size_t            _element_size,
    fn_consumer_const _apply,
    void*             _context
);

// 10.4   Quantifiers
//------------------------------------------------------------------------------
// 10.4.1
/**
 * @brief Tests whether _test accepts any element.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _test          the predicate.
 * @param[in] _context       passed to the callback with each element.
 * @return `true` if some element is accepted; `false` for no elements, or if
 *         _test is NULL, or _input is NULL or _element_size is 0 while _count
 *         is not 0.
 */
bool
d_functional_any(
    const void*  _input,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 10.4.2
/**
 * @brief Tests whether _test accepts every element.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _test          the predicate.
 * @param[in] _context       passed to the callback with each element.
 * @return `true` if every element is accepted, vacuously so for no elements;
 *         `false` if _test is NULL, or _input is NULL or _element_size is 0
 *         while _count is not 0, since nothing was shown to hold.
 */
bool
d_functional_all(
    const void*  _input,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 10.4.3
/**
 * @brief Tests whether _test accepts no element.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _test          the predicate.
 * @param[in] _context       passed to the callback with each element.
 * @return `true` if no element is accepted, vacuously so for no elements;
 *         `false` if _test is NULL, or _input is NULL or _element_size is 0
 *         while _count is not 0.
 */
bool
d_functional_none(
    const void*  _input,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 10.4.4
/**
 * @brief Counts the elements _test accepts.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _test          the predicate.
 * @param[in] _context       passed to the callback with each element.
 * @return the count; 0 if _test is NULL, or _input is NULL or _element_size is
 *         0 while _count is not 0.
 */
size_t
d_functional_count_if(
    const void*  _input,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 10.4.5
/**
 * @brief Finds the first element _test accepts.
 *
 * @param[in] _input         the array read; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements in _input.
 * @param[in] _element_size  the size of each element, in bytes.
 * @param[in] _test          the predicate.
 * @param[in] _context       passed to the callback with each element.
 * @return the element's address, or NULL if none is accepted, or _test is NULL,
 *         or _input is NULL or _element_size is 0 while _count is not 0.
 */
void*
d_functional_find_if(
    const void*  _input,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

#endif  // DJINTERP_C_FUNCTIONAL_COMMON_H
