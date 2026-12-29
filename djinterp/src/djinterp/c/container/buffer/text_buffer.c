/*******************************************************************************
* djinterp [container]                                             text_buffer.c
*
*   The dj_text_buffer functions text_buffer.h declares: a growable char
* buffer, always NUL-terminated, in RESIZE mode (reallocated) or APPEND mode
* (overflow chunks, consolidated on demand), with constructors, capacity,
* append, prepend, insert, set, replace, remove and consume, access, search,
* comparison, conversion and destruction.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/buffer/text_buffer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.11.13
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"  // corresponding header
// djinterp
#include "../container_internal.h"  // d_internal_container_put
#include "../../../../../inc/djinterp/c/dckdint.h"     // d_ckd_add, d_ckd_sub,
                                                       // d_ckd_mul
#include "../../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_bytes
#include "../../../../../inc/djinterp/c/dio.h"         // d_vformat_length


//==============================================================================
// 1.  TEXT BUFFER
//==============================================================================

// 1.0    internal
//------------------------------------------------------------------------------
/**
 * @brief Finds where a word first occurs in a text. Both are read by their
 *        lengths, so a zero in them is a character like the others.
 *
 * @param[in] _text    the text; may be NULL only when _count is 0.
 * @param[in] _count   its length.
 * @param[in] _word    the word looked for.
 * @param[in] _length  its length; an empty word is at the text's start.
 * @return where the word starts, or NULL if it isn't there.
 */
static
const char*
d_internal_text_buffer_find(
    const char* _text,
    size_t      _count,
    const char* _word,
    size_t      _length
)
{
    if (_length == 0)
    {
        return _text;
    }

    while (_length <= _count)
    {
        // the word's first character, where the rest of it still fits
        const char* const at = (const char*)memchr(_text,
                                                   (unsigned char)_word[0],
                                                   _count - _length + 1);

        if (!at)
        {
            return NULL;
        }

        if (memcmp(at,
                   _word,
                   _length) == 0)
        {
            return at;
        }

        _count -= (size_t)(at - _text) + 1;
        _text   = at + 1;
    }

    return NULL;
}

/**
 * @brief Compares two texts by their characters, then by their lengths. Both
 *        are read by their lengths, so a zero in them is a character like the
 *        others.
 *
 * @param[in] _a        the first text; may be NULL only when _a_count is 0.
 * @param[in] _a_count  its length.
 * @param[in] _b        the second text; may be NULL only when _b_count is 0.
 * @param[in] _b_count  its length.
 * @return negative, zero, or positive.
 */
static
int
d_internal_text_buffer_compare(
    const char* _a,
    size_t      _a_count,
    const char* _b,
    size_t      _b_count
)
{
    const size_t shared = (_a_count < _b_count) ? _a_count : _b_count;
    const int    order  = (shared > 0)
                          ? memcmp(_a,
                                   _b,
                                   shared)
                          : 0;

    if (order != 0)
    {
        return order;
    }

    return (_a_count > _b_count) - (_a_count < _b_count);
}

// 1.1    creation
//------------------------------------------------------------------------------
/*
d_text_buffer_new
  Creates a new text buffer with the specified initial capacity.
*/
dj_container_status_t
d_text_buffer_new(
    size_t                  _initial_capacity,
    struct dj_text_buffer** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out  = NULL;
    struct dj_text_buffer* buffer = malloc(sizeof(struct dj_text_buffer));

    if (!buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    buffer->count    = 0;
    buffer->capacity = _initial_capacity;

    d_buffer_common_chunk_list_init(&buffer->chunks);

    if (_initial_capacity > 0)
    {
        buffer->data = calloc(_initial_capacity,
                              sizeof(char));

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
*/
dj_container_status_t
d_text_buffer_new_default_capacity(
    struct dj_text_buffer** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_text_buffer_new(D_BUFFER_DEFAULT_CAPACITY,
                             _out);
}

/*
d_text_buffer_new_from_string
  Creates a new text buffer initialized from a null-terminated string.
*/
dj_container_status_t
d_text_buffer_new_from_string(
    const char*             _string,
    struct dj_text_buffer** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_string)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    size_t len = strlen(_string);

    struct dj_text_buffer* buffer = NULL;

    dj_container_status_t status = d_text_buffer_new(len + 1,
                                                     &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(buffer->data,
             _string,
             len + 1);  // includes null
    buffer->count = len;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_from_string_n
  Creates a new text buffer initialized from the first N characters of a string.
*/
dj_container_status_t
d_text_buffer_new_from_string_n(
    const char*             _string,
    size_t                  _length,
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

    return d_text_buffer_new_from_buffer(_string,
                                         _length,
                                         _out);
}

/*
d_text_buffer_new_from_strings
  Creates a new text buffer by concatenating a list of strings.
*/
dj_container_status_t
d_text_buffer_new_from_strings(
    size_t                  _count,
    struct dj_text_buffer** _out,
    ...
)
{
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

    va_list args;

    va_start(args,
             _out);

    const char* cur          = NULL;
    size_t      total_length = 0;

    for (size_t i = 0; i < _count; ++i)
    {
        cur = va_arg(args,
                     const char*);
        if (cur)
        {
            total_length += strlen(cur);
        }
    }
    va_end(args);

    struct dj_text_buffer* buffer = NULL;

    dj_container_status_t status = d_text_buffer_new(total_length + 1,
                                                     &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy via pointer walk (avoids repeated strlen + strcat)
    char* dst = buffer->data;
    va_start(args,
             _out);
    for (size_t i = 0; i < _count; ++i)
    {
        cur = va_arg(args,
                     const char*);
        if (cur)
        {
            size_t len = strlen(cur);
            d_memcpy(dst,
                     cur,
                     len);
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
*/
dj_container_status_t
d_text_buffer_new_from_buffer(
    const char*             _buffer,
    size_t                  _length,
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
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_text_buffer* text_buffer = NULL;

    dj_container_status_t status = d_text_buffer_new(_length + 1,
                                                     &text_buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(text_buffer->data,
             _buffer,
             _length);
    text_buffer->data[_length] = '\0';
    text_buffer->count = _length;
    *_out = text_buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_copy
  Creates a new text buffer by copying another text buffer.
*/
dj_container_status_t
d_text_buffer_new_copy(
    const struct dj_text_buffer* _other,
    struct dj_text_buffer**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_text_buffer* buffer = NULL;

    dj_container_status_t status = d_text_buffer_new(_other->capacity,
                                                     &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    if ( (_other->data) &&
         (_other->count > 0) )
    {
        d_memcpy(buffer->data,
                 _other->data,
                 _other->count);
        buffer->data[_other->count] = '\0';
        buffer->count = _other->count;
    }

    // what is in overflow chunks is in the copy's too
    for (const struct dj_buffer_chunk* cur = _other->chunks.head;
         cur;
         cur = cur->next)
    {
        status = d_buffer_common_append_data_chunked(&buffer->chunks,
                                                     sizeof(char),
                                                     cur->elements,
                                                     cur->count,
                                                     cur->capacity);

        if (d_container_failed(status))
        {
            d_text_buffer_free(buffer);

            return status;
        }
    }

    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_copy_range
  Creates a new text buffer by copying a range from another text buffer.
*/
dj_container_status_t
d_text_buffer_new_copy_range(
    const struct dj_text_buffer* _other,
    dj_index                     _start,
    dj_index                     _end,
    struct dj_text_buffer**      _out
)
{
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

    size_t start_pos = D_NEG_IDX(_start,
                                 _other->count);
    size_t end_pos = D_NEG_IDX(_end,
                               _other->count);

    if ( (start_pos >= _other->count)  ||
         (end_pos > _other->count)     ||
         (start_pos >= end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t range_length = end_pos - start_pos;

    struct dj_text_buffer* buffer = NULL;

    dj_container_status_t status = d_text_buffer_new(range_length + 1,
                                                     &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(buffer->data,
             _other->data + start_pos,
             range_length);
    buffer->data[range_length] = '\0';
    buffer->count = range_length;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_fill
  Creates a new text buffer filled with a repeated character.
*/
dj_container_status_t
d_text_buffer_new_fill(
    size_t                  _length,
    char                    _fill_char,
    struct dj_text_buffer** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_length == 0)
    {
        return d_text_buffer_new_default_capacity(_out);
    }

    struct dj_text_buffer* buffer = NULL;
    size_t                 bytes  = 0;

    if (d_ckd_add(&bytes,
                  _length,
                  1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dj_container_status_t status = d_text_buffer_new(bytes,
                                                     &buffer);
    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(buffer->data,
             _fill_char,
             _length);
    buffer->data[_length] = '\0';
    buffer->count = _length;
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_new_formatted
  Creates a new text buffer initialized from formatted text.
*/
dj_container_status_t
d_text_buffer_new_formatted(
    const char*             _format,
    struct dj_text_buffer** _out,
    ...
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_format)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_list args;

    va_start(args,
             _out);

    int required_size = d_vformat_length(_format,
                                         args);

    if (required_size < 0)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_text_buffer* buffer = NULL;

    dj_container_status_t status = d_text_buffer_new((size_t)required_size + 1,
                                                     &buffer);
    if (d_container_failed(status))
    {
        va_end(args);

        return status;
    }

    vsnprintf(buffer->data,
              buffer->capacity,
              _format,
              args);
    buffer->count = (size_t)required_size;
    va_end(args);
    *_out = buffer;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// 1.2    capacity management
//------------------------------------------------------------------------------
/*
d_text_buffer_ensure_capacity
  Ensures the buffer has at least the specified capacity.
*/
dj_container_status_t
d_text_buffer_ensure_capacity(
    struct dj_text_buffer* _buffer,
    size_t                 _required_capacity
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_buffer->capacity >= _required_capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // grow by doubling (fast for text workloads)
    size_t new_capacity = _buffer->capacity;
    if (new_capacity == 0)
    {
        new_capacity = D_BUFFER_DEFAULT_CAPACITY;
    }

    while (new_capacity < _required_capacity)
    {
        //   a doubling that wraps would loop for ever at zero; past the
        // largest doubling, grow to exactly what is required
        if (d_ckd_mul(&new_capacity,
                      new_capacity,
                      2))
        {
            new_capacity = _required_capacity;
        }
    }

    char* new_data = realloc(_buffer->data,
                             new_capacity);
    if (!new_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // storage where there was none holds the empty text
    if (!_buffer->data)
    {
        new_data[0] = '\0';
    }

    _buffer->data     = new_data;
    _buffer->capacity = new_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_resize_to_fit
  Resizes the internal storage to fit the current contents.
*/
dj_container_status_t
d_text_buffer_resize_to_fit(
    struct dj_text_buffer* _buffer
)
{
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

    size_t new_capacity = 0;

    // the count is below the capacity; a sum that wraps means a corrupt count
    if (d_ckd_add(&new_capacity,
                  _buffer->count,
                  1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    if (new_capacity == _buffer->capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    char* new_data = realloc(_buffer->data,
                             new_capacity);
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
*/
dj_container_status_t
d_text_buffer_reserve(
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

    size_t required = 0;

    if (d_ckd_add(&required,
                  _buffer->capacity,
                  _additional_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    return d_text_buffer_ensure_capacity(_buffer,
                                         required);
}

// 1.3    string operations (resize mode)
//------------------------------------------------------------------------------
/**
 * @brief Makes room for more characters after a text, and its terminator. What
 *        is in overflow chunks came before them, so it is consolidated first.
 *
 * @param[in,out] _buffer  the text buffer.
 * @param[in]     _more    how many characters.
 * @param[in,out] _source  if not NULL, where they are to be copied from. If
 *                         that is the buffer's own storage, which growing it
 *                         may move, it is moved along.
 * @return D_CONTAINER_STATUS_OK, or NO_MEMORY when the buffer cannot grow.
 */
static
dj_container_status_t
d_internal_text_buffer_make_room(
    struct dj_text_buffer* _buffer,
    size_t                 _more,
    const char**           _source
)
{
    const size_t own   = (_source)
                         ? d_internal_container_own_offset(_buffer->data,
                                                           _buffer->count,
                                                           *_source)
                         : D_INTERNAL_CONTAINER_NOT_OWN;
    size_t       bytes = 0;

    if ( (d_ckd_add(&bytes,
                    d_text_buffer_total_length(_buffer),
                    _more))  ||
         (d_ckd_add(&bytes,
                    bytes,
                    1)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // room for all of it at once: consolidating then moves nothing
    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 bytes);

    if (!d_container_failed(status))
    {
        status = d_text_buffer_consolidate(_buffer);
    }

    if ( (own != D_INTERNAL_CONTAINER_NOT_OWN) &&
         (!d_container_failed(status)) )
    {
        *_source = _buffer->data + own;
    }

    return status;
}

/**
 * @brief Puts characters into a text, before those from a position on.
 *
 * @param[in,out] _buffer    the text buffer.
 * @param[in]     _position  the position, from 0 to the count.
 * @param[in]     _data      the characters; they may be the text's own.
 * @param[in]     _length    how many.
 * @return D_CONTAINER_STATUS_OK, or NO_MEMORY when the buffer cannot grow.
 */
static
dj_container_status_t
d_internal_text_buffer_insert(
    struct dj_text_buffer* _buffer,
    size_t                 _position,
    const char*            _data,
    size_t                 _length
)
{
    const size_t own = d_internal_container_own_offset(_buffer->data,
                                                       _buffer->count,
                                                       _data);

    if (_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    dj_container_status_t status =
        d_text_buffer_ensure_capacity(_buffer,
                                      _buffer->count + _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    memmove(_buffer->data + _position + _length,
            _buffer->data + _position,
            _buffer->count - _position);
    d_internal_container_put(_buffer->data,
                             _position,
                             _data,
                             own,
                             _length);
    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_string
  Appends a null-terminated string to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_text_buffer_append_buffer(_buffer,
                                       _string,
                                       strlen(_string));
}

/*
d_text_buffer_append_string_n
  Appends data to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_string_n(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _length
)
{
    return d_text_buffer_append_buffer(_buffer,
                                       _string,
                                       _length);
}

/*
d_text_buffer_append_buffer
  Appends data to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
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

    dj_container_status_t status =
        d_internal_text_buffer_make_room(_buffer,
                                         _length,
                                         &_data);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data + _buffer->count,
             _data,
             _length);

    _buffer->count += _length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_char
  Appends data to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_char(
    struct dj_text_buffer* _buffer,
    char                   _character
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    dj_container_status_t status = d_internal_text_buffer_make_room(_buffer,
                                                                    1,
                                                                    NULL);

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
*/
dj_container_status_t
d_text_buffer_append_chars(
    struct dj_text_buffer* _buffer,
    char                   _character,
    size_t                 _count
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    dj_container_status_t status =
        d_internal_text_buffer_make_room(_buffer,
                                         _count,
                                         NULL);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(_buffer->data + _buffer->count,
             _character,
             _count);

    _buffer->count += _count;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_formatted
  Appends data to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
)
{
    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_list args;

    va_start(args,
             _format);

    int required_size = d_vformat_length(_format,
                                         args);

    if (required_size < 0)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    dj_container_status_t status =
        d_internal_text_buffer_make_room(_buffer,
                                         (size_t)required_size,
                                         NULL);

    if (d_container_failed(status))
    {
        va_end(args);

        return status;
    }

    vsnprintf(_buffer->data + _buffer->count,
              _buffer->capacity - _buffer->count,
              _format,
              args);
    _buffer->count += (size_t)required_size;
    va_end(args);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_append_buffer_obj
  Appends data to the end of a text buffer.
*/
dj_container_status_t
d_text_buffer_append_buffer_obj(
    struct dj_text_buffer*       _destination,
    const struct dj_text_buffer* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const size_t length = d_text_buffer_total_length(_source);

    // nothing to append
    if (length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // room for all of it at once, so that none of it is put in alone. This
    // consolidates the destination, and with it the source, if they are one
    dj_container_status_t status =
        d_internal_text_buffer_make_room(_destination,
                                         length,
                                         NULL);

    // the contiguous text, then what is in overflow chunks
    if (!d_container_failed(status))
    {
        status = d_text_buffer_append_buffer(_destination,
                                             _source->data,
                                             _source->count);
    }

    for (const struct dj_buffer_chunk* cur = _source->chunks.head;
         ( (cur) &&
           (!d_container_failed(status)) );
         cur = cur->next)
    {
        status = d_text_buffer_append_buffer(_destination,
                                             (const char*)cur->elements,
                                             cur->count);
    }

    return status;
}

/*
d_text_buffer_prepend_string
  Prepends data to the beginning of a text buffer.
*/
dj_container_status_t
d_text_buffer_prepend_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_internal_text_buffer_insert(_buffer,
                                         0,
                                         _string,
                                         strlen(_string));
}

/*
d_text_buffer_prepend_buffer
  Prepends data to the beginning of a text buffer.
*/
dj_container_status_t
d_text_buffer_prepend_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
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

    return d_internal_text_buffer_insert(_buffer,
                                         0,
                                         _data,
                                         _length);
}

/*
d_text_buffer_prepend_char
  Prepends data to the beginning of a text buffer.
*/
dj_container_status_t
d_text_buffer_prepend_char(
    struct dj_text_buffer* _buffer,
    char                   _character
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    dj_container_status_t status =
        d_text_buffer_ensure_capacity(_buffer,
                                      _buffer->count + 2);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_buffer->count > 0)
    {
        memmove(_buffer->data + 1,
                _buffer->data,
                _buffer->count);
    }

    _buffer->data[0] = _character;
    _buffer->count++;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_insert_string
  Inserts data into a text buffer at a given index.
*/
dj_container_status_t
d_text_buffer_insert_string(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _string
)
{

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t insert_pos = D_NEG_IDX(_index,
                                  _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    return d_internal_text_buffer_insert(_buffer,
                                         insert_pos,
                                         _string,
                                         strlen(_string));
}

/*
d_text_buffer_insert_buffer
  Inserts data into a text buffer at a given index.
*/
dj_container_status_t
d_text_buffer_insert_buffer(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    const char*            _data,
    size_t                 _length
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

    size_t insert_pos = D_NEG_IDX(_index,
                                  _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    return d_internal_text_buffer_insert(_buffer,
                                         insert_pos,
                                         _data,
                                         _length);
}

/*
d_text_buffer_insert_char
  Inserts data into a text buffer at a given index.
*/
dj_container_status_t
d_text_buffer_insert_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t insert_pos = D_NEG_IDX(_index,
                                  _buffer->count);
    if (insert_pos > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    dj_container_status_t status =
        d_text_buffer_ensure_capacity(_buffer,
                                      _buffer->count + 2);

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

// 1.4    string operations (append mode)
//------------------------------------------------------------------------------
/*
d_text_buffer_append_string_chunked
  Appends data using chunked storage without immediate consolidation.
*/
dj_container_status_t
d_text_buffer_append_string_chunked(
    struct dj_text_buffer* _buffer,
    const char*            _string,
    size_t                 _chunk_capacity
)
{

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t len = strlen(_string);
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
*/
dj_container_status_t
d_text_buffer_append_buffer_chunked(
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
*/
dj_container_status_t
d_text_buffer_append_char_chunked(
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
*/
dj_container_status_t
d_text_buffer_append_formatted_chunked(
    struct dj_text_buffer* _buffer,
    size_t                 _chunk_capacity,
    const char*            _format,
    ...
)
{
    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_list args;

    va_start(args,
             _format);

    int required_size = d_vformat_length(_format,
                                         args);

    if (required_size < 0)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    char* tmp = malloc((size_t)required_size + 1);
    if (!tmp)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    vsnprintf(tmp,
              (size_t)required_size + 1,
              _format,
              args);
    va_end(args);

    dj_container_status_t result =
        d_buffer_common_append_data_chunked(&_buffer->chunks,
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
*/
dj_container_status_t
d_text_buffer_consolidate(
    struct dj_text_buffer* _buffer
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_buffer->chunks.chunk_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t total = _buffer->count + _buffer->chunks.total_count;

    // ensure space for all data + null terminator
    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 total + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    // copy chunk data after the primary content
    char*                   dst = _buffer->data + _buffer->count;
    struct dj_buffer_chunk* cur = _buffer->chunks.head;

    while (cur)
    {
        if (cur->count > 0)
        {
            d_memcpy(dst,
                     cur->elements,
                     cur->count);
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
*/
size_t
d_text_buffer_total_length(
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
*/
dj_container_status_t
d_text_buffer_has_chunks(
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

// 1.5    modification operations
//------------------------------------------------------------------------------
/*
d_text_buffer_set_string
  Replaces the buffer contents with a null-terminated string.
*/
dj_container_status_t
d_text_buffer_set_string(
    struct dj_text_buffer* _buffer,
    const char*            _string
)
{

    if ( (!_buffer) ||
         (!_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t len = strlen(_string);

    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 len + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data,
             _string,
             len + 1);
    _buffer->count = len;
    d_buffer_common_chunk_list_free(&_buffer->chunks);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_set_buffer
  Replaces the buffer contents with another text buffer's contents.
*/
dj_container_status_t
d_text_buffer_set_buffer(
    struct dj_text_buffer* _buffer,
    const char*            _data,
    size_t                 _length
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to copy: the text becomes empty
    if (_length == 0)
    {
        d_text_buffer_clear(_buffer);

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 _length + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_buffer->data,
             _data,
             _length);
    _buffer->data[_length] = '\0';
    _buffer->count = _length;
    d_buffer_common_chunk_list_free(&_buffer->chunks);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_set_formatted
  Replaces the buffer contents with formatted text.
*/
dj_container_status_t
d_text_buffer_set_formatted(
    struct dj_text_buffer* _buffer,
    const char*            _format,
    ...
)
{
    if ( (!_buffer) ||
         (!_format) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    va_list args;

    va_start(args,
             _format);

    int required_size = d_vformat_length(_format,
                                         args);

    if (required_size < 0)
    {
        va_end(args);

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    dj_container_status_t status =
        d_text_buffer_ensure_capacity(_buffer,
                                      (size_t)required_size + 1);

    if (d_container_failed(status))
    {
        va_end(args);

        return status;
    }

    vsnprintf(_buffer->data,
              _buffer->capacity,
              _format,
              args);
    _buffer->count = (size_t)required_size;
    d_buffer_common_chunk_list_free(&_buffer->chunks);
    va_end(args);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_replace_char
  Replaces characters or substrings in a text buffer.
*/
dj_container_status_t
d_text_buffer_replace_char(
    struct dj_text_buffer* _buffer,
    char                   _old_char,
    char                   _new_char
)
{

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
    char*       p   = _buffer->data;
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

/**
 * @brief Counts the places _needle occurs in _text, without overlaps.
 *
 * @param[in] _text        the text.
 * @param[in] _count       its length.
 * @param[in] _needle      the text looked for.
 * @param[in] _needle_len  its length; not 0.
 * @return the number of occurrences.
 */
static
size_t
d_internal_text_buffer_count(
    const char* _text,
    size_t      _count,
    const char* _needle,
    size_t      _needle_len
)
{
    const char* rp          = _text;
    const char* fp          = NULL;
    size_t      occurrences = 0;

    while ( (fp = d_internal_text_buffer_find(rp,
                                              (size_t)((_text + _count) - rp),
                                              _needle,
                                              _needle_len)) != NULL )
    {
        ++occurrences;
        rp = fp + _needle_len;
    }

    return occurrences;
}

/**
 * @brief Writes _text into _out with every occurrence of _old replaced by
 *        _new, then a terminator.
 *
 * @param[out] _out      receives the text; room for the result and its
 *                       terminator.
 * @param[in]  _text     the text.
 * @param[in]  _count    its length.
 * @param[in]  _old      the text replaced.
 * @param[in]  _old_len  its length; not 0.
 * @param[in]  _new      the text put in its place.
 * @param[in]  _new_len  its length.
 */
static
void
d_internal_text_buffer_replace_into(
    char*       _out,
    const char* _text,
    size_t      _count,
    const char* _old,
    size_t      _old_len,
    const char* _new,
    size_t      _new_len
)
{
    const char* rp = _text;
    const char* fp = NULL;
    char*       wp = _out;

    while ( (fp = d_internal_text_buffer_find(rp,
                                              (size_t)((_text + _count) - rp),
                                              _old,
                                              _old_len)) != NULL )
    {
        size_t span = (size_t)(fp - rp);

        d_memcpy(wp,
                 rp,
                 span);
        wp += span;
        d_memcpy(wp,
                 _new,
                 _new_len);
        wp += _new_len;
        rp  = fp + _old_len;
    }

    // the tail
    size_t tail = (size_t)((_text + _count) - rp);

    d_memcpy(wp,
             rp,
             tail);
    wp[tail] = '\0';

    return;
}

/*
d_text_buffer_replace_string
  Replaces characters or substrings in a text buffer.
*/
dj_container_status_t
d_text_buffer_replace_string(
    struct dj_text_buffer* _buffer,
    const char*            _old_string,
    const char*            _new_string
)
{
    if ( (!_buffer)      ||
         (!_old_string)  ||
         (!_new_string) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text, so there is nothing to replace
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t old_len = strlen(_old_string);

    if (old_len == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t new_len = strlen(_new_string);

    size_t occurrences = d_internal_text_buffer_count(_buffer->data,
                                                      _buffer->count,
                                                      _old_string,
                                                      old_len);

    if (occurrences == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t added    = 0;
    size_t removed  = 0;
    size_t bytes    = 0;
    size_t new_size = 0;

    //   the removed text is part of the buffer, so it fits and is at most the
    // count; the added text, the new size and its terminator may not fit
    if ( (d_ckd_mul(&added,
                    occurrences,
                    new_len))  ||
         (d_ckd_mul(&removed,
                    occurrences,
                    old_len))  ||
         (d_ckd_sub(&new_size,
                    _buffer->count,
                    removed))  ||
         (d_ckd_add(&new_size,
                    new_size,
                    added))    ||
         (d_ckd_add(&bytes,
                    new_size,
                    1)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    char* temp = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_internal_text_buffer_replace_into(temp,
                                        _buffer->data,
                                        _buffer->count,
                                        _old_string,
                                        old_len,
                                        _new_string,
                                        new_len);

    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 new_size + 1);

    if (d_container_failed(status))
    {
        free(temp);

        return status;
    }

    d_memcpy(_buffer->data,
             temp,
             new_size + 1);

    _buffer->count = new_size;
    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_replace_range
  Replaces characters or substrings in a text buffer.
*/
dj_container_status_t
d_text_buffer_replace_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end,
    const char*            _replacement
)
{
    if ( (!_buffer) ||
         (!_replacement) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_pos = D_NEG_IDX(_start,
                                 _buffer->count);
    size_t end_pos = D_NEG_IDX(_end,
                               _buffer->count);

    if ( (start_pos > _buffer->count)  ||
         (end_pos > _buffer->count)    ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t range_length = end_pos - start_pos;
    size_t rep_len      = strlen(_replacement);
    size_t new_size     = _buffer->count - range_length + rep_len;

    dj_container_status_t status = d_text_buffer_ensure_capacity(_buffer,
                                                                 new_size + 1);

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

    d_memcpy(_buffer->data + start_pos,
             _replacement,
             rep_len);
    _buffer->count = new_size;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_remove_char
  Removes characters or ranges from a text buffer.
*/
dj_container_status_t
d_text_buffer_remove_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index
)
{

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

    size_t pos = D_NEG_IDX(_index,
                           _buffer->count);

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
*/
dj_container_status_t
d_text_buffer_remove_range(
    struct dj_text_buffer* _buffer,
    dj_index               _start,
    dj_index               _end
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_pos = D_NEG_IDX(_start,
                                 _buffer->count);
    size_t end_pos = D_NEG_IDX(_end,
                               _buffer->count);

    if ( (start_pos > _buffer->count)  ||
         (end_pos > _buffer->count)    ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t range_length = end_pos - start_pos;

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
*/
dj_container_status_t
d_text_buffer_consume_front(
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
*/
dj_container_status_t
d_text_buffer_consume_back(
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

// 1.6    access operations
//------------------------------------------------------------------------------
/*
d_text_buffer_get_char
  Gets a character from a text buffer.
*/
char
d_text_buffer_get_char(
    const struct dj_text_buffer* _buffer,
    dj_index                     _index
)
{

    if ( (!_buffer)        ||
         (!_buffer->data)  ||
         (_buffer->count == 0) )
    {
        return '\0';
    }

    size_t pos = D_NEG_IDX(_index,
                           _buffer->count);

    if (pos >= _buffer->count)
    {
        return '\0';
    }

    return _buffer->data[pos];
}

/*
d_text_buffer_set_char
  Sets a character in a text buffer.
*/
dj_container_status_t
d_text_buffer_set_char(
    struct dj_text_buffer* _buffer,
    dj_index               _index,
    char                   _character
)
{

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

    size_t pos = D_NEG_IDX(_index,
                           _buffer->count);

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
*/
dj_container_status_t
d_text_buffer_get_string(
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
*/
dj_container_status_t
d_text_buffer_get_range_string(
    const struct dj_text_buffer* _buffer,
    dj_index                     _start,
    dj_index                     _end,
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

    size_t start_pos = D_NEG_IDX(_start,
                                 _buffer->count);
    size_t end_pos = D_NEG_IDX(_end,
                               _buffer->count);

    if ( (start_pos > _buffer->count)  ||
         (end_pos > _buffer->count)    ||
         (start_pos > end_pos) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t range_length = end_pos - start_pos;

    size_t bytes = 0;

    // the range is within the count; a sum that wraps means a corrupt count
    if (d_ckd_add(&bytes,
                  range_length,
                  1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    char* result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // a buffer without storage holds the empty text; an empty range gives ""
    if (range_length > 0)
    {
        d_memcpy(result,
                 _buffer->data + start_pos,
                 range_length);
    }

    result[range_length] = '\0';

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// 1.7    search operations
//------------------------------------------------------------------------------
/*
d_text_buffer_find_char
  Finds a character or substring in a text buffer.
*/
dj_container_status_t
d_text_buffer_find_char(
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
*/
dj_container_status_t
d_text_buffer_find_char_from(
    const struct dj_text_buffer* _buffer,
    char                         _character,
    dj_index                     _start,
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

    size_t start_pos = D_NEG_IDX(_start,
                                 _buffer->count);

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
*/
dj_container_status_t
d_text_buffer_find_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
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

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an empty text may have no storage; the empty string is in it all the
    // same, and nothing else
    if (!_buffer->data)
    {
        return d_container_status_of((*_string == '\0')
                                         ? D_CONTAINER_STATUS_OK
                                         : D_CONTAINER_STATUS_NO);
    }

    const char* fp = d_internal_text_buffer_find(_buffer->data,
                                                 _buffer->count,
                                                 _string,
                                                 strlen(_string));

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
*/
dj_container_status_t
d_text_buffer_find_string_from(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    dj_index                     _start,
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

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_pos = D_NEG_IDX(_start,
                                 _buffer->count);

    if (start_pos >= _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const char* fp = d_internal_text_buffer_find(_buffer->data + start_pos,
                                                 _buffer->count - start_pos,
                                                 _string,
                                                 strlen(_string));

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
*/
dj_container_status_t
d_text_buffer_find_last_char(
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
*/
dj_container_status_t
d_text_buffer_find_last_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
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

    if (!_string)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an empty text may have no storage; the empty string is in it all the
    // same, and nothing else
    if (!_buffer->data)
    {
        return d_container_status_of((*_string == '\0')
                                         ? D_CONTAINER_STATUS_OK
                                         : D_CONTAINER_STATUS_NO);
    }

    size_t slen = strlen(_string);

    if (slen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // from the last place it fits back to the first; an empty string fits
    // after the last character
    for (size_t at = _buffer->count - slen + 1; at > 0; --at)
    {
        if (memcmp(_buffer->data + at - 1,
                   _string,
                   slen) == 0)
        {
            *_out = at - 1;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_contains_char
  Checks whether a text buffer contains a character or substring.
*/
dj_container_status_t
d_text_buffer_contains_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
)
{
    size_t found_index = 0;

    return d_text_buffer_find_char(_buffer,
                                   _character,
                                   &found_index);
}

/*
d_text_buffer_contains_string
  Checks whether a text buffer contains a character or substring.
*/
dj_container_status_t
d_text_buffer_contains_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    size_t found_index = 0;

    return d_text_buffer_find_string(_buffer,
                                     _string,
                                     &found_index);
}

/*
d_text_buffer_starts_with
  Checks whether a text buffer starts with a given string.
*/
dj_container_status_t
d_text_buffer_starts_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _prefix
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_prefix)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t plen = strlen(_prefix);

    if (plen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // every text starts with the empty string, even with no storage
    if (plen == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of((memcmp(_buffer->data,
                                         _prefix,
                                         plen) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_ends_with
  Checks whether a text buffer ends with a given string.
*/
dj_container_status_t
d_text_buffer_ends_with(
    const struct dj_text_buffer* _buffer,
    const char*                  _suffix
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_suffix)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t slen = strlen(_suffix);

    if (slen > _buffer->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // every text ends with the empty string, even with no storage
    if (slen == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of((memcmp(_buffer->data + _buffer->count - slen,
                                         _suffix,
                                         slen) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_count_char
  Counts occurrences of a character or substring in a text buffer.
*/
size_t
d_text_buffer_count_char(
    const struct dj_text_buffer* _buffer,
    char                         _character
)
{
    if ( (!_buffer) ||
         (!_buffer->data) )
    {
        return 0;
    }

    const char* p   = _buffer->data;
    const char* end = p + _buffer->count;

    size_t count = 0;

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
*/
size_t
d_text_buffer_count_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    if ( (!_buffer)        ||
         (!_buffer->data)  ||
         (!_string) )
    {
        return 0;
    }

    size_t slen = strlen(_string);

    if (slen == 0)
    {
        return 0;
    }

    return d_internal_text_buffer_count(_buffer->data,
                                        _buffer->count,
                                        _string,
                                        slen);
}

// 1.8    comparison operations
//------------------------------------------------------------------------------
/*
d_text_buffer_compare
  Compares two buffers or a buffer and a string.
*/
int
d_text_buffer_compare(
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

    // a buffer without storage holds the empty text
    return d_internal_text_buffer_compare(_buffer1->data,
                                          _buffer1->count,
                                          _buffer2->data,
                                          _buffer2->count);
}

/*
d_text_buffer_compare_string
  Compares two buffers or a buffer and a string.
*/
int
d_text_buffer_compare_string(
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

    // a buffer without storage holds the empty text
    return d_internal_text_buffer_compare(_buffer->data,
                                          _buffer->count,
                                          _string,
                                          strlen(_string));
}

/*
d_text_buffer_compare_n
  Compares two buffers or a buffer and a string.
*/
int
d_text_buffer_compare_n(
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

    // a buffer without storage holds the empty text
    return d_internal_text_buffer_compare(
        _buffer1->data,
        (_buffer1->count < _n) ? _buffer1->count : _n,
        _buffer2->data,
        (_buffer2->count < _n) ? _buffer2->count : _n);
}

/*
d_text_buffer_equals
  Checks whether two buffers hold the same text.
*/
dj_container_status_t
d_text_buffer_equals(
    const struct dj_text_buffer* _buffer1,
    const struct dj_text_buffer* _buffer2
)
{
    // NULL is allowed, as d_text_buffer_compare orders it: equal only to
    // NULL. Fast path: length mismatch
    if ( (_buffer1)  &&
         (_buffer2)  &&
         (_buffer1->count != _buffer2->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    return d_container_status_of((d_text_buffer_compare(_buffer1,
                                                        _buffer2) == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_text_buffer_equals_string
  Checks whether a buffer holds the given string.
*/
dj_container_status_t
d_text_buffer_equals_string(
    const struct dj_text_buffer* _buffer,
    const char*                  _string
)
{
    // NULL is allowed, as d_text_buffer_compare_string orders it
    return d_container_status_of((d_text_buffer_compare_string(_buffer,
                                                               _string) == 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

// 1.9    text processing
//------------------------------------------------------------------------------
/*
d_text_buffer_trim_whitespace
  Trims characters from a text buffer.
*/
dj_container_status_t
d_text_buffer_trim_whitespace(
    struct dj_text_buffer* _buffer
)
{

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

    size_t start = 0;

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

    size_t end = _buffer->count - 1;

    while ( (end > start) &&
            (isspace((unsigned char)_buffer->data[end])) )
    {
        --end;
    }

    size_t new_length = end - start + 1;

    if (start > 0)
    {
        memmove(_buffer->data,
                _buffer->data + start,
                new_length);
    }

    _buffer->count = new_length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_trim_front
  Trims characters from a text buffer.
*/
dj_container_status_t
d_text_buffer_trim_front(
    struct dj_text_buffer* _buffer
)
{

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

    size_t start = 0;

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

    memmove(_buffer->data,
            _buffer->data + start,
            _buffer->count - start);
    _buffer->count -= start;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_trim_back
  Trims characters from a text buffer.
*/
dj_container_status_t
d_text_buffer_trim_back(
    struct dj_text_buffer* _buffer
)
{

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

    size_t end = _buffer->count;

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
*/
dj_container_status_t
d_text_buffer_trim_chars(
    struct dj_text_buffer* _buffer,
    const char*            _chars
)
{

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

    // by its length: the zero that ends _chars is not one of them
    const size_t listed = strlen(_chars);
    size_t       start  = 0;

    while ( (start < _buffer->count) &&
            (memchr(_chars,
                    (unsigned char)_buffer->data[start],
                    listed) != NULL) )
    {
        ++start;
    }

    if (start == _buffer->count)
    {
        _buffer->count   = 0;
        _buffer->data[0] = '\0';

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t end = _buffer->count - 1;

    while ( (end > start) &&
            (memchr(_chars,
                    (unsigned char)_buffer->data[end],
                    listed) != NULL) )
    {
        --end;
    }

    size_t new_length = end - start + 1;

    if (start > 0)
    {
        memmove(_buffer->data,
                _buffer->data + start,
                new_length);
    }

    _buffer->count = new_length;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_to_upper
  Converts buffer contents to uppercase.
*/
dj_container_status_t
d_text_buffer_to_upper(
    struct dj_text_buffer* _buffer
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    char*       p   = _buffer->data;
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
*/
dj_container_status_t
d_text_buffer_to_lower(
    struct dj_text_buffer* _buffer
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a buffer without storage holds no text: nothing to change
    if (!_buffer->data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    char*       p   = _buffer->data;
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
*/
dj_container_status_t
d_text_buffer_reverse(
    struct dj_text_buffer* _buffer
)
{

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

    char* lo = _buffer->data;
    char* hi = _buffer->data + _buffer->count - 1;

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
*/
dj_container_status_t
d_text_buffer_pad_left(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
)
{
    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }
    else if (_buffer->count >= _width)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t pad = _width - _buffer->count;

    dj_container_status_t status = d_internal_text_buffer_make_room(_buffer,
                                                                    pad,
                                                                    NULL);

    if (d_container_failed(status))
    {
        return status;
    }

    memmove(_buffer->data + pad,
            _buffer->data,
            _buffer->count);
    d_memset(_buffer->data,
             _pad_char,
             pad);
    _buffer->count = _width;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_pad_right
  Pads a text buffer with a character.
*/
dj_container_status_t
d_text_buffer_pad_right(
    struct dj_text_buffer* _buffer,
    size_t                 _width,
    char                   _pad_char
)
{

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }
    else if (_buffer->count >= _width)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t pad = (_width - _buffer->count);

    dj_container_status_t status = d_internal_text_buffer_make_room(_buffer,
                                                                    pad,
                                                                    NULL);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memset(_buffer->data + _buffer->count,
             _pad_char,
             pad);
    _buffer->count = _width;
    _buffer->data[_buffer->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// 1.10   filter
//------------------------------------------------------------------------------
/*
d_text_buffer_filter
  Filters characters according to a filter chain.
*/
dj_container_status_t
d_text_buffer_filter(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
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

    if (!_chain)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void*  out_data  = NULL;
    size_t out_count = 0;

    dj_container_status_t status = d_buffer_common_filter(_buffer->data,
                                                          _buffer->count,
                                                          sizeof(char),
                                                          _chain,
                                                          &out_data,
                                                          &out_count);

    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_text_buffer* result = NULL;

    // wrap in a text_buffer
    status = d_text_buffer_new(out_count + 1,
                               &result);

    if (d_container_failed(status))
    {
        free(out_data);

        return status;
    }

    if ( (out_count > 0) &&
         (out_data) )
    {
        d_memcpy(result->data,
                 out_data,
                 out_count);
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
*/
dj_container_status_t
d_text_buffer_filter_in_place(
    struct dj_text_buffer*        _buffer,
    const struct dj_filter_chain* _chain
)
{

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

    dj_container_status_t status =
        d_buffer_common_filter_in_place(_buffer->data,
                                        &_buffer->count,
                                        sizeof(char),
                                        _chain);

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
*/
dj_container_status_t
d_text_buffer_filter_indices(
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
*/
size_t
d_text_buffer_count_matching(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain
)
{
    return ( (_buffer)        &&
             (_buffer->data)  &&
             (_chain) )
        ? d_buffer_common_count_matching(_buffer->data,
                                         _buffer->count,
                                         sizeof(char),
                                         _chain)
        : 0;
}

/*
d_text_buffer_filter_chunked
  Filters characters, including those in overflow chunks, according to a filter
chain.
*/
dj_container_status_t
d_text_buffer_filter_chunked(
    const struct dj_text_buffer*  _buffer,
    const struct dj_filter_chain* _chain,
    struct dj_text_buffer**       _out
)
{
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

    void*  out_data  = NULL;
    size_t out_count = 0;

    dj_container_status_t status =
        d_buffer_common_filter_chunked(_buffer->data,
                                       _buffer->count,
                                       sizeof(char),
                                       &_buffer->chunks,
                                       _chain,
                                       &out_data,
                                       &out_count);

    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_text_buffer* result = NULL;

    status = d_text_buffer_new(out_count + 1,
                               &result);

    if (d_container_failed(status))
    {
        free(out_data);

        return status;
    }

    if ( (out_count > 0) &&
         (out_data) )
    {
        d_memcpy(result->data,
                 out_data,
                 out_count);
        result->count = out_count;
        result->data[result->count] = '\0';
    }

    free(out_data);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// 1.11   utility
//------------------------------------------------------------------------------
/*
d_text_buffer_clear
  Clears the contents of a text buffer, overflow chunks included.
*/
void
d_text_buffer_clear(
    struct dj_text_buffer* _buffer
)
{
    if (!_buffer)
    {
        return;
    }

    if (_buffer->data)
    {
        _buffer->data[0] = '\0';
    }

    _buffer->count = 0;
    d_buffer_common_chunk_list_free(&_buffer->chunks);

    return;
}

/*
d_text_buffer_is_empty
  Returns whether the text buffer is empty.
*/
dj_container_status_t
d_text_buffer_is_empty(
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
*/
size_t
d_text_buffer_length(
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
*/
size_t
d_text_buffer_capacity(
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
*/
double
d_text_buffer_utilization(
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
*/
size_t
d_text_buffer_hash(
    const struct dj_text_buffer* _buffer
)
{
    if (!_buffer)
    {
        return 0;
    }

    // a buffer without storage holds the empty text, and equals one with
    return (size_t)d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                        (_buffer->data) ? _buffer->data : "",
                                        _buffer->count);
}

// 1.12   conversion
//------------------------------------------------------------------------------
/*
d_text_buffer_to_cstring
  Creates a newly allocated null-terminated string from a text buffer.
*/
dj_container_status_t
d_text_buffer_to_cstring(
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

    size_t bytes = 0;

    // the count is below the capacity; a sum that wraps means a corrupt count
    if (d_ckd_add(&bytes,
                  _buffer->count,
                  1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    char* result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // a buffer without storage gives the empty string
    if (_buffer->count > 0)
    {
        d_memcpy(result,
                 _buffer->data,
                 _buffer->count);
    }

    result[_buffer->count] = '\0';

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_copy_to_buffer
  Copies buffer contents into a destination character buffer.
*/
dj_container_status_t
d_text_buffer_copy_to_buffer(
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
        d_memcpy(_destination,
                 _source->data,
                 _source->count);
    }

    _destination[_source->count] = '\0';

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_text_buffer_copy_to_buffer_n
  Copies buffer contents into a destination character buffer.
*/
size_t
d_text_buffer_copy_to_buffer_n(
    const struct dj_text_buffer* _source,
    char*                        _destination,
    size_t                       _destination_size,
    size_t                       _max_chars
)
{

    if ( (!_destination) ||
         (_destination_size == 0) )
    {
        return 0;
    }

    // nothing to copy is a text all the same, which ends at once
    if ( (!_source) ||
         (!_source->data) )
    {
        _destination[0] = '\0';

        return 0;
    }

    size_t copy_count = _source->count;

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

    d_memcpy(_destination,
             _source->data,
             copy_count);
    _destination[copy_count] = '\0';

    return copy_count;
}

/*
d_text_buffer_to_d_string
  Creates a newly allocated dj_string from a text buffer.
*/
dj_container_status_t
d_text_buffer_to_d_string(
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
            ? d_string_new_from_buffer(_buffer->data,
                                       _buffer->count)
            : d_string_new();

    return d_container_status_of((*_out)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO_MEMORY);
}

// 1.13   memory management
//------------------------------------------------------------------------------
/*
d_text_buffer_free
  Frees a text buffer and all associated memory.
*/
void
d_text_buffer_free(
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
