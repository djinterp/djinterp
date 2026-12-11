/*******************************************************************************
* djinterp [c][tools]                                            desc_gen_text.c
*
*   desc_gen's memory, its growing texts and runs, and its reading of text: a
* file read whole, its line breaks made "\n" (Python's universal newlines);
* white space as Python's str.isspace has it, Unicode's; a data file's
* logical lines, its comments gone and its continued lines joined; and a
* line's words, quoted or not. A run's memory is blocks it frees at its end.
*
*
* path:      /src/djinterp/tools/desc_gen/desc_gen_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <errno.h>   // errno
#include <stdio.h>   // vsnprintf
#include <stdlib.h>  // free, malloc, qsort
#include <string.h>  // memcpy, memset, strcmp, strlen, strncmp
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_open
#include "../../../../inc/djinterp/c/filesys/file_io.h"   // d_file_read_all


/*
TABLE OF CONTENTS
=================
1.  MEMORY
2.  TEXTS
3.  CHARACTERS
4.  FILES
5.  LINES AND WORDS
*/

//==============================================================================
// 1.  MEMORY
//==============================================================================

/**
 * @brief Says why the run stops, unless it says so already, as Python's Bad
 *        did: the first fault is the one told.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _format  printf's format, and what it takes.
 * @return -1.
 */
int
d_desc_gen_fail(
    struct dj_desc_gen* _gen,
    const char*         _format,
    ...
)
{
    va_list args;

    // the first fault only
    if (_gen->why[0] == '\0')
    {
        va_start(args,
                 _format);
        (void)vsnprintf(_gen->why,
                        sizeof(_gen->why),
                        _format,
                        args);
        va_end(args);
    }

    return -1;
}

/**
 * @brief Room for _size bytes, zeroed, in the run's memory, which the run
 *        frees at its end.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _size  how many bytes.
 * @return the room, or NULL for no memory, said.
 */
void*
d_desc_gen_alloc(
    struct dj_desc_gen* _gen,
    size_t              _size
)
{
    struct dj_desc_gen_block* block = _gen->blocks;
    const size_t              want  = (_size + 15u) & ~(size_t)15u;
    void*                     room  = NULL;

    // a new block where the last has no room
    if ( (block == NULL) ||
         (block->size - block->used < want) )
    {
        const size_t size = (want > D_DESC_GEN_BLOCK) ? want
                                                      : D_DESC_GEN_BLOCK;

        block = (struct dj_desc_gen_block*)malloc(sizeof(*block) + size);

        // no memory: said
        if (block == NULL)
        {
            (void)d_desc_gen_fail(_gen,
                                  "no memory");

            return NULL;
        }

        block->before = _gen->blocks;
        block->used   = 0u;
        block->size   = size;
        block->bytes  = (unsigned char*)(block + 1);
        _gen->blocks  = block;
    }

    room         = block->bytes + block->used;
    block->used += want;
    memset(room,
           0,
           want);

    return room;
}

/**
 * @brief Frees the run's memory.
 *
 * @param[in,out] _gen  the run.
 */
void
d_desc_gen_free(
    struct dj_desc_gen* _gen
)
{
    // each block, the last made first
    while (_gen->blocks != NULL)
    {
        struct dj_desc_gen_block* const before = _gen->blocks->before;

        free(_gen->blocks);
        _gen->blocks = before;
    }

    return;
}

/**
 * @brief Makes a run empty, of items of _size bytes.
 *
 * @param[out] _array  the run.
 * @param[in]  _size   one item's bytes.
 */
void
d_desc_gen_array_init(
    struct dj_desc_gen_array* _array,
    size_t                    _size
)
{
    _array->items    = NULL;
    _array->count    = 0u;
    _array->capacity = 0u;
    _array->size     = _size;

    return;
}

/**
 * @brief A new item at a run's end, zeroed.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _array  the run.
 * @return the item, or NULL for no memory, said.
 */
void*
d_desc_gen_push(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _array
)
{
    // full: twice the room, the items moved into it
    if (_array->count == _array->capacity)
    {
        const size_t   capacity = (_array->capacity == 0u)
                                      ? 8u
                                      : (_array->capacity * 2u);
        unsigned char* items    = (unsigned char*)d_desc_gen_alloc(
            _gen,
            capacity * _array->size);

        // no memory: said
        if (items == NULL)
        {
            return NULL;
        }

        // the items so far, where there are any
        if (_array->count > 0u)
        {
            memcpy(items,
                   _array->items,
                   _array->count * _array->size);
        }

        _array->items    = items;
        _array->capacity = capacity;
    }

    _array->count += 1u;

    return _array->items + ((_array->count - 1u) * _array->size);
}

/**
 * @brief A run's item.
 *
 * @param[in] _array  the run.
 * @param[in] _index  the item's place, below the run's count.
 * @return the item.
 */
void*
d_desc_gen_at(
    const struct dj_desc_gen_array* _array,
    size_t                          _index
)
{
    return _array->items + (_index * _array->size);
}

/**
 * @brief A run of texts' item.
 *
 * @param[in] _array  the run, of const char*.
 * @param[in] _index  the item's place, below the run's count.
 * @return the text.
 */
const char*
d_desc_gen_str(
    const struct dj_desc_gen_array* _array,
    size_t                          _index
)
{
    return *(const char* const*)d_desc_gen_at(_array,
                                              _index);
}

/**
 * @brief Puts a text at the end of a run of texts.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _array  the run, of const char*.
 * @param[in]     _text   the text, which the run points at.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_push_str(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _array,
    const char*               _text
)
{
    const char** const item = (const char**)d_desc_gen_push(_gen,
                                                            _array);

    // no memory: said
    if (item == NULL)
    {
        return -1;
    }

    *item = _text;

    return 0;
}

/**
 * @brief A copy of _size bytes of a text, ended, in the run's memory.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _text  the bytes.
 * @param[in]     _size  how many.
 * @return the copy, or NULL for no memory, said.
 */
char*
d_desc_gen_copy(
    struct dj_desc_gen* _gen,
    const char*         _text,
    size_t              _size
)
{
    char* const copy = (char*)d_desc_gen_alloc(_gen,
                                               _size + 1u);

    // the bytes, where there is room
    if ( (copy != NULL) &&
         (_size > 0u) )
    {
        memcpy(copy,
               _text,
               _size);
    }

    return copy;
}


//==============================================================================
// 2.  TEXTS
//==============================================================================

/**
 * @brief Puts bytes at a text's end, which stays ended.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_put(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _bytes,
    size_t                   _size
)
{
    // too little room: twice as much, or what it takes
    if (_text->size + _size + 1u > _text->capacity)
    {
        size_t capacity = (_text->capacity == 0u) ? 256u
                                                  : (_text->capacity * 2u);
        char*  data     = NULL;

        // enough for the bytes and the end
        while (capacity < _text->size + _size + 1u)
        {
            capacity *= 2u;
        }

        data = (char*)d_desc_gen_alloc(_gen,
                                       capacity);

        // no memory: said
        if (data == NULL)
        {
            return -1;
        }

        // the text so far, where there is any
        if (_text->size > 0u)
        {
            memcpy(data,
                   _text->data,
                   _text->size);
        }

        _text->data     = data;
        _text->capacity = capacity;
    }

    // the bytes, where there are any
    if (_size > 0u)
    {
        memcpy(_text->data + _text->size,
               _bytes,
               _size);
    }

    _text->size              += _size;
    _text->data[_text->size]  = '\0';

    return 0;
}

/**
 * @brief Puts what a format makes at a text's end.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format.
 * @param[in]     _args    what it takes.
 * @return 0, or -1 for no memory or a format that failed, said.
 */
int
d_desc_gen_vformat(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    va_list                  _args
)
{
    char    small[512];
    va_list again;
    int     size = 0;
    int     held = 0;

    va_copy(again,
            _args);
    size = vsnprintf(small,
                     sizeof(small),
                     _format,
                     _args);

    // a failed format: said
    if (size < 0)
    {
        held = d_desc_gen_fail(_gen,
                               "a text not made");
    }
    // it fit: put
    else if ((size_t)size < sizeof(small))
    {
        held = d_desc_gen_put(_gen,
                              _text,
                              small,
                              (size_t)size);
    }
    // longer: made again in room of its size
    else
    {
        char* const room = (char*)d_desc_gen_alloc(_gen,
                                                   (size_t)size + 1u);

        held = (room != NULL) ? 0 : -1;

        // made, and put
        if (held == 0)
        {
            (void)vsnprintf(room,
                            (size_t)size + 1u,
                            _format,
                            again);
            held = d_desc_gen_put(_gen,
                                  _text,
                                  room,
                                  (size_t)size);
        }
    }

    va_end(again);

    return held;
}

/**
 * @brief Puts what a format makes at a text's end.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format, and what it takes.
 * @return 0, or -1, said.
 */
int
d_desc_gen_format(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    ...
)
{
    va_list args;
    int     held = 0;

    va_start(args,
             _format);
    held = d_desc_gen_vformat(_gen,
                              _text,
                              _format,
                              args);
    va_end(args);

    return held;
}

/**
 * @brief Puts a line in a text: a "\n" before it, but before the first, so
 *        that the lines are joined by "\n" as Python's "\n".join made them.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format, and what it takes.
 * @return 0, or -1, said.
 */
int
d_desc_gen_line(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    ...
)
{
    va_list args;
    int     held = 0;

    // a break before every line but the first
    if (_text->lines > 0u)
    {
        held = d_desc_gen_put(_gen,
                              _text,
                              "\n",
                              1u);
    }

    // the line
    if (held == 0)
    {
        va_start(args,
                 _format);
        held = d_desc_gen_vformat(_gen,
                                  _text,
                                  _format,
                                  args);
        va_end(args);
    }

    _text->lines += 1u;

    return held;
}


//==============================================================================
// 3.  CHARACTERS
//==============================================================================

/**
 * @brief The code point a UTF-8 character starts with, the text checked as
 *        UTF-8 already (d_desc_gen_read).
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its bytes.
 * @param[in]  _at    the character's first byte.
 * @param[out] _bytes its bytes.
 * @return the code point.
 */
static
unsigned long
d_internal_desc_gen_code(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _bytes
)
{
    const unsigned char* const s     = (const unsigned char*)_text;
    unsigned long              code  = s[_at];
    size_t                     more  = 0u;
    size_t                     i     = 0u;

    // a lead byte: how many follow it, and its own bits
    if (code >= 0xF0u)
    {
        more  = 3u;
        code &= 0x07u;
    }
    else if (code >= 0xE0u)
    {
        more  = 2u;
        code &= 0x0Fu;
    }
    else if (code >= 0xC0u)
    {
        more  = 1u;
        code &= 0x1Fu;
    }

    // the bytes that follow, six bits each, while the text has them
    for (i = 1u; (i <= more) && (_at + i < _size); ++i)
    {
        code = (code << 6) | (s[_at + i] & 0x3Fu);
    }

    *_bytes = i;

    return code;
}

/**
 * @brief Whether a code point is white space as Python's str.isspace says:
 *        Unicode's category Zs, or its bidirectional class WS, B or S.
 *
 * @param[in] _code  the code point.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_is_space(
    unsigned long _code
)
{
    return ( ( (_code >= 0x09u) &&
               (_code <= 0x0Du) ) ||
             ( (_code >= 0x1Cu) &&
               (_code <= 0x20u) ) ||
             (_code == 0x85u) ||
             (_code == 0xA0u) ||
             (_code == 0x1680u) ||
             ( (_code >= 0x2000u) &&
               (_code <= 0x200Au) ) ||
             (_code == 0x2028u) ||
             (_code == 0x2029u) ||
             (_code == 0x202Fu) ||
             (_code == 0x205Fu) ||
             (_code == 0x3000u) ) ? 1 : 0;
}

/**
 * @brief The bytes of a white space character at a place in a text.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    the place, below _size.
 * @return the character's bytes, or 0 where it is not white space.
 */
size_t
d_desc_gen_space(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    size_t              bytes = 0u;
    const unsigned long code  = d_internal_desc_gen_code(_text,
                                                         _size,
                                                         _at,
                                                         &bytes);

    return d_internal_desc_gen_is_space(code) ? bytes : 0u;
}

/**
 * @brief The bytes of a white space character that ends where a place
 *        starts.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the place, above 0.
 * @return the character's bytes, or 0 where it is not white space.
 */
size_t
d_desc_gen_space_before(
    const char* _text,
    size_t      _at
)
{
    size_t start = _at - 1u;

    // back to the character's first byte
    while ( (start > 0u) &&
            ( ((unsigned char)_text[start] & 0xC0u) == 0x80u) )
    {
        --start;
    }

    return (d_desc_gen_space(_text,
                             _at,
                             start) == _at - start) ? (_at - start) : 0u;
}

/**
 * @brief How many characters a UTF-8 text holds: Python's len.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the count.
 */
size_t
d_desc_gen_chars(
    const char* _text,
    size_t      _size
)
{
    size_t count = 0u;
    size_t i     = 0u;

    // each byte that starts a character
    for (i = 0u; i < _size; ++i)
    {
        count += ( ((unsigned char)_text[i] & 0xC0u) != 0x80u) ? 1u : 0u;
    }

    return count;
}

/**
 * @brief The bytes of the character at a place in a text.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    the place, below _size.
 * @return the bytes.
 */
size_t
d_desc_gen_char_size(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    size_t bytes = 0u;

    (void)d_internal_desc_gen_code(_text,
                                   _size,
                                   _at,
                                   &bytes);

    return bytes;
}

/**
 * @brief A text without its white space at either end, or both: Python's
 *        strip, lstrip and rstrip.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _text   the text.
 * @param[in]     _left   1 to strip its start.
 * @param[in]     _right  1 to strip its end.
 * @return the text stripped, or NULL for no memory, said.
 */
const char*
d_desc_gen_strip(
    struct dj_desc_gen* _gen,
    const char*         _text,
    int                 _left,
    int                 _right
)
{
    const size_t size  = strlen(_text);
    size_t       start = 0u;
    size_t       end   = size;
    size_t       step  = 0u;

    // past the white space at its start
    while ( (_left != 0) &&
            (start < end) &&
            ( (step = d_desc_gen_space(_text,
                                       size,
                                       start)) > 0u) )
    {
        start += step;
    }

    // back over the white space at its end
    while ( (_right != 0) &&
            (end > start) &&
            ( (step = d_desc_gen_space_before(_text,
                                              end)) > 0u) )
    {
        end -= step;
    }

    return d_desc_gen_copy(_gen,
                           _text + start,
                           end - start);
}

/**
 * @brief A text's words, its runs of other than white space: Python's split
 *        with no separator.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _text   the text.
 * @param[out]    _words  the words, put at its end (const char*).
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_split(
    struct dj_desc_gen*       _gen,
    const char*               _text,
    struct dj_desc_gen_array* _words
)
{
    const size_t size = strlen(_text);
    size_t       at   = 0u;
    int          held = 0;

    // each word
    while ( (held == 0) &&
            (at < size) )
    {
        size_t step  = d_desc_gen_space(_text,
                                        size,
                                        at);
        size_t start = at;

        // white space: passed
        if (step > 0u)
        {
            at += step;
            continue;
        }

        // the word's characters
        while ( (at < size) &&
                (d_desc_gen_space(_text,
                                  size,
                                  at) == 0u) )
        {
            at += d_desc_gen_char_size(_text,
                                       size,
                                       at);
        }

        held = d_desc_gen_push_str(_gen,
                                   _words,
                                   d_desc_gen_copy(_gen,
                                                   _text + start,
                                                   at - start));
    }

    return held;
}


//==============================================================================
// 4.  FILES
//==============================================================================

/**
 * @brief A path under the run's root, as Python's os.path.relpath gave it
 *        for one: the path past the root and its "/".
 *
 * @param[in] _gen   the run.
 * @param[in] _path  the path.
 * @return the part under the root, or the path where it is not under it.
 */
const char*
d_desc_gen_rel(
    const struct dj_desc_gen* _gen,
    const char*               _path
)
{
    const size_t size = strlen(_gen->root);

    return ( (strncmp(_path,
                      _gen->root,
                      size) == 0) &&
             (_path[size] == '/') ) ? (_path + size + 1u) : _path;
}

/**
 * @brief Joins two parts of a path with "/".
 *
 * @param[in,out] _gen     the run, told where the path is too long.
 * @param[out]    _out     D_DESC_GEN_PATH bytes for the path.
 * @param[in]     _first   the first part.
 * @param[in]     _second  the second.
 * @return 0, or -1 for a path too long, said.
 */
int
d_desc_gen_path(
    struct dj_desc_gen* _gen,
    char*               _out,
    const char*         _first,
    const char*         _second
)
{
    const size_t first  = strlen(_first);
    const size_t second = strlen(_second);

    // too long: said
    if (first + 1u + second + 1u > D_DESC_GEN_PATH)
    {
        return d_desc_gen_fail(_gen,
                               "%s/%s: a path too long",
                               _first,
                               _second);
    }

    memmove(_out,
            _first,
            first);
    _out[first] = '/';
    memcpy(_out + first + 1u,
           _second,
           second + 1u);

    return 0;
}

/**
 * @brief Whether bytes are UTF-8, as Python's decoder takes it: no stray or
 *        missing continuation, no overlong form, no surrogate, nothing past
 *        U+10FFFF.
 *
 * @param[in] _text  the bytes.
 * @param[in] _size  how many.
 * @return the place of the first fault, or _size where there is none.
 */
static
size_t
d_internal_desc_gen_utf8(
    const unsigned char* _text,
    size_t               _size
)
{
    size_t i = 0u;

    // each character
    while (i < _size)
    {
        const unsigned c    = _text[i];
        size_t         more = 0u;
        unsigned long  low  = 0u;
        unsigned long  code = 0u;
        size_t         k    = 0u;

        // ASCII: one byte
        if (c < 0x80u)
        {
            ++i;
            continue;
        }

        // its length, and the least code point it may hold
        if ( (c >= 0xC2u) &&
             (c <= 0xDFu) )
        {
            more = 1u;
            low  = 0x80u;
            code = c & 0x1Fu;
        }
        else if ( (c >= 0xE0u) &&
                  (c <= 0xEFu) )
        {
            more = 2u;
            low  = 0x800u;
            code = c & 0x0Fu;
        }
        else if ( (c >= 0xF0u) &&
                  (c <= 0xF4u) )
        {
            more = 3u;
            low  = 0x10000u;
            code = c & 0x07u;
        }
        else
        {
            return i;
        }

        // the continuation bytes
        for (k = 1u; k <= more; ++k)
        {
            // missing or not a continuation: a fault
            if ( (i + k >= _size) ||
                 ( (_text[i + k] & 0xC0u) != 0x80u) )
            {
                return i;
            }

            code = (code << 6) | (_text[i + k] & 0x3Fu);
        }

        // overlong, a surrogate, or past U+10FFFF: a fault
        if ( (code < low) ||
             ( (code >= 0xD800u) &&
               (code <= 0xDFFFu) ) ||
             (code > 0x10FFFFu) )
        {
            return i;
        }

        i += more + 1u;
    }

    return _size;
}

/**
 * @brief Reads a file whole as Python's open(path, encoding="utf-8") reads
 *        it: UTF-8, each "\r\n" and each "\r" made "\n".
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  the file.
 * @param[out]    _text  its text, ended, in the run's memory.
 * @param[out]    _size  its bytes.
 * @return 0, or -1 for a file not read, not UTF-8, or holding a NUL, said.
 */
int
d_desc_gen_read(
    struct dj_desc_gen* _gen,
    const char*         _path,
    char**              _text,
    size_t*             _size
)
{
    struct dj_desc_gen_text raw   = { NULL, 0u, 0u, 0u };
    size_t                  got   = 0u;
    void* const             bytes = d_file_read_all(_path,
                                                    &got);
    size_t                  i     = 0u;
    size_t                  out   = 0u;
    size_t                  bad   = 0u;

    // not read: said
    if (bytes == NULL)
    {
        return d_desc_gen_fail(_gen,
                               "%s: not read",
                               d_desc_gen_rel(_gen,
                                              _path));
    }

    // its bytes, kept in the run's memory
    if (d_desc_gen_put(_gen,
                       &raw,
                       (const char*)bytes,
                       got) != 0)
    {
        D_CFG_FILE_FREE(bytes);

        return -1;
    }

    D_CFG_FILE_FREE(bytes);
    bad = d_internal_desc_gen_utf8((const unsigned char*)raw.data,
                                   raw.size);

    // not UTF-8, or a NUL in it: said
    if ( (bad < raw.size) ||
         ( (raw.size > 0u) &&
           (memchr(raw.data,
                   '\0',
                   raw.size) != NULL) ) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: not UTF-8 text without NUL bytes",
                               d_desc_gen_rel(_gen,
                                              _path));
    }

    // its line breaks made "\n", in place
    for (i = 0u; i < raw.size; ++i)
    {
        // "\r\n" and "\r" are "\n"
        if (raw.data[i] == '\r')
        {
            raw.data[out++] = '\n';
            i += ( (i + 1u < raw.size) &&
                   (raw.data[i + 1u] == '\n') ) ? 1u : 0u;
        }
        else
        {
            raw.data[out++] = raw.data[i];
        }
    }

    // an empty file: an empty text
    if (raw.data == NULL)
    {
        raw.data = d_desc_gen_copy(_gen,
                                   "",
                                   0u);
    }
    else
    {
        raw.data[out] = '\0';
    }

    *_text = raw.data;
    *_size = out;

    return (raw.data != NULL) ? 0 : -1;
}


//==============================================================================
// 5.  LINES AND WORDS
//==============================================================================

/**
 * @brief Reads a file's lines as they are: its text split at each "\n",
 *        the empty text after a last "\n" kept, as Python's split("\n").
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_raw_lines(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
)
{
    char*  text  = NULL;
    size_t size  = 0u;
    size_t start = 0u;
    size_t i     = 0u;
    int    held  = d_desc_gen_read(_gen,
                                   _path,
                                   &text,
                                   &size);

    // each line, the last after the last break included
    for (i = 0u; (held == 0) && (i <= size); ++i)
    {
        // a line's end
        if ( (i == size) ||
             (text[i] == '\n') )
        {
            held  = d_desc_gen_push_str(_gen,
                                        _lines,
                                        d_desc_gen_copy(_gen,
                                                        text + start,
                                                        i - start));
            start = i + 1u;
        }
    }

    return held;
}

/**
 * @brief A data file's line without its comment: from a # at the line's
 *        start or after white space, outside quotes, in which \" is a quote;
 *        the rest stripped at its end.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _line  the line.
 * @return the line without it, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_uncomment(
    struct dj_desc_gen* _gen,
    const char*         _line
)
{
    const size_t size    = strlen(_line);
    int          quoted  = 0;
    int          escaped = 0;
    size_t       i       = 0u;

    // each byte: a quote's and a comment's marks are ASCII
    for (i = 0u; i < size; ++i)
    {
        const char c = _line[i];

        // the byte after a backslash in a quote
        if (escaped != 0)
        {
            escaped = 0;
        }
        else if ( (quoted != 0) &&
                  (c == '\\') )
        {
            escaped = 1;
        }
        else if (c == '"')
        {
            quoted = !quoted;
        }
        else if ( (c == '#') &&
                  (quoted == 0) &&
                  ( (i == 0u) ||
                    (d_desc_gen_space_before(_line,
                                             i) > 0u) ) )
        {
            return d_desc_gen_strip(_gen,
                                    d_desc_gen_copy(_gen,
                                                    _line,
                                                    i),
                                    0,
                                    1);
        }
    }

    return d_desc_gen_strip(_gen,
                            _line,
                            0,
                            1);
}

/**
 * @brief A data file's logical lines: comments and blank lines gone, and a
 *        line that starts with white space joined to the one before it, by
 *        one space, stripped.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (dj_desc_gen_line), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_logical(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
)
{
    struct dj_desc_gen_array raw;
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&raw,
                          sizeof(const char*));
    held = d_desc_gen_raw_lines(_gen,
                                _path,
                                &raw);

    // each line
    for (i = 0u; (held == 0) && (i < raw.count); ++i)
    {
        const char* const line = d_desc_gen_str(&raw,
                                                i);
        const char* const bare = d_internal_desc_gen_uncomment(_gen,
                                                              line);
        const char*       kept = (bare != NULL)
                                     ? d_desc_gen_strip(_gen,
                                                        bare,
                                                        1,
                                                        1)
                                     : NULL;
        struct dj_desc_gen_line* last = NULL;

        held = (kept != NULL) ? 0 : -1;

        // blank, or no memory: passed or stopped
        if ( (held != 0) ||
             (kept[0] == '\0') )
        {
            continue;
        }

        // a continuation: joined to the line before it
        if ( (line[0] != '\0') &&
             (d_desc_gen_space(line,
                               strlen(line),
                               0u) > 0u) &&
             (_lines->count > 0u) )
        {
            struct dj_desc_gen_text joined = { NULL, 0u, 0u, 0u };

            last = (struct dj_desc_gen_line*)d_desc_gen_at(_lines,
                                                           _lines->count - 1u);
            held = d_desc_gen_format(_gen,
                                     &joined,
                                     "%s %s",
                                     last->text,
                                     kept);
            last->text = joined.data;
        }
        else
        {
            last = (struct dj_desc_gen_line*)d_desc_gen_push(_gen,
                                                             _lines);
            held = (last != NULL) ? 0 : -1;

            // the line, and its number
            if (held == 0)
            {
                last->number = i + 1u;
                last->text   = bare;
            }
        }
    }

    return held;
}

/**
 * @brief A .lex or .gram file's lines as they are, blank ones gone, each
 *        stripped at its end: the engine reads them at run time.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_text_lines(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
)
{
    struct dj_desc_gen_array raw;
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&raw,
                          sizeof(const char*));
    held = d_desc_gen_raw_lines(_gen,
                                _path,
                                &raw);

    // each line that is not blank
    for (i = 0u; (held == 0) && (i < raw.count); ++i)
    {
        const char* const line = d_desc_gen_str(&raw,
                                                i);
        const char* const kept = d_desc_gen_strip(_gen,
                                                  line,
                                                  0,
                                                  1);

        held = (kept != NULL) ? 0 : -1;

        // kept where it holds more than white space
        if ( (held == 0) &&
             (kept[0] != '\0') )
        {
            held = d_desc_gen_push_str(_gen,
                                       _lines,
                                       kept);
        }
    }

    return held;
}

/**
 * @brief Puts a word in a line's words.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[out]    _tokens  the words.
 * @param[in]     _text    the word's text, in the run's memory.
 * @param[in]     _quoted  whether it was quoted.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_token(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _tokens,
    const char*               _text,
    int                       _quoted
)
{
    struct dj_desc_gen_token* const token =
        (struct dj_desc_gen_token*)d_desc_gen_push(_gen,
                                                   _tokens);

    // no memory: said
    if ( (token == NULL) ||
         (_text == NULL) )
    {
        return -1;
    }

    token->text   = _text;
    token->quoted = _quoted;

    return 0;
}

/**
 * @brief A quoted word: its text to the next quote, \" and \\ (a backslash
 *        and the character after it) taken as the character.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _line    the line.
 * @param[in]     _size    its bytes.
 * @param[in,out] _at      the quote's place; past the closing quote.
 * @param[in]     _where   the line's place, for a fault.
 * @param[out]    _tokens  the words.
 * @return 0, or -1 for an unended quote or no memory, said.
 */
static
int
d_internal_desc_gen_quoted(
    struct dj_desc_gen*       _gen,
    const char*               _line,
    size_t                    _size,
    size_t*                   _at,
    const char*               _where,
    struct dj_desc_gen_array* _tokens
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };
    size_t                  j    = *_at + 1u;
    int                     held = d_desc_gen_put(_gen,
                                                  &text,
                                                  "",
                                                  0u);

    // each character to the closing quote
    while ( (held == 0) &&
            (j < _size) &&
            (_line[j] != '"') )
    {
        size_t step = 0u;

        // a backslash takes the character after it, where there is one
        if ( (_line[j] == '\\') &&
             (j + 1u < _size) )
        {
            ++j;
        }

        step = d_desc_gen_char_size(_line,
                                    _size,
                                    j);
        held = d_desc_gen_put(_gen,
                              &text,
                              _line + j,
                              step);
        j   += step;
    }

    // no closing quote: said
    if ( (held == 0) &&
         (j >= _size) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: an unended quote",
                               _where);
    }

    *_at = j + 1u;

    return (held == 0) ? d_internal_desc_gen_token(_gen,
                                                   _tokens,
                                                   text.data,
                                                   1)
                       : -1;
}

/**
 * @brief A line's words: runs of other than white space, or "quoted".
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _line    the line.
 * @param[in]     _where   its place, for a fault.
 * @param[out]    _tokens  the words (dj_desc_gen_token), put at its end.
 * @return 0, or -1 for an unended quote, a quote inside a word, or no
 *         memory, said.
 */
int
d_desc_gen_tokens(
    struct dj_desc_gen*       _gen,
    const char*               _line,
    const char*               _where,
    struct dj_desc_gen_array* _tokens
)
{
    const size_t size = strlen(_line);
    size_t       i    = 0u;
    int          held = 0;

    // each word
    while ( (held == 0) &&
            (i < size) )
    {
        const size_t space = d_desc_gen_space(_line,
                                              size,
                                              i);
        size_t       j     = i;

        // white space: passed
        if (space > 0u)
        {
            i += space;
            continue;
        }

        // a quote: a quoted word
        if (_line[i] == '"')
        {
            held = d_internal_desc_gen_quoted(_gen,
                                              _line,
                                              size,
                                              &i,
                                              _where,
                                              _tokens);
            continue;
        }

        // a word: to the next white space
        while ( (j < size) &&
                (d_desc_gen_space(_line,
                                  size,
                                  j) == 0u) )
        {
            j += d_desc_gen_char_size(_line,
                                      size,
                                      j);
        }

        // a quote inside it: said
        if (memchr(_line + i,
                   '"',
                   j - i) != NULL)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: a quote inside a word",
                                   _where);
        }

        held = d_internal_desc_gen_token(_gen,
                                         _tokens,
                                         d_desc_gen_copy(_gen,
                                                         _line + i,
                                                         j - i),
                                         0);
        i    = j;
    }

    return held;
}

/**
 * @brief Reads a run of digits as Python's \d+ and int read it, where the
 *        run is ASCII; a character outside ASCII in it is refused, since
 *        Python's \d takes every script's digits.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _text    the run's first byte.
 * @param[in]     _size    its bytes.
 * @param[in]     _where   its place, for a fault.
 * @param[out]    _number  its value.
 * @return 0 for digits; 1 for none, or a character that is not a digit;
 *         -1 for a character outside ASCII or a number too large, said.
 */
int
d_desc_gen_digits(
    struct dj_desc_gen* _gen,
    const char*         _text,
    size_t              _size,
    const char*         _where,
    long*               _number
)
{
    long   number = 0;
    size_t i      = 0u;

    // each byte
    for (i = 0u; i < _size; ++i)
    {
        const unsigned char c = (unsigned char)_text[i];

        // outside ASCII: refused
        if (c >= 0x80u)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: a number in characters outside "
                                   "ASCII, which desc_gen does not read",
                                   _where);
        }

        // not a digit: not a number
        if ( (c < '0') ||
             (c > '9') )
        {
            return 1;
        }

        // past a long: refused
        if (number > (0x7FFFFFFFL - (long)(c - '0')) / 10L)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: a number too large",
                                   _where);
        }

        number = (number * 10L) + (long)(c - '0');
    }

    *_number = number;

    return (_size > 0u) ? 0 : 1;
}

/**
 * @brief Orders two names, byte by byte, which is UTF-8's code point order,
 *        as Python's sorted orders them.
 *
 * @param[in] _a  a name's place.
 * @param[in] _b  another's.
 * @return as strcmp.
 */
static
int
d_internal_desc_gen_by_name(
    const void* _a,
    const void* _b
)
{
    return strcmp(*(const char* const*)_a,
                  *(const char* const*)_b);
}

/**
 * @brief A folder's entries, "." and ".." left out, in order by name: as
 *        Python's sorted(os.listdir(folder)).
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the folder.
 * @param[out]    _names   the names (const char*), put at its end.
 * @return 0, or -1 for a folder not read or no memory, said.
 */
int
d_desc_gen_listdir(
    struct dj_desc_gen*       _gen,
    const char*               _folder,
    struct dj_desc_gen_array* _names
)
{
    struct dj_dir_t* const dir   = d_dir_open(_folder);
    const size_t           first = _names->count;
    const char*            name  = NULL;
    uint8_t                type  = 0u;
    int                    held  = (dir != NULL) ? 0 : -1;

    errno = 0;

    // each entry but "." and ".."
    while ( (held == 0) &&
            ( (name = d_dir_read_name(dir,
                                      &type)) != NULL) )
    {
        // "." and "..": passed
        if ( (strcmp(name,
                     ".") != 0) &&
             (strcmp(name,
                     "..") != 0) )
        {
            held = d_desc_gen_push_str(_gen,
                                       _names,
                                       d_desc_gen_copy(_gen,
                                                       name,
                                                       strlen(name)));
        }

        errno = 0;
    }

    held = ( (held == 0) &&
             (errno == 0) ) ? 0 : -1;

    // closed, where opened
    if (dir != NULL)
    {
        (void)d_dir_close(dir);
    }

    // in order, where read
    if ( (held == 0) &&
         (_names->count > first) )
    {
        qsort(d_desc_gen_at(_names,
                            first),
              _names->count - first,
              _names->size,
              d_internal_desc_gen_by_name);
    }

    return (held == 0) ? 0 : d_desc_gen_fail(_gen,
                                             "%s: a folder not read",
                                             d_desc_gen_rel(_gen,
                                                            _folder));
}
