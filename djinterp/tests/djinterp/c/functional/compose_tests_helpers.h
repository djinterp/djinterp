/*******************************************************************************
* djinterp [functional]                                  compose_tests_helpers.h
*
*   Shared helper transformer and consumer functions used across compose test
* files. Extracted to avoid duplication between transformer and partial
* application tests. All helpers are declared static inline so each
* translation unit gets its own copy without linker conflicts.
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/compose_tests_helpers.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.10
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMER HELPERS
    -------------------
2.  CONSUMER HELPERS
    ----------------
*/

#ifndef DJINTERP_TESTS_COMPOSE_HELPERS_
#define DJINTERP_TESTS_COMPOSE_HELPERS_ 1


//==============================================================================
// 1.  TRANSFORMER HELPERS
//==============================================================================

/**
 * @brief A transformer that doubles an int.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  unused.
 * @return true, or false if _input or _output is NULL.
 */
static inline
bool
transform_double(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_context;

    if ( (!_input) ||
         (!_output) )
    {
        return false;
    }

    const int* in  = (const int*)_input;
    int*       out = (int*)_output;

    *out = (*in) * 2;

    return true;
}

/**
 * @brief A transformer that adds 10 to an int.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  unused.
 * @return true, or false if _input or _output is NULL.
 */
static inline
bool
transform_add_10(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_context;

    if ( (!_input) ||
         (!_output) )
    {
        return false;
    }

    const int* in  = (const int*)_input;
    int*       out = (int*)_output;

    *out = (*in) + 10;

    return true;
}

/**
 * @brief A transformer that negates an int.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  unused.
 * @return true, or false if _input or _output is NULL.
 */
static inline
bool
transform_negate(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_context;

    if ( (!_input) ||
         (!_output) )
    {
        return false;
    }

    const int* in  = (const int*)_input;
    int*       out = (int*)_output;

    *out = -(*in);

    return true;
}

/**
 * @brief A transformer that multiplies an int by the int _context points to.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  the factor, an int.
 * @return true, or false if any pointer is NULL.
 */
static inline
bool
transform_multiply_by_context(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    if ( (!_input)   ||
         (!_output)  ||
         (!_context) )
    {
        return false;
    }

    const int* in         = (const int*)_input;
    int*       out        = (int*)_output;
    const int* multiplier = (const int*)_context;

    *out = (*in) * (*multiplier);

    return true;
}

/**
 * @brief A transformer that adds the int _context points to to an int.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  the addend, an int.
 * @return true, or false if any pointer is NULL.
 */
static inline
bool
transform_add_context(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    if ( (!_input)   ||
         (!_output)  ||
         (!_context) )
    {
        return false;
    }

    const int* in     = (const int*)_input;
    int*       out    = (int*)_output;
    const int* addend = (const int*)_context;

    *out = (*in) + (*addend);

    return true;
}

/**
 * @brief A transformer that always fails.
 *
 * @param[in]  _input    unused.
 * @param[out] _output   unused.
 * @param[in]  _context  unused.
 * @return false.
 */
static inline
bool
transform_always_fails(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_input;
    (void)_output;
    (void)_context;

    return false;
}

/**
 * @brief A transformer that copies an int unchanged.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the int.
 * @param[in]  _context  unused.
 * @return true, or false if _input or _output is NULL.
 */
static inline
bool
transform_identity(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_context;

    if ( (!_input) ||
         (!_output) )
    {
        return false;
    }

    const int* in  = (const int*)_input;
    int*       out = (int*)_output;

    *out = *in;

    return true;
}

/**
 * @brief A transformer that squares an int.
 *
 * @param[in]  _input    the int.
 * @param[out] _output   receives the result, an int.
 * @param[in]  _context  unused.
 * @return true, or false if _input or _output is NULL.
 */
static inline
bool
transform_square(
    const void* _input,
    void*       _output,
    void*       _context
)
{
    (void)_context;

    if ( (!_input) ||
         (!_output) )
    {
        return false;
    }

    const int* in  = (const int*)_input;
    int*       out = (int*)_output;

    *out = (*in) * (*in);

    return true;
}


//==============================================================================
// 2.  CONSUMER HELPERS
//==============================================================================

// dj_test_consumer_context
//   struct: accumulator context for consumer testing.
struct dj_test_consumer_context
{
    int sum;
    int count;
};

/**
 * @brief A consumer that adds an int to the context's sum and counts it; it
 *        does nothing if either pointer is NULL.
 *
 * @param[in]     _element  the int.
 * @param[in,out] _context  the running sum and count, a
 *                          dj_test_consumer_context.
 */
static inline
void
consumer_accumulate(
    void* _element,
    void* _context
)
{
    if ( (!_element) ||
         (!_context) )
    {
        return;
    }

    int*                             value = (int*)_element;
    struct dj_test_consumer_context* ctx   =
        (struct dj_test_consumer_context*)_context;

    ctx->sum += *value;
    ctx->count++;

    return;
}

/**
 * @brief A consumer that doubles an int in place; it does nothing if _element
 *        is NULL.
 *
 * @param[in,out] _element  the int.
 * @param[in]     _context  unused.
 */
static inline
void
consumer_double_in_place(
    void* _element,
    void* _context
)
{
    (void)_context;

    if (!_element)
    {
        return;
    }

    int* value = (int*)_element;
    *value = (*value) * 2;

    return;
}

/**
 * @brief A consumer that adds the int _context points to to an int in place; it
 *        does nothing if either pointer is NULL.
 *
 * @param[in,out] _element  the int.
 * @param[in]     _context  the addend, an int.
 */
static inline
void
consumer_add_context(
    void* _element,
    void* _context
)
{
    if ( (!_element) ||
         (!_context) )
    {
        return;
    }

    int* value  = (int*)_element;
    int* addend = (int*)_context;

    *value += *addend;

    return;
}

/**
 * @brief A consumer that does nothing.
 *
 * @param[in] _element  unused.
 * @param[in] _context  unused.
 */
static inline
void
consumer_noop(
    void* _element,
    void* _context
)
{
    (void)_element;
    (void)_context;

    return;
}


#endif  // DJINTERP_TESTS_COMPOSE_HELPERS_
