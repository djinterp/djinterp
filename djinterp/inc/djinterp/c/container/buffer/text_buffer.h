/*******************************************************************************
* djinterp [container]                                             text_buffer.h
*
* Text buffer implementation optimized for string operations with automatic
* null-termination and capacity management for temporary text processing.
*
*   Supports two write modes:
*
*   RESIZE mode (default):
*     The backing char array is reallocated in place via the growth
*     factor. Best for buffers whose final size is roughly known or that
*     are modified in a read-modify-write pattern.
*
*   APPEND mode:
*     Additional text is stored in linked overflow chunks instead of
*     reallocating. Ideal for streaming or incremental construction where
*     the final size is unknown. Use `consolidate` to flatten all chunks
*     into one contiguous, null-terminated buffer.
*
*   Both modes may be active on the same buffer simultaneously: an append
* without chunks consolidates those there are first, so the text keeps the order
* it was put in.
*
* HOW TO USE
* ----------
*   Include text_buffer.h for growable text: d_text_buffer_new (or
* _from_string_n, _copy, _formatted) makes one; the set, append, insert, consume
* and trim calls edit it; the accessors give its length and characters;
* d_text_buffer_free releases it.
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
* path:      /inc/djinterp/c/container/buffer/text_buffer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.11.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEXT BUFFER
    -----------
    1.  Types
         1.  dj_text_buffer
    2.  Creation and initialization
         1.  d_text_buffer_new
         2.  d_text_buffer_new_default_capacity
         3.  d_text_buffer_new_from_string
         4.  d_text_buffer_new_from_string_n
         5.  d_text_buffer_new_from_strings
         6.  d_text_buffer_new_from_buffer
         7.  d_text_buffer_new_copy
         8.  d_text_buffer_new_copy_range
         9.  d_text_buffer_new_fill
         10. d_text_buffer_new_formatted
         11. d_text_buffer_find_char_from
         12. d_text_buffer_find_string_from
    3.  Element access
         1.  d_text_buffer_set_string
         2.  d_text_buffer_set_buffer
         3.  d_text_buffer_set_formatted
         4.  d_text_buffer_consume_front
         5.  d_text_buffer_consume_back
         6.  d_text_buffer_get_char
         7.  d_text_buffer_set_char
         8.  d_text_buffer_get_string
         9.  d_text_buffer_get_range_string
         10. d_text_buffer_trim_front
         11. d_text_buffer_trim_back
    4.  Insertion and removal
         1.  d_text_buffer_append_string
         2.  d_text_buffer_append_string_n
         3.  d_text_buffer_append_buffer
         4.  d_text_buffer_append_char
         5.  d_text_buffer_append_chars
         6.  d_text_buffer_append_formatted
         7.  d_text_buffer_append_buffer_obj
         8.  d_text_buffer_prepend_string
         9.  d_text_buffer_prepend_buffer
         10. d_text_buffer_prepend_char
         11. d_text_buffer_insert_string
         12. d_text_buffer_insert_buffer
         13. d_text_buffer_insert_char
         14. d_text_buffer_append_string_chunked
         15. d_text_buffer_append_buffer_chunked
         16. d_text_buffer_append_char_chunked
         17. d_text_buffer_append_formatted_chunked
         18. d_text_buffer_remove_char
         19. d_text_buffer_remove_range
    5.  Search
         1.  d_text_buffer_find_char
         2.  d_text_buffer_find_string
         3.  d_text_buffer_find_last_char
         4.  d_text_buffer_find_last_string
         5.  d_text_buffer_contains_char
         6.  d_text_buffer_contains_string
    6.  Capacity and state queries
         1.  d_text_buffer_ensure_capacity
         2.  d_text_buffer_total_length
         3.  d_text_buffer_has_chunks
         4.  d_text_buffer_count_char
         5.  d_text_buffer_count_string
         6.  d_text_buffer_count_matching
         7.  d_text_buffer_is_empty
         8.  d_text_buffer_length
         9.  d_text_buffer_capacity
    7.  Mutation and reordering
         1.  d_text_buffer_reserve
         2.  d_text_buffer_reverse
         3.  d_text_buffer_clear
    8.  Conversion and reporting
         1.  d_text_buffer_resize_to_fit
         2.  d_text_buffer_to_upper
         3.  d_text_buffer_to_lower
         4.  d_text_buffer_to_cstring
         5.  d_text_buffer_copy_to_buffer
         6.  d_text_buffer_copy_to_buffer_n
         7.  d_text_buffer_to_d_string
    9.  Operations
         1.  d_text_buffer_consolidate
         2.  d_text_buffer_replace_char
         3.  d_text_buffer_replace_string
         4.  d_text_buffer_replace_range
         5.  d_text_buffer_starts_with
         6.  d_text_buffer_ends_with
         7.  d_text_buffer_compare
         8.  d_text_buffer_compare_string
         9.  d_text_buffer_compare_n
         10. d_text_buffer_equals
         11. d_text_buffer_equals_string
         12. d_text_buffer_trim_whitespace
         13. d_text_buffer_trim_chars
         14. d_text_buffer_pad_left
         15. d_text_buffer_pad_right
         16. d_text_buffer_filter
         17. d_text_buffer_filter_in_place
         18. d_text_buffer_filter_indices
         19. d_text_buffer_filter_chunked
         20. d_text_buffer_utilization
         21. d_text_buffer_hash
    10. Destruction
         1.  d_text_buffer_free
*/

#ifndef DJINTERP_C_CONTAINER_BUFFER_TEXT_BUFFER_H
#define DJINTERP_C_CONTAINER_BUFFER_TEXT_BUFFER_H 1

// std
#include <ctype.h>   // isspace, toupper, tolower (the source's)
#include <stdarg.h>  // va_list, va_start, va_arg (the source's)
#include <stdio.h>   // vsnprintf (the source's)
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "../../memory/dmemory.h"     // d_memset (the source's)
#include "../../dstring.h"            // dj_string
#include "../../functional/filter.h"  // dj_filter_chain
#include "../container.h"  // dj_merge_conflict_flag, dj_container_batch
#include "./buffer_common.h"          // dj_buffer_chunk_list
#include "../container_codes.h"       // dj_container_status_t
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its


D_EXTERN_C_BEGIN

                                                   // floor

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  TEXT BUFFER
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_text_buffer
//   struct: a capacity-aware text buffer optimized for string operations with
// automatic null-termination management. Optionally supports overflow chunks
// via a dj_buffer_chunk_list for append-mode writes.
struct dj_text_buffer
{
    size_t                      count;     // byte length (excl. null)
    size_t                      capacity;  // allocated bytes (incl. null)
    char*                       data;      // primary contiguous store
    struct dj_buffer_chunk_list chunks;    // overflow chunks (append mode)
};

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Creates a new text buffer with the specified initial capacity.
 *
 * @param[in]  _initial_capacity  the initial capacity in characters.
 * @param[out] _out               receives the new buffer, or NULL on failure.
 * @return D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT when _out is
 *         NULL, NO_MEMORY when an allocation is refused.
 */
dj_container_status_t
d_text_buffer_new(
    size_t                  _initial_capacity,
    struct dj_text_buffer** _out
);

// 1.2.2
/**
 * @brief Creates a new text buffer using the default initial capacity.
 *
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_default_capacity(
    struct dj_text_buffer** _out
);

// 1.2.3
/**
 * @brief Creates a new text buffer initialized from a null-terminated string.
 *
 * @param[in]  _string  the null-terminated string to use; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_from_string(
    const char*             _string,
    struct dj_text_buffer** _out
);

// 1.2.4
/**
 * @brief Creates a new text buffer initialized from the first N characters of a
 *        string.
 *
 * @param[in]  _string  the characters to copy; may be NULL only when _length is
 *                      0.
 * @param[in]  _length  the number of characters to use from the input.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL, or _string is NULL with a nonzero
 *         _length; NO_MEMORY if an allocation fails. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_text_buffer_new_from_string_n(
    const char*             _string,
    size_t                  _length,
    struct dj_text_buffer** _out
);

// 1.2.5
/**
 * @brief Creates a new text buffer by concatenating a list of strings.
 *
 * @param[in]  _count  the number of variadic string arguments that follow.
 * @param[out] _out    receives the result; must not be NULL.
 * @param[in]  ...     additional variadic arguments.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_from_strings(
    size_t                  _count,
    struct dj_text_buffer** _out,
    ...
);

// 1.2.6
/**
 * @brief Creates a new text buffer holding a copy of _length characters.
 *
 * @param[in]  _buffer  the characters to copy; may be NULL only when _length is
 *                      0.
 * @param[in]  _length  the number of characters to use from the input.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL, or _buffer is NULL with a nonzero
 *         _length; NO_MEMORY if an allocation fails. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_text_buffer_new_from_buffer(
    const char*             _buffer,
    size_t                  _length,
    struct dj_text_buffer** _out
);

// 1.2.7
/**
 * @brief Creates a new text buffer by copying another text buffer.
 *
 * @param[in]  _other  the source text buffer to copy from; must not be NULL.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _other or _out is NULL; NO_MEMORY if an allocation
 *         fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_copy(
    const struct dj_text_buffer* _other,
    struct dj_text_buffer**      _out
);

// 1.2.8
/**
 * @brief Creates a new text buffer by copying a range from another text buffer.
 *
 * @param[in]  _other  the source text buffer to copy from; must not be NULL.
 * @param[in]  _start  the start index.
 * @param[in]  _end    the end index.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _other or _out is NULL; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_copy_range(
    const struct dj_text_buffer* _other,
    dj_index                     _start,
    dj_index                     _end,
    struct dj_text_buffer**      _out
);

// 1.2.9
/**
 * @brief Creates a new text buffer filled with a repeated character.
 *
 * @param[in]  _length     the number of characters to use from the input.
 * @param[in]  _fill_char  parameter.
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_fill(
    size_t                  _length,
    char                    _fill_char,
    struct dj_text_buffer** _out
);

// 1.2.10
/**
 * @brief Creates a new text buffer initialized from formatted text.
 *
 * @param[in]  _format  printf-style format string; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @param[in]  ...      additional variadic arguments.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _format or _out is NULL; INDEX_RANGE if an index or
 *         a range is past the end; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_new_formatted(
    const char*             _format,
    struct dj_text_buffer** _out,
    ...
);

// 1.2.11
/**
 * @brief Finds a character or substring in a text buffer.
 *
 * @param[in]  _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]  _character  the character to operate on.
 * @param[in]  _start      the start index.
 * @param[out] _out        receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found; NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO,
 *         *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_char_from(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    dj_index                     _start,
    size_t*                      _out
);

// 1.2.12
/**
 * @brief Finds where a string first occurs in a text, from a place in it on.
 *
 * @note The empty string is found where the search starts, which may be the
 *       text's end, as std::string's find has it.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _string  the null-terminated string to find; must not be NULL.
 * @param[in]  _start   where the search starts, from the end if negative.
 * @param[out] _out     receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found, or if _start is outside the text; NULL_ARGUMENT if _buffer,
 *         _string or _out is NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_string_from(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    dj_index                     _start,
    size_t*                      _out
);

// 1.3    Element access
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Replaces the buffer contents with a null-terminated string.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _string  the null-terminated string to use.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
 *         NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_set_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
);

// 1.3.2
/**
 * @brief Replaces the buffer contents with another text buffer's contents.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _data    parameter.
 * @param[in]     _length  the number of characters to use from the input.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is
 *         NULL with a nonzero _length; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_set_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
);

// 1.3.3
/**
 * @brief Replaces the buffer contents with formatted text.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _format  printf-style format string.
 * @param[in]     ...      additional variadic arguments.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails.
 */
dj_container_status_t
d_text_buffer_set_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
);

// 1.3.4
/**
 * @brief Removes _amount characters from the front of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _amount  how many characters to remove; 0 removes nothing.
 * @return D_CONTAINER_STATUS_OK; TRUNCATED when fewer than _amount were there
 *         (all of them are removed); or the failure: NULL_ARGUMENT, or EMPTY
 *         when there was nothing to remove.
 */
dj_container_status_t
d_text_buffer_consume_front(
    struct dj_text_buffer* _buffer,
    size_t                 _amount
);

// 1.3.5
/**
 * @brief Removes _amount characters from the back of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _amount  how many characters to remove; 0 removes nothing.
 * @return D_CONTAINER_STATUS_OK; TRUNCATED when fewer than _amount were there
 *         (all of them are removed); or the failure: NULL_ARGUMENT, or EMPTY
 *         when there was nothing to remove.
 */
dj_container_status_t
d_text_buffer_consume_back(
    struct dj_text_buffer* _buffer,
    size_t                 _amount
);

// 1.3.6
/**
 * @brief Gets a character from a text buffer.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in] _index   the index into the buffer.
 * @return The character at the requested index, or '\0' on failure.
 */
char
d_text_buffer_get_char(
    const struct dj_text_buffer* _buffer,
    dj_index                     _index
);

// 1.3.7
/**
 * @brief Sets a character in a text buffer.
 *
 * @param[in,out] _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]     _index      the index into the buffer.
 * @param[in]     _character  the character to operate on.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE
 *         if an index or a range is past the end.
 */
dj_container_status_t
d_text_buffer_set_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
);

// 1.3.8
/**
 * @brief Returns a pointer to the internal null-terminated string.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the internal
 *         null-terminated string; NULL_ARGUMENT if _buffer or _out is NULL;
 *         EMPTY if there is no element to give back. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_text_buffer_get_string(
    const struct dj_text_buffer* _buffer,
    char**                       _out
);

// 1.3.9
/**
 * @brief Creates a newly allocated string containing a range of characters.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _start   the start index.
 * @param[in]  _end     the end index.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new null-terminated
 *         string for the requested range ("" for an empty one); NULL_ARGUMENT
 *         if _buffer or _out is NULL; INDEX_RANGE if an index or a range is
 *         past the end, or _end is before _start; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_get_range_string(
    const struct dj_text_buffer* _buffer,
    dj_index                     _start,
    dj_index                     _end,
    char**                       _out
);

// 1.3.10
/**
 * @brief Trims characters from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_trim_front(
    struct dj_text_buffer* _buffer
);

// 1.3.11
/**
 * @brief Trims characters from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_trim_back(
    struct dj_text_buffer* _buffer
);

// 1.4    Insertion and removal
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Appends a null-terminated string to the end of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _string  the null-terminated string to append; must not be
 *                         NULL.
 * @return D_CONTAINER_STATUS_OK (an empty string appends nothing), or the
 *         failure: NULL_ARGUMENT, or NO_MEMORY when the buffer cannot grow.
 */
dj_container_status_t
d_text_buffer_append_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
);

// 1.4.2
/**
 * @brief Appends data to the end of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _string  the null-terminated string to use.
 * @param[in]     _length  the number of characters to use from the input.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _string
 *         is NULL with a nonzero _length; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_append_string_n(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _length
);

// 1.4.3
/**
 * @brief Appends data to the end of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _data    parameter.
 * @param[in]     _length  the number of characters to use from the input.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is
 *         NULL with a nonzero _length; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_append_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
);

// 1.4.4
/**
 * @brief Appends data to the end of a text buffer.
 *
 * @param[in,out] _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]     _character  the character to operate on.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_append_char(
    struct dj_text_buffer* _buffer,
    char                   _character
);

// 1.4.5
/**
 * @brief Appends _count copies of a character to the end of a text buffer.
 *
 * @param[in,out] _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]     _character  the character to append.
 * @param[in]     _count      how many copies; 0 appends nothing.
 * @return D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT, or NO_MEMORY
 *         when the buffer cannot grow.
 */
dj_container_status_t
d_text_buffer_append_chars(
    struct dj_text_buffer* _buffer,
    char                   _character,
    size_t                 _count
);

// 1.4.6
/**
 * @brief Appends data to the end of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _format  printf-style format string.
 * @param[in]     ...      additional variadic arguments.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails.
 */
dj_container_status_t
d_text_buffer_append_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
);

// 1.4.7
/**
 * @brief Appends data to the end of a text buffer.
 *
 * @param[in,out] _destination  the destination buffer to write into; must not
 *                              be NULL.
 * @param[in]     _source       the source text buffer to copy from.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _destination or _source is
 *         NULL; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_append_buffer_obj(
    struct dj_text_buffer*       _destination,
    const struct dj_text_buffer* _source
);

// 1.4.8
/**
 * @brief Prepends data to the beginning of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _string  the null-terminated string to use.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
 *         NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_prepend_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
);

// 1.4.9
/**
 * @brief Prepends data to the beginning of a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _data    parameter.
 * @param[in]     _length  the number of characters to use from the input.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is
 *         NULL with a nonzero _length; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_prepend_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
);

// 1.4.10
/**
 * @brief Prepends data to the beginning of a text buffer.
 *
 * @param[in,out] _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]     _character  the character to operate on.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_prepend_char(
    struct dj_text_buffer* _buffer,
    char                   _character
);

// 1.4.11
/**
 * @brief Inserts data into a text buffer at a given index.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _index   the index into the buffer.
 * @param[in]     _string  the null-terminated string to use.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails.
 */
dj_container_status_t
d_text_buffer_insert_string(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _string
);

// 1.4.12
/**
 * @brief Inserts data into a text buffer at a given index.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _index   the index into the buffer.
 * @param[in]     _data    parameter.
 * @param[in]     _length  the number of characters to use from the input.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is
 *         NULL with a nonzero _length; INDEX_RANGE if an index or a range is
 *         past the end; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_text_buffer_insert_buffer(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _data,
    size_t                 _length
);

// 1.4.13
/**
 * @brief Inserts data into a text buffer at a given index.
 *
 * @param[in,out] _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]     _index      the index into the buffer.
 * @param[in]     _character  the character to operate on.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE
 *         if an index or a range is past the end; NO_MEMORY if an allocation
 *         fails.
 */
dj_container_status_t
d_text_buffer_insert_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
);

// 1.4.14
/**
 * @brief Appends data using chunked storage without immediate consolidation.
 *
 * @param[in,out] _buffer          the text buffer to operate on; must not be
 *                                 NULL.
 * @param[in]     _string          the null-terminated string to use.
 * @param[in]     _chunk_capacity  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_text_buffer_append_string_chunked(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _chunk_capacity
);

// 1.4.15
/**
 * @brief Appends data using chunked storage without immediate consolidation.
 *
 * @param[in,out] _buffer          the text buffer to operate on; must not be
 *                                 NULL.
 * @param[in]     _data            parameter.
 * @param[in]     _length          the number of characters to use from the
 *                                 input.
 * @param[in]     _chunk_capacity  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is
 *         NULL with a nonzero _length; INVALID_ARGUMENT if an argument is
 *         outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_text_buffer_append_buffer_chunked(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length,
    size_t                 _chunk_capacity
);

// 1.4.16
/**
 * @brief Appends data using chunked storage without immediate consolidation.
 *
 * @param[in,out] _buffer          the text buffer to operate on; must not be
 *                                 NULL.
 * @param[in]     _character       the character to operate on.
 * @param[in]     _chunk_capacity  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_text_buffer_append_char_chunked(
    struct dj_text_buffer* _buffer,
    char                   _character,
    size_t                 _chunk_capacity
);

// 1.4.17
/**
 * @brief Appends data using chunked storage without immediate consolidation.
 *
 * @param[in,out] _buffer          the text buffer to operate on; must not be
 *                                 NULL.
 * @param[in]     _chunk_capacity  parameter.
 * @param[in]     _format          printf-style format string.
 * @param[in]     ...              additional variadic arguments.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
 *         an index or a range is past the end; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_text_buffer_append_formatted_chunked(
    struct dj_text_buffer* _buffer,
    size_t                 _chunk_capacity,
    const char*            _format,
    ...
);

// 1.4.18
/**
 * @brief Removes characters or ranges from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _index   the index into the buffer.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE
 *         if _index is past the end, as every index into the empty text is.
 */
dj_container_status_t
d_text_buffer_remove_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index
);

// 1.4.19
/**
 * @brief Removes characters or ranges from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _start   the start index.
 * @param[in]     _end     the end index.
 * @return D_CONTAINER_STATUS_OK, an empty range removing nothing; NULL_ARGUMENT
 *         if _buffer is NULL; INDEX_RANGE if an index or a range is past the
 *         end, or _end is before _start.
 */
dj_container_status_t
d_text_buffer_remove_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end
);

// 1.5    Search
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Finds a character or substring in a text buffer.
 *
 * @param[in]  _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]  _character  the character to operate on.
 * @param[out] _out        receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found; NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO,
 *         *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_char(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    size_t*                      _out
);

// 1.5.2
/**
 * @brief Finds where a string first occurs in a text.
 *
 * @note The empty string is found at 0 in every text, a buffer without
 *       storage among them.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _string  the null-terminated string to find; must not be NULL.
 * @param[out] _out     receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found; NULL_ARGUMENT if _buffer, _string or _out is NULL. On a
 *         failure or NO, *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    size_t*                      _out
);

// 1.5.3
/**
 * @brief Finds a character or substring in a text buffer.
 *
 * @param[in]  _buffer     the text buffer to operate on; must not be NULL.
 * @param[in]  _character  the character to operate on.
 * @param[out] _out        receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found; NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO,
 *         *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_last_char(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    size_t*                      _out
);

// 1.5.4
/**
 * @brief Finds where a string last occurs in a text.
 *
 * @note The empty string is found after the last character, at 0 in an empty
 *       text, a buffer without storage among them.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _string  the null-terminated string to find; must not be NULL.
 * @param[out] _out     receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not
 *         found; NULL_ARGUMENT if _buffer, _string or _out is NULL. On a
 *         failure or NO, *_out is 0.
 */
dj_container_status_t
d_text_buffer_find_last_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    size_t*                      _out
);

// 1.5.5
/**
 * @brief Checks whether a text buffer contains a character or substring.
 *
 * @param[in] _buffer     the text buffer to operate on.
 * @param[in] _character  the character to operate on.
 * @return D_CONTAINER_STATUS_OK if the character is in the text; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL.
 */
dj_container_status_t
d_text_buffer_contains_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
);

// 1.5.6
/**
 * @brief Checks whether a text contains a string; every text contains the
 *        empty one.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in] _string  the null-terminated string to find; must not be NULL.
 * @return D_CONTAINER_STATUS_OK if the string is in the text; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL.
 */
dj_container_status_t
d_text_buffer_contains_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
);

// 1.6    Capacity and state queries
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Ensures the buffer has at least the specified capacity.
 *
 * @param[in,out] _buffer             the text buffer to operate on; must not be
 *                                    NULL.
 * @param[in]     _required_capacity  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_ensure_capacity(
    struct dj_text_buffer* _buffer,
    size_t                 _required_capacity
);

// 1.6.2
/**
 * @brief Returns the total length including any chunked data.
 *
 * @param[in] _buffer  the text buffer to operate on; may be NULL.
 * @return The number of characters in the text buffer.
 */
size_t
d_text_buffer_total_length(
    const struct dj_text_buffer* _buffer
);

// 1.6.3
/**
 * @brief Returns whether the buffer currently has chunked overflow data.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK if the buffer has overflow chunks; NO if not;
 *         NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_has_chunks(
    const struct dj_text_buffer* _buffer
);

// 1.6.4
/**
 * @brief Counts occurrences of a character or substring in a text buffer.
 *
 * @param[in] _buffer     the text buffer to operate on; may be NULL.
 * @param[in] _character  the character to operate on.
 * @return A size value result.
 */
size_t
d_text_buffer_count_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
);

// 1.6.5
/**
 * @brief Counts occurrences of a character or substring in a text buffer.
 *
 * @param[in] _buffer  the text buffer to operate on; may be NULL.
 * @param[in] _string  the null-terminated string to use.
 * @return A size value result.
 */
size_t
d_text_buffer_count_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
);

// 1.6.6
/**
 * @brief Counts the characters in a text buffer that satisfy a filter chain.
 *
 * @param[in] _buffer  the text buffer to operate on; may be NULL.
 * @param[in] _chain   the filter chain each character is tested against.
 * @return A size value result.
 */
size_t
d_text_buffer_count_matching(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain
);

// 1.6.7
/**
 * @brief Returns whether the text buffer is empty.
 *
 * @param[in] _buffer  the text buffer to operate on; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the buffer holds no text (or has no
 *         storage); NO if not; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_is_empty(
    const struct dj_text_buffer* _buffer
);

// 1.6.8
/**
 * @brief Returns the number of characters in the text buffer.
 *
 * @param[in] _buffer  the text buffer to operate on.
 * @return The number of characters in the text buffer.
 */
size_t
d_text_buffer_length(
    const struct dj_text_buffer* _buffer
);

// 1.6.9
/**
 * @brief Returns the capacity of the text buffer in characters.
 *
 * @param[in] _buffer  the text buffer to operate on.
 * @return The capacity of the text buffer in characters.
 */
size_t
d_text_buffer_capacity(
    const struct dj_text_buffer* _buffer
);

// 1.7    Mutation and reordering
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Ensures the buffer has at least the requested additional capacity.
 *
 * @param[in,out] _buffer               the text buffer to operate on; must not
 *                                      be NULL.
 * @param[in]     _additional_capacity  the additional capacity to reserve in
 *                                      characters.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_reserve(
    struct dj_text_buffer* _buffer,
    size_t                 _additional_capacity
);

// 1.7.2
/**
 * @brief Reverses buffer contents in-place.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_reverse(
    struct dj_text_buffer* _buffer
);

// 1.7.3
/**
 * @brief Clears the contents of a text buffer, overflow chunks included.
 *
 * @param[in,out] _buffer  the text buffer to operate on.
 */
void
d_text_buffer_clear(
    struct dj_text_buffer* _buffer
);

// 1.8   Conversion and reporting
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Resizes the internal storage to fit the current contents.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_text_buffer_resize_to_fit(
    struct dj_text_buffer* _buffer
);

// 1.8.2
/**
 * @brief Converts buffer contents to uppercase.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_to_upper(
    struct dj_text_buffer* _buffer
);

// 1.8.3
/**
 * @brief Converts buffer contents to lowercase.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_to_lower(
    struct dj_text_buffer* _buffer
);

// 1.8.4
/**
 * @brief Creates a newly allocated null-terminated string from a text buffer.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new null-terminated
 *         string; NULL_ARGUMENT if _buffer or _out is NULL; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_to_cstring(
    const struct dj_text_buffer* _buffer,
    char**                       _out
);

// 1.8.5
/**
 * @brief Copies buffer contents into a destination character buffer.
 *
 * @param[in]     _source            the source text buffer to copy from; must
 *                                   not be NULL.
 * @param[in,out] _destination       the destination buffer to write into.
 * @param[in]     _destination_size  the size of the destination buffer in
 *                                   bytes.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _source or _destination is
 *         NULL; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_text_buffer_copy_to_buffer(
    const struct dj_text_buffer* _source,
    char*                        _destination,
    size_t                       _destination_size
);

// 1.8.6
/**
 * @brief Copies as much of a text as fits into a destination character
 *        buffer, and terminates it.
 *
 * @param[in]  _source            the source text buffer to copy from; NULL
 *                                copies "", as an empty text does.
 * @param[out] _destination       the destination buffer to write into; NULL
 *                                copies nothing.
 * @param[in]  _destination_size  the size of the destination buffer in bytes,
 *                                the terminator's among them; 0 copies
 *                                nothing.
 * @param[in]  _max_chars         the maximum number of characters to copy.
 * @return the number of characters copied, the terminator not counted.
 */
size_t
d_text_buffer_copy_to_buffer_n(
    const struct dj_text_buffer* _source,
    char*                        _destination,
    size_t                       _destination_size,
    size_t                       _max_chars
);

// 1.8.7
/**
 * @brief Creates a newly allocated dj_string from a text buffer.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new dj_string;
 *         NULL_ARGUMENT if _buffer or _out is NULL; NO_MEMORY if an allocation
 *         fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_text_buffer_to_d_string(
    const struct dj_text_buffer* _buffer,
    struct dj_string**           _out
);

// 1.9   Operations
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Consolidates any chunked data into a single contiguous buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_consolidate(
    struct dj_text_buffer* _buffer
);

// 1.9.2
/**
 * @brief Replaces characters or substrings in a text buffer.
 *
 * @param[in,out] _buffer    the text buffer to operate on; must not be NULL.
 * @param[in]     _old_char  parameter.
 * @param[in]     _new_char  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_replace_char(
    struct dj_text_buffer* _buffer,
    char                   _old_char,
    char                   _new_char
);

// 1.9.3
/**
 * @brief Replaces characters or substrings in a text buffer.
 *
 * @param[in,out] _buffer      the text buffer to operate on; must not be NULL.
 * @param[in]     _old_string  parameter.
 * @param[in]     _new_string  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer, _old_string or
 *         _new_string is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_text_buffer_replace_string(
    struct dj_text_buffer* _buffer,
    const char*            _old_string,
    const char*            _new_string
);

// 1.9.4
/**
 * @brief Replaces characters or substrings in a text buffer.
 *
 * @param[in,out] _buffer       the text buffer to operate on; must not be NULL.
 * @param[in]     _start        the start index.
 * @param[in]     _end          the end index.
 * @param[in]     _replacement  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _replacement is
 *         NULL; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails.
 */
dj_container_status_t
d_text_buffer_replace_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end,
    const char*            _replacement
);

// 1.9.5
/**
 * @brief Checks whether a text buffer starts with a given string.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in] _prefix  parameter.
 * @return D_CONTAINER_STATUS_OK if the text starts with _prefix; NO if not;
 *         NULL_ARGUMENT if _buffer or _prefix is NULL.
 */
dj_container_status_t
d_text_buffer_starts_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _prefix
);

// 1.9.6
/**
 * @brief Checks whether a text buffer ends with a given string.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in] _suffix  parameter.
 * @return D_CONTAINER_STATUS_OK if the text ends with _suffix; NO if not;
 *         NULL_ARGUMENT if _buffer or _suffix is NULL.
 */
dj_container_status_t
d_text_buffer_ends_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _suffix
);

// 1.9.7
/**
 * @brief Compares two buffers or a buffer and a string.
 *
 * @param[in] _buffer1  parameter; must not be NULL.
 * @param[in] _buffer2  parameter; must not be NULL.
 * @return A comparison result: negative, zero, or positive.
 */
int
d_text_buffer_compare(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2
);

// 1.9.8
/**
 * @brief Compares two buffers or a buffer and a string.
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in] _string  the null-terminated string to use; must not be NULL.
 * @return A comparison result: negative, zero, or positive.
 */
int
d_text_buffer_compare_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
);

// 1.9.9
/**
 * @brief Compares two buffers or a buffer and a string.
 *
 * @param[in] _buffer1  parameter; must not be NULL.
 * @param[in] _buffer2  parameter; must not be NULL.
 * @param[in] _n        parameter.
 * @return A comparison result: negative, zero, or positive.
 */
int
d_text_buffer_compare_n(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2,
    size_t                       _n
);

// 1.9.10
/**
 * @brief Checks whether two buffers hold the same text.
 *
 * @param[in] _buffer1  a text buffer; may be NULL.
 * @param[in] _buffer2  a text buffer; may be NULL.
 * @return D_CONTAINER_STATUS_OK if they hold the same text, or are both NULL;
 *         NO otherwise. As d_text_buffer_compare orders them, NULL equals only
 *         NULL.
 */
dj_container_status_t
d_text_buffer_equals(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2
);

// 1.9.11
/**
 * @brief Checks whether a buffer holds the given string.
 *
 * @param[in] _buffer  the text buffer; may be NULL.
 * @param[in] _string  the null-terminated string; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the buffer holds the string, or both are
 *         NULL; NO otherwise, as d_text_buffer_compare_string orders them.
 */
dj_container_status_t
d_text_buffer_equals_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
);

// 1.9.12
/**
 * @brief Trims characters from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
 */
dj_container_status_t
d_text_buffer_trim_whitespace(
    struct dj_text_buffer* _buffer
);

// 1.9.13
/**
 * @brief Trims characters from a text buffer.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _chars   the set of characters to match.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _chars is NULL.
 */
dj_container_status_t
d_text_buffer_trim_chars(
    struct dj_text_buffer* _buffer,
    const char*            _chars
);

// 1.9.14
/**
 * @brief Pads a text buffer with a character.
 *
 * @param[in,out] _buffer    the text buffer to operate on; must not be NULL.
 * @param[in]     _width     parameter.
 * @param[in]     _pad_char  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_pad_left(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
);

// 1.9.15
/**
 * @brief Pads a text buffer with a character.
 *
 * @param[in,out] _buffer    the text buffer to operate on; must not be NULL.
 * @param[in]     _width     parameter.
 * @param[in]     _pad_char  parameter.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_text_buffer_pad_right(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
);

// 1.9.16
/**
 * @brief Filters characters according to a filter chain.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _chain   the filter chain each character is tested against.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _buffer, _chain or _out is NULL; INVALID_ARGUMENT if
 *         an argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_text_buffer_filter(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
);

// 1.9.17
/**
 * @brief Filters characters in place according to a filter chain.
 *
 * @param[in,out] _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]     _chain   the filter chain each character is tested against.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _chain is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain.
 */
dj_container_status_t
d_text_buffer_filter_in_place(
    struct dj_text_buffer*        _buffer,
    const struct dj_filter_chain* _chain
);

// 1.9.18
/**
 * @brief Collects the indices of the characters that satisfy a filter chain.
 *
 * @param[in]  _buffer       the text buffer to operate on; must not be NULL.
 * @param[in]  _chain        the filter chain each character is tested against.
 * @param[out] _out_indices  receives the allocated array of matching indices.
 * @param[out] _out_count    receives the number of matching indices.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_text_buffer_filter_indices(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    dj_index**                    _out_indices,
    size_t*                       _out_count
);

// 1.9.19
/**
 * @brief Filters characters, including those in overflow chunks, according to a
 *        filter chain.
 *
 * @param[in]  _buffer  the text buffer to operate on; must not be NULL.
 * @param[in]  _chain   the filter chain each character is tested against.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
 *         NULL_ARGUMENT if _buffer, _chain or _out is NULL; INVALID_ARGUMENT if
 *         an argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_text_buffer_filter_chunked(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
);

// 1.9.20
/**
 * @brief Returns the utilization ratio (count divided by capacity).
 *
 * @param[in] _buffer  the text buffer to operate on; must not be NULL.
 * @return The utilization ratio (count divided by capacity).
 */
double
d_text_buffer_utilization(
    const struct dj_text_buffer* _buffer
);

// 1.9.21
/**
 * @brief Computes a hash of a text buffer.
 *
 * @param[in] _buffer  the text buffer to operate on; may be NULL.
 * @return A hash value for the buffer contents.
 */
size_t
d_text_buffer_hash(
    const struct dj_text_buffer* _buffer
);

// 1.10   Destruction
//------------------------------------------------------------------------------
// 1.10.1
/**
 * @brief Frees a text buffer and all associated memory.
 *
 * @param[in,out] _buffer  the text buffer to operate on; may be NULL.
 */
void
d_text_buffer_free(
    struct dj_text_buffer* _buffer
);

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_BUFFER_TEXT_BUFFER_H
