/*******************************************************************************
* djinterp [text]                                                   str_interp.h
*
* Named-specifier interpolation: a table of names and values, and a
* find-and-replace of every name in a string by its value.
*   A name is matched as it is written, with no delimiters: at each position the
* longest name that matches there is replaced, so of two names one of which
* begins the other, the longer wins. Marker-aware parsing - a prefix and a
* suffix around each name, and nesting - is text_template.h's, built on this.
*
*   A context's names are in a table it allocates, which starts with
* D_STR_INTERP_DEFAULT_CAPACITY slots and doubles as it fills, so a context
* holds as many names as memory allows; each name and value is copied into an
* allocation of its own when it is added.
*
* HOW TO USE
* ----------
*   Make a context with d_str_interp_context_new, add names and values with
* d_str_interp_add_specifier, then interpolate into a buffer with d_str_interp,
* sized first with d_str_interp_length, or into an allocation with
* d_str_interp_alloc; free the context with d_str_interp_context_free.
* d_str_interp_quick does all of it for one call, from two NULL-terminated
* arrays of names and values.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Each call's arguments
* are its only choices.
*
* CONFIGURATION
* -------------
*   D_CFG_STR_INTERP_CAPACITY (8), in config/c/text/cfg_text_template.h: the
* table's first size.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/str_interp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.01.02
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
2.  ENUMERATIONS
    ------------
3.  STRUCTURES
    ----------
4.  CONTEXT MANAGEMENT
    ------------------
5.  SPECIFIER MANAGEMENT
    --------------------
6.  INTERPOLATION FUNCTIONS
    -----------------------
7.  SINGLE-CALL INTERPOLATION
    -------------------------
8.  UTILITY FUNCTIONS
    -----------------
*/

#ifndef DJINTERP_C_TEXT_STR_INTERP_H
#define DJINTERP_C_TEXT_STR_INTERP_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"                            // framework root
#include "../../config/c/text/cfg_text_template.h"  // D_CFG_STR_INTERP_CAPACITY


//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// D_STR_INTERP_DEFAULT_CAPACITY
//   constant: the slots a new context's table starts with, the knob
// D_CFG_STR_INTERP_CAPACITY, 8 unless set. The table doubles as it fills, so
// it is a hint, not a limit.
#define D_STR_INTERP_DEFAULT_CAPACITY                                         \
    D_CFG_NORM(D_CFG_STR_INTERP_CAPACITY)


//==============================================================================
// 2.  ENUMERATIONS
//==============================================================================

// dj_str_interp_error
//   enum: error codes returned by string interpolation functions.
enum dj_str_interp_error
{
    D_STR_INTERP_SUCCESS = 0,
    D_STR_INTERP_ERROR_NULL_PARAM,
    D_STR_INTERP_ERROR_BUFFER_TOO_SMALL,
    D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND,
    D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS,
    D_STR_INTERP_ERROR_ALLOCATION_FAILED
};


//==============================================================================
// 3.  STRUCTURES
//==============================================================================

// dj_str_interp_specifier
//   struct: represents a single named specifier and its replacement value.
// Both the name and value are heap-allocated and owned by the specifier.
struct dj_str_interp_specifier
{
    // the name of the specifier (e.g., "name", "description")
    char*  name;

    // length of the name string (cached for performance)
    size_t name_length;

    // the value to substitute for this specifier
    char*  value;

    // length of the value string (cached for performance)
    size_t value_length;
};

// dj_str_interp_context
//   struct: holds the state for an interpolation operation including
// specifiers. Performs direct name-to-value substitution with no
// marker or delimiter awareness.
struct dj_str_interp_context
{
    // the table of registered specifiers, allocated with the context; its
    // first specifier_count slots are in use
    struct dj_str_interp_specifier* specifiers;

    // number of currently registered specifiers
    size_t                          specifier_count;

    // the slots the table has; doubled when a name is added to a full table
    size_t                          specifier_capacity;
};


//==============================================================================
// 4.  CONTEXT MANAGEMENT
//==============================================================================

/**
 * @brief Creates a new interpolation context with default settings.
 *
 * @return a pointer to a newly allocated dj_str_interp_context, or NULL if
 *         allocation failed.
 */
struct dj_str_interp_context*
d_str_interp_context_new(void);

/**
 * @brief Frees an interpolation context and all associated memory including
 *        specifier names and values.
 *
 * @param[in,out] _context  the context to free; may be NULL.
 */
void
d_str_interp_context_free(
    struct dj_str_interp_context* _context
);

/**
 * @brief Clears all specifiers from a context without freeing the context
 *        itself.
 *
 * @param[in,out] _context  the context to clear; may be NULL.
 */
void
d_str_interp_context_clear(
    struct dj_str_interp_context* _context
);


//==============================================================================
// 5.  SPECIFIER MANAGEMENT
//==============================================================================

/**
 * @brief Adds a new specifier to the context. If a specifier with the same name
 *        already exists, its value is updated instead.
 *
 * @param[in,out] _context  the context to add the specifier to.
 * @param[in]     _name     the name of the specifier (null-terminated).
 * @param[in]     _value    the value to substitute for this specifier
 *                          (null-terminated).
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code: -
 *         D_STR_INTERP_ERROR_NULL_PARAM if any parameter is NULL, -
 *         D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS if the table is full and
 *         its size cannot double in a size_t, -
 *         D_STR_INTERP_ERROR_ALLOCATION_FAILED if memory allocation fails.
 */
enum dj_str_interp_error
d_str_interp_add_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    const char*                   _value
);

/**
 * @brief Adds a new specifier to the context with explicit name and value
 *        lengths. If a specifier with the same name already exists, its value
 *        is updated instead.
 *
 * @param[in,out] _context       the context to add the specifier to.
 * @param[in]     _name          the name of the specifier.
 * @param[in]     _name_length   the length of the name string.
 * @param[in]     _value         the value to substitute for this specifier.
 * @param[in]     _value_length  the length of the value string.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code: -
 *         D_STR_INTERP_ERROR_NULL_PARAM if any parameter is NULL, -
 *         D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS if the table is full and
 *         its size cannot double in a size_t, -
 *         D_STR_INTERP_ERROR_ALLOCATION_FAILED if memory allocation fails.
 */
enum dj_str_interp_error
d_str_interp_add_specifier_n(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    size_t                        _name_length,
    const char*                   _value,
    size_t                        _value_length
);

/**
 * @brief Removes a specifier from the context by name.
 *
 * @param[in,out] _context  the context to remove the specifier from.
 * @param[in]     _name     the name of the specifier to remove.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code: -
 *         D_STR_INTERP_ERROR_NULL_PARAM if any parameter is NULL, -
 *         D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND if specifier doesn't exist.
 */
enum dj_str_interp_error
d_str_interp_remove_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name
);

/**
 * @brief Updates the value of an existing specifier.
 *
 * @param[in,out] _context  the context containing the specifier.
 * @param[in]     _name     the name of the specifier to update.
 * @param[in]     _value    the new value for the specifier.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code: -
 *         D_STR_INTERP_ERROR_NULL_PARAM if any parameter is NULL, -
 *         D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND if specifier doesn't exist, -
 *         D_STR_INTERP_ERROR_ALLOCATION_FAILED if memory allocation fails.
 */
enum dj_str_interp_error
d_str_interp_update_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    const char*                   _value
);

/**
 * @brief Retrieves the value of a specifier by name.
 *
 * @param[in] _context  the context to search.
 * @param[in] _name     the name of the specifier to find.
 * @return the value string if found, or NULL if not found or parameters are
 *         invalid.
 */
const char*
d_str_interp_get_specifier(
    const struct dj_str_interp_context* _context,
    const char*                         _name
);

/**
 * @brief Checks if a specifier exists in the context.
 *
 * @param[in] _context  the context to search.
 * @param[in] _name     the name of the specifier to find.
 * @return true if the specifier exists, false otherwise.
 */
bool
d_str_interp_has_specifier(
    const struct dj_str_interp_context* _context,
    const char*                         _name
);


//==============================================================================
// 6.  INTERPOLATION FUNCTIONS
//==============================================================================

/**
 * @brief Performs string interpolation by replacing all occurrences of
 *        registered specifier names with their corresponding values.
 *
 * @param[in]  _context      the interpolation context containing specifiers.
 * @param[out] _buffer       destination buffer for the interpolated string.
 * @param[in]  _buffer_size  size of the destination buffer in bytes.
 * @param[in]  _input        the input string containing specifier names to
 *                           replace.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code.
 */
enum dj_str_interp_error
d_str_interp(
    const struct dj_str_interp_context* _context,
    char*                               _buffer,
    size_t                              _buffer_size,
    const char*                         _input
);

/**
 * @brief Performs string interpolation and allocates memory for the result.
 *
 * @param[in]  _context  the interpolation context containing specifiers.
 * @param[in]  _input    the input string containing specifier names to replace.
 * @param[out] _result   pointer to receive the allocated result string. Caller
 *                       must free the returned string.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code.
 */
enum dj_str_interp_error
d_str_interp_alloc(
    const struct dj_str_interp_context* _context,
    const char*                         _input,
    char**                              _result
);

/**
 * @brief Calculates the length of the interpolated string without performing
 *        the substitution. Scans the input for exact occurrences of registered
 *        specifier names and computes the total result length.
 *
 * @param[in]  _context  the interpolation context containing specifiers.
 * @param[in]  _input    the input string containing specifier names to replace.
 * @param[out] _length   pointer to receive the calculated length (excluding
 *                       null).
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code.
 */
enum dj_str_interp_error
d_str_interp_length(
    const struct dj_str_interp_context* _context,
    const char*                         _input,
    size_t*                             _length
);


//==============================================================================
// 7.  SINGLE-CALL INTERPOLATION
//==============================================================================

/**
 * @brief Performs a single interpolation without explicit context management.
 *
 * @param[out] _buffer       destination buffer for the interpolated string.
 * @param[in]  _buffer_size  size of the destination buffer in bytes.
 * @param[in]  _input        the input string containing specifier names to
 *                           replace.
 * @param[in]  _names        null-terminated array of specifier names.
 * @param[in]  _values       null-terminated array of specifier values.
 * @return D_STR_INTERP_SUCCESS on success, or an appropriate error code.
 */
enum dj_str_interp_error
d_str_interp_quick(
    char*        _buffer,
    size_t       _buffer_size,
    const char*  _input,
    const char** _names,
    const char** _values
);


//==============================================================================
// 8.  UTILITY FUNCTIONS
//==============================================================================

/**
 * @brief Returns a human-readable string describing the given error code.
 *
 * @param[in] _error  the error code to describe.
 * @return a constant string describing the error.
 */
const char*
d_str_interp_error_string(
    enum dj_str_interp_error _error
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_STR_INTERP_H
