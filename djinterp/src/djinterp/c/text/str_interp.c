/*******************************************************************************
* djinterp [c][text]                                                str_interp.c
*
* The named-specifier interpolation engine.
*   Every function str_interp.h declares is defined here; a name is found by a
* linear scan of the context's table, the longest match at each position
* winning.
*
*
* path:      /src/djinterp/c/text/str_interp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.26
*                                                            revised: 2026.12.09
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/str_interp.h"  // corresponding header
// std
#include <stdlib.h>  // malloc
#include <stddef.h>  // NULL
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul: the table's size


/*
d_str_interp_context_new
  The table's size is checked before anything is allocated; then the context
and its table of D_STR_INTERP_DEFAULT_CAPACITY slots, zeroed, the context freed
if the table cannot be had.
*/
struct dj_str_interp_context*
d_str_interp_context_new(void)
{
    struct dj_str_interp_context* context;
    size_t                        bytes = 0;

    // the table's size, checked before anything is allocated
    if (d_ckd_mul(&bytes,
                  (size_t)D_STR_INTERP_DEFAULT_CAPACITY,
                  sizeof(struct dj_str_interp_specifier)))
    {
        return NULL;
    }

    context = malloc(sizeof(struct dj_str_interp_context));

    // check if allocation succeeded
    if (!context)
    {
        return NULL;
    }

    context->specifiers = malloc(bytes);
    if (!context->specifiers)
    {
        free(context);

        return NULL;
    }

    // zero out the table
    memset(context->specifiers,
           0,
           bytes);

    context->specifier_count    = 0;
    context->specifier_capacity = (size_t)D_STR_INTERP_DEFAULT_CAPACITY;

    return context;
}

/*
d_str_interp_context_free
  Frees each specifier's name and value copies, then the context.
*/
void
d_str_interp_context_free(
    struct dj_str_interp_context* _context
)
{
    size_t i;

    if (_context)
    {
        // free all specifier names and values
        for (i = 0; i < _context->specifier_count; i++)
        {
            if (_context->specifiers[i].name)
            {
                free(_context->specifiers[i].name);
            }

            if (_context->specifiers[i].value)
            {
                free(_context->specifiers[i].value);
            }
        }

        free(_context->specifiers);
        free(_context);
    }

    return;
}

/*
d_str_interp_context_clear
  Frees each specifier's name and value copies and zeroes its slot, then the
count; the context stays.
*/
void
d_str_interp_context_clear(
    struct dj_str_interp_context* _context
)
{
    size_t i;

    if (_context)
    {
        // free all specifier names and values
        for (i = 0; i < _context->specifier_count; i++)
        {
            if (_context->specifiers[i].name)
            {
                free(_context->specifiers[i].name);
                _context->specifiers[i].name = NULL;
            }

            if (_context->specifiers[i].value)
            {
                free(_context->specifiers[i].value);
                _context->specifiers[i].value = NULL;
            }

            _context->specifiers[i].name_length  = 0;
            _context->specifiers[i].value_length = 0;
        }

        _context->specifier_count = 0;
    }

    return;
}

/**
 * @brief Internal function to find a specifier by name.
 *
 * @param[in] _context  the context to search.
 * @param[in] _name     the specifier name to find.
 * @return the index of the specifier if found, or -1 if not found.
 */
static
int
d_internal_interp_find_specifier(
    const struct dj_str_interp_context* _context,
    const char*                         _name
)
{
    size_t i;
    size_t name_len;

    name_len = strlen(_name);

    // search through all specifiers
    for (i = 0; i < _context->specifier_count; i++)
    {
        if ( (_context->specifiers[i].name_length == name_len) &&
             (memcmp(_context->specifiers[i].name,
                     _name,
                     name_len) == 0) )
        {
            return (int)i;
        }
    }

    return -1;
}

/**
 * @brief Internal function to find a specifier by name with explicit length.
 *
 * @param[in] _context      the context to search.
 * @param[in] _name         the specifier name to find.
 * @param[in] _name_length  the length of the name string.
 * @return the index of the specifier if found, or -1 if not found.
 */
static
int
d_internal_interp_find_specifier_n(
    const struct dj_str_interp_context* _context,
    const char*                         _name,
    size_t                              _name_length
)
{
    size_t i;

    // search through all specifiers
    for (i = 0; i < _context->specifier_count; i++)
    {
        if ( (_context->specifiers[i].name_length == _name_length) &&
             (memcmp(_context->specifiers[i].name,
                     _name,
                     _name_length) == 0) )
        {
            return (int)i;
        }
    }

    return -1;
}

/*
d_str_interp_add_specifier
  d_str_interp_add_specifier_n over the two strings' lengths.
*/
enum dj_str_interp_error
d_str_interp_add_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    const char*                   _value
)
{
    size_t name_len;
    size_t value_len;

    // validate parameters
    if ( (!_context) ||
         (!_name)    ||
         (!_value) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    name_len  = strlen(_name);
    value_len = strlen(_value);

    return d_str_interp_add_specifier_n(_context,
                                        _name,
                                        name_len,
                                        _value,
                                        value_len);
}

/**
 * @brief Ensures the context's table has room for one more specifier: where it
 *        is full, doubles it by allocating a new table, copying the specifiers
 *        in use, zeroing the rest and freeing the old one.
 *
 * @param[in,out] _context  the context whose table to grow if it is full.
 * @return D_STR_INTERP_SUCCESS when there is room;
 *         D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS when the table's size cannot
 *         double in a size_t; D_STR_INTERP_ERROR_ALLOCATION_FAILED when the new
 *         table cannot be allocated, the old one kept as it was.
 */
static
enum dj_str_interp_error
d_internal_interp_ensure_capacity(
    struct dj_str_interp_context* _context
)
{
    size_t                          new_capacity = 0;
    size_t                          bytes        = 0;
    struct dj_str_interp_specifier* table;

    // check if there is room
    if (_context->specifier_count < _context->specifier_capacity)
    {
        return D_STR_INTERP_SUCCESS;
    }

    // double the table, and its size in bytes, both checked
    if ( (d_ckd_mul(&new_capacity,
                    _context->specifier_capacity,
                    2)) ||
         (d_ckd_mul(&bytes,
                    new_capacity,
                    sizeof(struct dj_str_interp_specifier))) )
    {
        return D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS;
    }

    table = malloc(bytes);
    if (!table)
    {
        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    // copy the specifiers in use, then zero the new slots; both sizes are
    // below bytes, since the count was the old capacity, half the new one
    memcpy(table,
           _context->specifiers,
           _context->specifier_count * sizeof(struct dj_str_interp_specifier));
    memset(table + _context->specifier_count,
           0,
           (new_capacity - _context->specifier_count)
           * sizeof(struct dj_str_interp_specifier));

    free(_context->specifiers);
    _context->specifiers         = table;
    _context->specifier_capacity = new_capacity;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_add_specifier_n
  A name already there is an update of its value. Otherwise the table is grown
if it is full, the name and the value are each copied into an allocation of
their own, NUL-terminated, and the specifier appended.
*/
enum dj_str_interp_error
d_str_interp_add_specifier_n(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    size_t                        _name_length,
    const char*                   _value,
    size_t                        _value_length
)
{
    struct dj_str_interp_specifier* spec;
    char*                           name_copy;
    char*                           value_copy;
    int                             existing;
    enum dj_str_interp_error        room;

    // validate parameters
    if ( (!_context) ||
         (!_name)    ||
         (!_value) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // check if specifier already exists
    existing = d_internal_interp_find_specifier_n(_context,
                                                  _name,
                                                  _name_length);
    if (existing >= 0)
    {
        return d_str_interp_update_specifier(
                   _context,
                   _context->specifiers[existing].name,
                   _value);
    }

    // grow the table if it is full
    room = d_internal_interp_ensure_capacity(_context);
    if (room != D_STR_INTERP_SUCCESS)
    {
        return room;
    }

    // allocate and copy name
    name_copy = malloc(_name_length + 1);

    // check allocation
    if (!name_copy)
    {
        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    memcpy(name_copy,
           _name,
           _name_length);
    name_copy[_name_length] = '\0';

    // allocate and copy value
    value_copy = malloc(_value_length + 1);

    // check allocation
    if (!value_copy)
    {
        free(name_copy);

        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    memcpy(value_copy,
           _value,
           _value_length);
    value_copy[_value_length] = '\0';

    // add the specifier
    spec               = &_context->specifiers[_context->specifier_count];
    spec->name         = name_copy;
    spec->name_length  = _name_length;
    spec->value        = value_copy;
    spec->value_length = _value_length;

    _context->specifier_count++;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_remove_specifier
  Frees the specifier's copies, moves every later specifier down one slot to
keep the table in order, and zeroes the slot left at the end.
*/
enum dj_str_interp_error
d_str_interp_remove_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name
)
{
    int    index;
    size_t i;

    // validate parameters
    if ( (!_context) ||
         (!_name) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // find the specifier
    index = d_internal_interp_find_specifier(_context,
                                             _name);
    if (index < 0)
    {
        return D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND;
    }

    // free the name and value
    if (_context->specifiers[index].name)
    {
        free(_context->specifiers[index].name);
    }

    if (_context->specifiers[index].value)
    {
        free(_context->specifiers[index].value);
    }

    // shift remaining specifiers down
    for (i = (size_t)index; i < _context->specifier_count - 1; i++)
    {
        _context->specifiers[i] = _context->specifiers[i + 1];
    }

    // clear the last slot and decrement count
    memset(&_context->specifiers[_context->specifier_count - 1],
           0,
           sizeof(struct dj_str_interp_specifier));
    _context->specifier_count--;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_update_specifier
  Copies the new value into an allocation of its own first, so a failed
allocation leaves the old value in place, then frees the old.
*/
enum dj_str_interp_error
d_str_interp_update_specifier(
    struct dj_str_interp_context* _context,
    const char*                   _name,
    const char*                   _value
)
{
    int                             index;
    size_t                          value_len;
    char*                           value_copy;
    struct dj_str_interp_specifier* spec;

    // validate parameters
    if ( (!_context) ||
         (!_name)    ||
         (!_value) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // find the specifier
    index = d_internal_interp_find_specifier(_context,
                                             _name);
    if (index < 0)
    {
        return D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND;
    }

    // allocate and copy new value
    value_len  = strlen(_value);
    value_copy = malloc(value_len + 1);

    // check allocation
    if (!value_copy)
    {
        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    // copy the new value
    memcpy(value_copy,
           _value,
           value_len + 1);

    // free old value and update
    spec = &_context->specifiers[index];
    if (spec->value)
    {
        free(spec->value);
    }

    spec->value        = value_copy;
    spec->value_length = value_len;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_get_specifier
  A lookup by name; the value returned is the context's own copy.
*/
const char*
d_str_interp_get_specifier(
    const struct dj_str_interp_context* _context,
    const char*                         _name
)
{
    int index;

    // validate parameters
    if ( (!_context) ||
         (!_name) )
    {
        return NULL;
    }

    // find and return the specifier value
    index = d_internal_interp_find_specifier(_context,
                                             _name);
    if (index < 0)
    {
        return NULL;
    }

    return _context->specifiers[index].value;
}

/*
d_str_interp_has_specifier
  A lookup by name.
*/
bool
d_str_interp_has_specifier(
    const struct dj_str_interp_context* _context,
    const char*                         _name
)
{
    // validate parameters
    if ( (!_context) ||
         (!_name) )
    {
        return false;
    }

    return d_internal_interp_find_specifier(_context,
                                            _name) >= 0;
}

/**
 * @brief Internal function to check whether any registered specifier name
 *        matches the input string at the given position.
 *
 * @param[in] _context    the context containing specifiers to match against.
 * @param[in] _input      the input string.
 * @param[in] _pos        the position in the input to check.
 * @param[in] _input_len  the total length of the input string.
 * @return the index of the matching specifier, or -1 if none match. When
 *         multiple specifiers could match at the same position, the longest
 *         match wins.
 */
static
int
d_internal_interp_match_at(
    const struct dj_str_interp_context* _context,
    const char*                         _input,
    size_t                              _pos,
    size_t                              _input_len
)
{
    size_t remaining;
    int    best_index;
    size_t best_len;
    size_t i;

    remaining  = _input_len - _pos;
    best_index = -1;
    best_len   = 0;

    // check all specifiers for a match at this position
    for (i = 0; i < _context->specifier_count; i++)
    {
        // skip specifiers longer than remaining input
        if (_context->specifiers[i].name_length > remaining)
        {
            continue;
        }

        // prefer the longest matching specifier
        if (_context->specifiers[i].name_length <= best_len)
        {
            continue;
        }

        // check for match
        if (memcmp(&_input[_pos],
                   _context->specifiers[i].name,
                   _context->specifiers[i].name_length) == 0)
        {
            best_index = (int)i;
            best_len   = _context->specifiers[i].name_length;
        }
    }

    return best_index;
}

/*
d_str_interp_length
  Walks the input once: at each position the longest name that matches there is
replaced by its value's length, and any other byte counts one.
*/
enum dj_str_interp_error
d_str_interp_length(
    const struct dj_str_interp_context* _context,
    const char*                         _input,
    size_t*                             _length
)
{
    size_t pos;
    size_t len;
    size_t input_len;
    int    spec_index;

    // validate parameters
    if ( (!_context) ||
         (!_input)   ||
         (!_length) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // initialize
    pos       = 0;
    len       = 0;
    input_len = strlen(_input);

    // process input string
    while (pos < input_len)
    {
        // check for a specifier match at this position
        spec_index = d_internal_interp_match_at(_context,
                                                _input,
                                                pos,
                                                input_len);
        if (spec_index >= 0)
        {
            len += _context->specifiers[spec_index].value_length;
            pos += _context->specifiers[spec_index].name_length;

            continue;
        }

        // regular character
        len++;
        pos++;
    }

    *_length = len;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp
  Measures with d_str_interp_length first, so a buffer too small writes nothing;
then walks the input as the measure did, copying each matched value and each
other byte, and terminates.
*/
enum dj_str_interp_error
d_str_interp(
    const struct dj_str_interp_context* _context,
    char*                               _buffer,
    size_t                              _buffer_size,
    const char*                         _input
)
{
    size_t              pos;
    size_t              out_pos;
    size_t              input_len;
    size_t              required_len;
    int                 spec_index;
    enum dj_str_interp_error err;

    // validate parameters
    if ( (!_context) ||
         (!_buffer)  ||
         (!_input) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // check buffer size
    if (_buffer_size == 0)
    {
        return D_STR_INTERP_ERROR_BUFFER_TOO_SMALL;
    }

    // calculate required length
    err = d_str_interp_length(_context,
                              _input,
                              &required_len);
    if (err != D_STR_INTERP_SUCCESS)
    {
        return err;
    }

    // check if buffer is large enough
    if (required_len >= _buffer_size)
    {
        return D_STR_INTERP_ERROR_BUFFER_TOO_SMALL;
    }

    // initialize
    pos       = 0;
    out_pos   = 0;
    input_len = strlen(_input);

    // process input string
    while (pos < input_len)
    {
        // check for a specifier match at this position
        spec_index = d_internal_interp_match_at(_context,
                                                _input,
                                                pos,
                                                input_len);
        if (spec_index >= 0)
        {
            // copy specifier value
            memcpy(&_buffer[out_pos],
                   _context->specifiers[spec_index].value,
                   _context->specifiers[spec_index].value_length);
            out_pos += _context->specifiers[spec_index].value_length;
            pos     += _context->specifiers[spec_index].name_length;

            continue;
        }

        // regular character
        _buffer[out_pos++] = _input[pos++];
    }

    // null terminate
    _buffer[out_pos] = '\0';

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_alloc
  Measures with d_str_interp_length, allocates the length and its NUL, and fills
the allocation with d_str_interp.
*/
enum dj_str_interp_error
d_str_interp_alloc(
    const struct dj_str_interp_context* _context,
    const char*                         _input,
    char**                              _result
)
{
    size_t              len;
    char*               buffer;
    enum dj_str_interp_error err;

    // validate parameters
    if ( (!_context) ||
         (!_input)   ||
         (!_result) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // calculate required length
    err = d_str_interp_length(_context,
                              _input,
                              &len);
    if (err != D_STR_INTERP_SUCCESS)
    {
        return err;
    }

    // allocate buffer
    buffer = malloc(len + 1);

    // check allocation
    if (!buffer)
    {
        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    // perform interpolation
    err = d_str_interp(_context,
                       buffer,
                       len + 1,
                       _input);

    // check for errors
    if (err != D_STR_INTERP_SUCCESS)
    {
        free(buffer);

        return err;
    }

    *_result = buffer;

    return D_STR_INTERP_SUCCESS;
}

/*
d_str_interp_quick
  A context made for the call, filled from the two arrays until either ends,
used once, and freed whatever the result.
*/
enum dj_str_interp_error
d_str_interp_quick(
    char*        _buffer,
    size_t       _buffer_size,
    const char*  _input,
    const char** _names,
    const char** _values
)
{
    struct dj_str_interp_context* context;
    size_t                      i;
    enum dj_str_interp_error     err;

    // validate parameters
    if ( (!_buffer) ||
         (!_input)  ||
         (!_names)  ||
         (!_values) )
    {
        return D_STR_INTERP_ERROR_NULL_PARAM;
    }

    // create context
    context = d_str_interp_context_new();
    if (!context)
    {
        return D_STR_INTERP_ERROR_ALLOCATION_FAILED;
    }

    // add all specifiers
    for (i = 0;
         ( (_names[i] != NULL) &&
           (_values[i] != NULL) );
         i++)
    {
        err = d_str_interp_add_specifier(context,
                                         _names[i],
                                         _values[i]);

        // check for errors
        if (err != D_STR_INTERP_SUCCESS)
        {
            d_str_interp_context_free(context);

            return err;
        }
    }

    // perform interpolation
    err = d_str_interp(context,
                       _buffer,
                       _buffer_size,
                       _input);

    d_str_interp_context_free(context);

    return err;
}

/*
d_str_interp_error_string
  A switch over the errors; any other value is "unknown error".
*/
const char*
d_str_interp_error_string(
    enum dj_str_interp_error _error
)
{
    switch (_error)
    {
        case D_STR_INTERP_SUCCESS:
            return "success";

        case D_STR_INTERP_ERROR_NULL_PARAM:
            return "null parameter";

        case D_STR_INTERP_ERROR_BUFFER_TOO_SMALL:
            return "buffer too small";

        case D_STR_INTERP_ERROR_SPECIFIER_NOT_FOUND:
            return "specifier not found";

        case D_STR_INTERP_ERROR_TOO_MANY_SPECIFIERS:
            return "too many specifiers";

        case D_STR_INTERP_ERROR_ALLOCATION_FAILED:
            return "memory allocation failed";

        default:
            return "unknown error";
    }
}
