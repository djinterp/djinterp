/*******************************************************************************
* djinterp [c][container]                                          text_buffer.c
*
*   The dj_text_buffer functions text_buffer.h declares: a growable char
* buffer, always NUL-terminated, in RESIZE mode (reallocated) or APPEND mode
* (overflow chunks, consolidated on demand), with constructors, capacity,
* append, prepend, insert, set, replace, remove and consume, access, search,
* comparison, conversion and destruction.
*
*
* path:      /src/djinterp/c/container/buffer/text_buffer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.11.13
*                                                            revised: 2026.11.04
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_sub,
                                                    // d_ckd_mul


// ----------------------------------------------------------------------------
// Creation
// ----------------------------------------------------------------------------

/*
d_text_buffer_new
  Creates a new text buffer with the specified initial capacity.

Parameter(s):
  _initial_capacity: the initial capacity in characters.
  _out:              receives the new buffer, or NULL on failure.
Return:
  D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT when _out is NULL,
  NO_MEMORY when an allocation is refused.
*/
dj_container_status_t d_text_buffer_new(
    size_t                  _initial_capacity,
    struct dj_text_buffer** _out
)
{
    struct dj_text_buffer* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out  = NULL;
    buffer = malloc(sizeof(struct dj_text_buffer));

    if (!buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    buffer->count    = 0;
    buffer->capacity = _initial_capacity;

    d_buffer_common_chunk_list_init(&buffer->chunks);

    if (_initial_capacity > 0)
    {
        buffer->data = calloc(_initial_capacity, sizeof(char));

        if (!buffer->data)
        {
            free(buffer);

            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }
    else
    {
        buffer->data = NULL;
    }

    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_default_capacity
  Creates a new text buffer using the default initial capacity.

Parameter(s):
  none.
  _out: receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_default_capacity(
    struct dj_text_buffer** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_text_buffer_new(D_BUFFER_DEFAULT_CAPACITY, _out);
}

/*
d_text_buffer_new_from_string
  Creates a new text buffer initialized from a null-terminated string.

Parameter(s):
  _string: the null-terminated string to use; must not be NULL.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_from_string(
    const char* _string,
    struct dj_text_buffer** _out
)
{
    dj_container_status_t status;
    struct dj_text_buffer* buffer;
    size_t                len;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_string)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    len    = strlen(_string);
    status = d_text_buffer_new(len + 1, &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(buffer->data, _string, len + 1);  // includes null
    buffer->count = len;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_from_string_n
  Creates a new text buffer initialized from the first N characters of a string.

Parameter(s):
  _string: the characters to copy; may be NULL only when _length is 0.
  _length: the number of characters to use from the input.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL, or _string is NULL with a nonzero _length;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_from_string_n(
    const char* _string,
    size_t      _length,
    struct dj_text_buffer** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // no characters: an empty buffer, whatever the pointer
    if (_length == 0)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    // a NULL source with characters claimed is an error
    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_text_buffer_new_from_buffer(_string, _length, _out);
}

/*
d_text_buffer_new_from_strings
  Creates a new text buffer by concatenating a list of strings.

Parameter(s):
  _count: the number of variadic string arguments that follow. ...: additional
          variadic arguments.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_from_strings(
    size_t _count,
    struct dj_text_buffer** _out,
    ...
)
{
    dj_container_status_t  status;
    struct dj_text_buffer* buffer;
    va_list                args;
    size_t                 total_length;
    const char*            cur;
    char*                  dst;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_count == 0)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    // first pass: compute total length
    total_length = 0;
    va_start(args, _out);
    for (size_t i = 0; i < _count; ++i)
    {
        cur = va_arg(args, const char*);
        if (cur)
        {
            total_length += strlen(cur);
        }
    }
    va_end(args);

    status = d_text_buffer_new(total_length + 1, &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy via pointer walk (avoids repeated strlen + strcat)
    dst = buffer->data;
    va_start(args, _out);
    for (size_t i = 0; i < _count; ++i)
    {
        cur = va_arg(args, const char*);
        if (cur)
        {
            size_t len = strlen(cur);
            d_memcpy(dst, cur, len);
            dst += len;
        }
    }
    va_end(args);

    *dst = '\0';
    buffer->count = total_length;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_from_buffer
  Creates a new text buffer holding a copy of _length characters.

Parameter(s):
  _buffer: the characters to copy; may be NULL only when _length is 0.
  _length: the number of characters to use from the input.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL, or _buffer is NULL with a nonzero _length;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_from_buffer(
    const char* _buffer,
    size_t      _length,
    struct dj_text_buffer** _out
)
{
    dj_container_status_t  status;
    struct dj_text_buffer* text_buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // no characters: an empty buffer, whatever the pointer
    if (_length == 0)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    // a NULL source with characters claimed is an error
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_new(_length + 1, &text_buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(text_buffer->data, _buffer, _length);
    text_buffer->data[_length] = '\0';
    text_buffer->count = _length;
    *_out = text_buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_copy
  Creates a new text buffer by copying another text buffer.

Parameter(s):
  _other: the source text buffer to copy from; must not be NULL.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _other or _out is NULL; NO_MEMORY if an allocation fails.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_copy(
    const struct dj_text_buffer* _other,
    struct dj_text_buffer**      _out
)
{
    dj_container_status_t  status;
    struct dj_text_buffer* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_new(_other->capacity, &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    if ( (_other->data) &&
         (_other->count > 0) )
    {
        d_memcpy(buffer->data, _other->data, _other->count);
        buffer->data[_other->count] = '\0';
        buffer->count = _other->count;
    }

    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_copy_range
  Creates a new text buffer by copying a range from another text buffer.

Parameter(s):
  _other: the source text buffer to copy from; must not be NULL.
  _start: the start index.
  _end:   the end index.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _other or _out is NULL; INDEX_RANGE if an index or a range
  is past the end; NO_MEMORY if an allocation fails. On a failure, *_out is
  NULL.
*/
dj_container_status_t d_text_buffer_new_copy_range(
    const struct dj_text_buffer* _other,
    dj_index                     _start,
    dj_index                     _end,
    struct dj_text_buffer**      _out
)
{
    dj_container_status_t status;
    struct dj_text_buffer* buffer;
    size_t                start_pos;
    size_t                end_pos;
    size_t                range_length;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_other->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    start_pos = D_NEG_IDX(_start, _other->count);
    end_pos   = D_NEG_IDX(_end, _other->count);

    if (start_pos >= _other->count || end_pos > _other->count ||
        start_pos >= end_pos)
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);

    range_length = end_pos - start_pos;
    status = d_text_buffer_new(range_length + 1, &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(buffer->data, _other->data + start_pos, range_length);
    buffer->data[range_length] = '\0';
    buffer->count = range_length;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_fill
  Creates a new text buffer filled with a repeated character.

Parameter(s):
  _length:    the number of characters to use from the input.
  _fill_char: parameter.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_fill(
    size_t _length,
    char   _fill_char,
    struct dj_text_buffer** _out
)
{
    dj_container_status_t  status;
    struct dj_text_buffer* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_length == 0)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    status = d_text_buffer_new(_length + 1, &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(buffer->data, _fill_char, _length);
    buffer->data[_length] = '\0';
    buffer->count = _length;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_formatted
  Creates a new text buffer initialized from formatted text.

Parameter(s):
  _format: printf-style format string; must not be NULL. ...: additional
           variadic arguments.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _format or _out is NULL; INDEX_RANGE if an index or a
  range is past the end; NO_MEMORY if an allocation fails. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_text_buffer_new_formatted(
    const char* _format,
    struct dj_text_buffer** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_text_buffer* buffer;
    va_list               args;
    va_list               args_copy;
    int                   required_size;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_format)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_start(args, _out);
    va_copy(args_copy, args);
    required_size = vsnprintf(NULL, 0, _format, args_copy);
    va_end(args_copy);

    if (required_size < 0)
    {
        va_end(args);
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_text_buffer_new((size_t)required_size + 1, &buffer);
    if (d_container_failed(status))
    {
        va_end(args);
        return status;
    }

    vsnprintf(buffer->data, buffer->capacity, _format, args);
    buffer->count = (size_t)required_size;
    va_end(args);
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// Capacity management
// ----------------------------------------------------------------------------

/*
d_text_buffer_ensure_capacity
  Ensures the buffer has at least the specified capacity.

Parameter(s):
  _buffer:            the text buffer to operate on; must not be NULL.
  _required_capacity: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_ensure_capacity(
    struct dj_text_buffer* _buffer,
    size_t                 _required_capacity
)
{
    char*  new_data;
    size_t new_capacity;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_buffer->capacity >= _required_capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // grow by doubling (fast for text workloads)
    new_capacity = _buffer->capacity;
    if (new_capacity == 0)
    {
        new_capacity = D_BUFFER_DEFAULT_CAPACITY;
    }

    while (new_capacity < _required_capacity)
    {
        //   a doubling that wraps would loop for ever at zero; past the
        // largest doubling, grow to exactly what is required
        if (d_ckd_mul(&new_capacity, new_capacity, 2))
        {
            new_capacity = _required_capacity;
        }
    }

    new_data = realloc(_buffer->data, new_capacity);
    if (!new_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    _buffer->data     = new_data;
    _buffer->capacity = new_capacity;
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_resize_to_fit
  Resizes the internal storage to fit the current contents.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_text_buffer_resize_to_fit(
    struct dj_text_buffer* _buffer
)
{
    char*  new_data;
    size_t new_capacity;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_buffer->count == 0)
    {
        if (_buffer->data)
        {
            free(_buffer->data);
            _buffer->data     = NULL;
            _buffer->capacity = 0;
        }
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // the count is below the capacity; a sum that wraps means a corrupt count
    if (d_ckd_add(&new_capacity, _buffer->count, 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    if (new_capacity == _buffer->capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    new_data = realloc(_buffer->data, new_capacity);
    if (!new_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    _buffer->data     = new_data;
    _buffer->capacity = new_capacity;
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_reserve
  Ensures the buffer has at least the requested additional capacity.

Parameter(s):
  _buffer:              the text buffer to operate on; must not be NULL.
  _additional_capacity: the additional capacity to reserve in characters.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_reserve(
    struct dj_text_buffer* _buffer,
    size_t                 _additional_capacity
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }
    else if (_additional_capacity == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_text_buffer_ensure_capacity(_buffer,
                                         _buffer->capacity +
                                         _additional_capacity);
}

// ----------------------------------------------------------------------------
// String operations (resize mode)
// ----------------------------------------------------------------------------

/*
d_text_buffer_append_string
  Appends a null-terminated string to the end of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to append; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK (an empty string appends nothing), or the failure:
  NULL_ARGUMENT, or NO_MEMORY when the buffer cannot grow.
*/
dj_container_status_t d_text_buffer_append_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{
    dj_container_status_t status;
    size_t                len;

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    len = strlen(_string);

    if (len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + len + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data + _buffer->count, _string, len);
    _buffer->count += len;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_string_n
  Appends data to the end of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
  _length: the number of characters to use from the input.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _string is NULL
  with a nonzero _length; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_append_string_n(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _length
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to add
    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data + _buffer->count, _string, _length);

    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_buffer
  Appends data to the end of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _data:   parameter.
  _length: the number of characters to use from the input.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is NULL
  with a nonzero _length; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_append_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to add
    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data + _buffer->count, _data, _length);

    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_char
  Appends data to the end of a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to operate on.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_append_char(
    struct dj_text_buffer* _buffer,
    char                   _character
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + 2);

    if (d_container_failed(status))
    {
        return status;
    }

    _buffer->data[_buffer->count++] = _character;
    _buffer->data[_buffer->count]   = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_chars
  Appends _count copies of a character to the end of a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to append.
  _count:     how many copies; 0 appends nothing.
Return:
  D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT, or NO_MEMORY when
  the buffer cannot grow.
*/
dj_container_status_t d_text_buffer_append_chars(
    struct dj_text_buffer* _buffer,
    char                   _character,
    size_t                 _count
)
{
    dj_container_status_t status;
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + _count + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(_buffer->data + _buffer->count, _character, _count);

    _buffer->count += _count;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_formatted
  Appends data to the end of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _format: printf-style format string. ...: additional variadic arguments.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_append_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
)
{
    dj_container_status_t status;
    va_list               args;
    va_list               args_copy;
    int                   required_size;

    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_start(args, _format);
    va_copy(args_copy, args);
    required_size = vsnprintf(NULL, 0, _format, args_copy);
    va_end(args_copy);

    if (required_size < 0)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + (size_t)required_size + 1);

    if (d_container_failed(status))
    {
        va_end(args);

        return status;
    }

    vsnprintf(_buffer->data + _buffer->count,
              _buffer->capacity - _buffer->count,
              _format, args);
    _buffer->count += (size_t)required_size;
    va_end(args);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_buffer_obj
  Appends data to the end of a text buffer.

Parameter(s):
  _destination: the destination buffer to write into; must not be NULL.
  _source:      the source text buffer to copy from.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _destination or _source is NULL;
  NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_append_buffer_obj(
    struct dj_text_buffer*       _destination,
    const struct dj_text_buffer* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to append
    if (!_source->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_text_buffer_append_buffer(_destination,
                                       _source->data,
                                       _source->count);
}

/*
d_text_buffer_prepend_string
  Prepends data to the beginning of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
  NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_prepend_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{
    dj_container_status_t status;
    size_t                len;

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    len = strlen(_string);
    if (len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + len + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_buffer->count > 0)
    {
        memmove(_buffer->data + len, _buffer->data, _buffer->count);
    }

    d_memcpy(_buffer->data, _string, len);
    _buffer->count += len;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_prepend_buffer
  Prepends data to the beginning of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _data:   parameter.
  _length: the number of characters to use from the input.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is NULL
  with a nonzero _length; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_prepend_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to add
    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_buffer->count > 0)
    {
        memmove(_buffer->data + _length, _buffer->data, _buffer->count);
    }

    d_memcpy(_buffer->data, _data, _length);

    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_prepend_char
  Prepends data to the beginning of a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to operate on.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_prepend_char(
    struct dj_text_buffer* _buffer,
    char                   _character
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + 2);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_buffer->count > 0)
    {
        memmove(_buffer->data + 1, _buffer->data, _buffer->count);
    }

    _buffer->data[0] = _character;
    _buffer->count++;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_insert_string
  Inserts data into a text buffer at a given index.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _index:  the index into the buffer.
  _string: the null-terminated string to use.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_insert_string(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _string
)
{
    dj_container_status_t status;
    size_t                insert_pos;
    size_t                len;

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    insert_pos = D_NEG_IDX(_index, _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    len = strlen(_string);
    if (len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + len + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    if (insert_pos < _buffer->count)
    {
        memmove(_buffer->data + insert_pos + len,
                _buffer->data + insert_pos,
                _buffer->count - insert_pos);
    }

    d_memcpy(_buffer->data + insert_pos, _string, len);
    _buffer->count += len;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_insert_buffer
  Inserts data into a text buffer at a given index.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _index:  the index into the buffer.
  _data:   parameter.
  _length: the number of characters to use from the input.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is NULL
  with a nonzero _length; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_insert_buffer(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _data,
    size_t                 _length
)
{
    dj_container_status_t status;
    size_t                insert_pos;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to add
    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    insert_pos = D_NEG_IDX(_index, _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    if (insert_pos < _buffer->count)
    {
        memmove(_buffer->data + insert_pos + _length,
                _buffer->data + insert_pos,
                _buffer->count - insert_pos);
    }

    d_memcpy(_buffer->data + insert_pos, _data, _length);
    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_insert_char
  Inserts data into a text buffer at a given index.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _index:     the index into the buffer.
  _character: the character to operate on.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE if an
  index or a range is past the end; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_insert_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
)
{
    dj_container_status_t status;
    size_t                insert_pos;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    insert_pos = D_NEG_IDX(_index, _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _buffer->count + 2);

    if (d_container_failed(status))
    {
        return status;
    }

    if (insert_pos < _buffer->count)
    {
        memmove(_buffer->data + insert_pos + 1,
                _buffer->data + insert_pos,
                _buffer->count - insert_pos);
    }

    _buffer->data[insert_pos] = _character;
    _buffer->count++;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// String operations (append mode)
// ----------------------------------------------------------------------------

/*
d_text_buffer_append_string_chunked
  Appends data using chunked storage without immediate consolidation.

Parameter(s):
  _buffer:         the text buffer to operate on; must not be NULL.
  _string:         the null-terminated string to use.
  _chunk_capacity: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_text_buffer_append_string_chunked(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _chunk_capacity
)
{
    size_t len;

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    len = strlen(_string);
    if (len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_buffer_common_append_data_chunked(&_buffer->chunks,
                                               sizeof(char),
                                               _string,
                                               len,
                                               _chunk_capacity);
}

/*
d_text_buffer_append_buffer_chunked
  Appends data using chunked storage without immediate consolidation.

Parameter(s):
  _buffer:         the text buffer to operate on; must not be NULL.
  _data:           parameter.
  _length:         the number of characters to use from the input.
  _chunk_capacity: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is NULL
  with a nonzero _length; INVALID_ARGUMENT if an argument is outside its
  domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_text_buffer_append_buffer_chunked(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length,
    size_t                 _chunk_capacity
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to add
    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_buffer_common_append_data_chunked(&_buffer->chunks,
                                               sizeof(char),
                                               _data,
                                               _length,
                                               _chunk_capacity);
}

/*
d_text_buffer_append_char_chunked
  Appends data using chunked storage without immediate consolidation.

Parameter(s):
  _buffer:         the text buffer to operate on; must not be NULL.
  _character:      the character to operate on.
  _chunk_capacity: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INVALID_ARGUMENT
  if an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_text_buffer_append_char_chunked(
    struct dj_text_buffer* _buffer,
    char                   _character,
    size_t                 _chunk_capacity
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_buffer_common_append_element_chunked(&_buffer->chunks,
                                                  sizeof(char),
                                                  &_character,
                                                  _chunk_capacity);
}

/*
d_text_buffer_append_formatted_chunked
  Appends data using chunked storage without immediate consolidation.

Parameter(s):
  _buffer:         the text buffer to operate on; must not be NULL.
  _chunk_capacity: parameter.
  _format:         printf-style format string. ...: additional variadic
                   arguments.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if an
  index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_text_buffer_append_formatted_chunked(
    struct dj_text_buffer* _buffer,
    size_t                 _chunk_capacity,
    const char*            _format,
    ...
)
{
    va_list               args;
    va_list               args_copy;
    int                   required_size;
    char*                 tmp;
    dj_container_status_t result;

    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_start(args, _format);
    va_copy(args_copy, args);
    required_size = vsnprintf(NULL, 0, _format, args_copy);
    va_end(args_copy);

    if (required_size < 0)
    {
        va_end(args);
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    tmp = malloc((size_t)required_size + 1);
    if (!tmp)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    vsnprintf(tmp, (size_t)required_size + 1, _format, args);
    va_end(args);

    result = d_buffer_common_append_data_chunked(&_buffer->chunks,
                                                 sizeof(char),
                                                 tmp,
                                                 (size_t)required_size,
                                                 _chunk_capacity);
    free(tmp);

    return result;
}

/*
d_text_buffer_consolidate
  Consolidates any chunked data into a single contiguous buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_consolidate(
    struct dj_text_buffer* _buffer
)
{
    dj_container_status_t status;
    size_t total;
    char* dst;
    struct dj_buffer_chunk* cur;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_buffer->chunks.chunk_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    total = _buffer->count + _buffer->chunks.total_count;

    // ensure space for all data + null terminator
    status = d_text_buffer_ensure_capacity(_buffer, total + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    // copy chunk data after the primary content
    dst = _buffer->data + _buffer->count;
    cur = _buffer->chunks.head;

    while (cur)
    {
        if (cur->count > 0)
        {
            d_memcpy(dst, cur->elements, cur->count);
            dst += cur->count;
        }
        cur = cur->next;
    }

    _buffer->count = total;
    _buffer->data[_buffer->count] = '\0';

    d_buffer_common_chunk_list_free(&_buffer->chunks);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_total_length
  Returns the total length including any chunked data.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
Return:
  The number of characters in the text buffer.
*/
size_t d_text_buffer_total_length(
    const struct dj_text_buffer* _buffer
)
{
    return (_buffer)
        ? (_buffer->count + _buffer->chunks.total_count)
        : 0;
}

/*
d_text_buffer_has_chunks
  Returns whether the buffer currently has chunked overflow data.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK if the buffer has overflow chunks; NO if not;
  NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_has_chunks(
    const struct dj_text_buffer* _buffer
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_buffer->chunks.chunk_count > 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

// ----------------------------------------------------------------------------
// Modification operations
// ----------------------------------------------------------------------------

/*
d_text_buffer_set_string
  Replaces the buffer contents with a null-terminated string.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _string is NULL;
  NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_set_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{
    dj_container_status_t status;
    size_t                len;

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    len = strlen(_string);

    status = d_text_buffer_ensure_capacity(_buffer, len + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data, _string, len + 1);
    _buffer->count = len;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_set_buffer
  Replaces the buffer contents with another text buffer's contents.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _data:   parameter.
  _length: the number of characters to use from the input.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL, or _data is NULL
  with a nonzero _length; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_text_buffer_set_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to copy: the text becomes empty
    if (_length == 0)
    {
        if (_buffer->data)
        {
            _buffer->data[0] = '\0';
        }

        _buffer->count = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_text_buffer_ensure_capacity(_buffer, _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data, _data, _length);
    _buffer->data[_length] = '\0';
    _buffer->count = _length;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_set_formatted
  Replaces the buffer contents with formatted text.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _format: printf-style format string. ...: additional variadic arguments.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _format is NULL;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_set_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
)
{
    dj_container_status_t status;
    va_list               args;
    va_list               args_copy;
    int                   required_size;

    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_start(args, _format);
    va_copy(args_copy, args);

    required_size = vsnprintf(NULL, 0, _format, args_copy);

    va_end(args_copy);

    if (required_size < 0)
    {
        va_end(args);
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_text_buffer_ensure_capacity(_buffer, (size_t)required_size + 1);

    if (d_container_failed(status))
    {
        va_end(args);
        return status;
    }

    vsnprintf(_buffer->data, _buffer->capacity, _format, args);
    _buffer->count = (size_t)required_size;
    va_end(args);
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_replace_char
  Replaces characters or substrings in a text buffer.

Parameter(s):
  _buffer:   the text buffer to operate on; must not be NULL.
  _old_char: parameter.
  _new_char: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_replace_char(
    struct dj_text_buffer* _buffer,
    char                   _old_char,
    char                   _new_char
)
{
    char*       p;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text, so there is nothing to replace
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // tight loop: single branch per byte
    p = _buffer->data;
    const char* end = p + _buffer->count;

    while (p < end)
    {
        if (*p == _old_char)
        {
            *p = _new_char;
        }

        ++p;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_replace_string
  Replaces characters or substrings in a text buffer.

Parameter(s):
  _buffer:     the text buffer to operate on; must not be NULL.
  _old_string: parameter.
  _new_string: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer, _old_string or _new_string
  is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
  a count does not fit.
*/
dj_container_status_t d_text_buffer_replace_string(
    struct dj_text_buffer* _buffer,
    const char*            _old_string,
    const char*            _new_string
)
{
    dj_container_status_t status;
    char*                 temp;
    char*                 rp;
    char*                 wp;
    char*                 fp;
    size_t                old_len;
    size_t                new_len;
    size_t                occurrences;
    size_t                new_size;
    size_t                tail;

    if ( (!_buffer) ||
         (!_old_string) ||
         (!_new_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text, so there is nothing to replace
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    old_len = strlen(_old_string);

    if (old_len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    new_len = strlen(_new_string);

    // count occurrences
    occurrences = 0;
    rp = _buffer->data;

    while ( (fp = strstr(rp, _old_string)) != NULL)
    {
        ++occurrences;
        rp = fp + old_len;
    }

    if (occurrences == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t added   = 0;
    size_t removed = 0;
    size_t bytes   = 0;

    //   the removed text is part of the buffer, so it fits and is at most the
    // count; the added text, the new size and its terminator may not fit
    if ( (d_ckd_mul(&added, occurrences, new_len))            ||
         (d_ckd_mul(&removed, occurrences, old_len))          ||
         (d_ckd_sub(&new_size, _buffer->count, removed))      ||
         (d_ckd_add(&new_size, new_size, added))              ||
         (d_ckd_add(&bytes, new_size, 1)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    temp = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    rp = _buffer->data;
    wp = temp;

    while ((fp = strstr(rp, _old_string)) != NULL)
    {
        size_t span = (size_t)(fp - rp);
        d_memcpy(wp, rp, span);
        wp += span;
        d_memcpy(wp, _new_string, new_len);
        wp += new_len;
        rp = fp + old_len;
    }

    // copy tail (including null)
    tail = (size_t)((_buffer->data + _buffer->count) - rp);
    d_memcpy(wp, rp, tail);
    wp[tail] = '\0';

    status = d_text_buffer_ensure_capacity(_buffer, new_size + 1);

    if (d_container_failed(status))
    {
        free(temp);
        return status;
    }

    d_memcpy(_buffer->data, temp, new_size + 1);

    _buffer->count = new_size;
    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_replace_range
  Replaces characters or substrings in a text buffer.

Parameter(s):
  _buffer:      the text buffer to operate on; must not be NULL.
  _start:       the start index.
  _end:         the end index.
  _replacement: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _replacement is NULL;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_replace_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end,
    const char*            _replacement
)
{
    dj_container_status_t status;
    size_t                start_pos;
    size_t                end_pos;
    size_t                range_length;
    size_t                rep_len;
    size_t                new_size;

    if ( (!_buffer) ||
         (!_replacement) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    start_pos = D_NEG_IDX(_start, _buffer->count);
    end_pos   = D_NEG_IDX(_end, _buffer->count);

    if ( (start_pos > _buffer->count) ||
         (end_pos > _buffer->count)   ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    range_length = end_pos - start_pos;
    rep_len  = strlen(_replacement);
    new_size = _buffer->count - range_length + rep_len;

    status = d_text_buffer_ensure_capacity(_buffer, new_size + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    if (end_pos < _buffer->count)
    {
        memmove(_buffer->data + start_pos + rep_len,
                _buffer->data + end_pos,
                _buffer->count - end_pos);
    }

    d_memcpy(_buffer->data + start_pos, _replacement, rep_len);
    _buffer->count = new_size;
    _buffer->data[_buffer->count] = '\0';
    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_remove_char
  Removes characters or ranges from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _index:  the index into the buffer.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE if
  _index is past the end, as every index into the empty text is.
*/
dj_container_status_t d_text_buffer_remove_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index
)
{
    size_t pos;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the empty text, with or without storage: no index is in range
    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    pos = D_NEG_IDX(_index, _buffer->count);

    if (pos >= _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (pos < _buffer->count - 1)
    {
        memmove(_buffer->data + pos,
                _buffer->data + pos + 1,
                _buffer->count - pos - 1);
    }

    _buffer->count--;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_remove_range
  Removes characters or ranges from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _start:  the start index.
  _end:    the end index.
Return:
  D_CONTAINER_STATUS_OK, an empty range removing nothing; NULL_ARGUMENT if
  _buffer is NULL; INDEX_RANGE if an index or a range is past the end, or
  _end is before _start.
*/
dj_container_status_t d_text_buffer_remove_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end
)
{
    size_t start_pos;
    size_t end_pos;
    size_t range_length;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    start_pos = D_NEG_IDX(_start, _buffer->count);
    end_pos   = D_NEG_IDX(_end, _buffer->count);

    if ( (start_pos > _buffer->count) ||
         (end_pos > _buffer->count)   ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    range_length = end_pos - start_pos;

    // an empty range removes nothing; a buffer without storage holds the
    // empty text, so only an empty range fits it
    if (range_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (end_pos < _buffer->count)
    {
        memmove(_buffer->data + start_pos,
                _buffer->data + end_pos,
                _buffer->count - end_pos);
    }

    _buffer->count -= range_length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_consume_front
  Removes _amount characters from the front of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _amount: how many characters to remove; 0 removes nothing.
Return:
  D_CONTAINER_STATUS_OK; TRUNCATED when fewer than _amount were there (all
  of them are removed); or the failure: NULL_ARGUMENT, or EMPTY when there
  was nothing to remove.
*/
dj_container_status_t d_text_buffer_consume_front(
    struct dj_text_buffer* _buffer,
    size_t                 _amount
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    if (_amount >= _buffer->count)
    {
        const bool short_of = (_amount > _buffer->count);

        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(short_of
                                     ? D_CONTAINER_STATUS_TRUNCATED
                                     : D_CONTAINER_STATUS_OK);
    }

    memmove(_buffer->data,
            _buffer->data + _amount,
            _buffer->count - _amount);
    _buffer->count -= _amount;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_consume_back
  Removes _amount characters from the back of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _amount: how many characters to remove; 0 removes nothing.
Return:
  D_CONTAINER_STATUS_OK; TRUNCATED when fewer than _amount were there (all
  of them are removed); or the failure: NULL_ARGUMENT, or EMPTY when there
  was nothing to remove.
*/
dj_container_status_t d_text_buffer_consume_back(
    struct dj_text_buffer* _buffer,
    size_t                 _amount
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    if (_amount >= _buffer->count)
    {
        const bool short_of = (_amount > _buffer->count);

        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(short_of
                                     ? D_CONTAINER_STATUS_TRUNCATED
                                     : D_CONTAINER_STATUS_OK);
    }

    _buffer->count -= _amount;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// Access operations
// ----------------------------------------------------------------------------

/*
d_text_buffer_get_char
  Gets a character from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _index:  the index into the buffer.
Return:
  The character at the requested index, or '\0' on failure.
*/
char d_text_buffer_get_char(
    const struct dj_text_buffer* _buffer,
    dj_index                     _index
)
{
    size_t pos;

    if ( (!_buffer)       ||
         (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return '\0';
    }

    pos = D_NEG_IDX(_index, _buffer->count);

    if (pos >= _buffer->count)
    {
        return '\0';
    }

    return _buffer->data[pos];
}

/*
d_text_buffer_set_char
  Sets a character in a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _index:     the index into the buffer.
  _character: the character to operate on.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INDEX_RANGE if an
  index or a range is past the end.
*/
dj_container_status_t d_text_buffer_set_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
)
{
    size_t pos;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no text: no index is in range
    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    pos = D_NEG_IDX(_index, _buffer->count);

    if (pos >= _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    _buffer->data[pos] = _character;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_get_string
  Returns a pointer to the internal null-terminated string.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the internal null-terminated
  string; NULL_ARGUMENT if _buffer or _out is NULL; EMPTY if there is no
  element to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_get_string(
    const struct dj_text_buffer* _buffer,
    char**                       _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage has no string to point at
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = _buffer->data;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_get_range_string
  Creates a newly allocated string containing a range of characters.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _start:  the start index.
  _end:    the end index.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new null-terminated
  string for the requested range ("" for an empty one); NULL_ARGUMENT if
  _buffer or _out is NULL; INDEX_RANGE if an index or a range is past the
  end, or _end is before _start; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_get_range_string(
    const struct dj_text_buffer* _buffer,
    dj_index                     _start,
    dj_index                     _end,
    char**                       _out
)
{
    size_t start_pos;
    size_t end_pos;
    size_t range_length;
    char*  result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    start_pos = D_NEG_IDX(_start, _buffer->count);
    end_pos   = D_NEG_IDX(_end, _buffer->count);

    if ( (start_pos > _buffer->count) ||
         (end_pos > _buffer->count) ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    range_length = end_pos - start_pos;

    size_t bytes = 0;

    // the range is within the count; a sum that wraps means a corrupt count
    if (d_ckd_add(&bytes, range_length, 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // a buffer without storage holds the empty text; an empty range gives ""
    if (range_length > 0)
    {
        d_memcpy(result, _buffer->data + start_pos, range_length);
    }

    result[range_length] = '\0';

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// Search operations
// ----------------------------------------------------------------------------

/*
d_text_buffer_find_char
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to operate on.
  _out:       receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_text_buffer_find_char(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    size_t*                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // use memchr for speed
    const char* p = (const char*)memchr(_buffer->data,
                                        (unsigned char)_character,
                                        _buffer->count);

    if (!p)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(p - _buffer->data);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_find_char_from
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to operate on.
  _start:     the start index.
  _out:       receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_text_buffer_find_char_from(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    dj_index                     _start,
    size_t*                      _out
)
{
    size_t start_pos;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    start_pos = D_NEG_IDX(_start, _buffer->count);

    if (start_pos >= _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const char* p = (const char*)memchr(_buffer->data + start_pos,
                                        (unsigned char)_character,
                                        _buffer->count - start_pos);

    if (!p)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(p - _buffer->data);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_find_string
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
  _out:    receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer, _string or _out is NULL. On a failure or NO,
  *_out is 0.
*/
dj_container_status_t d_text_buffer_find_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    size_t*                      _out
)
{
    char* fp;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    fp = strstr(_buffer->data, _string);

    if (!fp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(fp - _buffer->data);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_find_string_from
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
  _start:  the start index.
  _out:    receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer, _string or _out is NULL. On a failure or NO,
  *_out is 0.
*/
dj_container_status_t d_text_buffer_find_string_from(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    dj_index                     _start,
    size_t*                      _out
)
{
    size_t start_pos;
    char*  fp;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    start_pos = D_NEG_IDX(_start, _buffer->count);

    if (start_pos >= _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    fp = strstr(_buffer->data + start_pos, _string);

    if (!fp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(fp - _buffer->data);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_find_last_char
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; must not be NULL.
  _character: the character to operate on.
  _out:       receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer or _out is NULL. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_text_buffer_find_last_char(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    size_t*                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // scan backwards
    const char* p = _buffer->data + _buffer->count;

    while (p-- > _buffer->data)
    {
        if (*p == _character)
        {
            *_out = (size_t)(p - _buffer->data);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_find_last_string
  Finds a character or substring in a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use.
  _out:    receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the match; NO if not found;
  NULL_ARGUMENT if _buffer, _string or _out is NULL. On a failure or NO,
  *_out is 0.
*/
dj_container_status_t d_text_buffer_find_last_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    size_t*                      _out
)
{
    char*  fp;
    char*  last_found;
    size_t slen;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    slen = strlen(_string);

    if (slen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    last_found = NULL;
    fp = _buffer->data;

    while ((fp = strstr(fp, _string)) != NULL)
    {
        last_found = fp;
        ++fp;
    }

    if (!last_found)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(last_found - _buffer->data);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_contains_char
  Checks whether a text buffer contains a character or substring.

Parameter(s):
  _buffer:    the text buffer to operate on.
  _character: the character to operate on.
Return:
  D_CONTAINER_STATUS_OK if the character is in the text; NO if not;
  NULL_ARGUMENT if a required pointer is NULL.
*/
dj_container_status_t d_text_buffer_contains_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
)
{
    size_t found_index;

    return d_text_buffer_find_char(_buffer, _character, &found_index);
}

/*
d_text_buffer_contains_string
  Checks whether a text buffer contains a character or substring.

Parameter(s):
  _buffer: the text buffer to operate on.
  _string: the null-terminated string to use.
Return:
  D_CONTAINER_STATUS_OK if the string is in the text; NO if not;
  NULL_ARGUMENT if a required pointer is NULL.
*/
dj_container_status_t d_text_buffer_contains_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    size_t found_index;

    return d_text_buffer_find_string(_buffer, _string, &found_index);
}

/*
d_text_buffer_starts_with
  Checks whether a text buffer starts with a given string.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _prefix: parameter.
Return:
  D_CONTAINER_STATUS_OK if the text starts with _prefix; NO if not;
  NULL_ARGUMENT if _buffer or _prefix is NULL.
*/
dj_container_status_t d_text_buffer_starts_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _prefix
)
{
    size_t plen;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }


    if (!_prefix)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    plen = strlen(_prefix);

    if (plen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // every text starts with the empty string, even with no storage
    if (plen == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of((memcmp(_buffer->data, _prefix, plen) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_ends_with
  Checks whether a text buffer ends with a given string.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _suffix: parameter.
Return:
  D_CONTAINER_STATUS_OK if the text ends with _suffix; NO if not;
  NULL_ARGUMENT if _buffer or _suffix is NULL.
*/
dj_container_status_t d_text_buffer_ends_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _suffix
)
{
    size_t slen;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }


    if (!_suffix)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    slen = strlen(_suffix);

    if (slen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // every text ends with the empty string, even with no storage
    if (slen == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of((memcmp(_buffer->data + _buffer->count - slen, _suffix, slen) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_count_char
  Counts occurrences of a character or substring in a text buffer.

Parameter(s):
  _buffer:    the text buffer to operate on; may be NULL.
  _character: the character to operate on.
Return:
  A size value result.
*/
size_t d_text_buffer_count_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
)
{
    size_t      count;

    if ( (!_buffer) ||
         (!_buffer->data) )
    {
        return 0;
    }

    count = 0;
    const char* p   = _buffer->data;
    const char* end = p + _buffer->count;

    while (p < end)
    {
        p = (const char*)memchr(p,
                                (unsigned char)_character,
                                (size_t)(end - p));
        if (!p)
        {
            break;
        }

        ++count;
        ++p;
    }

    return count;
}

/*
d_text_buffer_count_string
  Counts occurrences of a character or substring in a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
  _string: the null-terminated string to use.
Return:
  A size value result.
*/
size_t d_text_buffer_count_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    size_t slen;
    size_t count;
    char*  p;

    if ( (!_buffer)       ||
         (!_buffer->data) ||
         (!_string) )
    {
        return 0;
    }

    slen = strlen(_string);

    if ( (slen == 0) ||
         (slen > _buffer->count) )
    {
        return 0;
    }

    count = 0;
    p = _buffer->data;

    while ((p = strstr(p, _string)) != NULL)
    {
        ++count;
        p += slen;
    }

    return count;
}

// ----------------------------------------------------------------------------
// Comparison operations
// ----------------------------------------------------------------------------

/*
d_text_buffer_compare
  Compares two buffers or a buffer and a string.

Parameter(s):
  _buffer1: parameter; must not be NULL.
  _buffer2: parameter; must not be NULL.
Return:
  A comparison result: negative, zero, or positive.
*/
int d_text_buffer_compare(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2
)
{
    if ( (!_buffer1) &&
         (!_buffer2) )
    {
        return  0;
    }

    if (!_buffer1)
    {
        return -1;
    }

    if (!_buffer2)
    {
        return  1;
    }

    if ( (!_buffer1->data) &&
         (!_buffer2->data) )
    {
        return 0;
    }

    if (!_buffer1->data)
    {
        return -1;
    }

    if (!_buffer2->data)
    {
        return  1;
    }

    return strcmp(_buffer1->data, _buffer2->data);
}

/*
d_text_buffer_compare_string
  Compares two buffers or a buffer and a string.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _string: the null-terminated string to use; must not be NULL.
Return:
  A comparison result: negative, zero, or positive.
*/
int d_text_buffer_compare_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    if ( (!_buffer) &&
         (!_string) )
    {
        return  0;
    }

    if (!_buffer)
    {
        return -1;
    }

    if (!_string)
    {
        return  1;
    }

    if (!_buffer->data)
    {
        return -1;
    }

    return strcmp(_buffer->data, _string);
}

/*
d_text_buffer_compare_n
  Compares two buffers or a buffer and a string.

Parameter(s):
  _buffer1: parameter; must not be NULL.
  _buffer2: parameter; must not be NULL.
  _n:       parameter.
Return:
  A comparison result: negative, zero, or positive.
*/
int d_text_buffer_compare_n(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2,
    size_t                       _n
)
{
    if ( (!_buffer1) &&
         (!_buffer2) )
    {
        return  0;
    }

    if (!_buffer1)
    {
        return -1;
    }

    if (!_buffer2)
    {
        return  1;
    }

    if ( (!_buffer1->data) &&
         (!_buffer2->data) )
    {
        return 0;
    }

    if (!_buffer1->data)
    {
        return -1;
    }

    if (!_buffer2->data)
    {
        return  1;
    }

    return strncmp(_buffer1->data, _buffer2->data, _n);
}

/*
d_text_buffer_equals
  Checks whether two buffers hold the same text.

Parameter(s):
  _buffer1: a text buffer; may be NULL.
  _buffer2: a text buffer; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if they hold the same text, or are both NULL; NO
  otherwise. As d_text_buffer_compare orders them, NULL equals only NULL.
*/
dj_container_status_t d_text_buffer_equals(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2
)
{
    // NULL is allowed, as d_text_buffer_compare orders it: equal only to
    // NULL. Fast path: length mismatch
    if ( (_buffer1) &&
         (_buffer2) &&
         (_buffer1->count != _buffer2->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    return d_container_status_of((d_text_buffer_compare(_buffer1, _buffer2) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_equals_string
  Checks whether a buffer holds the given string.

Parameter(s):
  _buffer: the text buffer; may be NULL.
  _string: the null-terminated string; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the buffer holds the string, or both are NULL;
  NO otherwise, as d_text_buffer_compare_string orders them.
*/
dj_container_status_t d_text_buffer_equals_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    // NULL is allowed, as d_text_buffer_compare_string orders it
    return d_container_status_of(
               (d_text_buffer_compare_string(_buffer, _string) == 0)
                   ? D_CONTAINER_STATUS_OK
                   : D_CONTAINER_STATUS_NO);
}

// ----------------------------------------------------------------------------
// Text processing
// ----------------------------------------------------------------------------

/*
d_text_buffer_trim_whitespace
  Trims characters from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_trim_whitespace(
    struct dj_text_buffer* _buffer
)
{
    size_t start;
    size_t end;
    size_t new_length;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (_buffer->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    start = 0;

    while ( (start < _buffer->count) &&
            (isspace((unsigned char)_buffer->data[start])) )
    {
        ++start;
    }

    if (start == _buffer->count)
    {
        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    end = _buffer->count - 1;

    while ( (end > start) &&
            (isspace((unsigned char)_buffer->data[end])) )
    {
        --end;
    }

    new_length = end - start + 1;

    if (start > 0)
    {
        memmove(_buffer->data, _buffer->data + start, new_length);
    }

    _buffer->count = new_length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_trim_front
  Trims characters from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_trim_front(
    struct dj_text_buffer* _buffer
)
{
    size_t start;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no storage or no text: nothing to change
    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    start = 0;

    while ( (start < _buffer->count) &&
            (isspace((unsigned char)_buffer->data[start])) )
    {
        ++start;
    }

    if (start == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (start == _buffer->count)
    {
        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    memmove(_buffer->data, _buffer->data + start, _buffer->count - start);
    _buffer->count -= start;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_trim_back
  Trims characters from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_trim_back(
    struct dj_text_buffer* _buffer
)
{
    size_t end;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no storage or no text: nothing to change
    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    end = _buffer->count;

    while ( (end > 0) &&
            (isspace((unsigned char)_buffer->data[end - 1])) )
    {
        --end;
    }

    _buffer->count = end;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_trim_chars
  Trims characters from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _chars:  the set of characters to match.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _chars is NULL.
*/
dj_container_status_t d_text_buffer_trim_chars(
    struct dj_text_buffer* _buffer,
    const char*            _chars
)
{
    size_t start;
    size_t end;
    size_t new_length;

    if ( (!_buffer) ||
         (!_chars) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no storage or no text: nothing to change
    if ( (!_buffer->data) ||
         (_buffer->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    start = 0;
    while ( (start < _buffer->count) &&
            (strchr(_chars, _buffer->data[start]) != NULL) )
    {
        ++start;
    }

    if (start == _buffer->count)
    {
        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    end = _buffer->count - 1;

    while ( (end > start) &&
            (strchr(_chars, _buffer->data[end]) != NULL) )
    {
        --end;
    }

    new_length = end - start + 1;

    if (start > 0)
    {
        memmove(_buffer->data, _buffer->data + start, new_length);
    }

    _buffer->count = new_length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_to_upper
  Converts buffer contents to uppercase.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_to_upper(
    struct dj_text_buffer* _buffer
)
{
    char*       p;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    p = _buffer->data;
    const char* end = (p + _buffer->count);

    while (p < end)
    {
        *p = (char)toupper((unsigned char)*p);
        ++p;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_to_lower
  Converts buffer contents to lowercase.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_to_lower(
    struct dj_text_buffer* _buffer
)
{
    char*       p;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    p = _buffer->data;
    const char* end = (p + _buffer->count);

    while (p < end)
    {
        *p = (char)tolower((unsigned char)*p);
        ++p;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_reverse
  Reverses buffer contents in-place.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_reverse(
    struct dj_text_buffer* _buffer
)
{
    char* lo;
    char* hi;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no storage, or one character or none: already reversed
    if ( (!_buffer->data) ||
         (_buffer->count <= 1) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    lo = _buffer->data;
    hi = _buffer->data + _buffer->count - 1;

    while (lo < hi)
    {
        char t = *lo;

        *lo++ = *hi;
        *hi-- = t;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_pad_left
  Pads a text buffer with a character.

Parameter(s):
  _buffer:   the text buffer to operate on; must not be NULL.
  _width:    parameter.
  _pad_char: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_pad_left(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
)
{
    dj_container_status_t status;
    size_t                pad;
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }
    else if (_buffer->count >= _width)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    pad = _width - _buffer->count;

    status = d_text_buffer_ensure_capacity(_buffer, _width + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    memmove(_buffer->data + pad, _buffer->data, _buffer->count);
    d_memset(_buffer->data, _pad_char, pad);
    _buffer->count = _width;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_pad_right
  Pads a text buffer with a character.

Parameter(s):
  _buffer:   the text buffer to operate on; must not be NULL.
  _width:    parameter.
  _pad_char: parameter.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_text_buffer_pad_right(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
)
{
    dj_container_status_t status;
    size_t                pad;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }
    else if (_buffer->count >= _width)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    pad = (_width - _buffer->count);

    status = d_text_buffer_ensure_capacity(_buffer, _width + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(_buffer->data + _buffer->count, _pad_char, pad);
    _buffer->count = _width;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// Filter
// ----------------------------------------------------------------------------

/*
d_text_buffer_filter
  Filters characters according to a filter chain.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _chain:  the filter chain each character is tested against.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _buffer, _chain or _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_filter(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
)
{
    dj_container_status_t status;
    void*                 out_data  = NULL;
    size_t                out_count = 0;

    struct dj_text_buffer* result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_chain)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_buffer_common_filter(_buffer->data, _buffer->count, sizeof(char), _chain, &out_data, &out_count);

    if (d_container_failed(status))
    {
        return status;
    }

    // wrap in a text_buffer
    status = d_text_buffer_new(out_count + 1, &result);

    if (d_container_failed(status))
    {
        free(out_data);

        return status;
    }

    if ( (out_count > 0) &&
         (out_data) )
    {
        d_memcpy(result->data, out_data, out_count);
        result->count = out_count;
        result->data[result->count] = '\0';
    }

    free(out_data);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_filter_in_place
  Filters characters in place according to a filter chain.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _chain:  the filter chain each character is tested against.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer or _chain is NULL;
  INVALID_ARGUMENT if an argument is outside its domain.
*/
dj_container_status_t d_text_buffer_filter_in_place(
    struct dj_text_buffer*        _buffer,
    const struct dj_filter_chain* _chain
)
{
    dj_container_status_t status;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_chain)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_buffer_common_filter_in_place(_buffer->data, &_buffer->count, sizeof(char), _chain);

    if (d_container_failed(status))
    {
        return status;
    }

    // re-null-terminate
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_filter_indices
  Collects the indices of the characters that satisfy a filter chain.

Parameter(s):
  _buffer:      the text buffer to operate on; must not be NULL.
  _chain:       the filter chain each character is tested against.
  _out_indices: receives the allocated array of matching indices.
  _out_count:   receives the number of matching indices.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _buffer is NULL; INVALID_ARGUMENT
  if an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_text_buffer_filter_indices(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    dj_index**                    _out_indices,
    size_t*                       _out_count
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage has a count of 0, which matches nothing
    return d_buffer_common_filter_indices(_buffer->data,
                                          _buffer->count,
                                          sizeof(char),
                                          _chain,
                                          _out_indices,
                                          _out_count);
}

/*
d_text_buffer_count_matching
  Counts the characters in a text buffer that satisfy a filter chain.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
  _chain:  the filter chain each character is tested against.
Return:
  A size value result.
*/
size_t d_text_buffer_count_matching(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain
)
{
    return ( (_buffer)       &&
             (_buffer->data) &&
             (_chain) )
        ? d_buffer_common_count_matching(_buffer->data,
                                         _buffer->count,
                                         sizeof(char),
                                         _chain)
        : 0;
}

/*
d_text_buffer_filter_chunked
  Filters characters, including those in overflow chunks, according to a
filter chain.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _chain:  the filter chain each character is tested against.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new text buffer;
  NULL_ARGUMENT if _buffer, _chain or _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_filter_chunked(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
)
{
    dj_container_status_t status;
    void*                 out_data  = NULL;
    size_t                out_count = 0;

    struct dj_text_buffer* result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_buffer) ||
         (!_chain) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_buffer_common_filter_chunked(_buffer->data, _buffer->count, sizeof(char), &_buffer->chunks, _chain, &out_data, &out_count);

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_text_buffer_new(out_count + 1, &result);

    if (d_container_failed(status))
    {
        free(out_data);

        return status;
    }

    if ( (out_count > 0) &&
         (out_data) )
    {
        d_memcpy(result->data, out_data, out_count);
        result->count = out_count;
        result->data[result->count] = '\0';
    }

    free(out_data);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// ----------------------------------------------------------------------------
// Utility
// ----------------------------------------------------------------------------

/*
d_text_buffer_clear
  Clears the contents of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on.
Return:
  none.
*/
void d_text_buffer_clear(
    struct dj_text_buffer* _buffer
)
{
    if ( (_buffer) &&
         (_buffer->data) )
    {
        _buffer->count   = 0;
        _buffer->data[0] = '\0';
    }

    return;
}

/*
d_text_buffer_is_empty
  Returns whether the text buffer is empty.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the buffer holds no text (or has no storage); NO
  if not; NULL_ARGUMENT if _buffer is NULL.
*/
dj_container_status_t d_text_buffer_is_empty(
    const struct dj_text_buffer* _buffer
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text
    return d_container_status_of(( (!_buffer->data) ||
                                   (_buffer->count == 0) )
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_length
  Returns the number of characters in the text buffer.

Parameter(s):
  _buffer: the text buffer to operate on.
Return:
  The number of characters in the text buffer.
*/
size_t d_text_buffer_length(
    const struct dj_text_buffer* _buffer
)
{
    return _buffer
        ? _buffer->count
        : 0;
}

/*
d_text_buffer_capacity
  Returns the capacity of the text buffer in characters.

Parameter(s):
  _buffer: the text buffer to operate on.
Return:
  The capacity of the text buffer in characters.
*/
size_t d_text_buffer_capacity(
    const struct dj_text_buffer* _buffer
)
{
    return _buffer
        ? _buffer->capacity
        : 0;
}

/*
d_text_buffer_utilization
  Returns the utilization ratio (count divided by capacity).

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
Return:
  The utilization ratio (count divided by capacity).
*/
double d_text_buffer_utilization(
    const struct dj_text_buffer* _buffer
)
{
    return ( (_buffer) &&
             (_buffer->capacity != 0) )
        ? ( (double)_buffer->count / (double)_buffer->capacity)
        : 0.0;
}

/*
d_text_buffer_hash
  Computes a hash of a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
Return:
  A hash value for the buffer contents.
*/
size_t d_text_buffer_hash(
    const struct dj_text_buffer* _buffer
)
{
    size_t hash;

    if ( (!_buffer) ||
         (!_buffer->data) )
    {
        return 0;
    }

    // FNV-1a
    hash = 14695981039346656037ULL;
    const unsigned char* p   = (const unsigned char*)_buffer->data;
    const unsigned char* end = (p + _buffer->count);

    while (p < end)
    {
        hash ^= (size_t)*p++;
        hash *= 1099511628211ULL;
    }

    return hash;
}

// ----------------------------------------------------------------------------
// Conversion
// ----------------------------------------------------------------------------

/*
d_text_buffer_to_cstring
  Creates a newly allocated null-terminated string from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new null-terminated
  string; NULL_ARGUMENT if _buffer or _out is NULL; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit. On
  a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_to_cstring(
    const struct dj_text_buffer* _buffer,
    char**                       _out
)
{
    char* result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t bytes = 0;

    // the count is below the capacity; a sum that wraps means a corrupt count
    if (d_ckd_add(&bytes, _buffer->count, 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // a buffer without storage gives the empty string
    if (_buffer->count > 0)
    {
        d_memcpy(result, _buffer->data, _buffer->count);
    }

    result[_buffer->count] = '\0';

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_copy_to_buffer
  Copies buffer contents into a destination character buffer.

Parameter(s):
  _source:           the source text buffer to copy from; must not be NULL.
  _destination:      the destination buffer to write into.
  _destination_size: the size of the destination buffer in bytes.
Return:
  D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _source or _destination is NULL;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_text_buffer_copy_to_buffer(
    const struct dj_text_buffer* _source,
    char*                        _destination,
    size_t                       _destination_size
)
{
    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_destination)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no room even for the terminator
    if (_destination_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (_source->count + 1 > _destination_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // a buffer without storage copies the empty string
    if (_source->count > 0)
    {
        d_memcpy(_destination, _source->data, _source->count);
    }
    _destination[_source->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_copy_to_buffer_n
  Copies buffer contents into a destination character buffer.

Parameter(s):
  _source:           the source text buffer to copy from; may be NULL.
  _destination:      the destination buffer to write into.
  _destination_size: the size of the destination buffer in bytes.
  _max_chars:        the maximum number of characters to copy.
Return:
  The number of characters copied.
*/
size_t d_text_buffer_copy_to_buffer_n(
    const struct dj_text_buffer* _source,
    char*                        _destination,
    size_t                       _destination_size,
    size_t                       _max_chars
)
{
    size_t copy_count;

    if ( (!_source)       ||
         (!_source->data) ||
         (!_destination)  ||
         (_destination_size == 0) )
    {
        return 0;
    }

    copy_count = _source->count;

    // the cap on characters
    if (copy_count > _max_chars)
    {
        copy_count = _max_chars;
    }

    //   and, separately, the room in the destination, less its terminator:
    // as an else to the cap above, a capped count larger than the
    // destination was written past it
    if (copy_count >= _destination_size)
    {
        copy_count = _destination_size - 1;
    }

    d_memcpy(_destination, _source->data, copy_count);
    _destination[copy_count] = '\0';

    return copy_count;
}

/*
d_text_buffer_to_d_string
  Creates a newly allocated dj_string from a text buffer.

Parameter(s):
  _buffer: the text buffer to operate on; must not be NULL.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new dj_string;
  NULL_ARGUMENT if _buffer or _out is NULL; NO_MEMORY if an allocation fails.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_text_buffer_to_d_string(
    const struct dj_text_buffer* _buffer,
    struct dj_string**           _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds the empty text
    *_out = (_buffer->data)
            ? d_string_new_from_buffer(_buffer->data, _buffer->count)
            : d_string_new();

    return d_container_status_of((*_out)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO_MEMORY);
}

// ----------------------------------------------------------------------------
// Memory management
// ----------------------------------------------------------------------------

/*
d_text_buffer_free
  Frees a text buffer and all associated memory.

Parameter(s):
  _buffer: the text buffer to operate on; may be NULL.
Return:
  none.
*/
void d_text_buffer_free(
    struct dj_text_buffer* _buffer
)
{
    if (!_buffer)
    {
        return;
    }

    // free overflow chunks first
    d_buffer_common_chunk_list_free(&_buffer->chunks);

    if (_buffer->data)
    {
        free(_buffer->data);
    }

    free(_buffer);

    return;
}
