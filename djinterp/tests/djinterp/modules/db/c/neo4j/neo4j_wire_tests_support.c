/*******************************************************************************
* djinterp [db]                                       neo4j_wire_tests_support.c
*
* The server that is a script: its connection, and its notation read and
* written.
*   The encoder writes every value in the fewest bytes, as a server does; a test
* that wants another form writes the bytes out. The decoder reads any form. Both
* stop the program at a text or a size that is the test's own mistake.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_support.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_wire_tests_support.h"  // corresponding header
// std
#include <ctype.h>   // isalnum, isxdigit
#include <stdio.h>   // fprintf, snprintf, stderr
#include <stdlib.h>  // exit, free, realloc, strtod, strtoll, strtoul
#include <string.h>  // memcmp, memcpy, memset, strchr, strcmp, strcspn, strlen,
                     // strncmp, strpbrk, strspn
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_NOTE
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t


//==============================================================================
// BYTES
//==============================================================================

/**
 * @brief Ends the program at a mistake of a test's own.
 *
 * @param[in] _what  what is wrong.
 * @param[in] _text  where.
 */
static
void
d_tests_neo4j_mistake(
    const char* _what,
    const char* _text
)
{
    fprintf(stderr,
            "neo4j_wire_tests: %s: %.60s\n",
            _what,
            _text);
    exit(2);

    return;
}

/**
 * @brief Adds bytes to others.
 *
 * @param[in,out] _bytes  the others.
 * @param[in]     _data   the bytes.
 * @param[in]     _size   how many.
 */
static
void
d_tests_neo4j_put(
    struct dj_tests_neo4j_bytes* _bytes,
    const void*                  _data,
    size_t                       _size
)
{
    if ((_bytes->capacity - _bytes->size) < _size)
    {
        const size_t         room = (_bytes->size + _size) * 2u;
        unsigned char* const data = (unsigned char*)realloc(_bytes->data,
                                                            room);

        if (!data)
        {
            d_tests_neo4j_mistake("out of memory",
                                  "");
        }

        _bytes->data     = data;
        _bytes->capacity = room;
    }

    if (_size > 0u)
    {
        memcpy(_bytes->data + _bytes->size,
               _data,
               _size);
    }

    _bytes->size += _size;

    return;
}

/**
 * @brief Adds a number to bytes, the high byte first.
 *
 * @param[in,out] _bytes   the bytes.
 * @param[in]     _number  the number.
 * @param[in]     _size    how many bytes of it.
 */
static
void
d_tests_neo4j_put_number(
    struct dj_tests_neo4j_bytes* _bytes,
    uint64_t                     _number,
    unsigned                     _size
)
{
    for (unsigned i = _size; i > 0u; --i)
    {
        const unsigned char byte =
            (unsigned char)((_number >> (8u * (i - 1u))) & 0xFFu);

        d_tests_neo4j_put(_bytes,
                          &byte,
                          1u);
    }

    return;
}

/**
 * @brief Adds bytes written as hexadecimal digits.
 *
 * @param[in,out] _bytes   the bytes.
 * @param[in]     _digits  the digits; what is none between two pairs is passed
 *                         over where it is a space, and ends them otherwise.
 * @return what follows the digits.
 */
static
const char*
d_tests_neo4j_put_digits(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _digits
)
{
    const char* at = _digits;

    for (;;)
    {
        at += strspn(at,
                     " ");

        if ( (!isxdigit((unsigned char)at[0])) ||
             (!isxdigit((unsigned char)at[1])) )
        {
            return at;
        }

        const char pair[3] = { at[0], at[1], '\0' };

        d_tests_neo4j_put_number(_bytes,
                                 strtoul(pair,
                                         NULL,
                                         16),
                                 1u);
        at += 2;
    }
}


//==============================================================================
// FROM TEXT
//==============================================================================

// dj_internal_tests_neo4j_message
//   struct: a message's name and tag.
struct dj_internal_tests_neo4j_message
{
    const char* name;
    unsigned    tag;
};

// dj_internal_tests_neo4j_messages
//   table: every message of Bolt's, either way.
static const struct dj_internal_tests_neo4j_message
    dj_internal_tests_neo4j_messages[] =
{
    { "HELLO",    0x01u },
    { "GOODBYE",  0x02u },
    { "RESET",    0x0Fu },
    { "RUN",      0x10u },
    { "BEGIN",    0x11u },
    { "COMMIT",   0x12u },
    { "ROLLBACK", 0x13u },
    { "DISCARD",  0x2Fu },
    { "PULL",     0x3Fu },
    { "ROUTE",    0x66u },
    { "LOGON",    0x6Au },
    { "SUCCESS",  0x70u },
    { "RECORD",   0x71u },
    { "IGNORED",  0x7Eu },
    { "FAILURE",  0x7Fu }
};

// forward declarations
/**
 * @brief Adds a value's encoding to bytes.
 *
 * @param[in,out] _bytes  the bytes.
 * @param[in]     _text   the value, spaces before it allowed.
 * @return what follows it.
 */
static
const char*
d_tests_neo4j_put_value(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text
);

/**
 * @brief Adds a head that has a size.
 *
 * @param[in,out] _bytes  the bytes.
 * @param[in]     _tiny   the marker for a size of up to 15; 0 for none.
 * @param[in]     _first  the marker for one of 8 bits.
 * @param[in]     _size   the size.
 */
static
void
d_tests_neo4j_put_head(
    struct dj_tests_neo4j_bytes* _bytes,
    unsigned                     _tiny,
    unsigned                     _first,
    size_t                       _size
)
{
    if ( (_tiny != 0u) &&
         (_size < 16u) )
    {
        d_tests_neo4j_put_number(_bytes,
                                 _tiny + _size,
                                 1u);

        return;
    }

    const unsigned step = (_size < 256u)     ? 0u
                          : (_size < 65536u) ? 1u
                                             : 2u;

    d_tests_neo4j_put_number(_bytes,
                             _first + step,
                             1u);
    d_tests_neo4j_put_number(_bytes,
                             _size,
                             1u << step);

    return;
}

/**
 * @brief Adds an integer in the fewest bytes.
 *
 * @param[in,out] _bytes  the bytes.
 * @param[in]     _value  the integer.
 */
static
void
d_tests_neo4j_put_integer(
    struct dj_tests_neo4j_bytes* _bytes,
    int64_t                      _value
)
{
    const uint64_t bits = (uint64_t)_value;

    if ( (_value >= -16) &&
         (_value <= 127) )
    {
        d_tests_neo4j_put_number(_bytes,
                                 bits,
                                 1u);

        return;
    }

    const unsigned step = ( (_value >= -128) &&
                            (_value <= 127) )            ? 0u
                          : ( (_value >= -32768) &&
                              (_value <= 32767) )        ? 1u
                          : ( (_value >= -2147483647 - 1) &&
                              (_value <= 2147483647) )   ? 2u
                                                         : 3u;

    d_tests_neo4j_put_number(_bytes,
                             0xC8u + step,
                             1u);
    d_tests_neo4j_put_number(_bytes,
                             bits,
                             1u << step);

    return;
}

/**
 * @brief Reads a text in single quotes, a backslash before what stands for
 *        itself or before a 0 for a NUL, and how often it is repeated.
 *
 * @param[in,out] _bytes  takes the text, with no head.
 * @param[in]     _text   the opening quote.
 * @return what follows it.
 */
static
const char*
d_tests_neo4j_read_text(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text
)
{
    const size_t start = _bytes->size;
    const char*  at    = _text + 1;

    while ( (*at != '\'') &&
            (*at != '\0') )
    {
        const bool escaped = (*at == '\\');

        at += (escaped) ? 1
                        : 0;
        d_tests_neo4j_put(_bytes,
                          ( (escaped) &&
                            (*at == '0') ) ? "" : at,
                          1u);
        ++at;
    }

    if (*at == '\0')
    {
        d_tests_neo4j_mistake("a text without its end",
                              _text);
    }

    ++at;

    if (*at == '*')
    {
        char*               end   = NULL;
        const unsigned long times = strtoul(at + 1,
                                            &end,
                                            10);
        const size_t        size  = _bytes->size - start;
        unsigned char       one[64];  // filled before it is read

        if (size > sizeof(one))
        {
            d_tests_neo4j_mistake("too long a text to repeat",
                                  _text);
        }

        memcpy(one,
               _bytes->data + start,
               size);
        _bytes->size = start;

        for (unsigned long i = 0ul; i < times; ++i)
        {
            d_tests_neo4j_put(_bytes,
                              one,
                              size);
        }

        at = end;
    }

    return at;
}

/**
 * @brief Adds a text, or a map's key, which needs no quotes where it is a word.
 *
 * @param[in,out] _bytes  the bytes.
 * @param[in]     _text   the text.
 * @return what follows it.
 */
static
const char*
d_tests_neo4j_put_text(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text
)
{
    struct dj_tests_neo4j_bytes read = { NULL, 0u, 0u };
    const char*                 at   = _text;

    if (*at == '\'')
    {
        at = d_tests_neo4j_read_text(&read,
                                     at);
    }
    else
    {
        while ( (isalnum((unsigned char)*at)) ||
                ( (*at != '\0') &&
                  (strchr("_.-",
                          *at)) ) )
        {
            d_tests_neo4j_put(&read,
                              at,
                              1u);
            ++at;
        }
    }

    d_tests_neo4j_put_head(_bytes,
                           0x80u,
                           0xD0u,
                           read.size);
    d_tests_neo4j_put(_bytes,
                      read.data,
                      read.size);
    free(read.data);

    return at;
}

/**
 * @brief Adds the items between two brackets, and counts them.
 *
 * @param[in,out] _bytes  takes the items, one after another.
 * @param[in]     _text   the opening bracket.
 * @param[in]     _close  the closing one; a map's items are pairs.
 * @param[out]    _count  receives how many items, or pairs.
 * @return what follows the closing bracket.
 */
static
const char*
d_tests_neo4j_put_items(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text,
    char                         _close,
    size_t*                      _count
)
{
    const char* at = _text + 1;

    *_count = 0u;

    for (;;)
    {
        at += strspn(at,
                     " ,");

        if (*at == _close)
        {
            return at + 1;
        }

        if (*at == '\0')
        {
            d_tests_neo4j_mistake("a bracket without its end",
                                  _text);
        }

        if (_close == '}')
        {
            at  = d_tests_neo4j_put_text(_bytes,
                                         at);
            at += strspn(at,
                         " :");
        }

        at = d_tests_neo4j_put_value(_bytes,
                                     at);
        ++*_count;
    }
}

/**
 * @brief Adds a number: a float where it has a point, an exponent or a name.
 *
 * @param[in,out] _bytes  the bytes.
 * @param[in]     _text   the number.
 * @return what follows it.
 */
static
const char*
d_tests_neo4j_put_figure(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text
)
{
    const size_t size = strcspn(_text,
                                " ,:]})\n");
    char*        end  = NULL;
    bool         real = false;

    for (size_t i = 0u; i < size; ++i)
    {
        real = ( (real) ||
                 (strchr(".eEna",
                         _text[i]) != NULL) );
    }

    if (real)
    {
        const double value = strtod(_text,
                                    &end);
        uint64_t     bits  = 0u;

        memcpy(&bits,
               &value,
               sizeof(bits));
        d_tests_neo4j_put_number(_bytes,
                                 0xC1u,
                                 1u);
        d_tests_neo4j_put_number(_bytes,
                                 bits,
                                 8u);
    }
    else
    {
        d_tests_neo4j_put_integer(_bytes,
                                  (int64_t)strtoll(_text,
                                                   &end,
                                                   10));
    }

    if (end != (_text + size))
    {
        d_tests_neo4j_mistake("no value",
                              _text);
    }

    return end;
}

/*
d_tests_neo4j_put_value
  By its first character. What is in brackets is gathered first, since its head
says how many items follow.
*/
static
const char*
d_tests_neo4j_put_value(
    struct dj_tests_neo4j_bytes* _bytes,
    const char*                  _text
)
{
    struct dj_tests_neo4j_bytes items = { NULL, 0u, 0u };
    const char*                 at    = _text + strspn(_text,
                                                       " ");
    size_t                      count = 0u;

    // the words
    const struct
    {
        const char* word;
        unsigned    marker;
    } words[] =
    {
        { "null",  0xC0u },
        { "false", 0xC2u },
        { "true",  0xC3u }
    };

    for (size_t i = 0u; i < (sizeof(words) / sizeof(words[0])); ++i)
    {
        const size_t size = strlen(words[i].word);

        if ( (strncmp(at,
                      words[i].word,
                      size) == 0) &&
             (!isalnum((unsigned char)at[size])) )
        {
            d_tests_neo4j_put_number(_bytes,
                                     words[i].marker,
                                     1u);

            return at + size;
        }
    }

    if (*at == '\'')
    {
        return d_tests_neo4j_put_text(_bytes,
                                      at);
    }

    if (*at == '#')
    {
        at = d_tests_neo4j_put_digits(&items,
                                      at + 1);
        d_tests_neo4j_put_head(_bytes,
                               0u,
                               0xCCu,
                               items.size);
    }
    else if (*at == '[')
    {
        at = d_tests_neo4j_put_items(&items,
                                     at,
                                     ']',
                                     &count);
        d_tests_neo4j_put_head(_bytes,
                               0x90u,
                               0xD4u,
                               count);
    }
    else if (*at == '{')
    {
        at = d_tests_neo4j_put_items(&items,
                                     at,
                                     '}',
                                     &count);
        d_tests_neo4j_put_head(_bytes,
                               0xA0u,
                               0xD8u,
                               count);
    }
    else if ( (*at != '\0') &&
              (at[1] == '(') )
    {
        const char tag = *at;

        at = d_tests_neo4j_put_items(&items,
                                     at + 1,
                                     ')',
                                     &count);
        d_tests_neo4j_put_number(_bytes,
                                 0xB0u + count,
                                 1u);
        d_tests_neo4j_put(_bytes,
                          &tag,
                          1u);
    }
    else if (strncmp(at,
                     "uuid#",
                     5u) == 0)
    {
        at = d_tests_neo4j_put_digits(&items,
                                      at + 5);
        d_tests_neo4j_put_number(_bytes,
                                 0xE0u,
                                 1u);
    }
    else
    {
        return d_tests_neo4j_put_figure(_bytes,
                                        at);
    }

    d_tests_neo4j_put(_bytes,
                      items.data,
                      items.size);
    free(items.data);

    return at;
}

/**
 * @brief Adds a message to bytes, in chunks.
 *
 * @param[in,out] _bytes    the bytes.
 * @param[in]     _message  the message.
 * @param[in]     _chunk    the most a chunk holds.
 */
static
void
d_tests_neo4j_put_chunks(
    struct dj_tests_neo4j_bytes*       _bytes,
    const struct dj_tests_neo4j_bytes* _message,
    size_t                             _chunk
)
{
    for (size_t at = 0u; at < _message->size; )
    {
        const size_t left = _message->size - at;
        const size_t part = (left < _chunk) ? left
                                            : _chunk;

        d_tests_neo4j_put_number(_bytes,
                                 part,
                                 2u);
        d_tests_neo4j_put(_bytes,
                          _message->data + at,
                          part);
        at += part;
    }

    d_tests_neo4j_put_number(_bytes,
                             0u,
                             2u);

    return;
}

/*
d_tests_neo4j_say
  A message is its name and its fields, which are counted before its head is
written.
*/
void
d_tests_neo4j_say(
    struct dj_tests_neo4j_server* _server,
    const char*                   _messages
)
{
    const size_t kinds = sizeof(dj_internal_tests_neo4j_messages) /
                         sizeof(dj_internal_tests_neo4j_messages[0]);
    const char*  at    = _messages;

    while (*at != '\0')
    {
        struct dj_tests_neo4j_bytes fields  = { NULL, 0u, 0u };
        struct dj_tests_neo4j_bytes message = { NULL, 0u, 0u };
        const size_t                size    = strcspn(at,
                                                      " \n");
        size_t                      kind    = 0u;
        size_t                      count   = 0u;

        while ( (kind < kinds) &&
                ( (strlen(dj_internal_tests_neo4j_messages[kind].name) !=
                       size) ||
                  (strncmp(dj_internal_tests_neo4j_messages[kind].name,
                           at,
                           size) != 0) ) )
        {
            ++kind;
        }

        if (kind == kinds)
        {
            d_tests_neo4j_mistake("no message",
                                  at);
        }

        at += size;
        at += strspn(at,
                     " ");

        while ( (*at != '\n') &&
                (*at != '\0') )
        {
            at  = d_tests_neo4j_put_value(&fields,
                                          at);
            at += strspn(at,
                         " ");
            ++count;
        }

        at += (*at == '\n') ? 1
                            : 0;
        d_tests_neo4j_put_number(&message,
                                 0xB0u + count,
                                 1u);
        d_tests_neo4j_put_number(&message,
                                 dj_internal_tests_neo4j_messages[kind].tag,
                                 1u);
        d_tests_neo4j_put(&message,
                          fields.data,
                          fields.size);
        d_tests_neo4j_put_chunks(&_server->says,
                                 &message,
                                 65535u);
        free(message.data);
        free(fields.data);
    }

    return;
}

/*
d_tests_neo4j_add
  The NUL after the whole is not counted, so that what is added next takes its
place.
*/
const char*
d_tests_neo4j_add(
    struct dj_tests_neo4j_bytes* _whole,
    const char*                  _part,
    size_t                       _times
)
{
    for (size_t i = 0u; i < _times; ++i)
    {
        d_tests_neo4j_put(_whole,
                          _part,
                          strlen(_part));
    }

    d_tests_neo4j_put(_whole,
                      "",
                      1u);
    --_whole->size;

    return (const char*)_whole->data;
}

/*
d_tests_neo4j_bytes_free
  As they began.
*/
void
d_tests_neo4j_bytes_free(
    struct dj_tests_neo4j_bytes* _bytes
)
{
    free(_bytes->data);
    memset(_bytes,
           0,
           sizeof(*_bytes));

    return;
}

/*
d_tests_neo4j_say_bytes
  With no chunks and no message about them.
*/
void
d_tests_neo4j_say_bytes(
    struct dj_tests_neo4j_server* _server,
    const char*                   _digits
)
{
    const char* const rest = d_tests_neo4j_put_digits(&_server->says,
                                                      _digits);

    if (*rest != '\0')
    {
        d_tests_neo4j_mistake("no bytes",
                              rest);
    }

    return;
}

/*
d_tests_neo4j_say_message
  Whatever the bytes are.
*/
void
d_tests_neo4j_say_message(
    struct dj_tests_neo4j_server* _server,
    const char*                   _digits,
    size_t                        _chunk
)
{
    struct dj_tests_neo4j_bytes message = { NULL, 0u, 0u };

    (void)d_tests_neo4j_put_digits(&message,
                                   _digits);
    d_tests_neo4j_put_chunks(&_server->says,
                             &message,
                             _chunk);
    free(message.data);

    return;
}


//==============================================================================
// TO TEXT
//==============================================================================

// dj_internal_tests_neo4j_view
//   struct: bytes being read, and the text they make.
struct dj_internal_tests_neo4j_view
{
    const unsigned char*        at;   // the next byte
    const unsigned char*        end;  // past the last
    bool                        bad;  // they were no value
    struct dj_tests_neo4j_bytes text;
};

/**
 * @brief Adds words to a view's text.
 *
 * @param[in,out] _view   the view.
 * @param[in]     _words  the words.
 */
static
void
d_tests_neo4j_write(
    struct dj_internal_tests_neo4j_view* _view,
    const char*                          _words
)
{
    d_tests_neo4j_put(&_view->text,
                      _words,
                      strlen(_words));

    return;
}

/**
 * @brief Takes a number, the high byte first.
 *
 * @param[in,out] _view  the view; bad where there are too few bytes.
 * @param[in]     _size  how many bytes.
 * @return the number.
 */
static
uint64_t
d_tests_neo4j_take(
    struct dj_internal_tests_neo4j_view* _view,
    unsigned                             _size
)
{
    uint64_t number = 0u;

    for (unsigned i = 0u; i < _size; ++i)
    {
        if (_view->at == _view->end)
        {
            _view->bad = true;

            return 0u;
        }

        number = (number << 8) | *_view->at;
        ++_view->at;
    }

    return number;
}

/**
 * @brief Writes a text in single quotes, a run of one character past 40 as that
 *        character repeated.
 *
 * @param[in,out] _view  the view, at the text's bytes.
 * @param[in]     _size  how many.
 */
static
void
d_tests_neo4j_show_text(
    struct dj_internal_tests_neo4j_view* _view,
    size_t                               _size
)
{
    if ((size_t)(_view->end - _view->at) < _size)
    {
        _view->bad = true;

        return;
    }

    bool same = (_size > 40u);

    for (size_t i = 1u;
         ( (i < _size) &&
           (same) );
         ++i)
    {
        same = (_view->at[i] == _view->at[0]);
    }

    d_tests_neo4j_write(_view,
                        "'");

    for (size_t i = 0u; i < ((same) ? 1u : _size); ++i)
    {
        if ( (_view->at[i] == (unsigned char)'\'') ||
             (_view->at[i] == (unsigned char)'\\') )
        {
            d_tests_neo4j_write(_view,
                                "\\");
        }

        d_tests_neo4j_put(&_view->text,
                          _view->at + i,
                          1u);
    }

    d_tests_neo4j_write(_view,
                        "'");

    if (same)
    {
        char times[32];  // filled before it is read

        snprintf(times,
                 sizeof(times),
                 "*%lu",
                 (unsigned long)_size);
        d_tests_neo4j_write(_view,
                            times);
    }

    _view->at += _size;

    return;
}

/**
 * @brief Writes a text without quotes where it is a word, as a map's key.
 *
 * @param[in,out] _view  the view, at the key's marker.
 */
static
void
d_tests_neo4j_show_key(
    struct dj_internal_tests_neo4j_view* _view
)
{
    const unsigned marker = (unsigned)d_tests_neo4j_take(_view,
                                                         1u);
    const size_t   size   =
        ((marker & 0xF0u) == 0x80u)
            ? (marker & 0x0Fu)
            : (size_t)d_tests_neo4j_take(_view,
                                         1u << ((marker - 0xD0u) & 3u));
    bool           word   = (size > 0u);

    if ( (_view->bad) ||
         ((size_t)(_view->end - _view->at) < size) )
    {
        _view->bad = true;

        return;
    }

    for (size_t i = 0u; i < size; ++i)
    {
        word = ( (word) &&
                 ( (isalnum(_view->at[i])) ||
                   (strchr("_.-",
                           _view->at[i])) ) );
    }

    if (word)
    {
        d_tests_neo4j_put(&_view->text,
                          _view->at,
                          size);
        _view->at += size;
    }
    else
    {
        d_tests_neo4j_show_text(_view,
                                size);
    }

    return;
}

/**
 * @brief Writes a number.
 *
 * @param[in,out] _view  the view.
 * @param[in]     _size  how many bytes it has; 8 with `_real` for a float.
 * @param[in]     _real  whether it is a float.
 */
static
void
d_tests_neo4j_show_figure(
    struct dj_internal_tests_neo4j_view* _view,
    unsigned                             _size,
    bool                                 _real
)
{
    const uint64_t bits = d_tests_neo4j_take(_view,
                                             _size);
    char           text[64];  // filled before it is read
    const char*    tail = "";

    if (_real)
    {
        double value = 0.0;

        memcpy(&value,
               &bits,
               sizeof(value));
        snprintf(text,
                 sizeof(text),
                 "%.17g",
                 value);

        tail = (strpbrk(text,
                        ".ena")) ? ""
                                 : ".0";
    }
    else
    {
        const uint64_t sign  = (uint64_t)1u << ((8u * _size) - 1u);
        const int64_t  value = ((bits & sign) == 0u)
                                   ? (int64_t)bits
                                   : ((int64_t)(bits & (sign - 1u)) -
                                      (int64_t)(sign - 1u)) - 1;

        snprintf(text,
                 sizeof(text),
                 "%lld",
                 (long long)value);
    }

    d_tests_neo4j_write(_view,
                        text);
    d_tests_neo4j_write(_view,
                        tail);

    return;
}

/**
 * @brief Writes the next value.
 *
 * @param[in,out] _view  the view.
 */
static
void
d_tests_neo4j_show_value(
    struct dj_internal_tests_neo4j_view* _view
)
{
    const unsigned marker = (unsigned)d_tests_neo4j_take(_view,
                                                         1u);
    const unsigned high   = marker & 0xF0u;
    char           open   = '\0';
    char           close  = '\0';
    size_t         count  = marker & 0x0Fu;

    if (_view->bad)
    {
        return;
    }

    if ( (marker < 0x80u) ||
         (marker >= 0xF0u) )
    {
        --_view->at;
        d_tests_neo4j_show_figure(_view,
                                  1u,
                                  false);
    }
    else if (high == 0x80u)
    {
        d_tests_neo4j_show_text(_view,
                                count);
    }
    else if ( (marker >= 0xD0u) &&
              (marker <= 0xD2u) )
    {
        count = (size_t)d_tests_neo4j_take(_view,
                                           1u << (marker - 0xD0u));
        d_tests_neo4j_show_text(_view,
                                count);
    }
    else if (marker == 0xC0u)
    {
        d_tests_neo4j_write(_view,
                            "null");
    }
    else if (marker == 0xC1u)
    {
        d_tests_neo4j_show_figure(_view,
                                  8u,
                                  true);
    }
    else if ( (marker == 0xC2u) ||
              (marker == 0xC3u) )
    {
        d_tests_neo4j_write(_view,
                            (marker == 0xC3u) ? "true"
                                              : "false");
    }
    else if ( (marker >= 0xC8u) &&
              (marker <= 0xCBu) )
    {
        d_tests_neo4j_show_figure(_view,
                                  1u << (marker - 0xC8u),
                                  false);
    }
    else if ( ( (marker >= 0xCCu) &&
                (marker <= 0xCEu) ) ||
              (marker == 0xE0u) )
    {
        count = (marker == 0xE0u)
                    ? 16u
                    : (size_t)d_tests_neo4j_take(_view,
                                                 1u << (marker - 0xCCu));
        d_tests_neo4j_write(_view,
                            (marker == 0xE0u) ? "uuid#"
                                              : "#");

        for (size_t i = 0u;
             ( (i < count) &&
               (!_view->bad) );
             ++i)
        {
            char digits[3];  // filled before it is read

            snprintf(digits,
                     sizeof(digits),
                     "%02X",
                     (unsigned)d_tests_neo4j_take(_view,
                                                  1u));
            d_tests_neo4j_write(_view,
                                digits);
        }
    }
    else if (high == 0xB0u)
    {
        const char tag[2] = { (char)d_tests_neo4j_take(_view,
                                                       1u), '\0' };

        d_tests_neo4j_write(_view,
                            tag);
        open  = '(';
        close = ')';
    }
    else if ( (high == 0x90u) ||
              ( (marker >= 0xD4u) &&
                (marker <= 0xD6u) ) )
    {
        count = (high == 0x90u)
                    ? count
                    : (size_t)d_tests_neo4j_take(_view,
                                                 1u << (marker - 0xD4u));
        open  = '[';
        close = ']';
    }
    else if ( (high == 0xA0u) ||
              ( (marker >= 0xD8u) &&
                (marker <= 0xDAu) ) )
    {
        count = (high == 0xA0u)
                    ? count
                    : (size_t)d_tests_neo4j_take(_view,
                                                 1u << (marker - 0xD8u));
        open  = '{';
        close = '}';
    }
    else
    {
        _view->bad = true;
    }

    if (open == '\0')
    {
        return;
    }

    d_tests_neo4j_put(&_view->text,
                      &open,
                      1u);

    for (size_t i = 0u;
         ( (i < count) &&
           (!_view->bad) );
         ++i)
    {
        d_tests_neo4j_write(_view,
                            (i == 0u) ? ""
                                      : ", ");

        if (open == '{')
        {
            d_tests_neo4j_show_key(_view);
            d_tests_neo4j_write(_view,
                                ": ");
        }

        d_tests_neo4j_show_value(_view);
    }

    d_tests_neo4j_put(&_view->text,
                      &close,
                      1u);

    return;
}

/**
 * @brief Keeps a text for the caller until the next.
 *
 * @param[in,out] _server  the server.
 * @param[in,out] _text    the text, taken over.
 * @return the text, terminated.
 */
static
const char*
d_tests_neo4j_keep(
    struct dj_tests_neo4j_server* _server,
    struct dj_tests_neo4j_bytes*  _text
)
{
    d_tests_neo4j_put(_text,
                      "",
                      1u);
    free(_server->text);
    _server->text = (char*)_text->data;

    return _server->text;
}

/*
d_tests_neo4j_heard
  The chunks first, gathered into the message they are, then its name and its
fields.
*/
const char*
d_tests_neo4j_heard(
    struct dj_tests_neo4j_server* _server
)
{
    const size_t kinds = sizeof(dj_internal_tests_neo4j_messages) /
                         sizeof(dj_internal_tests_neo4j_messages[0]);
    struct dj_internal_tests_neo4j_view chunks  = { NULL, NULL, false,
                                                    { NULL, 0u, 0u } };
    struct dj_internal_tests_neo4j_view message = { NULL, NULL, false,
                                                    { NULL, 0u, 0u } };

    if (_server->heard_at == _server->heard.size)
    {
        return d_tests_neo4j_keep(_server,
                                  &message.text);
    }

    chunks.at  = _server->heard.data + _server->heard_at;
    chunks.end = _server->heard.data + _server->heard.size;

    for (;;)
    {
        const size_t size = (size_t)d_tests_neo4j_take(&chunks,
                                                       2u);

        if ( (size == 0u) ||
             ((size_t)(chunks.end - chunks.at) < size) )
        {
            chunks.bad = (size != 0u);
            break;
        }

        d_tests_neo4j_put(&chunks.text,
                          chunks.at,
                          size);
        chunks.at += size;
    }

    _server->heard_at = (size_t)(chunks.at - _server->heard.data);
    message.at        = chunks.text.data;
    message.end       = chunks.text.data + chunks.text.size;

    const unsigned marker = (unsigned)d_tests_neo4j_take(&message,
                                                         1u);
    const unsigned tag    = (unsigned)d_tests_neo4j_take(&message,
                                                         1u);
    size_t         kind   = 0u;

    while ( (kind < kinds) &&
            (dj_internal_tests_neo4j_messages[kind].tag != tag) )
    {
        ++kind;
    }

    if ( (chunks.bad)                 ||
         (message.bad)                ||
         ((marker & 0xF0u) != 0xB0u)  ||
         (kind == kinds) )
    {
        d_tests_neo4j_write(&message,
                            "<no message>");
        free(chunks.text.data);

        return d_tests_neo4j_keep(_server,
                                  &message.text);
    }

    d_tests_neo4j_write(&message,
                        dj_internal_tests_neo4j_messages[kind].name);

    for (unsigned i = 0u;
         ( (i < (marker & 0x0Fu)) &&
           (!message.bad) );
         ++i)
    {
        d_tests_neo4j_write(&message,
                            " ");
        d_tests_neo4j_show_value(&message);
    }

    if ( (message.bad) ||
         (message.at != message.end) )
    {
        d_tests_neo4j_write(&message,
                            "<and bytes that are no value>");
    }

    free(chunks.text.data);

    return d_tests_neo4j_keep(_server,
                              &message.text);
}

/*
d_tests_neo4j_heard_bytes
  What is not in messages: the handshake.
*/
const char*
d_tests_neo4j_heard_bytes(
    struct dj_tests_neo4j_server* _server,
    size_t                        _count
)
{
    struct dj_tests_neo4j_bytes text = { NULL, 0u, 0u };

    for (size_t i = 0u;
         ( (i < _count) &&
           (_server->heard_at < _server->heard.size) );
         ++i)
    {
        char digits[4];  // filled before it is read

        snprintf(digits,
                 sizeof(digits),
                 "%s%02X",
                 (i == 0u) ? ""
                           : " ",
                 _server->heard.data[_server->heard_at]);
        d_tests_neo4j_put(&text,
                          digits,
                          strlen(digits));
        ++_server->heard_at;
    }

    return d_tests_neo4j_keep(_server,
                              &text);
}

/*
d_tests_neo4j_hears
  A message at a time, so that a note shows the one that is wrong.
*/
bool
d_tests_neo4j_hears(
    struct dj_tests_neo4j_server* _server,
    const char*                   _messages
)
{
    const char* at = _messages;

    while (*at != '\0')
    {
        const char* const end   = strchr(at,
                                         '\n');
        const size_t      size  = (end) ? (size_t)(end - at)
                                        : strlen(at);
        const char* const heard = d_tests_neo4j_heard(_server);

        if ( (strlen(heard) != size) ||
             (memcmp(heard,
                     at,
                     size) != 0) )
        {
            d_test_suite_note_current("heard \"%s\" for \"%.*s\"",
                                      heard,
                                      (int)size,
                                      at);

            return false;
        }

        at += size + ((end) ? 1u
                            : 0u);
    }

    return true;
}


//==============================================================================
// THE CONNECTION
//==============================================================================

/**
 * @brief The connection's read: what the server says next, up to a chunk, and
 *        past that what the test has it report.
 *
 * @param[in,out] _connection  the server.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size.
 * @return the count and the error.
 */
static
struct dj_net_io_result
d_tests_neo4j_server_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    struct dj_tests_neo4j_server* const server =
        (struct dj_tests_neo4j_server*)_connection;
    const size_t left = server->says.size - server->says_at;
    const size_t most = ( (server->chunk != 0u) &&
                          (server->chunk < _size) ) ? server->chunk
                                                    : _size;
    const size_t part = (left < most) ? left
                                      : most;

    if (!server->open)
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CLOSED);
    }

    if (part == 0u)
    {
        return d_net_io_result_make(0u,
                                    server->ending);
    }

    memcpy(_buffer,
           server->says.data + server->says_at,
           part);
    server->says_at += part;

    return d_net_io_result_make(part,
                                D_NET_OK);
}

/**
 * @brief The connection's write: kept, until the server is gone.
 *
 * @param[in,out] _connection  the server.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return the count and the error.
 */
static
struct dj_net_io_result
d_tests_neo4j_server_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    struct dj_tests_neo4j_server* const server =
        (struct dj_tests_neo4j_server*)_connection;

    if ( (!server->open) ||
         ( (server->limit != 0u) &&
           ((server->heard.size + _size) > server->limit) ) )
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CONNECTION_RESET);
    }

    d_tests_neo4j_put(&server->heard,
                      _data,
                      _size);

    return d_net_io_result_make(_size,
                                D_NET_OK);
}

/**
 * @brief Whether the connection was not closed.
 *
 * @param[in] _connection  the server.
 * @return `true` until it is.
 */
static
bool
d_tests_neo4j_server_is_open(
    const struct dj_net_connection* _connection
)
{
    return ((const struct dj_tests_neo4j_server*)_connection)->open;
}

/**
 * @brief Closes the connection.
 *
 * @param[in,out] _connection  the server.
 */
static
void
d_tests_neo4j_server_close(
    struct dj_net_connection* _connection
)
{
    ((struct dj_tests_neo4j_server*)_connection)->open = false;

    return;
}

// dj_internal_tests_neo4j_vtable
//   table: the server's operations: the four a connection must have.
static const struct dj_net_connection_vtable dj_internal_tests_neo4j_vtable =
{
    d_tests_neo4j_server_read, d_tests_neo4j_server_write,
    d_tests_neo4j_server_is_open, d_tests_neo4j_server_close, NULL, NULL, NULL,
    NULL, NULL
};

/*
d_tests_neo4j_server_init
  All zero but for its operations, and open.
*/
void
d_tests_neo4j_server_init(
    struct dj_tests_neo4j_server* _server
)
{
    memset(_server,
           0,
           sizeof(*_server));
    (void)d_net_connection_init(&_server->base,
                                &dj_internal_tests_neo4j_vtable);
    _server->open = true;

    return;
}

/*
d_tests_neo4j_server_free
  Both sides, and the last text.
*/
void
d_tests_neo4j_server_free(
    struct dj_tests_neo4j_server* _server
)
{
    free(_server->says.data);
    free(_server->heard.data);
    free(_server->text);
    d_tests_neo4j_server_init(_server);

    return;
}


//==============================================================================
// HANDLES
//==============================================================================

/*
d_tests_neo4j_say_welcome
  From 5.7 on by the manifest, as a server of Neo4j 5.26 and later has it: the
version alone, and no capabilities.
*/
void
d_tests_neo4j_say_welcome(
    struct dj_tests_neo4j_server* _server,
    unsigned                      _bolt
)
{
    char       bytes[64];  // filled before it is read
    const bool lists = (_bolt >= 507u);

    snprintf(bytes,
             sizeof(bytes),
             "%s00 00 %02X %02X%s",
             (lists) ? "00 00 01 FF 01 "
                     : "",
             _bolt % 100u,
             _bolt / 100u,
             (lists) ? " 00"
                     : "");
    d_tests_neo4j_say_bytes(_server,
                            bytes);
    d_tests_neo4j_say(_server,
                      "SUCCESS {server: 'Neo4j/5.26.1', connection_id: "
                      "'bolt-7', hints: {}}");

    if (_bolt >= 501u)
    {
        d_tests_neo4j_say(_server,
                          "SUCCESS {}");
    }

    return;
}

/*
d_tests_neo4j_open
  The handshake is 20 bytes and, where the server lists its versions, 5 more.
*/
struct dj_neo4j*
d_tests_neo4j_open(
    struct dj_tests_neo4j_server*  _server,
    unsigned                       _bolt,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count
)
{
    const struct dj_neo4j_options options = { NULL, "ada", "secret", NULL, 0u,
                                              NULL };
    struct dj_neo4j* db  = NULL;
    char*            why = NULL;

    d_tests_neo4j_server_init(_server);
    d_tests_neo4j_say_welcome(_server,
                              _bolt);

    const int result = d_neo4j_adopt(&_server->base,
                                     false,
                                     &options,
                                     _settings,
                                     _count,
                                     &db,
                                     &why);

    if (result != 0)
    {
        d_test_suite_note_current("the layer did not connect: %d, %s",
                                  result,
                                  (why) ? why
                                        : "no reason");
    }

    d_db_free(why);
    (void)d_tests_neo4j_heard_bytes(_server,
                                    (_bolt >= 507u) ? 25u
                                                    : 20u);
    (void)d_tests_neo4j_heard(_server);

    if (_bolt >= 501u)
    {
        (void)d_tests_neo4j_heard(_server);
    }

    return db;
}

/*
d_tests_neo4j_done
  A handle whose connection stands says GOODBYE; one that lost it says nothing.
*/
bool
d_tests_neo4j_done(
    struct dj_neo4j*              _db,
    struct dj_tests_neo4j_server* _server
)
{
    const bool  stands = d_neo4j_is_open(_db);
    const char* more   = d_tests_neo4j_heard(_server);
    bool        good   = true;

    if (more[0] != '\0')
    {
        d_test_suite_note_current("the layer sent more than was looked at: %s",
                                  more);
        good = false;
    }

    if (_server->says_at != _server->says.size)
    {
        d_test_suite_note_current("%lu bytes the server said were not read",
                                  (unsigned long)(_server->says.size -
                                                  _server->says_at));
        good = false;
    }

    (void)d_neo4j_close(_db);
    more = d_tests_neo4j_heard(_server);

    if ( (_server->limit == 0u) &&
         (strcmp(more,
                 (stands) ? "GOODBYE"
                          : "") != 0) )
    {
        d_test_suite_note_current("closing sent %s",
                                  more);
        good = false;
    }

    d_tests_neo4j_server_free(_server);

    return good;
}
