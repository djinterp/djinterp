/*******************************************************************************
* djinterp [functional]                                predicate_tests_helpers.h
*
*   Shared helper predicate functions used across predicate test files.
*   Extracted to avoid duplication between constructor and evaluation tests.
*   All helpers are declared D_STATIC inline so each translation unit gets its
* own copy without linker conflicts.
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/predicate_tests_helpers.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_PREDICATE_STANDALONE_HELPERS_
#define DJINTERP_TESTS_PREDICATE_STANDALONE_HELPERS_ 1

// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root


/**
 * @brief A predicate that holds for every element.
 *
 * @param[in] _element  unused.
 * @param[in] _context  unused.
 * @return true.
 */
D_STATIC
bool
pred_always_true(
    const void* _element,
    void*       _context
)
{
    (void)_element;
    (void)_context;

    return true;
}

/**
 * @brief A predicate that holds for no element.
 *
 * @param[in] _element  unused.
 * @param[in] _context  unused.
 * @return false.
 */
D_STATIC
bool
pred_always_false(
    const void* _element,
    void*       _context
)
{
    (void)_element;
    (void)_context;

    return false;
}

/**
 * @brief Whether an int element is even.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is even; false if it is odd or _element is NULL.
 */
D_STATIC
bool
pred_is_even(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    if (!_element)
    {
        return false;
    }

    const int* value = (const int*)_element;

    return (*value % 2 == 0);
}

/**
 * @brief Whether an int element is odd.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is odd; false if it is even or _element is NULL.
 */
D_STATIC
bool
pred_is_odd(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    if (!_element)
    {
        return false;
    }

    const int* value = (const int*)_element;

    return (*value % 2 != 0);
}

/**
 * @brief Whether an int element is greater than 0.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is positive; false otherwise or if _element is NULL.
 */
D_STATIC
bool
pred_is_positive(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    if (!_element)
    {
        return false;
    }

    const int* value = (const int*)_element;

    return (*value > 0);
}

/**
 * @brief Whether an int element is less than 0.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is negative; false otherwise or if _element is NULL.
 */
D_STATIC
bool
pred_is_negative(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    if (!_element)
    {
        return false;
    }

    const int* value = (const int*)_element;

    return (*value < 0);
}

/**
 * @brief Whether an int element is greater than the int _context points to.
 *
 * @param[in] _element  the int.
 * @param[in] _context  the threshold, an int.
 * @return true if it is greater; false otherwise or if either pointer is NULL.
 */
D_STATIC
bool
pred_greater_than_threshold(
    const void* _element,
    void*       _context
)
{
    if ( (!_element) ||
         (!_context) )
    {
        return false;
    }

    const int* value     = (const int*)_element;
    const int* threshold = (const int*)_context;

    return (*value > *threshold);
}


#endif  // DJINTERP_TESTS_PREDICATE_STANDALONE_HELPERS_
