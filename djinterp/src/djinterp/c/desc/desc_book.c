/*******************************************************************************
* djinterp [desc]                                                    desc_book.c
*
*   A workbook's tabs as text cells, declared in desc_book.h. Opening a
* workbook extracts its zip archive whole (util/archive): the parts stay in
* the extraction's arena, in the archive's order, with their names, modes
* and times. The package's relationships name the workbook part, and the
* workbook's name its worksheets and its shared strings, which are read into
* a list. Opening a tab reads its worksheet: the text before its rows, each
* row (its start tag, its cells, and the row as read) and the text after.
*   A cell's text is decoded from its element: a shared string's by its
* index, an inline string's from its runs, and any other cell's from its
* cached value; rich runs are joined, phonetic runs left out, and entities
* and _xHHHH_ escapes undone.
*   Saving writes each part again in its place: a worksheet with cells set is
* its text before its rows (its dimension widened where the rows grew), its
* rows (those unchanged as they were read) and its text after; the shared
* strings, with any added, are their part as read, the new items before its
* end, and their counts set. The archive is written whole again, DEFLATE'd.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_book.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_book.h"  // corresponding header
// std
#include <limits.h>  // LONG_MAX
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, malloc, realloc, strtoul
#include <string.h>  // memchr, memcmp, memcpy, memmove, memset, strchr,
                     // strcmp, strlen, strncmp, strpbrk, strrchr, strstr
// djinterp
#include "../../../../inc/djinterp/c/util/archive/archive_common.h"  // zip


/*
TABLE OF CONTENTS
=================
1.  TEXT
2.  XML
3.  THE PACKAGE
4.  THE SHARED STRINGS
5.  A TAB'S ROWS
6.  THE WORKBOOK
7.  READING AND WRITING CELLS
8.  ADDING A TAB
9.  SAVING
*/


//==============================================================================
// 1.  TEXT
//==============================================================================

// D_INTERNAL_DESC_BOOK_NONE
//   constant: no part, row or column.
#define D_INTERNAL_DESC_BOOK_NONE ((size_t)-1)

// D_INTERNAL_DESC_BOOK_ROWS
//   constant: the most rows a worksheet has, 1048576.
#define D_INTERNAL_DESC_BOOK_ROWS 1048576u

// D_INTERNAL_DESC_BOOK_COLUMNS
//   constant: the most columns a worksheet has, 16384 (XFD).
#define D_INTERNAL_DESC_BOOK_COLUMNS 16384u

// D_INTERNAL_DESC_BOOK_PATH
//   constant: the room for a part's name.
#define D_INTERNAL_DESC_BOOK_PATH 512u

// dj_internal_desc_book_text
//   struct: a text that grows: its bytes, always ended, their count and the
// room.
struct dj_internal_desc_book_text
{
    char*  data;
    size_t length;
    size_t capacity;
};

/**
 * @brief Adds bytes to a text, growing it.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _data  the bytes.
 * @param[in]     _size  how many.
 * @return 0 when added; -1 for no memory.
 */
static
int
d_internal_desc_book_add(
    struct dj_internal_desc_book_text* _text,
    const char*                        _data,
    size_t                             _size
)
{
    // room for the bytes and the end
    if (_text->length + _size + 1u > _text->capacity)
    {
        size_t capacity = (_text->capacity > 0u) ? _text->capacity : 256u;

        // the capacity doubled until the text fits
        while (_text->length + _size + 1u > capacity)
        {
            capacity *= 2u;
        }

        char* grown = (char*)realloc(_text->data,
                                     capacity);

        // no memory: the text stays as it was
        if (grown == NULL)
        {
            return -1;
        }

        _text->data     = grown;
        _text->capacity = capacity;
    }

    if (_size > 0u)
    {
        memcpy(_text->data + _text->length,
               _data,
               _size);
    }

    _text->length              += _size;
    _text->data[_text->length]  = '\0';

    return 0;
}

/**
 * @brief Adds an ended string to a text.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _string  the string.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_put(
    struct dj_internal_desc_book_text* _text,
    const char*                        _string
)
{
    return d_internal_desc_book_add(_text,
                                    _string,
                                    strlen(_string));
}

/**
 * @brief Adds a text escaped for XML, as an element's content or an
 *        attribute's value: & < > " escaped, and control characters other than
 *        tab, line feed and return as SpreadsheetML's _xHHHH_.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _string  the string, UTF-8.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_escape(
    struct dj_internal_desc_book_text* _text,
    const char*                        _string
)
{
    int held = 0;

    // each byte, the five XML marks written as entities
    for (const char* at = _string;
         ( (held == 0) &&
           (*at != '\0') );
         ++at)
    {
        const unsigned char c          = (unsigned char)*at;
        char                code[16]   = { 0 };

        if (c == '&')
        {
            held = d_internal_desc_book_put(_text,
                                            "&amp;");
        }
        else if (c == '<')
        {
            held = d_internal_desc_book_put(_text,
                                            "&lt;");
        }
        else if (c == '>')
        {
            held = d_internal_desc_book_put(_text,
                                            "&gt;");
        }
        else if (c == '"')
        {
            held = d_internal_desc_book_put(_text,
                                            "&quot;");
        }
        else if ( (c < 0x20u)  &&
                  (c != '\t')  &&
                  (c != '\n')  &&
                  (c != '\r') )
        {
            (void)snprintf(code,
                           sizeof(code),
                           "_x%04X_",
                           (unsigned)c);
            held = d_internal_desc_book_put(_text,
                                            code);
        }
        else
        {
            held = d_internal_desc_book_add(_text,
                                            at,
                                            1u);
        }
    }

    return held;
}

/**
 * @brief Copies bytes into a new ended string.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return the string, which the caller frees; NULL for no memory.
 */
static
char*
d_internal_desc_book_copy(
    const char* _data,
    size_t      _size
)
{
    char* const copy = (char*)malloc(_size + 1u);

    // the copy, ended with a zero
    if (copy != NULL)
    {
        if (_size > 0u)
        {
            memcpy(copy,
                   _data,
                   _size);
        }

        copy[_size] = '\0';
    }

    return copy;
}

/**
 * @brief Writes why something failed, where there is room for it.
 *
 * @param[out] _why       the room; may be NULL.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _what      what to say.
 * @param[in]  _name      a name it is about, or NULL.
 */
static
void
d_internal_desc_book_why(
    char*       _why,
    size_t      _capacity,
    const char* _what,
    const char* _name
)
{
    // why, where there is a buffer for it
    if ( (_why != NULL) &&
         (_capacity > 0u) )
    {
        (void)snprintf(_why,
                       _capacity,
                       (_name != NULL) ? "%s '%s'" : "%s",
                       _what,
                       (_name != NULL) ? _name : "");
    }

    return;
}


//==============================================================================
// 2.  XML
//==============================================================================

/**
 * @brief Whether a tag at a place is an element of a local name, its prefix
 *        set aside: `<row`, `<x:row`, and with _closing, `</row`.
 *
 * @param[in] _xml      the text.
 * @param[in] _size     its length.
 * @param[in] _at       the place of a '<'.
 * @param[in] _local    the local name.
 * @param[in] _closing  1 for an end tag.
 * @return 1 when it is; 0 when not.
 */
static
int
d_internal_desc_book_is(
    const char* _xml,
    size_t      _size,
    size_t      _at,
    const char* _local,
    int         _closing
)
{
    const size_t local = strlen(_local);
    size_t       name  = _at + 1u + (size_t)(_closing != 0);
    size_t       end   = name;

    // no tag, or a closing tag asked for and this one opens
    if ( (_at >= _size)      ||
         (_xml[_at] != '<')  ||
         ( (_closing != 0) &&
           ( (name > _size) ||
             (_xml[name - 1u] != '/') ) ) )
    {
        return 0;
    }

    // the name runs to a space, '>' or '/'
    while ( (end < _size) &&
            (strchr(" \t\r\n>/",
                    _xml[end]) == NULL) )
    {
        ++end;
    }

    // its local name: after a prefix's ':'
    for (size_t i = name; i < end; ++i)
    {
        // a prefix before the local name
        if (_xml[i] == ':')
        {
            name = i + 1u;
        }
    }

    return ( (end - name == local) &&
             (memcmp(_xml + name,
                     _local,
                     local) == 0) ) ? 1 : 0;
}

/**
 * @brief The next tag of a local name at or after a place.
 *
 * @param[in] _xml      the text.
 * @param[in] _from     where to look from.
 * @param[in] _to       where to stop.
 * @param[in] _local    the local name.
 * @param[in] _closing  1 for an end tag.
 * @return its '<''s place; D_INTERNAL_DESC_BOOK_NONE for none.
 */
static
size_t
d_internal_desc_book_find(
    const char* _xml,
    size_t      _from,
    size_t      _to,
    const char* _local,
    int         _closing
)
{
    // each tag in the span, for the one named
    for (size_t at = _from; at < _to; ++at)
    {
        if ( (_xml[at] == '<') &&
             (d_internal_desc_book_is(_xml,
                                      _to,
                                      at,
                                      _local,
                                      _closing) != 0) )
        {
            return at;
        }
    }

    return D_INTERNAL_DESC_BOOK_NONE;
}

/**
 * @brief Where a tag ends: one past its '>', quoted values passed over.
 *
 * @param[in] _xml   the text.
 * @param[in] _at    the tag's '<'.
 * @param[in] _to    where the text ends.
 * @return the place; D_INTERNAL_DESC_BOOK_NONE for a tag not ended.
 */
static
size_t
d_internal_desc_book_tag_end(
    const char* _xml,
    size_t      _at,
    size_t      _to
)
{
    char quote = '\0';

    // the tag's end, quoted values passed over
    for (size_t i = _at; i < _to; ++i)
    {
        // inside a quoted value: only its quote ends it
        if (quote != '\0')
        {
            quote = (_xml[i] == quote) ? '\0' : quote;
        }
        else if ( (_xml[i] == '"') ||
                  (_xml[i] == '\'') )
        {
            quote = _xml[i];
        }
        else if (_xml[i] == '>')
        {
            return i + 1u;
        }
    }

    return D_INTERNAL_DESC_BOOK_NONE;
}

/**
 * @brief Where an element ends: one past its end tag, or past its start tag
 *        where that closes it (`<c r="A1"/>`).
 *
 * @param[in] _xml    the text.
 * @param[in] _at     its start tag's '<'.
 * @param[in] _to     where the text ends.
 * @param[in] _local  its local name; the element holds none of its own name.
 * @return the place; D_INTERNAL_DESC_BOOK_NONE for an element not ended.
 */
static
size_t
d_internal_desc_book_element_end(
    const char* _xml,
    size_t      _at,
    size_t      _to,
    const char* _local
)
{
    const size_t open = d_internal_desc_book_tag_end(_xml,
                                                     _at,
                                                     _to);
    size_t       close = D_INTERNAL_DESC_BOOK_NONE;

    // no such element
    if (open == D_INTERNAL_DESC_BOOK_NONE)
    {
        return D_INTERNAL_DESC_BOOK_NONE;
    }

    // a start tag that closes the element
    if (_xml[open - 2u] == '/')
    {
        return open;
    }

    close = d_internal_desc_book_find(_xml,
                                      open,
                                      _to,
                                      _local,
                                      1);

    return (close == D_INTERNAL_DESC_BOOK_NONE)
        ? D_INTERNAL_DESC_BOOK_NONE
        : d_internal_desc_book_tag_end(_xml,
                                       close,
                                       _to);
}

/**
 * @brief Writes a code point as UTF-8.
 *
 * @param[in]  _code  the code point.
 * @param[out] _utf8  its bytes: room for 4.
 * @return how many bytes, 1 to 4.
 */
static
size_t
d_internal_desc_book_utf8(
    unsigned long _code,
    char*         _utf8
)
{
    size_t n = 0u;

    // one byte, two, three or four, by the code's size
    if (_code < 0x80ul)
    {
        _utf8[n++] = (char)_code;
    }
    else if (_code < 0x800ul)
    {
        _utf8[n++] = (char)(0xC0ul | (_code >> 6));
        _utf8[n++] = (char)(0x80ul | (_code & 0x3Ful));
    }
    else if (_code < 0x10000ul)
    {
        _utf8[n++] = (char)(0xE0ul | (_code >> 12));
        _utf8[n++] = (char)(0x80ul | ((_code >> 6) & 0x3Ful));
        _utf8[n++] = (char)(0x80ul | (_code & 0x3Ful));
    }
    else
    {
        _utf8[n++] = (char)(0xF0ul | ((_code >> 18) & 0x07ul));
        _utf8[n++] = (char)(0x80ul | ((_code >> 12) & 0x3Ful));
        _utf8[n++] = (char)(0x80ul | ((_code >> 6) & 0x3Ful));
        _utf8[n++] = (char)(0x80ul | (_code & 0x3Ful));
    }

    return n;
}

/**
 * @brief Decodes XML text: its five entities, character references, and
 *        SpreadsheetML's _xHHHH_ escapes, each written as UTF-8.
 *
 * @param[in,out] _out   the text decoded is added to.
 * @param[in]     _xml   the text.
 * @param[in]     _size  how many bytes.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_decode(
    struct dj_internal_desc_book_text* _out,
    const char*                        _xml,
    size_t                             _size
)
{
    int held = d_internal_desc_book_add(_out,
                                        "",
                                        0u);

    // each byte, entities decoded
    for (size_t i = 0u;
         ( (held == 0) &&
           (i < _size) );
         ++i)
    {
        unsigned long code = 0ul;
        size_t        used = 0u;

        // an entity or a reference: its code, and how many bytes it took
        if (_xml[i] == '&')
        {
            static const char* const names[5] = { "amp;", "lt;", "gt;",
                                                  "quot;", "apos;" };
            static const char        chars[5] = { '&', '<', '>', '"', '\'' };

            // the five named entities
            for (size_t n = 0u; n < 5u; ++n)
            {
                const size_t length = strlen(names[n]);

                if ( (i + 1u + length <= _size) &&
                     (memcmp(_xml + i + 1u,
                             names[n],
                             length) == 0) )
                {
                    code = (unsigned long)(unsigned char)chars[n];
                    used = 1u + length;
                }
            }

            // else a numbered one, decimal or hexadecimal: its number copied,
            // since strtoul reads up to a byte that is no digit, and the text
            // may end before one
            if ( (used == 0u)      &&
                 (i + 2u < _size)  &&
                 (_xml[i + 1u] == '#') )
            {
                char         number[32] = { 0 };
                const size_t left       = _size - i - 2u;
                char*        end        = NULL;

                memcpy(number,
                       _xml + i + 2u,
                       (left < sizeof(number)) ? left : sizeof(number) - 1u);

                const int hex = ( (number[0] == 'x') ||
                                  (number[0] == 'X') ) ? 1 : 0;

                code = strtoul(number + hex,
                               &end,
                               (hex != 0) ? 16 : 10);
                used = (*end == ';') ? (size_t)(end - number) + 3u : 0u;
            }
        }
        else if ( (_xml[i] == '_')       &&
                  (i + 7u <= _size)      &&
                  (_xml[i + 1u] == 'x')  &&
                  (_xml[i + 6u] == '_') )
        {
            char  hex[5] = { _xml[i + 2u], _xml[i + 3u], _xml[i + 4u],
                             _xml[i + 5u], '\0' };
            char* end    = NULL;

            code = strtoul(hex,
                           &end,
                           16);
            used = ( (end == hex + 4) &&
                     (strchr(hex,
                             ' ') == NULL) ) ? 7u : 0u;
        }

        if (used == 0u)
        {
            held = d_internal_desc_book_add(_out,
                                            _xml + i,
                                            1u);
        }
        else
        {
            char         utf8[4] = { 0 };
            const size_t n       = d_internal_desc_book_utf8(code,
                                                             utf8);

            held = d_internal_desc_book_add(_out,
                                            utf8,
                                            n);
            i   += used - 1u;
        }
    }

    return held;
}

/**
 * @brief An attribute's value, by its local name, decoded.
 *
 * @param[in]  _xml    the text.
 * @param[in]  _at     the tag's '<'.
 * @param[in]  _end    one past its '>'.
 * @param[in]  _local  the attribute's local name: "id" finds `r:id`.
 * @param[out] _out    the value; emptied first.
 * @return 1 when found; 0 when not; -1 for no memory.
 */
static
int
d_internal_desc_book_attribute(
    const char*                        _xml,
    size_t                             _at,
    size_t                             _end,
    const char*                        _local,
    struct dj_internal_desc_book_text* _out
)
{
    const size_t local = strlen(_local);
    size_t       i     = _at + 1u;

    _out->length = 0u;

    // past the element's name
    while ( (i < _end) &&
            (strchr(" \t\r\n>/",
                    _xml[i]) == NULL) )
    {
        ++i;
    }

    // each attribute: its name, '=', and its quoted value
    while (i < _end)
    {
        // the spaces before an attribute's name
        while ( (i < _end) &&
                (strchr(" \t\r\n",
                        _xml[i]) != NULL) )
        {
            ++i;
        }

        size_t name = i;

        // the attribute's name
        while ( (i < _end) &&
                (strchr(" \t\r\n=>/",
                        _xml[i]) == NULL) )
        {
            ++i;
        }

        size_t stop = i;

        // up to its quote
        while ( (i < _end)         &&
                (_xml[i] != '"')   &&
                (_xml[i] != '\'')  &&
                (_xml[i] != '>') )
        {
            ++i;
        }

        if ( (i >= _end) ||
             (_xml[i] == '>') )
        {
            return 0;
        }

        char quote = _xml[i++];

        {
            const size_t value = i;
            size_t       colon = name;

            // its value, up to the closing quote
            while ( (i < _end) &&
                    (_xml[i] != quote) )
            {
                ++i;
            }

            // the name's local part, after any prefix
            for (size_t c = name; c < stop; ++c)
            {
                colon = (_xml[c] == ':') ? c + 1u : colon;
            }

            // the attribute named: its value, decoded
            if ( (stop - colon == local) &&
                 (memcmp(_xml + colon,
                         _local,
                         local) == 0) )
            {
                return (d_internal_desc_book_decode(_out,
                                                    _xml + value,
                                                    i - value) == 0) ? 1
                                                                      : -1;
            }
        }

        ++i;
    }

    return 0;
}

/**
 * @brief The text of the `<t>` elements in a stretch of XML, joined, those in
 *        phonetic runs (`<rPh>`) left out: a shared string's or an inline
 *        string's text.
 *
 * @param[in]  _xml   the text.
 * @param[in]  _from  where the stretch starts.
 * @param[in]  _to    where it ends.
 * @param[out] _out   the text; emptied first.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_runs(
    const char*                        _xml,
    size_t                             _from,
    size_t                             _to,
    struct dj_internal_desc_book_text* _out
)
{
    size_t at = _from;

    _out->length = 0u;
    int held = d_internal_desc_book_add(_out,
                                        "",
                                        0u);

    // each run of text in the span
    while ( (held == 0) &&
            (at < _to) )
    {
        const size_t t   = d_internal_desc_book_find(_xml,
                                                     at,
                                                     _to,
                                                     "t",
                                                     0);
        const size_t rph = d_internal_desc_book_find(_xml,
                                                     at,
                                                     _to,
                                                     "rPh",
                                                     0);

        // a phonetic run before the next <t>: passed over whole
        if ( (rph != D_INTERNAL_DESC_BOOK_NONE) &&
             ( (t == D_INTERNAL_DESC_BOOK_NONE) ||
               (rph < t) ) )
        {
            at = d_internal_desc_book_element_end(_xml,
                                                  rph,
                                                  _to,
                                                  "rPh");
            at = (at == D_INTERNAL_DESC_BOOK_NONE) ? _to : at;

            continue;
        }

        if (t == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        size_t open  = d_internal_desc_book_tag_end(_xml,
                                                    t,
                                                    _to);
        size_t close = (open == D_INTERNAL_DESC_BOOK_NONE)
                   ? D_INTERNAL_DESC_BOOK_NONE
                   : (_xml[open - 2u] == '/')
                       ? open
                       : d_internal_desc_book_find(_xml,
                                                   open,
                                                   _to,
                                                   "t",
                                                   1);

        // an unclosed run ends the text
        if (close == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        // its content, decoded and joined
        if (close > open)
        {
            held = d_internal_desc_book_decode(_out,
                                               _xml + open,
                                               close - open);
        }

        at = close + 1u;
    }

    return held;
}


//==============================================================================
// 3.  THE PACKAGE
//==============================================================================

// dj_internal_desc_book_row
//   struct: a row of a tab: its number from 0; its start tag's attributes; the
// row as read, or NULL for one made; its cells, in their columns' order; and
// whether a cell of it was set.
struct dj_internal_desc_book_row;

// dj_internal_desc_book_cell
//   struct: a cell: its column from 0; its element, as read or as made; its
// text; and whether it held a shared string, for the strings' count.
struct dj_internal_desc_book_cell
{
    size_t column;
    char*  xml;
    char*  text;
    int    shared;
};

struct dj_internal_desc_book_row
{
    size_t                             number;
    char*                              attributes;
    char*                              xml;
    struct dj_internal_desc_book_cell* cells;
    size_t                             count;
    size_t                             capacity;
    int                                changed;
};

struct dj_desc_tab
{
    struct dj_desc_book*              book;
    char*                             name;
    size_t                            part;
    char*                             head;
    char*                             tail;
    struct dj_internal_desc_book_row* rows;
    size_t                            count;
    size_t                            capacity;
    size_t                            columns;
    int                               empty;
    int                               changed;
};

struct dj_desc_book
{
    void*                    arena;
    struct dj_archive_entry* entries;
    size_t                   count;
    size_t                   workbook;
    char                     folder[D_INTERNAL_DESC_BOOK_PATH];
    size_t                   strings;
    char**                   shared;
    size_t                   shared_count;
    size_t                   shared_capacity;
    size_t                   shared_read;
    long                     shared_references;
    struct dj_desc_tab**     tabs;
    size_t                   tab_count;
    char**                   owned;
    size_t                   owned_count;
};

/**
 * @brief A part by its name.
 *
 * @param[in] _book  the workbook.
 * @param[in] _name  the part's name, without a leading '/'.
 * @return its index; D_INTERNAL_DESC_BOOK_NONE for none.
 */
static
size_t
d_internal_desc_book_part(
    const struct dj_desc_book* _book,
    const char*                _name
)
{
    const size_t length = strlen(_name);

    // each part of the book, for the one named
    for (size_t i = 0u; i < _book->count; ++i)
    {
        const struct dj_archive_entry* const entry = &_book->entries[i];

        if ( (entry->name.length == length) &&
             (memcmp(entry->name.data,
                     _name,
                     length) == 0) )
        {
            return i;
        }
    }

    return D_INTERNAL_DESC_BOOK_NONE;
}

/**
 * @brief A relationship's target as a part's name: from the package's root
 *        where it starts with '/', else from the folder of the part the
 *        relationships are of; each "../" takes a folder off and each "./"
 *        is passed over.
 *
 * @param[in]  _folder    the folder, ending in '/', or "".
 * @param[in]  _target    the target.
 * @param[out] _out       the part's name.
 * @param[in]  _capacity  _out's size.
 * @return 0; -1 for a name too long.
 */
static
int
d_internal_desc_book_resolve(
    const char* _folder,
    const char* _target,
    char*       _out,
    size_t      _capacity
)
{
    size_t length = 0u;

    // a target from the package's root
    if (_target[0] == '/')
    {
        ++_target;
    }
    else if (strlen(_folder) < _capacity)
    {
        length = strlen(_folder);
        memcpy(_out,
               _folder,
               length);
    }

    // each segment: "..", ".", or a name and its '/'
    while (*_target != '\0')
    {
        const char* const slash = strchr(_target,
                                         '/');
        const size_t      size  = (slash != NULL) ? (size_t)(slash - _target)
                                                  : strlen(_target);

        // "..": up one folder
        if ( (size == 2u) &&
             (memcmp(_target,
                     "..",
                     2u) == 0) )
        {
            length -= (length > 0u) ? 1u : 0u;

            // back to the folder's slash
            while ( (length > 0u) &&
                    (_out[length - 1u] != '/') )
            {
                --length;
            }
        }
        else if ( (size != 1u) ||
                  (_target[0] != '.') )
        {
            // no room for the name
            if (length + size + 2u > _capacity)
            {
                return -1;
            }

            memcpy(_out + length,
                   _target,
                   size);
            length += size;
            _out[length] = '/';
            length += (slash != NULL) ? 1u : 0u;
        }

        _target += size + ((slash != NULL) ? 1u : 0u);
    }

    _out[length] = '\0';

    return 0;
}

/**
 * @brief The name of a part's relationships part: "xl/workbook.xml" has
 *        "xl/_rels/workbook.xml.rels".
 *
 * @param[in]  _part      the part's name.
 * @param[in]  _length    its length.
 * @param[out] _out       the name.
 * @param[in]  _capacity  _out's size.
 * @return 0; -1 for a name too long.
 */
static
int
d_internal_desc_book_rels(
    const char* _part,
    size_t      _length,
    char*       _out,
    size_t      _capacity
)
{
    size_t folder = _length;

    // the part's folder
    while ( (folder > 0u) &&
            (_part[folder - 1u] != '/') )
    {
        --folder;
    }

    // no room for the relationships' name
    if (_length + sizeof("_rels/.rels") > _capacity)
    {
        return -1;
    }

    memcpy(_out,
           _part,
           folder);
    memcpy(_out + folder,
           "_rels/",
           6u);
    memcpy(_out + folder + 6u,
           _part + folder,
           _length - folder);
    memcpy(_out + 6u + _length,
           ".rels",
           sizeof(".rels"));

    return 0;
}

/**
 * @brief Finds a relationship in a relationships part, by its type's last
 *        word or by its id, and gives its target as a part's name.
 *
 * @param[in]  _book      the workbook.
 * @param[in]  _rels      the relationships part's name.
 * @param[in]  _folder    the folder its targets are from.
 * @param[in]  _type      the type's last word ("worksheet"), or NULL.
 * @param[in]  _id        the id ("rId2"), or NULL.
 * @param[out] _out       the part's name.
 * @param[in]  _capacity  _out's size.
 * @return 1 when found; 0 when not; -1 for no memory.
 */
static
int
d_internal_desc_book_relation(
    const struct dj_desc_book* _book,
    const char*                _rels,
    const char*                _folder,
    const char*                _type,
    const char*                _id,
    char*                      _out,
    size_t                     _capacity
)
{
    const size_t part   = d_internal_desc_book_part(_book,
                                                    _rels);
    size_t       at     = 0u;
    int          found  = 0;
    struct dj_internal_desc_book_text value = { NULL, 0u, 0u };

    // no relationships part: none
    if (part == D_INTERNAL_DESC_BOOK_NONE)
    {
        return 0;
    }

    const char* xml  = (const char*)_book->entries[part].data.data;
    size_t      size = _book->entries[part].data.size;

    // each relationship, until one matches
    while ( (found == 0) &&
            ( (at = d_internal_desc_book_find(xml,
                                              at,
                                              size,
                                              "Relationship",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_tag_end(xml,
                                                        at,
                                                        size);
        int          held = 1;

        // an unclosed tag ends the search
        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        // a type asked for: the type's last word must match
        if (_type != NULL)
        {
            held = d_internal_desc_book_attribute(xml,
                                                  at,
                                                  end,
                                                  "Type",
                                                  &value);
            const char* slash = (held == 1) ? strrchr(value.data,
                                                      '/') : NULL;
            held  = ( (slash != NULL) &&
                      (strcmp(slash + 1,
                              _type) == 0) ) ? held : 0;
        }

        // an id asked for: it must match
        if ( (held == 1) &&
             (_id != NULL) )
        {
            held = d_internal_desc_book_attribute(xml,
                                                  at,
                                                  end,
                                                  "Id",
                                                  &value);
            held = ( (held == 1) &&
                     (strcmp(value.data,
                             _id) == 0) ) ? 1 : held;
            held = ( (held == 1) &&
                     (strcmp(value.data,
                             _id) != 0) ) ? 0 : held;
        }

        // a match: its target, resolved from the folder
        if ( (held == 1) &&
             (d_internal_desc_book_attribute(xml,
                                             at,
                                             end,
                                             "Target",
                                             &value) == 1) )
        {
            found = (d_internal_desc_book_resolve(_folder,
                                                  value.data,
                                                  _out,
                                                  _capacity) == 0) ? 1 : 0;
        }

        found = (held < 0) ? -1 : found;
        at    = end;
    }

    free(value.data);

    return found;
}


//==============================================================================
// 4.  THE SHARED STRINGS
//==============================================================================

/**
 * @brief Adds a string to the shared strings' list.
 *
 * @param[in,out] _book  the workbook.
 * @param[in]     _text  the string, taken: the list frees it.
 * @return 0; -1 for no memory, _text freed.
 */
static
int
d_internal_desc_book_share(
    struct dj_desc_book* _book,
    char*                _text
)
{
    // the list full: its room doubled
    if (_book->shared_count == _book->shared_capacity)
    {
        const size_t capacity = (_book->shared_capacity > 0u)
            ? _book->shared_capacity * 2u
            : 64u;
        char** const grown    = (char**)realloc(_book->shared,
                                                capacity * sizeof(char*));

        // no memory: the text freed
        if (grown == NULL)
        {
            free(_text);

            return -1;
        }

        _book->shared          = grown;
        _book->shared_capacity = capacity;
    }

    _book->shared[_book->shared_count++] = _text;

    return 0;
}

/**
 * @brief Reads the shared strings' part, an item a string.
 *
 * @param[in,out] _book  the workbook, its `strings` part found.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_strings(
    struct dj_desc_book* _book
)
{
    const char*  xml  = (const char*)_book->entries[_book->strings].data.data;
    const size_t size = _book->entries[_book->strings].data.size;
    size_t       at   = 0u;
    int          held = 0;
    struct dj_internal_desc_book_text text = { NULL, 0u, 0u };

    // each item
    while ( (held == 0) &&
            ( (at = d_internal_desc_book_find(xml,
                                              at,
                                              size,
                                              "si",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_element_end(xml,
                                                            at,
                                                            size,
                                                            "si");

        // an unclosed item ends the list
        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        held = d_internal_desc_book_runs(xml,
                                         at,
                                         end,
                                         &text);

        // the item's text kept, in order
        if (held == 0)
        {
            char* const copy = d_internal_desc_book_copy(text.data,
                                                         text.length);

            held = (copy != NULL) ? d_internal_desc_book_share(_book,
                                                               copy)
                                  : -1;
        }

        at = end;
    }

    free(text.data);
    _book->shared_read = _book->shared_count;

    return held;
}

/**
 * @brief A string's index among the shared strings, added where it is not
 *        among them.
 *
 * @param[in,out] _book  the workbook.
 * @param[in]     _text  the string.
 * @return its index; D_INTERNAL_DESC_BOOK_NONE for no memory.
 */
static
size_t
d_internal_desc_book_index(
    struct dj_desc_book* _book,
    const char*          _text
)
{
    // the shared strings, for this text
    for (size_t i = 0u; i < _book->shared_count; ++i)
    {
        if (strcmp(_book->shared[i],
                   _text) == 0)
        {
            return i;
        }
    }

    char* copy = d_internal_desc_book_copy(_text,
                                           strlen(_text));

    return ( (copy != NULL) &&
             (d_internal_desc_book_share(_book,
                                         copy) == 0) )
        ? _book->shared_count - 1u
        : D_INTERNAL_DESC_BOOK_NONE;
}


//==============================================================================
// 5.  A TAB'S ROWS
//==============================================================================

/**
 * @brief Reads a cell reference: "B12" is column 1 of row 11.
 *
 * @param[in]  _reference  the reference.
 * @param[out] _row        its row, from 0; untouched where it has none.
 * @param[out] _column     its column, from 0.
 * @return 1 for a column and a row; 0 for a column alone or a reference
 *         that does not read.
 */
static
int
d_internal_desc_book_reference(
    const char* _reference,
    size_t*     _row,
    size_t*     _column
)
{
    size_t      column = 0u;
    const char* at     = _reference;

    // the column's letters, base 26
    while ( (*at >= 'A') &&
            (*at <= 'Z') )
    {
        column = column * 26u + (size_t)(*at - 'A' + 1);
        ++at;
    }

    // no letters, or a column past the last
    if ( (at == _reference) ||
         (column > D_INTERNAL_DESC_BOOK_COLUMNS) )
    {
        return 0;
    }

    *_column = column - 1u;

    // the row's number, from 1
    if ( (*at >= '1') &&
         (*at <= '9') )
    {
        const unsigned long row = strtoul(at,
                                          NULL,
                                          10);

        // a row past the last: no reference
        if ( (row >= 1ul) &&
             (row <= D_INTERNAL_DESC_BOOK_ROWS) )
        {
            *_row = (size_t)row - 1u;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Writes a cell reference: column 1 of row 11 is "B12".
 *
 * @param[in]  _row     the row, from 0.
 * @param[in]  _column  the column, from 0.
 * @param[out] _out     at least 16 bytes.
 */
static
void
d_internal_desc_book_name(
    size_t _row,
    size_t _column,
    char*  _out
)
{
    char   letters[8] = { 0 };
    size_t count      = 0u;
    size_t column     = _column + 1u;

    // the column's letters, last first
    while ( (column > 0u) &&
            (count < sizeof(letters)) )
    {
        letters[count++] = (char)('A' + (int)((column - 1u) % 26u));
        column           = (column - 1u) / 26u;
    }

    // then written first first
    for (size_t i = 0u; i < count; ++i)
    {
        _out[i] = letters[count - 1u - i];
    }

    (void)snprintf(_out + count,
                   16u - count,
                   "%lu",
                   (unsigned long)_row + 1ul);

    return;
}

/**
 * @brief Reads a cell's text from its element: a shared string by its index,
 *        an inline string from its runs, and any other cell's cached value.
 *
 * @param[in]  _book   the workbook.
 * @param[in]  _xml    the text.
 * @param[in]  _at     the cell's '<'.
 * @param[in]  _end    one past its element.
 * @param[out] _cell   its text and whether it held a shared string.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_cell_text(
    const struct dj_desc_book*         _book,
    const char*                        _xml,
    size_t                             _at,
    size_t                             _end,
    struct dj_internal_desc_book_cell* _cell
)
{
    struct dj_internal_desc_book_text kind  = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text text  = { NULL, 0u, 0u };
    const size_t open = d_internal_desc_book_tag_end(_xml,
                                                     _at,
                                                     _end);
    int          held = (d_internal_desc_book_attribute(_xml,
                                                        _at,
                                                        open,
                                                        "t",
                                                        &kind) < 0) ? -1 : 0;
    const char*  type = (kind.data != NULL) ? kind.data : "";

    // an inline string: its runs
    if ( (held == 0) &&
         (strcmp(type,
                 "inlineStr") == 0) )
    {
        held = d_internal_desc_book_runs(_xml,
                                         open,
                                         _end,
                                         &text);
    }
    else if (held == 0)
    {
        const size_t v     = d_internal_desc_book_find(_xml,
                                                       open,
                                                       _end,
                                                       "v",
                                                       0);
        const size_t start = (v != D_INTERNAL_DESC_BOOK_NONE)
            ? d_internal_desc_book_tag_end(_xml,
                                           v,
                                           _end)
            : D_INTERNAL_DESC_BOOK_NONE;
        const size_t stop  = (start != D_INTERNAL_DESC_BOOK_NONE)
            ? d_internal_desc_book_find(_xml,
                                        start,
                                        _end,
                                        "v",
                                        1)
            : D_INTERNAL_DESC_BOOK_NONE;

        held = d_internal_desc_book_add(&text,
                                        "",
                                        0u);

        // its value, decoded
        if ( (held == 0) &&
             (stop != D_INTERNAL_DESC_BOOK_NONE) )
        {
            held = d_internal_desc_book_decode(&text,
                                               _xml + start,
                                               stop - start);
        }

        // a shared string's index: the string
        if ( (held == 0) &&
             (strcmp(type,
                     "s") == 0) )
        {
            const unsigned long index = strtoul(text.data,
                                                NULL,
                                                10);

            _cell->shared = 1;
            text.length   = 0u;
            held          =
                d_internal_desc_book_put(&text,
                                         (index < _book->shared_read)
                                             ? _book->shared[index]
                                             : "");
        }
    }

    _cell->text = (held == 0) ? d_internal_desc_book_copy(text.data,
                                                          text.length)
                              : NULL;
    free(kind.data);
    free(text.data);

    return (_cell->text != NULL) ? 0 : -1;
}

/**
 * @brief Makes room for more cells in a row.
 *
 * @param[in,out] _row  the row.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_grow(
    struct dj_internal_desc_book_row* _row
)
{
    const size_t capacity = (_row->capacity > 0u) ? _row->capacity * 2u : 8u;
    struct dj_internal_desc_book_cell* const grown =
        (struct dj_internal_desc_book_cell*)realloc(_row->cells,
                                                    capacity * sizeof(*grown));

    // no memory: the row stays as it was
    if (grown == NULL)
    {
        return -1;
    }

    _row->cells    = grown;
    _row->capacity = capacity;

    return 0;
}

/**
 * @brief Reads a row's cells.
 *
 * @param[in]     _book  the workbook.
 * @param[in]     _xml   the worksheet.
 * @param[in]     _at    the row's '<'.
 * @param[in]     _end   one past its element.
 * @param[in,out] _row   the row; its cells added.
 * @param[in,out] _tab   the tab; its columns widened.
 * @return 0; -1 for a cell past the worksheet's columns, or no memory.
 */
static
int
d_internal_desc_book_cells(
    const struct dj_desc_book*        _book,
    const char*                       _xml,
    size_t                            _at,
    size_t                            _end,
    struct dj_internal_desc_book_row* _row,
    struct dj_desc_tab*               _tab
)
{
    size_t at     = d_internal_desc_book_tag_end(_xml,
                                                 _at,
                                                 _end);
    size_t column = 0u;
    struct dj_internal_desc_book_text reference = { NULL, 0u, 0u };

    // each cell of the row
    while ( (at != D_INTERNAL_DESC_BOOK_NONE) &&
            ( (at = d_internal_desc_book_find(_xml,
                                              at,
                                              _end,
                                              "c",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t stop = d_internal_desc_book_element_end(_xml,
                                                             at,
                                                             _end,
                                                             "c");
        const size_t open = d_internal_desc_book_tag_end(_xml,
                                                         at,
                                                         _end);
        size_t       row  = 0u;
        struct dj_internal_desc_book_cell cell = { 0u, NULL, NULL, 0 };

        // an unclosed cell, or one with no reference, ends the row
        if ( (stop == D_INTERNAL_DESC_BOOK_NONE) ||
             (d_internal_desc_book_attribute(_xml,
                                             at,
                                             open,
                                             "r",
                                             &reference) < 0) )
        {
            break;
        }

        // its column: by its reference, else the one after the last
        if (reference.length > 0u)
        {
            (void)d_internal_desc_book_reference(reference.data,
                                                 &row,
                                                 &column);
        }

        cell.column = column++;

        // a column past the last, or no room for the cell
        if ( (cell.column >= D_INTERNAL_DESC_BOOK_COLUMNS) ||
             ( (_row->count == _row->capacity) &&
               (d_internal_desc_book_grow(_row) != 0) ) )
        {
            break;
        }

        cell.xml = d_internal_desc_book_copy(_xml + at,
                                             stop - at);

        // a cell whose text cannot be read is freed
        if ( (cell.xml == NULL) ||
             (d_internal_desc_book_cell_text(_book,
                                             _xml,
                                             at,
                                             stop,
                                             &cell) != 0) )
        {
            free(cell.xml);
            break;
        }

        _row->cells[_row->count++] = cell;
        _tab->columns = (column > _tab->columns) ? column : _tab->columns;
        at            = stop;
    }

    free(reference.data);

    return (at == D_INTERNAL_DESC_BOOK_NONE) ? 0 : -1;
}

/**
 * @brief Frees a row's cells and its texts.
 *
 * @param[in,out] _row  the row.
 */
static
void
d_internal_desc_book_row_free(
    struct dj_internal_desc_book_row* _row
)
{
    // each cell's XML
    for (size_t i = 0u; i < _row->count; ++i)
    {
        free(_row->cells[i].xml);
        free(_row->cells[i].text);
    }

    free(_row->cells);
    free(_row->attributes);
    free(_row->xml);

    return;
}

/**
 * @brief Makes room for one more row in a tab.
 *
 * @param[in,out] _tab  the tab.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_room(
    struct dj_desc_tab* _tab
)
{
    // the rows full: their room doubled
    if (_tab->count == _tab->capacity)
    {
        const size_t capacity = (_tab->capacity > 0u)
            ? _tab->capacity * 2u : 64u;
        struct dj_internal_desc_book_row* const grown =
            (struct dj_internal_desc_book_row*)realloc(
                _tab->rows,
                capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return -1;
        }

        _tab->rows     = grown;
        _tab->capacity = capacity;
    }

    return 0;
}

/**
 * @brief Reads a row: its number, its start tag's attributes, the row as
 *        read, and its cells.
 *
 * @param[in,out] _tab     the tab; the row added.
 * @param[in]     _xml     the worksheet.
 * @param[in]     _at      the row's '<'.
 * @param[in]     _end     one past its element.
 * @param[in]     _number  its number where it names none: the one after the
 *                         last.
 * @return 0; -1 for a row past the worksheet's, or no memory.
 */
static
int
d_internal_desc_book_row(
    struct dj_desc_tab* _tab,
    const char*         _xml,
    size_t              _at,
    size_t              _end,
    size_t              _number
)
{
    const size_t open   = d_internal_desc_book_tag_end(_xml,
                                                       _at,
                                                       _end);
    size_t       name   = _at + 1u;
    struct dj_internal_desc_book_text number = { NULL, 0u, 0u };
    struct dj_internal_desc_book_row  row    =
        { _number, NULL, NULL, NULL, 0u, 0u, 0 };
    int held = d_internal_desc_book_attribute(_xml,
                                              _at,
                                              open,
                                              "r",
                                              &number);

    // its number, by its r
    if (held == 1)
    {
        const unsigned long r = strtoul(number.data,
                                        NULL,
                                        10);

        row.number = ( (r >= 1ul) &&
                       (r <= D_INTERNAL_DESC_BOOK_ROWS) ) ? (size_t)r - 1u
                                                          : _number;
    }

    free(number.data);

    // the tag's name
    while (strchr(" \t\r\n>/",
                  _xml[name]) == NULL)
    {
        ++name;
    }

    // its start tag's attributes, the row as read, and its cells
    row.attributes = d_internal_desc_book_copy(
                         _xml + name,
                         open - name - ((_xml[open - 2u] == '/') ? 2u : 1u));
    row.xml        = d_internal_desc_book_copy(_xml + _at,
                                               _end - _at);

    // a row that cannot be read, or kept, is freed
    if ( (held < 0)                                 ||
         (row.number >= D_INTERNAL_DESC_BOOK_ROWS)  ||
         (row.attributes == NULL)                   ||
         (row.xml == NULL)                          ||
         (d_internal_desc_book_cells(_tab->book,
                                     _xml,
                                     _at,
                                     _end,
                                     &row,
                                     _tab) != 0)    ||
         (d_internal_desc_book_room(_tab) != 0) )
    {
        d_internal_desc_book_row_free(&row);

        return -1;
    }

    _tab->rows[_tab->count++] = row;

    return 0;
}

/**
 * @brief Reads a worksheet: the text before its rows, each row, and the text
 *        after.
 *
 * @param[in,out] _tab  the tab, its part found.
 * @return 0; -1 for a worksheet with no sheetData, rows that do not end, or
 *         no memory.
 */
static
int
d_internal_desc_book_sheet(
    struct dj_desc_tab* _tab
)
{
    const struct dj_archive_entry* const entry =
        &_tab->book->entries[_tab->part];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    const size_t data  = d_internal_desc_book_find(xml,
                                                   0u,
                                                   size,
                                                   "sheetData",
                                                   0);
    const size_t open  = (data != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_tag_end(xml,
                                       data,
                                       size)
        : D_INTERNAL_DESC_BOOK_NONE;
    const int    empty = ( (open != D_INTERNAL_DESC_BOOK_NONE) &&
                           (xml[open - 2u] == '/') ) ? 1 : 0;
    const size_t close = (empty != 0)
        ? open
        : (open != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_find(xml,
                                    open,
                                    size,
                                    "sheetData",
                                    1)
        : D_INTERNAL_DESC_BOOK_NONE;
    size_t       at    = open;
    size_t       next  = 0u;

    // no sheetData's end: not a sheet
    if (close == D_INTERNAL_DESC_BOOK_NONE)
    {
        return -1;
    }

    _tab->empty = empty;

    // before the rows: to sheetData's start tag, ended, where it closed itself
    _tab->head = d_internal_desc_book_copy(xml,
                                           (empty != 0) ? data : open);
    _tab->tail = d_internal_desc_book_copy(xml + close,
                                           size - close);

    // no memory for the sheet's head or tail
    if ( (_tab->head == NULL) ||
         (_tab->tail == NULL) )
    {
        return -1;
    }

    // each row
    while ( (empty == 0) &&
            ( (at = d_internal_desc_book_find(xml,
                                              at,
                                              close,
                                              "row",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_element_end(xml,
                                                            at,
                                                            close,
                                                            "row");

        // an unclosed row, or one that cannot be read
        if ( (end == D_INTERNAL_DESC_BOOK_NONE) ||
             (d_internal_desc_book_row(_tab,
                                       xml,
                                       at,
                                       end,
                                       next) != 0) )
        {
            return -1;
        }

        next = _tab->rows[_tab->count - 1u].number + 1u;
        at   = end;
    }

    return 0;
}


//==============================================================================
// 6.  THE WORKBOOK
//==============================================================================

/**
 * @brief Extracts the archive's parts into a workbook.
 *
 * @param[in,out] _book          the workbook.
 * @param[in]     _xlsx          the file's bytes.
 * @param[in]     _size          how many.
 * @param[out]    _why           why not; may be NULL.
 * @param[in]     _why_capacity  _why's size.
 * @return 0; -1 for an archive this build does not read, or no memory.
 */
static
int
d_internal_desc_book_extract(
    struct dj_desc_book* _book,
    const void*          _xlsx,
    size_t               _size,
    char*                _why,
    size_t               _why_capacity
)
{
    struct dj_archive_layout layout = { 0u, 0u };

    // an archive that is no ZIP
    if (d_archive_measure(D_FORMAT_ID_ZIP,
                          _xlsx,
                          _size,
                          NULL,
                          &layout) != D_PACK_STATUS_OK)
    {
        d_internal_desc_book_why(
            _why,
            _why_capacity,
            "not a zip archive this build reads (an .xlsx file's parts "
            "are DEFLATE'd: D_CFG_COMPRESS_CODEC_DEFLATE)",
            NULL);

        return -1;
    }

    _book->entries = (struct dj_archive_entry*)calloc(
                         (layout.entry_count > 0u) ? layout.entry_count : 1u,
                         sizeof(struct dj_archive_entry));
    _book->arena   = malloc((layout.arena_size > 0u) ? layout.arena_size
                                                     : 1u);

    // no memory, or an archive that will not open
    if ( (_book->entries == NULL)  ||
         (_book->arena == NULL)    ||
         (d_archive_extract(D_FORMAT_ID_ZIP,
                            _xlsx,
                            _size,
                            NULL,
                            _book->entries,
                            layout.entry_count,
                            _book->arena,
                            layout.arena_size,
                            &layout) != D_PACK_STATUS_OK) )
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "the archive's parts could not be read",
                                 NULL);

        return -1;
    }

    _book->count = layout.entry_count;

    return 0;
}

/**
 * @brief Finds the workbook part, by the package's relationships, else at
 *        xl/workbook.xml, and its shared strings, by its own.
 *
 * @param[in,out] _book          the workbook, its parts extracted.
 * @param[out]    _why           why not; may be NULL.
 * @param[in]     _why_capacity  _why's size.
 * @return 0; -1 for no workbook part, shared strings that do not read, or no
 *         memory.
 */
static
int
d_internal_desc_book_find_parts(
    struct dj_desc_book* _book,
    char*                _why,
    size_t               _why_capacity
)
{
    char name[D_INTERNAL_DESC_BOOK_PATH] = { 0 };
    char rels[D_INTERNAL_DESC_BOOK_PATH] = { 0 };
    int  found = d_internal_desc_book_relation(_book,
                                               "_rels/.rels",
                                               "",
                                               "officeDocument",
                                               NULL,
                                               name,
                                               sizeof(name));

    // no relationship to the workbook: the usual name
    if (found <= 0)
    {
        memcpy(name,
               "xl/workbook.xml",
               sizeof("xl/workbook.xml"));
    }

    _book->workbook = d_internal_desc_book_part(_book,
                                                name);

    // no workbook
    if (_book->workbook == D_INTERNAL_DESC_BOOK_NONE)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "no workbook part, as",
                                 name);

        return -1;
    }

    // its folder, and its relationships' part: folder/_rels/name.rels
    char* slash = strrchr(name,
                          '/');
    memcpy(_book->folder,
           name,
           (slash != NULL) ? (size_t)(slash - name) + 1u : 0u);
    (void)d_internal_desc_book_rels(name,
                                    strlen(name),
                                    rels,
                                    sizeof(rels));

    found = d_internal_desc_book_relation(_book,
                                          rels,
                                          _book->folder,
                                          "sharedStrings",
                                          NULL,
                                          name,
                                          sizeof(name));
    _book->strings = (found == 1) ? d_internal_desc_book_part(_book,
                                                              name)
                                  : D_INTERNAL_DESC_BOOK_NONE;

    // shared strings that cannot be read
    if ( (_book->strings != D_INTERNAL_DESC_BOOK_NONE) &&
         (d_internal_desc_book_strings(_book) != 0) )
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "no memory",
                                 NULL);

        return -1;
    }

    return 0;
}

/*
d_desc_book_open
  The archive extracted, the workbook part and its shared strings found and
read.
*/
struct dj_desc_book*
d_desc_book_open(
    const void* _xlsx,
    size_t      _size,
    char*       _why,
    size_t      _why_capacity
)
{
    struct dj_desc_book* book = (struct dj_desc_book*)calloc(1u,
                                                             sizeof(*book));

    // no memory for the book
    if (book == NULL)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "no memory",
                                 NULL);

        return NULL;
    }

    book->strings = D_INTERNAL_DESC_BOOK_NONE;

    // no archive, or one that is not a workbook
    if ( (_xlsx == NULL)                                     ||
         (d_internal_desc_book_extract(book,
                                       _xlsx,
                                       _size,
                                       _why,
                                       _why_capacity) != 0)  ||
         (d_internal_desc_book_find_parts(book,
                                          _why,
                                          _why_capacity) != 0) )
    {
        d_desc_book_free(book);

        return NULL;
    }

    return book;
}

/**
 * @brief Frees a tab: its rows, its texts and itself.
 *
 * @param[in] _tab  the tab.
 */
static
void
d_internal_desc_book_tab_free(
    struct dj_desc_tab* _tab
)
{
    // each row
    for (size_t r = 0u; r < _tab->count; ++r)
    {
        d_internal_desc_book_row_free(&_tab->rows[r]);
    }

    free(_tab->rows);
    free(_tab->head);
    free(_tab->tail);
    free(_tab->name);
    free(_tab);

    return;
}

/*
d_desc_book_free
  Each tab's rows, the shared strings, the parts.
*/
void
d_desc_book_free(
    struct dj_desc_book* _book
)
{
    // nothing to free
    if (_book == NULL)
    {
        return;
    }

    // each tab
    for (size_t t = 0u; t < _book->tab_count; ++t)
    {
        d_internal_desc_book_tab_free(_book->tabs[t]);
    }

    for (size_t s = 0u; s < _book->shared_count; ++s)
    {
        free(_book->shared[s]);
    }

    for (size_t o = 0u; o < _book->owned_count; ++o)
    {
        free(_book->owned[o]);
    }

    free(_book->owned);
    free(_book->tabs);
    free(_book->shared);
    free(_book->entries);
    free(_book->arena);
    free(_book);

    return;
}

/**
 * @brief The worksheet part of a tab named in the workbook part.
 *
 * @param[in]  _book      the workbook.
 * @param[in]  _name      the tab's name.
 * @param[out] _part      its part's index.
 * @return 1 when found; 0 when not; -1 for no memory.
 */
static
int
d_internal_desc_book_sheet_part(
    const struct dj_desc_book* _book,
    const char*                _name,
    size_t*                    _part
)
{
    const struct dj_archive_entry* const entry =
        &_book->entries[_book->workbook];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    size_t       at    = 0u;
    int          found = 0;
    char         part[D_INTERNAL_DESC_BOOK_PATH] = { 0 };
    char         rels[D_INTERNAL_DESC_BOOK_PATH] = { 0 };
    struct dj_internal_desc_book_text value = { NULL, 0u, 0u };
    const char*  file  = (const char*)entry->name.data;

    // the workbook's relationships part: folder/_rels/name.rels
    (void)d_internal_desc_book_rels(file,
                                    entry->name.length,
                                    rels,
                                    sizeof(rels));

    // each <sheet>, until one of that name
    while ( (found == 0) &&
            ( (at = d_internal_desc_book_find(xml,
                                              at,
                                              size,
                                              "sheet",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_tag_end(xml,
                                                        at,
                                                        size);

        // an unclosed tag ends the search
        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        int held = d_internal_desc_book_attribute(xml,
                                                  at,
                                                  end,
                                                  "name",
                                                  &value);

        // the sheet named: its relationship id
        if ( (held == 1) &&
             (strcmp(value.data,
                     _name) == 0) )
        {
            held  = d_internal_desc_book_attribute(xml,
                                                   at,
                                                   end,
                                                   "id",
                                                   &value);
            found = (held == 1)
                ? d_internal_desc_book_relation(_book,
                                                rels,
                                                _book->folder,
                                                NULL,
                                                value.data,
                                                part,
                                                sizeof(part))
                : held;
            found = (found == 0) ? -2 : found;
        }

        found = (held < 0) ? -1 : found;
        at    = end;
    }

    free(value.data);
    *_part = (found == 1) ? d_internal_desc_book_part(_book,
                                                      part)
                          : D_INTERNAL_DESC_BOOK_NONE;

    return ( (found == 1) &&
             (*_part != D_INTERNAL_DESC_BOOK_NONE) ) ? 1
                                                     : (found == -1) ? -1 : 0;
}

/*
d_desc_book_tab
  A tab open already, else its worksheet found by the workbook's sheets and
relationships, and read.
*/
struct dj_desc_tab*
d_desc_book_tab(
    struct dj_desc_book* _book,
    const char*          _name,
    char*                _why,
    size_t               _why_capacity
)
{
    size_t part = D_INTERNAL_DESC_BOOK_NONE;

    // no book, or no name
    if ( (_book == NULL) ||
         (_name == NULL) )
    {
        return NULL;
    }

    // a tab opened before
    for (size_t t = 0u; t < _book->tab_count; ++t)
    {
        if (strcmp(_book->tabs[t]->name,
                   _name) == 0)
        {
            return _book->tabs[t];
        }
    }

    // no sheet of that name
    if (d_internal_desc_book_sheet_part(_book,
                                        _name,
                                        &part) != 1)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "the workbook has no worksheet named",
                                 _name);

        return NULL;
    }

    struct dj_desc_tab*  tab   = (struct dj_desc_tab*)calloc(1u,
                                                             sizeof(*tab));
    struct dj_desc_tab** grown =
        (struct dj_desc_tab**)realloc(_book->tabs,
                                      (_book->tab_count + 1u) * sizeof(*grown));

    if (grown != NULL)
    {
        _book->tabs = grown;
    }

    // no memory for the tab
    if ( (tab == NULL)    ||
         (grown == NULL)  ||
         ( (tab->name = d_internal_desc_book_copy(_name,
                                                  strlen(_name))) ==
           NULL ) )
    {
        free(tab);
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "no memory",
                                 NULL);

        return NULL;
    }

    tab->book = _book;
    tab->part = part;

    // a sheet that cannot be read
    if (d_internal_desc_book_sheet(tab) != 0)
    {
        d_internal_desc_book_tab_free(tab);
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "the worksheet does not read:",
                                 _name);

        return NULL;
    }

    _book->tabs[_book->tab_count++] = tab;

    return tab;
}


//==============================================================================
// 7.  READING AND WRITING CELLS
//==============================================================================

/**
 * @brief A row of a tab by its number, or where it would go.
 *
 * @param[in]  _tab     the tab.
 * @param[in]  _number  the row's number, from 0.
 * @param[out] _place   where it is, or where it would go.
 * @return 1 when it is there; 0 when not.
 */
static
int
d_internal_desc_book_find_row(
    const struct dj_desc_tab* _tab,
    size_t                    _number,
    size_t*                   _place
)
{
    size_t low  = 0u;
    size_t high = _tab->count;

    // the rows are in their numbers' order
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2u;

        // a binary search, by the row's number
        if (_tab->rows[middle].number < _number)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    *_place = low;

    return ( (low < _tab->count) &&
             (_tab->rows[low].number == _number) ) ? 1 : 0;
}

/*
d_desc_tab_rows
  One past the last row's number.
*/
size_t
d_desc_tab_rows(
    const struct dj_desc_tab* _tab
)
{
    return ( (_tab == NULL) ||
             (_tab->count == 0u) ) ? 0u
                                   : _tab->rows[_tab->count - 1u].number + 1u;
}

/*
d_desc_tab_columns
  One past the last column with a cell, kept as cells are read and set.
*/
size_t
d_desc_tab_columns(
    const struct dj_desc_tab* _tab
)
{
    return (_tab != NULL) ? _tab->columns : 0u;
}

/*
d_desc_tab_cell
  The row by its number, the cell by its column.
*/
const char*
d_desc_tab_cell(
    const struct dj_desc_tab* _tab,
    size_t                    _row,
    size_t                    _column
)
{
    size_t place = 0u;

    // the row, where it exists
    if ( (_tab != NULL) &&
         (d_internal_desc_book_find_row(_tab,
                                        _row,
                                        &place) != 0) )
    {
        const struct dj_internal_desc_book_row* const row =
            &_tab->rows[place];

        // the cell in the column asked
        for (size_t i = 0u; i < row->count; ++i)
        {
            if (row->cells[i].column == _column)
            {
                return row->cells[i].text;
            }
        }
    }

    return "";
}

/*
d_desc_tab_column
  Row 0's cells, compared.
*/
size_t
d_desc_tab_column(
    const struct dj_desc_tab* _tab,
    const char*               _heading
)
{
    const size_t columns = d_desc_tab_columns(_tab);

    // each heading in the first row
    for (size_t c = 0u;
         ( (_heading != NULL) &&
           (c < columns) );
         ++c)
    {
        if (strcmp(d_desc_tab_cell(_tab,
                                   0u,
                                   c),
                   _heading) == 0)
        {
            return c;
        }
    }

    return D_INTERNAL_DESC_BOOK_NONE;
}

/**
 * @brief Makes a cell's element anew for a text: a shared string where the
 *        workbook has shared strings, else an inline string; nothing but its
 *        style for an empty text. Its style, `s`, is kept from the element as
 *        read.
 *
 * @param[in,out] _book    the workbook; a shared string added.
 * @param[in]     _old     the element as read, or NULL.
 * @param[in]     _row     the cell's row.
 * @param[in]     _column  its column.
 * @param[in]     _text    the text.
 * @return the element, which the caller frees; NULL for no memory.
 */
static
char*
d_internal_desc_book_element(
    struct dj_desc_book* _book,
    const char*          _old,
    size_t               _row,
    size_t               _column,
    const char*          _text
)
{
    struct dj_internal_desc_book_text xml   = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text style = { NULL, 0u, 0u };
    char   reference[16] = { 0 };
    char   number[32]    = { 0 };
    int    held          = 0;
    size_t index         = 0u;

    d_internal_desc_book_name(_row,
                              _column,
                              reference);

    // its style, kept
    if (_old != NULL)
    {
        held = (d_internal_desc_book_attribute(_old,
                                               0u,
                                               strlen(_old),
                                               "s",
                                               &style) < 0) ? -1 : 0;
    }

    held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                  "<c r=\"") : held;
    held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                  reference) : held;
    held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                  "\"") : held;

    // the cell's style, kept
    if ( (held == 0) &&
         (style.length > 0u) )
    {
        held = d_internal_desc_book_put(&xml,
                                        " s=\"");
        held = (held == 0) ? d_internal_desc_book_escape(&xml,
                                                         style.data)
                           : held;
        held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                      "\"") : held;
    }

    // its value: none, a shared string, or an inline string
    if ( (held == 0) &&
         (_text[0] == '\0') )
    {
        held = d_internal_desc_book_put(&xml,
                                        "/>");
    }
    else if ( (held == 0) &&
              (_book->strings != D_INTERNAL_DESC_BOOK_NONE) )
    {
        index = d_internal_desc_book_index(_book,
                                           _text);
        (void)snprintf(number,
                       sizeof(number),
                       "%lu",
                       (unsigned long)index);
        held = (index != D_INTERNAL_DESC_BOOK_NONE)
            ? d_internal_desc_book_put(&xml,
                                       " t=\"s\"><v>") : -1;
        held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                      number) : held;
        held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                      "</v></c>")
                           : held;
    }
    else if (held == 0)
    {
        held = d_internal_desc_book_put(&xml,
                                        " t=\"inlineStr\"><is><t "
                                        "xml:space=\"preserve\">");
        held = (held == 0) ? d_internal_desc_book_escape(&xml,
                                                         _text) : held;
        held = (held == 0) ? d_internal_desc_book_put(&xml,
                                                      "</t></is></c>")
                           : held;
    }

    free(style.data);

    // no memory: the XML freed
    if (held != 0)
    {
        free(xml.data);

        return NULL;
    }

    return xml.data;
}

/**
 * @brief A row of a tab, made where it has none.
 *
 * @param[in,out] _tab     the tab.
 * @param[in]     _number  the row's number.
 * @return the row; NULL for no memory.
 */
static
struct dj_internal_desc_book_row*
d_internal_desc_book_make_row(
    struct dj_desc_tab* _tab,
    size_t              _number
)
{
    size_t place = 0u;
    char   attributes[32] = { 0 };

    // a row that exists
    if (d_internal_desc_book_find_row(_tab,
                                      _number,
                                      &place) != 0)
    {
        return &_tab->rows[place];
    }

    (void)snprintf(attributes,
                   sizeof(attributes),
                   " r=\"%lu\"",
                   (unsigned long)_number + 1ul);

    // else a new one, if there is room
    if (d_internal_desc_book_room(_tab) != 0)
    {
        return NULL;
    }

    memmove(&_tab->rows[place + 1u],
            &_tab->rows[place],
            (_tab->count - place) * sizeof(_tab->rows[0]));
    memset(&_tab->rows[place],
           0,
           sizeof(_tab->rows[0]));
    ++_tab->count;
    _tab->rows[place].number     = _number;
    _tab->rows[place].attributes =
        d_internal_desc_book_copy(attributes,
                                  strlen(attributes));

    return (_tab->rows[place].attributes != NULL) ? &_tab->rows[place] : NULL;
}

/*
d_desc_tab_set
  The row and its cell found or made, the cell's element made anew and its
text kept; the row and the tab marked changed.
*/
int
d_desc_tab_set(
    struct dj_desc_tab* _tab,
    size_t              _row,
    size_t              _column,
    const char*         _text
)
{
    struct dj_internal_desc_book_row* row  = NULL;
    size_t                            at   = 0u;

    // a tab, a text, and a row and column in range
    if ( (_tab == NULL)                             ||
         (_text == NULL)                            ||
         (_row >= D_INTERNAL_DESC_BOOK_ROWS)        ||
         (_column >= D_INTERNAL_DESC_BOOK_COLUMNS)  ||
         ( (row = d_internal_desc_book_make_row(_tab,
                                                _row)) == NULL ) )
    {
        return -1;
    }

    // the cell's place in its row
    while ( (at < row->count) &&
            (row->cells[at].column < _column) )
    {
        ++at;
    }

    char* xml  =
        d_internal_desc_book_element(_tab->book,
                                     ( (at < row->count) &&
                                       (row->cells[at].column == _column) )
                                         ? row->cells[at].xml
                                         : NULL,
                                     _row,
                                     _column,
                                     _text);
    char* text = d_internal_desc_book_copy(_text,
                                           strlen(_text));

    // no memory for the cell
    if ( (xml == NULL)   ||
         (text == NULL)  ||
         ( ( (at == row->count) ||
             (row->cells[at].column != _column) )  &&
           (row->count == row->capacity)           &&
           (d_internal_desc_book_grow(row) != 0) ) )
    {
        free(xml);
        free(text);

        return -1;
    }

    // a cell made: room for it at its place
    if ( (at == row->count) ||
         (row->cells[at].column != _column) )
    {
        memmove(&row->cells[at + 1u],
                &row->cells[at],
                (row->count - at) * sizeof(row->cells[0]));
        memset(&row->cells[at],
               0,
               sizeof(row->cells[0]));
        row->cells[at].column = _column;
        ++row->count;
    }

    // the shared strings' references: one less, one more
    _tab->book->shared_references -= (long)row->cells[at].shared;
    row->cells[at].shared = ( (_text[0] != '\0') &&
                              (_tab->book->strings !=
                               D_INTERNAL_DESC_BOOK_NONE) ) ? 1 : 0;
    _tab->book->shared_references += (long)row->cells[at].shared;

    free(row->cells[at].xml);
    free(row->cells[at].text);
    row->cells[at].xml  = xml;
    row->cells[at].text = text;
    row->changed        = 1;
    _tab->changed       = 1;
    _tab->columns       = (_column + 1u > _tab->columns) ? _column + 1u
                                                         : _tab->columns;

    return 0;
}


//==============================================================================
// 8.  ADDING A TAB
//==============================================================================

// D_INTERNAL_DESC_BOOK_WORKSHEET_TYPE
//   constant: a worksheet relationship's type where the workbook has none to
// copy (transitional SpreadsheetML).
#define D_INTERNAL_DESC_BOOK_WORKSHEET_TYPE                                    \
    "http://schemas.openxmlformats.org/officeDocument/2006/relationships/"    \
    "worksheet"

// D_INTERNAL_DESC_BOOK_WORKSHEET_CONTENT
//   constant: a worksheet part's content type, where the package has none to
// copy.
#define D_INTERNAL_DESC_BOOK_WORKSHEET_CONTENT                                 \
    "application/vnd.openxmlformats-officedocument.spreadsheetml."            \
    "worksheet+xml"

/**
 * @brief Keeps a text the workbook owns from now on, freed with it.
 *
 * @param[in,out] _book  the workbook.
 * @param[in]     _text  the text; freed where it cannot be kept.
 * @return the text; NULL for no memory.
 */
static
char*
d_internal_desc_book_own(
    struct dj_desc_book* _book,
    char*                _text
)
{
    char** const grown = (_text != NULL)
        ? (char**)realloc(_book->owned,
                          (_book->owned_count + 1u) * sizeof(char*))
        : NULL;

    // no memory: the text freed
    if (grown == NULL)
    {
        free(_text);

        return NULL;
    }

    _book->owned                        = grown;
    _book->owned[_book->owned_count++] = _text;

    return _text;
}

/**
 * @brief Whether a tab's name is one Excel takes: 1 to 31 characters, none
 *        of []:*?/\, not starting or ending with an apostrophe, and not
 *        "History", which Excel keeps.
 *
 * @param[in] _name  the name, UTF-8.
 * @return 1 when it is; 0 when not.
 */
static
int
d_internal_desc_book_tab_name(
    const char* _name
)
{
    const size_t size       = strlen(_name);
    size_t       characters = 0u;

    // the name's characters, not its bytes
    for (size_t i = 0u; i < size; ++i)
    {
        characters += ((_name[i] & 0xC0) != 0x80) ? 1u : 0u;
    }

    return ( (characters >= 1u)             &&
             (characters <= 31u)            &&
             (strpbrk(_name,
                      "[]:*?/\\") == NULL)  &&
             (_name[0] != '\'')             &&
             (_name[size - 1u] != '\'')     &&
             (strcmp(_name,
                     "History") != 0) ) ? 1 : 0;
}

/**
 * @brief The largest number in an attribute's values across a part's tags of
 *        a local name, after a prefix: rId7 gives 7 for "Id" and "rId".
 *
 * @param[in] _xml     the part.
 * @param[in] _size    its length.
 * @param[in] _local   the tags' local name.
 * @param[in] _name    the attribute's local name.
 * @param[in] _prefix  the text before the number: "rId", or "".
 * @return the number; 0 for none.
 */
static
unsigned long
d_internal_desc_book_largest(
    const char* _xml,
    size_t      _size,
    const char* _local,
    const char* _name,
    const char* _prefix
)
{
    struct dj_internal_desc_book_text value   = { NULL, 0u, 0u };
    unsigned long                     largest = 0ul;
    size_t                            at      = 0u;

    // each element named, for its largest number
    while ( (at = d_internal_desc_book_find(_xml,
                                            at,
                                            _size,
                                            _local,
                                            0)) !=
            D_INTERNAL_DESC_BOOK_NONE )
    {
        const size_t end = d_internal_desc_book_tag_end(_xml,
                                                        at,
                                                        _size);

        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        // a value with the prefix: its number
        if ( (d_internal_desc_book_attribute(_xml,
                                             at,
                                             end,
                                             _name,
                                             &value) ==
              1) &&
             (strncmp(value.data,
                      _prefix,
                      strlen(_prefix)) == 0) )
        {
            const unsigned long n = strtoul(value.data + strlen(_prefix),
                                            NULL,
                                            10);

            largest = (n > largest) ? n : largest;
        }

        at = end;
    }

    free(value.data);

    return largest;
}

/**
 * @brief An attribute's value on the first tag of a local name whose other
 *        attribute ends in a text: the Type of a worksheet's relationship,
 *        the ContentType of a worksheet's Override.
 *
 * @param[in]  _xml    the part.
 * @param[in]  _size   its length.
 * @param[in]  _local  the tags' local name.
 * @param[in]  _key    the attribute that must end in _end.
 * @param[in]  _end    the ending: "/worksheet", "worksheet+xml".
 * @param[in]  _name   the attribute to give.
 * @param[out] _out    its value; emptied first.
 * @return 1 when found; 0 when not; -1 for no memory.
 */
static
int
d_internal_desc_book_like(
    const char*                        _xml,
    size_t                             _size,
    const char*                        _local,
    const char*                        _key,
    const char*                        _end,
    const char*                        _name,
    struct dj_internal_desc_book_text* _out
)
{
    struct dj_internal_desc_book_text key   = { NULL, 0u, 0u };
    size_t                            at    = 0u;
    int                               found = 0;

    // each element named, for one whose key ends as asked
    while ( (found == 0) &&
            ( (at = d_internal_desc_book_find(_xml,
                                              at,
                                              _size,
                                              _local,
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_tag_end(_xml,
                                                        at,
                                                        _size);

        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        int has = d_internal_desc_book_attribute(_xml,
                                                 at,
                                                 end,
                                                 _key,
                                                 &key);

        // a match: its value
        if ( (has == 1)                    &&
             (key.length >= strlen(_end))  &&
             (strcmp(key.data + key.length - strlen(_end),
                     _end) == 0) )
        {
            found = d_internal_desc_book_attribute(_xml,
                                                   at,
                                                   end,
                                                   _name,
                                                   _out);
        }

        found = (has < 0) ? -1 : found;
        at    = end;
    }

    free(key.data);

    return found;
}

/**
 * @brief A part with a line put inside an element of a local name that its
 *        start tag closes (`<Types xmlns="..."/>`): the tag opened, the line,
 *        and its end tag, in the element's prefix.
 *
 * @param[in,out] _book   the workbook; the part's text replaced, and owned.
 * @param[in]     _part   the part.
 * @param[in]     _local  the element's local name.
 * @param[in]     _line   the line, from its tag's name on.
 * @return 0; -1 for no such element, one its start tag does not close, or no
 *         memory.
 */
static
int
d_internal_desc_book_open_up(
    struct dj_desc_book* _book,
    size_t               _part,
    const char*          _local,
    const char*          _line
)
{
    struct dj_archive_entry* const entry = &_book->entries[_part];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    const size_t at    = d_internal_desc_book_find(xml,
                                                   0u,
                                                   size,
                                                   _local,
                                                   0);
    const size_t end   = (at != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_tag_end(xml,
                                       at,
                                       size)
        : D_INTERNAL_DESC_BOOK_NONE;
    size_t       name  = at + 1u;
    size_t       colon = 0u;
    struct dj_internal_desc_book_text out = { NULL, 0u, 0u };

    // only an empty element is opened up
    if ( (end == D_INTERNAL_DESC_BOOK_NONE) ||
         (xml[end - 2u] != '/') )
    {
        return -1;
    }

    // the element's name, and its prefix's length with its ':'
    while (strchr(" \t\r\n/>",
                  xml[name]) == NULL)
    {
        colon = (xml[name] == ':') ? name - at : colon;
        ++name;
    }

    int held = d_internal_desc_book_add(&out,
                                        xml,
                                        end - 2u);
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  "><") : held;
    held = (held == 0) ? d_internal_desc_book_add(&out,
                                                  xml + at + 1u,
                                                  colon)
                       : held;
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  _line) : held;
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  "</") : held;
    held = (held == 0) ? d_internal_desc_book_add(&out,
                                                  xml + at + 1u,
                                                  name - at - 1u)
                       : held;
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  ">") : held;
    held = (held == 0) ? d_internal_desc_book_add(&out,
                                                  xml + end,
                                                  size - end)
                       : held;
    char* text = (held == 0) ? d_internal_desc_book_own(_book,
                                                        out.data) : NULL;

    // no memory: the new text freed
    if (text == NULL)
    {
        free((held != 0) ? out.data : NULL);

        return -1;
    }

    entry->data.data = text;
    entry->data.size = out.length;

    return 0;
}

/**
 * @brief A part with a line put before the end tag of its element of a local
 *        name, in that element's prefix: the new tab's <sheet> before
 *        </sheets>, its relationship before </Relationships>.
 *
 * @param[in,out] _book   the workbook; the part's text replaced, and owned.
 * @param[in]     _part   the part.
 * @param[in]     _local  the element's local name.
 * @param[in]     _line   the line, from its tag's name on ("sheet name=...");
 *                        the end tag's prefix is put before it.
 * @return 0; -1 for no such end tag, or no memory.
 */
static
int
d_internal_desc_book_insert(
    struct dj_desc_book* _book,
    size_t               _part,
    const char*          _local,
    const char*          _line
)
{
    struct dj_archive_entry* const entry = &_book->entries[_part];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    const size_t close = d_internal_desc_book_find(xml,
                                                   0u,
                                                   size,
                                                   _local,
                                                   1);
    size_t       name  = close + 2u;
    struct dj_internal_desc_book_text out = { NULL, 0u, 0u };

    // no end tag: an empty element, opened up
    if (close == D_INTERNAL_DESC_BOOK_NONE)
    {
        return d_internal_desc_book_open_up(_book,
                                            _part,
                                            _local,
                                            _line);
    }

    // the end tag's prefix: up to its ':', where it has one
    while ( (name < size)       &&
            (xml[name] != ':')  &&
            (xml[name] != '>') )
    {
        ++name;
    }

    // an end tag that the part ends in the middle of is none
    if (name == size)
    {
        return -1;
    }

    int held = d_internal_desc_book_add(&out,
                                        xml,
                                        close);
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  "<") : held;
    held = ( (held == 0) &&
             (xml[name] == ':') )
        ? d_internal_desc_book_add(&out,
                                   xml + close + 2u,
                                   name - close - 1u)
        : held;
    held = (held == 0) ? d_internal_desc_book_put(&out,
                                                  _line) : held;
    held = (held == 0) ? d_internal_desc_book_add(&out,
                                                  xml + close,
                                                  size - close)
                       : held;
    char* text = (held == 0) ? d_internal_desc_book_own(_book,
                                                        out.data) : NULL;

    // no memory: the new text freed
    if (text == NULL)
    {
        free((held != 0) ? out.data : NULL);

        return -1;
    }

    entry->data.data = text;
    entry->data.size = out.length;

    return 0;
}

/**
 * @brief The prefix a workbook gives its sheets' relationship ids: "r" for
 *        `r:id`.
 *
 * @param[in]  _xml       the workbook part.
 * @param[in]  _size      its length.
 * @param[out] _out       the prefix.
 * @param[in]  _capacity  _out's size.
 * @return 0; -1 for a workbook with no sheet that names one.
 */
static
int
d_internal_desc_book_id_prefix(
    const char* _xml,
    size_t      _size,
    char*       _out,
    size_t      _capacity
)
{
    const size_t at  = d_internal_desc_book_find(_xml,
                                                 0u,
                                                 _size,
                                                 "sheet",
                                                 0);
    const size_t end = (at != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_tag_end(_xml,
                                       at,
                                       _size)
        : D_INTERNAL_DESC_BOOK_NONE;

    // ":id=" in the tag, and the name before it
    for (size_t i = at;
         ( (end != D_INTERNAL_DESC_BOOK_NONE) &&
           (i + 4u < end) );
         ++i)
    {
        // the attribute's name: its prefix, and the name before it
        if (memcmp(_xml + i,
                   ":id=",
                   4u) == 0)
        {
            size_t start = i;

            while ( (start > at) &&
                    (strchr(" \t\r\n",
                            _xml[start - 1u]) == NULL) )
            {
                --start;
            }

            // no room for the prefix
            if (i - start + 1u > _capacity)
            {
                return -1;
            }

            memcpy(_out,
                   _xml + start,
                   i - start);
            _out[i - start] = '\0';

            return 0;
        }
    }

    return -1;
}

/**
 * @brief Whether the workbook names a tab as a name, its case set aside, as
 *        Excel compares tabs' names.
 *
 * @param[in] _book  the workbook.
 * @param[in] _name  the name.
 * @return 1 when it does; 0 when not; -1 for no memory.
 */
static
int
d_internal_desc_book_named(
    const struct dj_desc_book* _book,
    const char*                _name
)
{
    const struct dj_archive_entry* const entry =
        &_book->entries[_book->workbook];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    size_t       at    = 0u;
    int          found = 0;
    struct dj_internal_desc_book_text value = { NULL, 0u, 0u };

    // each sheet, for one of this name
    while ( (found == 0) &&
            ( (at = d_internal_desc_book_find(xml,
                                              at,
                                              size,
                                              "sheet",
                                              0)) !=
              D_INTERNAL_DESC_BOOK_NONE ) )
    {
        const size_t end = d_internal_desc_book_tag_end(xml,
                                                        at,
                                                        size);

        if (end == D_INTERNAL_DESC_BOOK_NONE)
        {
            break;
        }

        int held = d_internal_desc_book_attribute(xml,
                                                  at,
                                                  end,
                                                  "name",
                                                  &value);
        found = (held < 0) ? -1 : 0;

        // the same letters, ASCII's case set aside
        if ( (held == 1) &&
             (value.length == strlen(_name)) )
        {
            found = 1;

            // letter by letter
            for (size_t i = 0u;
                 ( (found == 1) &&
                   (i < value.length) );
                 ++i)
            {
                const char a = value.data[i];
                const char b = _name[i];

                found = ( (a == b)           ||
                          ( (a >= 'A')  &&
                            (a <= 'Z')  &&
                            (a + 32 == b) )  ||
                          ( (b >= 'A')  &&
                            (b <= 'Z')  &&
                            (b + 32 == a) ) )
                    ? 1 : 0;
            }
        }

        at = end;
    }

    free(value.data);

    return found;
}

/**
 * @brief Adds the new worksheet's part to the archive's list: its name and
 *        text owned by the workbook, its mode and time the workbook part's.
 *
 * @param[in,out] _book  the workbook.
 * @param[in]     _name  the part's name.
 * @param[in]     _ns    SpreadsheetML's namespace, as the workbook gives it.
 * @return the part's index; D_INTERNAL_DESC_BOOK_NONE for no memory.
 */
static
size_t
d_internal_desc_book_new_part(
    struct dj_desc_book* _book,
    const char*          _name,
    const char*          _ns
)
{
    struct dj_internal_desc_book_text text = { NULL, 0u, 0u };
    struct dj_archive_entry* const    grown = (struct dj_archive_entry*)realloc(
        _book->entries,
        (_book->count + 1u) * sizeof(struct dj_archive_entry));
    int   held = (grown != NULL) ? 0 : -1;

    _book->entries = (grown != NULL) ? grown : _book->entries;
    held = (held == 0) ? d_internal_desc_book_put(
        &text,
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n"
        "<worksheet xmlns=\"") : held;
    held = (held == 0) ? d_internal_desc_book_escape(&text,
                                                     _ns) : held;
    held = (held == 0) ? d_internal_desc_book_put(
        &text,
        "\"><dimension ref=\"A1\"/><sheetViews><sheetView workbookViewId="
        "\"0\"/></sheetViews><sheetFormatPr defaultRowHeight=\"15\"/>"
        "<sheetData/><pageMargins left=\"0.7\" right=\"0.7\" top=\"0.75\" "
        "bottom=\"0.75\" header=\"0.3\" footer=\"0.3\"/></worksheet>") : held;
    char* name = (held == 0)
              ? d_internal_desc_book_own(_book,
                                         d_internal_desc_book_copy(_name,
                                                                   strlen(
                                                                       _name)))
              : NULL;

    // no memory: the part's name and text freed
    if ( (name == NULL) ||
         (d_internal_desc_book_own(_book,
                                   text.data) == NULL) )
    {
        free((name == NULL) ? text.data : NULL);

        return D_INTERNAL_DESC_BOOK_NONE;
    }

    {
        struct dj_archive_entry entry = _book->entries[_book->workbook];

        entry.name.data             = name;
        entry.name.length           = strlen(name);
        entry.data.data             = text.data;
        entry.data.size             = text.length;
        entry.is_directory          = 0;
        _book->entries[_book->count] = entry;
    }

    return _book->count++;
}

/**
 * @brief Whether the workbook can take a tab of a name: one Excel takes, that
 *        the workbook has not in any case, with relationships and content
 *        types to add to and a prefix for its relationship's id.
 *
 * @param[in]  _book       the workbook.
 * @param[in]  _name       the name.
 * @param[out] _relations  the workbook's relationships part.
 * @param[out] _types      the content types part.
 * @param[out] _prefix     the id's prefix, "r".
 * @param[in]  _capacity   _prefix's size.
 * @return 0 when it can; -1 when not.
 */
static
int
d_internal_desc_book_can_add(
    const struct dj_desc_book* _book,
    const char*                _name,
    size_t*                    _relations,
    size_t*                    _types,
    char*                      _prefix,
    size_t                     _capacity
)
{
    const struct dj_archive_entry* const book =
        &_book->entries[_book->workbook];
    char rels[D_INTERNAL_DESC_BOOK_PATH] = { 0 };

    (void)d_internal_desc_book_rels((const char*)book->name.data,
                                    book->name.length,
                                    rels,
                                    sizeof(rels));
    *_relations = d_internal_desc_book_part(_book,
                                            rels);
    *_types     = d_internal_desc_book_part(_book,
                                            "[Content_Types].xml");

    return ( (d_internal_desc_book_tab_name(_name) == 0)  ||
             (d_internal_desc_book_named(_book,
                                         _name) != 0)     ||
             (*_relations == D_INTERNAL_DESC_BOOK_NONE)   ||
             (*_types == D_INTERNAL_DESC_BOOK_NONE)       ||
             (d_internal_desc_book_id_prefix((const char*)book->data.data,
                                             book->data.size,
                                             _prefix,
                                             _capacity) != 0) ) ? -1 : 0;
}

/**
 * @brief The kinds a new worksheet takes from the package's own: its
 *        relationship's type, its content type, and SpreadsheetML's namespace
 *        as the workbook part gives it; each left empty where none is.
 *
 * @param[in]  _book       the workbook.
 * @param[in]  _relations  the workbook's relationships part.
 * @param[in]  _types      the content types part.
 * @param[out] _type       the relationship's type.
 * @param[out] _kind       the content type.
 * @param[out] _ns         the namespace.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_kinds(
    const struct dj_desc_book*         _book,
    size_t                             _relations,
    size_t                             _types,
    struct dj_internal_desc_book_text* _type,
    struct dj_internal_desc_book_text* _kind,
    struct dj_internal_desc_book_text* _ns
)
{
    const struct dj_archive_entry* const book =
        &_book->entries[_book->workbook];
    const char* const xml  = (const char*)book->data.data;
    const size_t      root = d_internal_desc_book_find(xml,
                                                       0u,
                                                       book->data.size,
                                                       "workbook",
                                                       0);

    return ( (d_internal_desc_book_like(
                  (const char*)_book->entries[_relations].data.data,
                  _book->entries[_relations].data.size,
                  "Relationship",
                  "Type",
                  "/worksheet",
                  "Type",
                  _type) < 0)  ||
             (d_internal_desc_book_like(
                  (const char*)_book->entries[_types].data.data,
                  _book->entries[_types].data.size,
                  "Override",
                  "ContentType",
                  "worksheet+xml",
                  "ContentType",
                  _kind) <
              0)               ||
             ( (root != D_INTERNAL_DESC_BOOK_NONE) &&
               (d_internal_desc_book_attribute(xml,
                                               root,
                                               book->data.size,
                                               "xmlns",
                                               _ns) < 0) ) ) ? -1
                                                                      : 0;
}

/**
 * @brief The new worksheet's relationship and its content type: a line in
 *        the workbook's relationships, its target from the workbook's folder,
 *        and an Override in the package's content types.
 *
 * @param[in,out] _book       the workbook.
 * @param[in]     _relations  the workbook's relationships part.
 * @param[in]     _types      the content types part.
 * @param[in]     _id         the relationship's id, rId7.
 * @param[in]     _part       the worksheet part's name.
 * @param[in]     _type       the relationship's type.
 * @param[in]     _kind       the part's content type.
 * @return 0; -1 for no memory, or a part with no end tag to put a line
 *         before.
 */
static
int
d_internal_desc_book_relate(
    struct dj_desc_book* _book,
    size_t               _relations,
    size_t               _types,
    const char*          _id,
    const char*          _part,
    const char*          _type,
    const char*          _kind
)
{
    struct dj_internal_desc_book_text line = { NULL, 0u, 0u };
    const size_t folder = strlen(_book->folder);
    int          held   = d_internal_desc_book_put(&line,
                                                   "Relationship Id=\"");

    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  _id) : held;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "\" Type=\"") : held;
    held = (held == 0) ? d_internal_desc_book_escape(&line,
                                                     _type) : held;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "\" Target=\"") : held;
    held = (held == 0) ? d_internal_desc_book_escape(&line,
                                                     _part + folder)
                       : held;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "\"/>") : held;
    held = (held == 0) ? d_internal_desc_book_insert(_book,
                                                     _relations,
                                                     "Relationships",
                                                     line.data)
                       : held;
    line.length = 0u;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "Override PartName=\"/")
                       : held;
    held = (held == 0) ? d_internal_desc_book_escape(&line,
                                                     _part) : held;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "\" ContentType=\"") : held;
    held = (held == 0) ? d_internal_desc_book_escape(&line,
                                                     _kind) : held;
    held = (held == 0) ? d_internal_desc_book_put(&line,
                                                  "\"/>") : held;
    held = (held == 0) ? d_internal_desc_book_insert(_book,
                                                     _types,
                                                     "Types",
                                                     line.data)
                       : held;
    free(line.data);

    return held;
}

/**
 * @brief The new tab's <sheet>, its '<' left to the insert, as the workbook
 *        writes its own: its name, the next sheetId, and its relationship's
 *        id in the workbook's prefix; and that prefix's namespace declared on
 *        it where the workbook's first <sheet> declares it for itself, as
 *        openpyxl writes them, since the workbook's root then does not.
 *
 * @param[in]  _book    the workbook.
 * @param[in]  _name    the tab's name.
 * @param[in]  _prefix  the prefix the workbook gives the relationships'
 *                      namespace.
 * @param[in]  _id      the relationship's id.
 * @param[out] _out     the element.
 * @return 0, or -1 for no memory.
 */
static
int
d_internal_desc_book_sheet_tag(
    const struct dj_desc_book*         _book,
    const char*                        _name,
    const char*                        _prefix,
    const char*                        _id,
    struct dj_internal_desc_book_text* _out
)
{
    const struct dj_archive_entry* const book =
        &_book->entries[_book->workbook];
    const char* const                 xml   = (const char*)book->data.data;
    const size_t                      first = d_internal_desc_book_find(
                                                  xml,
                                                  0u,
                                                  book->data.size,
                                                  "sheet",
                                                  0);
    struct dj_internal_desc_book_text local = { NULL, 0u, 0u };
    char                              line[160] = { 0 };

    // the namespace the first <sheet> declares for its prefix, if it does
    int held = ( (first != D_INTERNAL_DESC_BOOK_NONE) &&
                 (d_internal_desc_book_attribute(
                      xml,
                      first,
                      d_internal_desc_book_tag_end(xml,
                                                   first,
                                                   book->data.size),
                      _prefix,
                      &local) < 0) ) ? -1 : 0;

    (void)snprintf(line,
                   sizeof(line),
                   "sheet xmlns:%s=\"",
                   _prefix);
    held = ( (held == 0) &&
             (local.length > 0u) )
        ? ( (d_internal_desc_book_put(_out,
                                      line) == 0)           &&
            (d_internal_desc_book_escape(_out,
                                         local.data) == 0)  &&
            (d_internal_desc_book_put(_out,
                                      "\" name=\"") == 0) ) ? 0 : -1
        : (held == 0) ? d_internal_desc_book_put(_out,
                                                 "sheet name=\"")
                      : held;
    held = (held == 0) ? d_internal_desc_book_escape(_out,
                                                     _name) : held;
    (void)snprintf(line,
                   sizeof(line),
                   "\" sheetId=\"%lu\" %s:id=\"%s\"/>",
                   d_internal_desc_book_largest(xml,
                                                book->data.size,
                                                "sheet",
                                                "sheetId",
                                                "") + 1ul,
                   _prefix,
                   _id);
    held = (held == 0) ? d_internal_desc_book_put(_out,
                                                  line) : held;
    free(local.data);

    return held;
}

/**
 * @brief Adds a new tab's parts: its <sheet> in the workbook, after the
 *        others (d_internal_desc_book_sheet_tag); the relationship to its
 *        part; its content type; and the part, empty. Each is typed as the
 *        package's own parts are.
 *
 * @param[in,out] _book       the workbook.
 * @param[in]     _name       the tab's name.
 * @param[in]     _part       its part's name.
 * @param[in]     _relations  the workbook's relationships' entry.
 * @param[in]     _types      the content types' entry.
 * @param[in]     _prefix     the prefix the workbook gives the
 *                            relationships' namespace.
 * @return 0, or -1 for no memory.
 */
static
int
d_internal_desc_book_add_parts(
    struct dj_desc_book* _book,
    const char*          _name,
    const char*          _part,
    size_t               _relations,
    size_t               _types,
    const char*          _prefix
)
{
    char                              id[32]    = { 0 };
    struct dj_internal_desc_book_text type      = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text kind      = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text ns        = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text out       = { NULL, 0u, 0u };

    // the types and namespace the package's own parts use
    int held = d_internal_desc_book_kinds(_book,
                                          _relations,
                                          _types,
                                          &type,
                                          &kind,
                                          &ns);

    // the workbook's <sheet>, the relationship, the content type, the part
    (void)snprintf(id,
                   sizeof(id),
                   "rId%lu",
                   d_internal_desc_book_largest(
                       (const char*)_book->entries[_relations].data.data,
                       _book->entries[_relations].data.size,
                       "Relationship",
                       "Id",
                       "rId") + 1ul);
    held = (held == 0) ? d_internal_desc_book_sheet_tag(_book,
                                                        _name,
                                                        _prefix,
                                                        id,
                                                        &out) : held;
    held = (held == 0) ? d_internal_desc_book_relate(
                             _book,
                             _relations,
                             _types,
                             id,
                             _part,
                             (type.length > 0u)
                                 ? type.data
                                 : D_INTERNAL_DESC_BOOK_WORKSHEET_TYPE,
                             (kind.length > 0u)
                                 ? kind.data
                                 : D_INTERNAL_DESC_BOOK_WORKSHEET_CONTENT)
                       : held;
    held = (held == 0) ? d_internal_desc_book_insert(_book,
                                                     _book->workbook,
                                                     "sheets",
                                                     out.data)
                       : held;
    held = ( (held == 0) &&
             (d_internal_desc_book_new_part(
                  _book,
                  _part,
                  (ns.length > 0u)
                      ? ns.data
                      : "http://schemas.openxmlformats.org/spreadsheetml/"
                        "2006/main") == D_INTERNAL_DESC_BOOK_NONE) ) ? -1
                                                                    : held;
    free(type.data);
    free(kind.data);
    free(ns.data);
    free(out.data);

    return held;
}

/*
d_desc_book_add_tab
  The tab as it is where the workbook has it; else, a name Excel takes and
the workbook has not in any case: a worksheet part, named after the smallest
number no part has, its <sheet> in the workbook after the others, its
relationship and its content type, each in the way the workbook writes the
ones it has; then the tab opened as any is.
*/
struct dj_desc_tab*
d_desc_book_add_tab(
    struct dj_desc_book* _book,
    const char*          _name,
    char*                _why,
    size_t               _why_capacity
)
{
    char          part[D_INTERNAL_DESC_BOOK_PATH] = { 0 };
    char          prefix[32]                      = { 0 };
    size_t        found                           = D_INTERNAL_DESC_BOOK_NONE;
    size_t        types                           = D_INTERNAL_DESC_BOOK_NONE;
    size_t        relations                       = D_INTERNAL_DESC_BOOK_NONE;
    unsigned long number                          = 1ul;

    // no book, or no name
    if ( (_book == NULL) ||
         (_name == NULL) )
    {
        return NULL;
    }

    // a tab the workbook has
    if (d_internal_desc_book_sheet_part(_book,
                                        _name,
                                        &found) == 1)
    {
        return d_desc_book_tab(_book,
                               _name,
                               _why,
                               _why_capacity);
    }

    if (d_internal_desc_book_can_add(_book,
                                     _name,
                                     &relations,
                                     &types,
                                     prefix,
                                     sizeof(prefix)) != 0)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "the workbook cannot take a tab named",
                                 _name);

        return NULL;
    }

    // the part: the smallest worksheets/sheetN.xml no part has
    do
    {
        (void)snprintf(part,
                       sizeof(part),
                       "%.400sworksheets/sheet%lu.xml",
                       _book->folder,
                       number++);
    }
    while (d_internal_desc_book_part(_book,
                                     part) !=
           D_INTERNAL_DESC_BOOK_NONE);

    // its parts
    int held = d_internal_desc_book_add_parts(_book,
                                              _name,
                                              part,
                                              relations,
                                              types,
                                              prefix);

    // its parts could not be made
    if (held != 0)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "no memory for the tab",
                                 _name);

        return NULL;
    }

    return d_desc_book_tab(_book,
                           _name,
                           _why,
                           _why_capacity);
}


//==============================================================================
// 9.  SAVING
//==============================================================================

/**
 * @brief Adds a stretch of XML with an attribute of a tag set: the tag at
 *        _tag, the attribute `name="..."`, its value replaced; where the tag
 *        has no such attribute, the stretch is added as it was.
 *
 * @param[in,out] _out    the text added to.
 * @param[in]     _xml    the stretch.
 * @param[in]     _size   its length.
 * @param[in]     _tag    the tag's '<' in it, or D_INTERNAL_DESC_BOOK_NONE.
 * @param[in]     _name   the attribute's name, as written, with its prefix.
 * @param[in]     _value  its new value, escaped already.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_with(
    struct dj_internal_desc_book_text* _out,
    const char*                        _xml,
    size_t                             _size,
    size_t                             _tag,
    const char*                        _name,
    const char*                        _value
)
{
    const size_t end    = (_tag != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_tag_end(_xml,
                                       _tag,
                                       _size)
        : D_INTERNAL_DESC_BOOK_NONE;
    const size_t length = strlen(_name);
    size_t       value  = D_INTERNAL_DESC_BOOK_NONE;

    // the attribute's value: after ` name=` and its quote
    for (size_t i = _tag;
         ( (end != D_INTERNAL_DESC_BOOK_NONE) &&
           (i < end) );
         ++i)
    {
        // the attribute, between a space and its quote
        if ( (strchr(" \t\r\n",
                     _xml[i]) != NULL)       &&
             (i + 2u + length < end)         &&
             (memcmp(_xml + i + 1u,
                     _name,
                     length) == 0)           &&
             (_xml[i + 1u + length] == '=')  &&
             ( (_xml[i + 2u + length] == '"') ||
               (_xml[i + 2u + length] == '\'') ) )
        {
            value = i + 3u + length;
            break;
        }
    }

    // no such attribute: the tag as it is
    if (value == D_INTERNAL_DESC_BOOK_NONE)
    {
        return d_internal_desc_book_add(_out,
                                        _xml,
                                        _size);
    }

    {
        // its closing quote, in the tag
        const char* const close = (const char*)memchr(_xml + value,
                                                      _xml[value - 1u],
                                                      end - value);
        const size_t      after = (close != NULL) ? (size_t)(close - _xml)
                                                  : value;

        return ( (d_internal_desc_book_add(_out,
                                           _xml,
                                           value) == 0)   &&
                 (d_internal_desc_book_put(_out,
                                           _value) == 0)  &&
                 (d_internal_desc_book_add(_out,
                                           _xml + after,
                                           _size - after) == 0) ) ? 0 : -1;
    }
}

/**
 * @brief Adds a row: as read where none of its cells was set; else its start
 *        tag, without its `spans` hint, and its cells.
 *
 * @param[in,out] _out  the text added to.
 * @param[in]     _row  the row.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_put_row(
    struct dj_internal_desc_book_text* _out,
    const struct dj_internal_desc_book_row* _row
)
{
    // a row unchanged: its XML as read
    if ( (_row->changed == 0) &&
         (_row->xml != NULL) )
    {
        return d_internal_desc_book_put(_out,
                                        _row->xml);
    }

    const char* spans = strstr(_row->attributes,
                               " spans=");
    int         held  = d_internal_desc_book_put(_out,
                                                 "<row");

    // its attributes, but spans
    if ( (held == 0)      &&
         (spans != NULL)  &&
         ( (spans[7] == '"') ||
           (spans[7] == '\'') ) )
    {
        const char* const close = strchr(spans + 8,
                                         spans[7]);

        held = d_internal_desc_book_add(_out,
                                        _row->attributes,
                                        (size_t)(spans - _row->attributes));
        held = ( (held == 0) &&
                 (close != NULL) ) ? d_internal_desc_book_put(_out,
                                                              close + 1)
                                   : held;
    }
    else if (held == 0)
    {
        held = d_internal_desc_book_put(_out,
                                        _row->attributes);
    }

    held = (held == 0) ? d_internal_desc_book_put(_out,
                                                  ">") : held;

    // each cell's XML
    for (size_t i = 0u;
         ( (held == 0) &&
           (i < _row->count) );
         ++i)
    {
        held = d_internal_desc_book_put(_out,
                                        _row->cells[i].xml);
    }

    return (held == 0) ? d_internal_desc_book_put(_out,
                                                  "</row>") : held;
}

/**
 * @brief Writes a tab's worksheet again: its text before its rows, its
 *        dimension widened where the rows grew past it, its rows, and its
 *        text after.
 *
 * @param[in]  _tab  the tab.
 * @param[out] _out  the worksheet.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_put_sheet(
    const struct dj_desc_tab*          _tab,
    struct dj_internal_desc_book_text* _out
)
{
    const size_t dimension = d_internal_desc_book_find(_tab->head,
                                                       0u,
                                                       strlen(_tab->head),
                                                       "dimension",
                                                       0);
    char         last[16]  = { 0 };
    char         ref[40]   = { 0 };

    // its dimension: from A1 to its last row and column
    d_internal_desc_book_name((d_desc_tab_rows(_tab) > 0u)
                                  ? d_desc_tab_rows(_tab) - 1u : 0u,
                              (_tab->columns > 0u) ? _tab->columns - 1u : 0u,
                              last);
    (void)snprintf(ref,
                   sizeof(ref),
                   "A1:%s",
                   last);

    int held = d_internal_desc_book_with(_out,
                                         _tab->head,
                                         strlen(_tab->head),
                                         dimension,
                                         "ref",
                                         ref);
    held = ( (held == 0) &&
             (_tab->empty != 0) ) ? d_internal_desc_book_put(_out,
                                                              "<sheetData>")
                                  : held;

    // each row's XML
    for (size_t r = 0u;
         ( (held == 0) &&
           (r < _tab->count) );
         ++r)
    {
        held = d_internal_desc_book_put_row(_out,
                                            &_tab->rows[r]);
    }

    held = ( (held == 0) &&
             (_tab->empty != 0) ) ? d_internal_desc_book_put(_out,
                                                              "</sheetData>")
                                  : held;

    return (held == 0) ? d_internal_desc_book_put(_out,
                                                  _tab->tail) : held;
}

/**
 * @brief Writes the strings added since the workbook was read, each an
 *        <si> of its own.
 *
 * @param[in]     _book  the workbook.
 * @param[in,out] _out   the text they are written to.
 * @return as d_internal_desc_book_add.
 */
static
int
d_internal_desc_book_put_added(
    const struct dj_desc_book*         _book,
    struct dj_internal_desc_book_text* _out
)
{
    int held = 0;

    // each string added, from the first not read
    for (size_t i = _book->shared_read;
         ( (held == 0) &&
           (i < _book->shared_count) );
         ++i)
    {
        held = d_internal_desc_book_put(_out,
                                        "<si><t xml:space=\"preserve\">");
        held = (held == 0) ? d_internal_desc_book_escape(_out,
                                                         _book->shared[i])
                           : held;
        held = (held == 0) ? d_internal_desc_book_put(_out,
                                                      "</t></si>")
                           : held;
    }

    return held;
}

/**
 * @brief The shared strings' count of references, as written again: what the
 *        part said, and the references the cells set moved.
 *
 * @param[in] _said   the count the part gave, as text.
 * @param[in] _moved  the references moved, below 0 where there are fewer.
 * @return the count: 0 at the least, and at the most what a long holds.
 */
static
long
d_internal_desc_book_references(
    const char* _said,
    long        _moved
)
{
    const unsigned long given = strtoul(_said,
                                        NULL,
                                        10);
    const long          said  = (given < (unsigned long)LONG_MAX)
        ? (long)given
        : LONG_MAX;

    // the sum stops at what a long holds
    if ( (_moved > 0l) &&
         (said > (LONG_MAX - _moved)) )
    {
        return LONG_MAX;
    }

    return ((said + _moved) > 0l) ? (said + _moved) : 0l;
}

/**
 * @brief Writes the shared strings' part again: as read, the strings added
 *        before its end, and its counts set.
 *
 * @param[in]  _book  the workbook.
 * @param[out] _out   the part.
 * @return 0; -1 for no memory.
 */
static
int
d_internal_desc_book_put_strings(
    const struct dj_desc_book*         _book,
    struct dj_internal_desc_book_text* _out
)
{
    const struct dj_archive_entry* const entry =
        &_book->entries[_book->strings];
    const char*  xml   = (const char*)entry->data.data;
    const size_t size  = entry->data.size;
    const size_t sst   = d_internal_desc_book_find(xml,
                                                   0u,
                                                   size,
                                                   "sst",
                                                   0);
    const size_t open  = (sst != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_tag_end(xml,
                                       sst,
                                       size)
        : D_INTERNAL_DESC_BOOK_NONE;
    const int    empty = ( (open != D_INTERNAL_DESC_BOOK_NONE) &&
                           (xml[open - 2u] == '/') ) ? 1 : 0;
    const size_t close = (empty != 0)
        ? open - 2u
        : (open != D_INTERNAL_DESC_BOOK_NONE)
        ? d_internal_desc_book_find(xml,
                                    open,
                                    size,
                                    "sst",
                                    1)
        : D_INTERNAL_DESC_BOOK_NONE;
    struct dj_internal_desc_book_text count  = { NULL, 0u, 0u };
    struct dj_internal_desc_book_text head   = { NULL, 0u, 0u };
    char         number[32] = { 0 };
    int          held       = (close == D_INTERNAL_DESC_BOOK_NONE) ? -1 : 0;

    // count: what it said, and the references the cells set moved
    if ( (held == 0) &&
         (d_internal_desc_book_attribute(xml,
                                         sst,
                                         open,
                                         "count",
                                         &count) ==
          1) )
    {
        (void)snprintf(number,
                       sizeof(number),
                       "%ld",
                       d_internal_desc_book_references(
                           count.data,
                           _book->shared_references));
        held = d_internal_desc_book_with(&head,
                                         xml,
                                         close,
                                         sst,
                                         "count",
                                         number);
    }
    else if (held == 0)
    {
        held = d_internal_desc_book_add(&head,
                                        xml,
                                        close);
    }

    // uniqueCount: how many strings
    (void)snprintf(number,
                   sizeof(number),
                   "%lu",
                   (unsigned long)_book->shared_count);
    held = (held == 0) ? d_internal_desc_book_with(_out,
                                                   head.data,
                                                   head.length,
                                                   sst,
                                                   "uniqueCount",
                                                   number)
                       : held;
    held = ( (held == 0) &&
             (empty != 0) ) ? d_internal_desc_book_put(_out,
                                                       ">") : held;

    // each string added
    held = (held == 0) ? d_internal_desc_book_put_added(_book,
                                                        _out)
                       : held;

    held = ( (held == 0) &&
             (empty != 0) ) ? d_internal_desc_book_put(_out,
                                                       "</sst>")
                            : (held == 0) ? d_internal_desc_book_add(
                                                _out,
                                                xml + close,
                                                size - close)
                                          : held;
    free(count.data);
    free(head.data);

    return held;
}

/**
 * @brief Writes the parts as an .xlsx file's bytes.
 *
 * @param[in]  _book      the workbook.
 * @param[in]  _entries   its parts, some replaced.
 * @param[out] _out       the bytes, malloc'd.
 * @param[out] _out_size  how many.
 * @return 0; -1 for no memory or an archive not written.
 */
static
int
d_internal_desc_book_archive(
    const struct dj_desc_book*     _book,
    const struct dj_archive_entry* _entries,
    void**                         _out,
    size_t*                        _out_size
)
{
    size_t need = 0u;
    const enum dj_pack_status measured = d_archive_create(D_FORMAT_ID_ZIP,
                                                          _entries,
                                                          _book->count,
                                                          NULL,
                                                          NULL,
                                                          0u,
                                                          &need);

    // an archive that cannot be measured
    if ( (measured != D_PACK_STATUS_OK) &&
         (measured != D_PACK_STATUS_BUFFER_TOO_SMALL) )
    {
        return -1;
    }

    void* out = malloc((need > 0u) ? need : 1u);

    // no memory, or an archive that cannot be made
    if ( (out == NULL) ||
         (d_archive_create(D_FORMAT_ID_ZIP,
                           _entries,
                           _book->count,
                           NULL,
                           out,
                           need,
                           &need) != D_PACK_STATUS_OK) )
    {
        free(out);

        return -1;
    }

    *_out      = out;
    *_out_size = need;

    return 0;
}

/*
d_desc_book_save
  Each changed tab's worksheet and the shared strings, where they changed,
written again into a copy of the parts' list, and the archive written whole.
*/
int
d_desc_book_save(
    const struct dj_desc_book* _book,
    void**                     _out,
    size_t*                    _out_size,
    char*                      _why,
    size_t                     _why_capacity
)
{
    // a book, and a place for the bytes and their size
    if ( (_book == NULL)  ||
         (_out == NULL)   ||
         (_out_size == NULL) )
    {
        return -1;
    }

    struct dj_archive_entry*           entries =
        (struct dj_archive_entry*)malloc(
            (_book->count + 1u) * sizeof(*entries));
    struct dj_internal_desc_book_text* parts   =
        (struct dj_internal_desc_book_text*)calloc(_book->tab_count + 1u,
                                                   sizeof(*parts));
    int                                held    = ( (entries != NULL) &&
                                                   (parts != NULL) ) ? 0 : -1;

    if (held == 0)
    {
        memcpy(entries,
               _book->entries,
               _book->count * sizeof(*entries));
    }

    // each tab with cells set
    for (size_t t = 0u;
         ( (held == 0) &&
           (t < _book->tab_count) );
         ++t)
    {
        // a changed tab: its sheet written again
        if (_book->tabs[t]->changed != 0)
        {
            held = d_internal_desc_book_put_sheet(_book->tabs[t],
                                                  &parts[t]);
            entries[_book->tabs[t]->part].data.data = parts[t].data;
            entries[_book->tabs[t]->part].data.size = parts[t].length;
        }
    }

    // the shared strings, where any were added or referred to anew
    if ( (held == 0)                                    &&
         (_book->strings != D_INTERNAL_DESC_BOOK_NONE)  &&
         ( (_book->shared_count > _book->shared_read) ||
           (_book->shared_references != 0l) ) )
    {
        held = d_internal_desc_book_put_strings(_book,
                                                &parts[_book->tab_count]);
        entries[_book->strings].data.data = parts[_book->tab_count].data;
        entries[_book->strings].data.size = parts[_book->tab_count].length;
    }

    held = (held == 0) ? d_internal_desc_book_archive(_book,
                                                      entries,
                                                      _out,
                                                      _out_size)
                       : held;

    // the book could not be written
    if (held != 0)
    {
        d_internal_desc_book_why(_why,
                                 _why_capacity,
                                 "the workbook could not be written",
                                 NULL);
    }

    // the parts written, freed
    for (size_t t = 0u;
         ( (parts != NULL) &&
           (t <= _book->tab_count) );
         ++t)
    {
        free(parts[t].data);
    }

    free(parts);
    free(entries);

    return held;
}
