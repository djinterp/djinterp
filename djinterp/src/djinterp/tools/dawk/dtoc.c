/*******************************************************************************
* djinterp [tools]                                                        dtoc.c
*
* Tables of contents held to their headings: definitions for dtoc.h.
*   A header is read as lines, its line ends kept. Its banner and its table
* are found first; the body after them is read for its numbered headings,
* and the table for its entries. The two lists are matched by number: what
* the body has and the table lacks is added, what the table has and the body
* lacks is kept and said, and a name that disagrees is kept and said. The
* table is then written again from the matched list, in the guide's layout,
* and it replaces the old one only where it differs and the run mends.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dtoc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dtoc.h"  // corresponding header
// std
#include <ctype.h>    // isalpha, isdigit, tolower
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // FILE, fprintf, fread, fwrite, snprintf
#include <stdlib.h>   // malloc, realloc, free, qsort
#include <string.h>   // memcmp, memcpy, memset, strcmp, strlen, strrchr,
                      // strstr
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_open.h"               // files
#include "../../../../inc/djinterp/tools/dawk/dfs.h"                    // walk
#include "../../../../inc/djinterp/tools/dawk/ext/check/dext_source.h"  // gen


//==============================================================================
// 1.  LINES
//==============================================================================

// D_INTERNAL_TOC_DEPTH
//   constant (internal): the deepest heading the guide numbers: 1.1.1.1.
#define D_INTERNAL_TOC_DEPTH 4

// D_INTERNAL_TOC_RULE_MIN
//   constant (internal): the fewest `=` or `-` that make a line a rule.
#define D_INTERNAL_TOC_RULE_MIN 20

// D_INTERNAL_TOC_TITLE
//   constant (internal): the table's title.
#define D_INTERNAL_TOC_TITLE "TABLE OF CONTENTS"

// D_INTERNAL_TOC_TITLE_UL
//   constant (internal): the rule under the table's title, as long as it.
#define D_INTERNAL_TOC_TITLE_UL "================="

// dj_internal_toc_line
//   struct: one line of a text, its end left out, where it starts in the text
// and how long its end is: 0, 1 or 2 bytes.
struct dj_internal_toc_line
{
    const char* text;
    size_t      length;
    size_t      start;
    size_t      end;
};

// dj_internal_toc_lines
//   struct: a text's lines, in order.
struct dj_internal_toc_lines
{
    struct dj_internal_toc_line* items;
    size_t                       count;
};

// dj_internal_toc_buffer
//   struct: bytes being written, allocated.
struct dj_internal_toc_buffer
{
    char*  bytes;
    size_t length;
    size_t capacity;
};

/**
 * @brief Splits a text into lines at each `\n`, a `\r` before it counted in
 *        the line's end; the text after the last `\n` is a line of its own.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  its length, in bytes.
 * @param[out] _lines   receives the lines.
 * @return true when split; false when memory runs out.
 */
static
bool
d_internal_toc_split(
    const char*                   _text,
    size_t                        _length,
    struct dj_internal_toc_lines* _lines
)
{
    size_t count = 1u;

    // the line ends, counted, to size the list
    for (size_t at = 0u; at < _length; ++at)
    {
        count += (_text[at] == '\n') ? 1u : 0u;
    }

    _lines->items = malloc(count * sizeof(struct dj_internal_toc_line));
    _lines->count = 0u;

    // no room for the lines
    if (!_lines->items)
    {
        return false;
    }

    size_t start = 0u;

    // a line closes at each `\n`, a `\r` before it being its end's
    for (size_t at = 0u; at <= _length; ++at)
    {
        if ( (at < _length) &&
             (_text[at] != '\n') )
        {
            continue;
        }

        struct dj_internal_toc_line* const line =
            &_lines->items[_lines->count];
        const bool cr = ( (at < _length)  &&
                          (at > start)    &&
                          (_text[at - 1u] == '\r') );

        line->text   = _text + start;
        line->length = at - start - ((cr) ? 1u : 0u);
        line->start  = start;
        line->end    = (at < _length) ? ((cr) ? 2u : 1u) : 0u;
        ++_lines->count;
        start = at + 1u;
    }

    return true;
}

/**
 * @brief Appends bytes to a buffer, growing it as needed.
 *
 * @param[in,out] _buffer  the buffer.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  how many.
 * @return true when appended; false when memory runs out.
 */
static
bool
d_internal_toc_append(
    struct dj_internal_toc_buffer* _buffer,
    const char*                    _bytes,
    size_t                         _length
)
{
    // a full buffer grows first
    if (_buffer->length + _length + 1u > _buffer->capacity)
    {
        size_t more = (_buffer->capacity) ? _buffer->capacity : 1024u;

        while (more < _buffer->length + _length + 1u)
        {
            more *= 2u;
        }

        char* const bytes = realloc(_buffer->bytes,
                                    more);

        // no room to grow
        if (!bytes)
        {
            return false;
        }

        _buffer->bytes    = bytes;
        _buffer->capacity = more;
    }

    memcpy(_buffer->bytes + _buffer->length,
           _bytes,
           _length);
    _buffer->length                += _length;
    _buffer->bytes[_buffer->length] = '\0';

    return true;
}

/**
 * @brief Appends `_count` copies of one byte to a buffer.
 *
 * @param[in,out] _buffer  the buffer.
 * @param[in]     _c       the byte.
 * @param[in]     _count   how many.
 * @return true when appended; false when memory runs out.
 */
static
bool
d_internal_toc_repeat(
    struct dj_internal_toc_buffer* _buffer,
    char                           _c,
    size_t                         _count
)
{
    bool ok = true;

    // one byte at a time: the runs are short
    for (size_t at = 0u;
         ( (ok) &&
           (at < _count) );
         ++at)
    {
        ok = d_internal_toc_append(_buffer,
                                   &_c,
                                   1u);
    }

    return ok;
}


//==============================================================================
// 2.  READING A LINE
//==============================================================================

/**
 * @brief How many blanks and tabs a line opens with.
 *
 * @param[in] _line  the line.
 * @return the count.
 */
static
size_t
d_internal_toc_indent(
    const struct dj_internal_toc_line* _line
)
{
    size_t at = 0u;

    // past the blanks
    while ( (at < _line->length) &&
            ( (_line->text[at] == ' ') ||
              (_line->text[at] == '\t') ) )
    {
        ++at;
    }

    return at;
}

/**
 * @brief A line's length without the blanks it ends with.
 *
 * @param[in] _line  the line.
 * @return the length.
 */
static
size_t
d_internal_toc_trimmed(
    const struct dj_internal_toc_line* _line
)
{
    size_t length = _line->length;

    // back over the blanks
    while ( (length > 0u) &&
            ( (_line->text[length - 1u] == ' ') ||
              (_line->text[length - 1u] == '\t') ) )
    {
        --length;
    }

    return length;
}

/**
 * @brief Whether a line, its blanks at either end aside, is exactly a text.
 *
 * @param[in] _line  the line.
 * @param[in] _text  the text.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_is(
    const struct dj_internal_toc_line* _line,
    const char*                        _text
)
{
    const size_t from   = d_internal_toc_indent(_line);
    const size_t to     = d_internal_toc_trimmed(_line);
    const size_t length = strlen(_text);

    return ( (to >= from)           &&
             (to - from == length)  &&
             (memcmp(_line->text + from,
                     _text,
                     length) == 0) );
}

/**
 * @brief Where a line's `//` comment's text starts: past the blanks, the
 *        `//` and one blank.
 *
 * @param[in]  _line  the line.
 * @param[out] _at    receives the offset of the comment's first byte.
 * @return true when the line is a `//` comment whose text starts after one
 *         blank; false otherwise.
 */
static
bool
d_internal_toc_comment(
    const struct dj_internal_toc_line* _line,
    size_t*                            _at
)
{
    const size_t at = d_internal_toc_indent(_line);

    // a `//`, a blank, and something after it
    if ( (at + 3u > _line->length)      ||
         (_line->text[at] != '/')       ||
         (_line->text[at + 1u] != '/')  ||
         (_line->text[at + 2u] != ' ') )
    {
        return false;
    }

    *_at = at + 3u;

    return true;
}

/**
 * @brief Whether a line is a rule of one byte: `//`, a blank or none, and at
 *        least D_INTERNAL_TOC_RULE_MIN of the byte, then nothing but blanks.
 *
 * @param[in] _line  the line.
 * @param[in] _fill  the byte: `=` for a section, `-` for a subsection.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_rule(
    const struct dj_internal_toc_line* _line,
    char                               _fill
)
{
    size_t       at  = d_internal_toc_indent(_line);
    const size_t end = d_internal_toc_trimmed(_line);

    // the comment's opening
    if ( (at + 2u > end)           ||
         (_line->text[at] != '/')  ||
         (_line->text[at + 1u] != '/') )
    {
        return false;
    }

    at += 2u;

    // the older form puts a blank before the fill
    if ( (at < end) &&
         (_line->text[at] == ' ') )
    {
        ++at;
    }

    const size_t fill = at;

    while ( (at < end) &&
            (_line->text[at] == _fill) )
    {
        ++at;
    }

    return ( (at == end) &&
             (at - fill >= D_INTERNAL_TOC_RULE_MIN) );
}

/**
 * @brief Reads a decimal number, `1`, `1.2`, `1.2.3` or `1.2.3.4`, and the
 *        `.` that may end it.
 *
 * @param[in]     _line     the line.
 * @param[in,out] _at       the offset it starts at; receives the offset past
 *                          it, and past a closing `.`.
 * @param[out]    _numbers  receives its parts.
 * @param[out]    _depth    receives how many parts it has.
 * @param[out]    _dotted   receives whether a `.` closed it.
 * @return true when a number was read; false otherwise.
 */
static
bool
d_internal_toc_number(
    const struct dj_internal_toc_line* _line,
    size_t*                            _at,
    unsigned*                          _numbers,
    unsigned*                          _depth,
    bool*                              _dotted
)
{
    size_t   at    = *_at;
    unsigned depth = 0u;

    *_dotted = false;

    // each part, and the `.` after it
    while ( (at < _line->length) &&
            (isdigit((unsigned char)_line->text[at])) )
    {
        unsigned value = 0u;

        while ( (at < _line->length)                       &&
                (isdigit((unsigned char)_line->text[at]))  &&
                (value < 100000u) )
        {
            value = value * 10u + (unsigned)(_line->text[at] - '0');
            ++at;
        }

        // a fifth part, or a number too long, is no heading's
        if ( (depth == D_INTERNAL_TOC_DEPTH) ||
             ( (at < _line->length) &&
               (isdigit((unsigned char)_line->text[at])) ) )
        {
            return false;
        }

        _numbers[depth] = value;
        ++depth;

        if ( (at >= _line->length) ||
             (_line->text[at] != '.') )
        {
            break;
        }

        ++at;
        *_dotted = true;
    }

    // a number is a part or more; a `.` that another part follows is not
    // its close
    if ( (depth > 0u)  &&
         (*_dotted)    &&
         (at > 0u)     &&
         (_line->text[at - 1u] != '.') )
    {
        *_dotted = false;
    }

    *_at    = at;
    *_depth = depth;

    return (depth > 0u);
}


//==============================================================================
// 3.  ENTRIES
//==============================================================================

// dj_internal_toc_entry
//   struct: one heading of the body, or one line of the table: its number's
// parts, how many there are, its name where it has one, the line it is on,
// how many lines beneath that one hold a further name of the same entry, and,
// once matched, the entry of the other list that names it.
struct dj_internal_toc_entry
{
    unsigned    numbers[D_INTERNAL_TOC_DEPTH];
    unsigned    depth;
    const char* name;
    size_t      name_length;
    size_t      line;
    size_t      further;
    size_t      partner;
    bool        matched;
};

// dj_internal_toc_entries
//   struct: entries, in the order they were read.
struct dj_internal_toc_entries
{
    struct dj_internal_toc_entry* items;
    size_t                        count;
    size_t                        capacity;
};

/**
 * @brief Appends an entry.
 *
 * @param[in,out] _entries  the entries.
 * @param[in]     _entry    the entry, copied.
 * @return true when appended; false when memory runs out.
 */
static
bool
d_internal_toc_push(
    struct dj_internal_toc_entries*     _entries,
    const struct dj_internal_toc_entry* _entry
)
{
    // a full list grows first
    if (_entries->count == _entries->capacity)
    {
        const size_t more = (_entries->capacity) ? _entries->capacity * 2u
                                                 : 64u;
        struct dj_internal_toc_entry* const items =
            realloc(_entries->items,
                    more * sizeof(struct dj_internal_toc_entry));

        // no room to grow
        if (!items)
        {
            return false;
        }

        _entries->items    = items;
        _entries->capacity = more;
    }

    _entries->items[_entries->count] = *_entry;
    ++_entries->count;

    return true;
}

/**
 * @brief Whether two entries have the same number.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_same(
    const struct dj_internal_toc_entry* _a,
    const struct dj_internal_toc_entry* _b
)
{
    return ( (_a->depth == _b->depth) &&
             (memcmp(_a->numbers,
                     _b->numbers,
                     _a->depth * sizeof(unsigned)) == 0) );
}

/**
 * @brief qsort's order for entries: by number, a number before the numbers
 *        it heads.
 *
 * @param[in] _a  the one entry, as a pointer to its pointer.
 * @param[in] _b  the other.
 * @return less than, equal to or greater than 0, as the order has them.
 */
static
int
d_internal_toc_order(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_toc_entry* const a =
        *(const struct dj_internal_toc_entry* const*)_a;
    const struct dj_internal_toc_entry* const b =
        *(const struct dj_internal_toc_entry* const*)_b;
    const unsigned depth = (a->depth < b->depth) ? a->depth : b->depth;

    // the first part that differs decides
    for (unsigned at = 0u; at < depth; ++at)
    {
        if (a->numbers[at] != b->numbers[at])
        {
            return (a->numbers[at] < b->numbers[at]) ? -1 : 1;
        }
    }

    // a shorter number heads the longer
    if (a->depth != b->depth)
    {
        return (a->depth < b->depth) ? -1 : 1;
    }

    return (a->line < b->line) ? -1 : ( (a->line > b->line) ? 1 : 0 );
}

/**
 * @brief Writes an entry's number, `2.1.3`, into a buffer.
 *
 * @param[in]  _entry  the entry.
 * @param[out] _out    receives the number, with its end.
 */
static
void
d_internal_toc_format(
    const struct dj_internal_toc_entry* _entry,
    char*                               _out
)
{
    size_t used = 0u;

    _out[0] = '\0';

    // each part, a `.` between
    for (unsigned at = 0u; at < _entry->depth; ++at)
    {
        const int wrote = snprintf(_out + used,
                                   D_TOC_NUMBER_MAX - used,
                                   (at) ? ".%u" : "%u",
                                   _entry->numbers[at]);

        if ( (wrote < 0) ||
             ((size_t)wrote >= D_TOC_NUMBER_MAX - used) )
        {
            break;
        }

        used += (size_t)wrote;
    }

    return;
}

/**
 * @brief How many characters a UTF-8 text holds: its bytes, less those that
 *        continue a character.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length, in bytes.
 * @return the count, as the guide counts a line: in code points.
 */
static
size_t
d_internal_toc_characters(
    const char* _text,
    size_t      _length
)
{
    size_t count = 0u;

    // a byte of the form 10xxxxxx continues the character before it
    for (size_t at = 0u; at < _length; ++at)
    {
        count += ((((unsigned char)_text[at]) & 0xC0u) != 0x80u) ? 1u : 0u;
    }

    return count;
}


//==============================================================================
// 4.  READING THE BODY
//==============================================================================

/**
 * @brief Reads a section's heading, `// 1.  NAME`, between its two rules.
 *
 * @param[in]  _lines  the lines.
 * @param[in]  _at     the heading's line.
 * @param[out] _entry  receives the heading.
 * @return true when the line is one; false otherwise.
 */
static
bool
d_internal_toc_section(
    const struct dj_internal_toc_lines* _lines,
    size_t                              _at,
    struct dj_internal_toc_entry*       _entry
)
{
    const struct dj_internal_toc_line* const line   = &_lines->items[_at];
    size_t                                   at     = 0u;
    bool                                     dotted = false;

    // a section's box: a rule of `=` either side
    if ( (_at == 0u)                        ||
         (_at + 1u >= _lines->count)        ||
         (!d_internal_toc_rule(&_lines->items[_at - 1u],
                               '='))        ||
         (!d_internal_toc_rule(&_lines->items[_at + 1u],
                               '='))        ||
         (!d_internal_toc_comment(line,
                                  &at))     ||
         (!d_internal_toc_number(line,
                                 &at,
                                 _entry->numbers,
                                 &_entry->depth,
                                 &dotted))  ||
         (_entry->depth != 1u)              ||
         (!dotted)                          ||
         (at >= line->length)               ||
         (line->text[at] != ' ') )
    {
        return false;
    }

    // past the blanks to the name
    while ( (at < line->length) &&
            (line->text[at] == ' ') )
    {
        ++at;
    }

    const size_t end = d_internal_toc_trimmed(line);

    _entry->name        = line->text + at;
    _entry->name_length = (end > at) ? end - at : 0u;
    _entry->line        = _at;

    return (_entry->name_length > 0u);
}

/**
 * @brief Reads a subsection's heading, `// 1.2    Name`, over its rule of
 *        `-`.
 *
 * @param[in]  _lines  the lines.
 * @param[in]  _at     the heading's line.
 * @param[out] _entry  receives the heading.
 * @return true when the line is one; false otherwise.
 */
static
bool
d_internal_toc_subsection(
    const struct dj_internal_toc_lines* _lines,
    size_t                              _at,
    struct dj_internal_toc_entry*       _entry
)
{
    const struct dj_internal_toc_line* const line   = &_lines->items[_at];
    size_t                                   at     = 0u;
    bool                                     dotted = false;

    // a number of two parts, a blank, and a rule of `-` under it
    if ( (_at + 1u >= _lines->count)        ||
         (!d_internal_toc_rule(&_lines->items[_at + 1u],
                               '-'))        ||
         (!d_internal_toc_comment(line,
                                  &at))     ||
         (!d_internal_toc_number(line,
                                 &at,
                                 _entry->numbers,
                                 &_entry->depth,
                                 &dotted))  ||
         (_entry->depth != 2u)              ||
         (at >= line->length)               ||
         (line->text[at] != ' ') )
    {
        return false;
    }

    // past the blanks to the name
    while ( (at < line->length) &&
            (line->text[at] == ' ') )
    {
        ++at;
    }

    const size_t end = d_internal_toc_trimmed(line);

    _entry->name        = line->text + at;
    _entry->name_length = (end > at) ? end - at : 0u;
    _entry->line        = _at;

    return (_entry->name_length > 0u);
}

/**
 * @brief Whether the line after a marker reads as a name: one that does not
 *        end a clause, and that a table line at the marker's depth holds
 *        within 80 characters.
 *
 * @param[in] _text    the line's text, its comment's opening left out.
 * @param[in] _length  its length.
 * @param[in] _depth   the marker's depth, 2 to 4.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_named(
    const char* _text,
    size_t      _length,
    unsigned    _depth
)
{
    // a table line's indentation and ordinal, by depth
    static const size_t room[D_INTERNAL_TOC_DEPTH + 1u] =
        { 0u, 76u, 72u, 67u, 62u };
    const char          last = (_length) ? _text[_length - 1u] : '.';

    return ( (_length > 0u)                                        &&
             (d_internal_toc_characters(_text,
                                        _length) <= room[_depth])  &&
             (last != '.')                                         &&
             (last != ',')                                         &&
             (last != ';')                                         &&
             (last != ':') );
}

/**
 * @brief Reads a marker alone on its line, `// 1.2`, `// 1.2.3` or
 *        `// 1.2.3.4`, and its name from the next line.
 *
 * @param[in]  _lines  the lines.
 * @param[in]  _at     the marker's line.
 * @param[out] _entry  receives the heading; its name `NULL` when the next
 *                     line is no name, a contract's opening say.
 * @return true when the line is a marker; false otherwise.
 */
static
bool
d_internal_toc_marker(
    const struct dj_internal_toc_lines* _lines,
    size_t                              _at,
    struct dj_internal_toc_entry*       _entry
)
{
    const struct dj_internal_toc_line* const line   = &_lines->items[_at];
    size_t                                   at     = 0u;
    bool                                     dotted = false;

    // a number of two to four parts, and nothing after it
    if ( (!d_internal_toc_comment(line,
                                  &at))     ||
         (!d_internal_toc_number(line,
                                 &at,
                                 _entry->numbers,
                                 &_entry->depth,
                                 &dotted))  ||
         (_entry->depth < 2u)               ||
         (dotted)                           ||
         (at != d_internal_toc_trimmed(line)) )
    {
        return false;
    }

    _entry->name        = NULL;
    _entry->name_length = 0u;
    _entry->line        = _at;

    // the name, on the next line: a comment, not a rule, opening with text
    if (_at + 1u < _lines->count)
    {
        const struct dj_internal_toc_line* next = &_lines->items[_at + 1u];
        size_t                             from = 0u;

        if ( (d_internal_toc_comment(next,
                                     &from))  &&
             (from < next->length)            &&
             (next->text[from] != ' ')        &&
             (!d_internal_toc_rule(next,
                                   '-'))      &&
             (!d_internal_toc_rule(next,
                                   '=')) )
        {
            const size_t end = d_internal_toc_trimmed(next);

            // a line of prose is no name: one that ends a clause, or one too
            // long for its table line to keep within 80 characters
            if (d_internal_toc_named(next->text + from,
                                     end - from,
                                     _entry->depth))
            {
                _entry->name        = next->text + from;
                _entry->name_length = end - from;
            }
        }
    }

    return true;
}

/**
 * @brief Reads every numbered heading from a line on.
 *
 * @param[in]  _lines    the lines.
 * @param[in]  _from     the first line to read.
 * @param[out] _entries  receives the headings, in order.
 * @return true when read; false when memory runs out.
 */
static
bool
d_internal_toc_body(
    const struct dj_internal_toc_lines* _lines,
    size_t                              _from,
    struct dj_internal_toc_entries*     _entries
)
{
    bool ok = true;

    // each line, as a section's, a subsection's or a marker's
    for (size_t at = _from;
         ( (ok) &&
           (at < _lines->count) );
         ++at)
    {
        struct dj_internal_toc_entry entry = {0};

        if ( (d_internal_toc_section(_lines,
                                     at,
                                     &entry))     ||
             (d_internal_toc_subsection(_lines,
                                        at,
                                        &entry))  ||
             (d_internal_toc_marker(_lines,
                                    at,
                                    &entry)) )
        {
            ok = d_internal_toc_push(_entries,
                                     &entry);
        }
    }

    return ok;
}


//==============================================================================
// 5.  READING THE TABLE
//==============================================================================

// dj_internal_toc_table
//   struct: where a text's banner ends and its table stands: the banner's
// last line, the table's opening and closing lines, and the first line of
// the table that is no entry, no further name of one and no underline.
struct dj_internal_toc_table
{
    bool   banner;
    size_t banner_last;
    bool   found;
    size_t first;
    size_t last;
    bool   unread;
    size_t unread_line;
};

/**
 * @brief Finds the banner's end and the table: its opening line, the title
 *        and its rule, the entries, its closing line.
 *
 * @param[in]  _lines  the lines.
 * @param[out] _table  receives where they are.
 */
static
void
d_internal_toc_find(
    const struct dj_internal_toc_lines* _lines,
    struct dj_internal_toc_table*       _table
)
{
    memset(_table,
           0,
           sizeof(*_table));

    // the banner closes with 79 `*` and a `/`
    for (size_t at = 0u; at < _lines->count; ++at)
    {
        const struct dj_internal_toc_line* const line = &_lines->items[at];

        if ( (line->length == 80u)    &&
             (line->text[0] == '*')   &&
             (line->text[78] == '*')  &&
             (line->text[79] == '/') )
        {
            _table->banner      = true;
            _table->banner_last = at;

            break;
        }
    }

    // the title, the opening line before it, and the line that closes the
    // table
    for (size_t at = 1u; at < _lines->count; ++at)
    {
        if ( (!d_internal_toc_is(&_lines->items[at],
                                 D_INTERNAL_TOC_TITLE)) ||
             (!d_internal_toc_is(&_lines->items[at - 1u],
                                 "/*")) )
        {
            continue;
        }

        for (size_t end = at + 1u; end < _lines->count; ++end)
        {
            if (d_internal_toc_is(&_lines->items[end],
                                  "*/"))
            {
                _table->found = true;
                _table->first = at - 1u;
                _table->last  = end;

                break;
            }
        }

        break;
    }

    return;
}

/**
 * @brief Whether a line is one byte alone, blanks before and after aside.
 *
 * @param[in] _line  the line.
 * @param[in] _fill  the byte.
 * @return true when the line holds at least one, and nothing else; false
 *         otherwise.
 */
static
bool
d_internal_toc_rule_only(
    const struct dj_internal_toc_line* _line,
    char                               _fill
)
{
    size_t       at  = d_internal_toc_indent(_line);
    const size_t end = d_internal_toc_trimmed(_line);

    // at least one, and nothing else
    if (at >= end)
    {
        return false;
    }

    while ( (at < end) &&
            (_line->text[at] == _fill) )
    {
        ++at;
    }

    return (at == end);
}

/**
 * @brief Whether a line is an underline: blanks, then `-` alone.
 *
 * @param[in] _line  the line.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_underline(
    const struct dj_internal_toc_line* _line
)
{
    return d_internal_toc_rule_only(_line,
                                    '-');
}

/**
 * @brief Whether a line with no ordinal holds a further name of the entry
 *        above it: "An entry names one symbol a line", and one that covers
 *        two or more "puts each other on a line of its own beneath it, in
 *        the first name's column".
 *
 * A section's title and a subsection's "is words, not symbols, and stays on
 * one line", so a section takes none, and a subsection a name with an
 * underscore alone.
 *
 * @param[in] _lines    the lines.
 * @param[in] _entries  the entries read so far.
 * @param[in] _at       the line.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_further(
    const struct dj_internal_toc_lines*   _lines,
    const struct dj_internal_toc_entries* _entries,
    size_t                                _at
)
{
    // no entry to belong to
    if (_entries->count == 0u)
    {
        return false;
    }

    const struct dj_internal_toc_entry* const entry  =
        &_entries->items[_entries->count - 1u];
    const struct dj_internal_toc_line* const  line   = &_lines->items[_at];
    const size_t                              column =
        (size_t)(entry->name - _lines->items[entry->line].text);
    const size_t                              from   =
        d_internal_toc_indent(line);
    const size_t                              length =
        d_internal_toc_trimmed(line) - from;
    const unsigned char                       first  =
        (unsigned char)line->text[from];

    // directly beneath, in the first name's column, and one name
    return ( (_at == entry->line + entry->further + 1u)  &&
             (from == column)                            &&
             ( (isalpha(first)) ||
               (first == '_') )                          &&
             (!memchr(line->text + from,
                      ' ',
                      length))                           &&
             ( (entry->depth > 2u) ||
               ( (entry->depth == 2u) &&
                 (memchr(line->text + from,
                         '_',
                         length) != NULL) ) ) );
}

/**
 * @brief Reads the table's entries: each line `N.` and a name, its depth
 *        found from its indentation against the lines above it, and the
 *        lines beneath it that hold its further names.
 *
 * @param[in]     _lines    the lines.
 * @param[in,out] _table    the table; receives its first unread line.
 * @param[out]    _entries  receives the entries, in order.
 * @return true when read; false when memory runs out.
 *
 * Long as one table line meets each test of its form in turn: an empty line
 * or an underline, its ordinal with its `.` and a blank, or else a further
 * name of the entry above, its depth against the lines indented less, then
 * its name; the tests share the line's cursor and the depths still open.
 */
static
bool
d_internal_toc_entries(
    const struct dj_internal_toc_lines* _lines,
    struct dj_internal_toc_table*       _table,
    struct dj_internal_toc_entries*     _entries
)
{
    size_t   indents[D_INTERNAL_TOC_DEPTH] = {0};
    unsigned path[D_INTERNAL_TOC_DEPTH]    = {0};
    unsigned open                          = 0u;
    bool     ok                            = true;

    // each line after the title's rule, of whatever length, to the close
    const struct dj_internal_toc_line* const rule  =
        &_lines->items[_table->first + 2u];
    const size_t                             begin =
        (d_internal_toc_rule_only(rule,
                                  '=')) ? _table->first + 3u
                                        : _table->first + 2u;

    for (size_t at = begin;
         ( (ok) &&
           (at < _table->last) );
         ++at)
    {
        const struct dj_internal_toc_line* const line   =
            &_lines->items[at];
        const size_t                             indent =
            d_internal_toc_indent(line);
        struct dj_internal_toc_entry             entry  = {0};
        size_t                                   from   = indent;
        bool                                     dotted = false;

        // an empty line or an underline: the layout's to judge
        if ( (indent == d_internal_toc_trimmed(line)) ||
             (d_internal_toc_underline(line)) )
        {
            continue;
        }

        // an ordinal, its `.`, a blank and a name
        if ( (!d_internal_toc_number(line,
                                     &from,
                                     entry.numbers,
                                     &entry.depth,
                                     &dotted))  ||
             (entry.depth != 1u)                ||
             (!dotted)                          ||
             (from >= line->length)             ||
             (line->text[from] != ' ') )
        {
            if (d_internal_toc_further(_lines,
                                       _entries,
                                       at))
            {
                ++_entries->items[_entries->count - 1u].further;
            }
            else if (!_table->unread)
            {
                _table->unread      = true;
                _table->unread_line = at;
            }

            continue;
        }

        // the depth: one below the last line indented less
        while ( (open > 0u) &&
                (indents[open - 1u] >= indent) )
        {
            --open;
        }

        if (open == D_INTERNAL_TOC_DEPTH)
        {
            if (!_table->unread)
            {
                _table->unread      = true;
                _table->unread_line = at;
            }

            continue;
        }

        const unsigned ordinal = entry.numbers[0];

        indents[open] = indent;
        path[open]    = ordinal;
        ++open;
        entry.depth = open;
        memcpy(entry.numbers,
               path,
               open * sizeof(unsigned));

        // past the blanks to the name
        while ( (from < line->length) &&
                (line->text[from] == ' ') )
        {
            ++from;
        }

        entry.name        = line->text + from;
        entry.name_length = d_internal_toc_trimmed(line) - from;
        entry.line        = at;
        ok                = d_internal_toc_push(_entries,
                                                &entry);
    }

    return ok;
}


//==============================================================================
// 6.  FINDINGS
//==============================================================================

/**
 * @brief Appends a finding.
 *
 * @param[in,out] _findings  the findings.
 * @param[in]     _kind      its kind.
 * @param[in]     _line      the line it concerns, counted from 0.
 * @param[in]     _entry     the entry it concerns, or `NULL`.
 * @param[in]     _mended    whether the run mends it.
 * @return true when appended; false when memory runs out.
 */
static
bool
d_internal_toc_finding(
    struct dj_toc_findings*             _findings,
    enum dj_toc_kind                    _kind,
    size_t                              _line,
    const struct dj_internal_toc_entry* _entry,
    bool                                _mended
)
{
    // a full list grows first
    if (_findings->count == _findings->capacity)
    {
        const size_t more = (_findings->capacity) ? _findings->capacity * 2u
                                                  : 16u;
        struct dj_toc_finding* const items =
            realloc(_findings->items,
                    more * sizeof(struct dj_toc_finding));

        // no room to grow
        if (!items)
        {
            return false;
        }

        _findings->items    = items;
        _findings->capacity = more;
    }

    struct dj_toc_finding* const finding =
        &_findings->items[_findings->count];

    memset(finding,
           0,
           sizeof(*finding));
    finding->kind   = _kind;
    finding->line   = _line + 1u;
    finding->mended = _mended;

    // the heading's number and name, the name cut to fit
    if (_entry)
    {
        const size_t room = sizeof(finding->text) - 1u;
        const size_t take = (_entry->name_length < room) ? _entry->name_length
                                                         : room;

        d_internal_toc_format(_entry,
                              finding->number);

        if (_entry->name)
        {
            memcpy(finding->text,
                   _entry->name,
                   take);
        }

        finding->text[take] = '\0';
    }

    ++_findings->count;

    return true;
}

/**
 * @brief Whether a name stands at a place of another, letters' case aside.
 *
 * @param[in] _in      the name looked in.
 * @param[in] _length  its length.
 * @param[in] _at      the place.
 * @param[in] _name    the name looked for.
 * @param[in] _size    its length.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_stands(
    const char* _in,
    size_t      _length,
    size_t      _at,
    const char* _name,
    size_t      _size
)
{
    if ( (_at > _length) ||
         (_length - _at < _size) )
    {
        return false;
    }

    // each letter, its case aside
    for (size_t at = 0u; at < _size; ++at)
    {
        if (tolower((unsigned char)_in[_at + at]) !=
            tolower((unsigned char)_name[at]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Past what parts two names of one heading: blanks, and a `,`, a `/`
 *        or `and` between them.
 *
 * @param[in] _body  the heading.
 * @param[in] _at    where the first of the two ends.
 * @return where the second begins, or `_at` where nothing parts them.
 */
static
size_t
d_internal_toc_parted(
    const struct dj_internal_toc_entry* _body,
    size_t                              _at
)
{
    static const char and_text[] = "and ";
    size_t            at         = _at;
    bool              parted     = false;

    while ( (at < _body->name_length) &&
            ( (_body->name[at] == ' ')  ||
              (_body->name[at] == ',')  ||
              (_body->name[at] == '/') ) )
    {
        parted = ( (parted) ||
                   (_body->name[at] != ' ') );
        ++at;
    }

    // `A and B`, and `A, and B`
    if ( (at > _at) &&
         (d_internal_toc_stands(_body->name,
                                _body->name_length,
                                at,
                                and_text,
                                sizeof(and_text) - 1u)) )
    {
        parted  = true;
        at     += sizeof(and_text) - 1u;
    }

    return (parted) ? at : _at;
}

/**
 * @brief Whether an entry's names, the first and each beneath it, are those
 *        that its heading gives on one line, in their order.
 *
 * @param[in] _lines  the lines.
 * @param[in] _table  the table's entry, with a further name at least.
 * @param[in] _body   the heading, with a name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_all_named(
    const struct dj_internal_toc_lines* _lines,
    const struct dj_internal_toc_entry* _table,
    const struct dj_internal_toc_entry* _body
)
{
    size_t at = 0u;

    // the first name, then each beneath it, parted from the one before
    for (size_t more = 0u; more <= _table->further; ++more)
    {
        const struct dj_internal_toc_line* const line   =
            &_lines->items[_table->line + more];
        const size_t                             from   =
            (more == 0u) ? (size_t)(_table->name - line->text)
                         : d_internal_toc_indent(line);
        const size_t                             length =
            d_internal_toc_trimmed(line) - from;

        if (more > 0u)
        {
            const size_t next = d_internal_toc_parted(_body,
                                                      at);

            if (next == at)
            {
                return false;
            }

            at = next;
        }

        if (!d_internal_toc_stands(_body->name,
                                   _body->name_length,
                                   at,
                                   line->text + from,
                                   length))
        {
            return false;
        }

        at += length;
    }

    return ( (at == _body->name_length) ||
             (_body->name[at] == ' ') );
}

/**
 * @brief Whether a table line's name names its heading: the same, letters'
 *        case aside, or the heading's name, a blank and a note, or, where
 *        the line has further names beneath it, all that the heading gives.
 *
 * @param[in] _lines  the lines.
 * @param[in] _table  the table's entry.
 * @param[in] _body   the heading.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_agrees(
    const struct dj_internal_toc_lines* _lines,
    const struct dj_internal_toc_entry* _table,
    const struct dj_internal_toc_entry* _body
)
{
    // a heading with no name agrees with whatever names it
    if (!_body->name)
    {
        return true;
    }

    if ( (d_internal_toc_stands(_table->name,
                                _table->name_length,
                                0u,
                                _body->name,
                                _body->name_length)) &&
         ( (_table->name_length == _body->name_length) ||
           (_table->name[_body->name_length] == ' ') ) )
    {
        return true;
    }

    return ( (_table->further > 0u) &&
             (d_internal_toc_all_named(_lines,
                                       _table,
                                       _body)) );
}

/**
 * @brief Checks the headings' numbers: each one more than the last under the
 *        same parent, the first under a parent 1 (a section's 0 or 1), each
 *        under the heading its number names, and none twice.
 *
 * @param[in]     _body      the headings.
 * @param[in,out] _findings  receives a finding for each heading out of turn.
 * @param[out]    _twice     receives whether a number is used twice.
 * @return true when checked; false when memory runs out.
 *
 * Long as each heading meets three tests in the one pass that keeps each
 * depth's last number: its turn after the last at its depth, a number used
 * twice, and a parent its number names.
 */
static
bool
d_internal_toc_numbering(
    const struct dj_internal_toc_entries* _body,
    struct dj_toc_findings*               _findings,
    bool*                                 _twice
)
{
    unsigned last[D_INTERNAL_TOC_DEPTH] = {0};
    bool     seen[D_INTERNAL_TOC_DEPTH] = {0};
    bool     ok                         = true;

    *_twice = false;

    // each heading against the one before it at its depth
    for (size_t at = 0u;
         ( (ok) &&
           (at < _body->count) );
         ++at)
    {
        const struct dj_internal_toc_entry* const entry = &_body->items[at];
        const unsigned                            depth = entry->depth - 1u;
        const unsigned                            value = entry->numbers[depth];
        bool                                      turn  = true;

        // a parent's number that is not the last heading's at its depth
        for (unsigned up = 0u; up < depth; ++up)
        {
            if ( (seen[up]) &&
                 (last[up] != entry->numbers[up]) )
            {
                turn = false;
            }
        }

        if (seen[depth])
        {
            turn = ( (turn) &&
                     (value == last[depth] + 1u) );
        }
        else
        {
            turn = ( (turn) &&
                     ( (value == 1u) ||
                       ( (depth == 0u) &&
                         (value == 0u) ) ) );
        }

        // the same number, twice; and the heading its number names
        bool parent = (depth == 0u);

        for (size_t before = 0u; before < at; ++before)
        {
            const struct dj_internal_toc_entry* const other =
                &_body->items[before];

            if (d_internal_toc_same(other,
                                    entry))
            {
                *_twice = true;
                turn    = false;
            }

            parent = ( (parent) ||
                       ( (other->depth == depth) &&
                         (memcmp(other->numbers,
                                 entry->numbers,
                                 depth * sizeof(unsigned)) == 0) ) );
        }

        turn = ( (turn) &&
                 (parent) );

        if (!turn)
        {
            ok = d_internal_toc_finding(_findings,
                                         D_TOC_NUMBERING,
                                         entry->line,
                                         entry,
                                         false);
        }

        last[depth] = value;
        seen[depth] = true;

        // a heading closes every deeper level
        for (unsigned below = depth + 1u; below < D_INTERNAL_TOC_DEPTH; ++below)
        {
            seen[below] = false;
        }

        // a level it skips takes its number from it
        for (unsigned up = 0u; up < depth; ++up)
        {
            last[up] = entry->numbers[up];
            seen[up] = true;
        }
    }

    return ok;
}


//==============================================================================
// 7.  MATCHING
//==============================================================================

/**
 * @brief Matches each heading to the table's line of its number, and says
 *        what the table leaves out, what it names wrong, and what it names
 *        that the body has not.
 *
 * @param[in]     _lines     the text's lines.
 * @param[in,out] _body      the headings; each receives its match.
 * @param[in,out] _table     the table's entries; each receives its match.
 * @param[in]     _fix       whether the run mends what can be mended.
 * @param[in,out] _findings  receives the findings.
 * @return true when matched; false when memory runs out.
 */
static
bool
d_internal_toc_match(
    const struct dj_internal_toc_lines* _lines,
    struct dj_internal_toc_entries*     _body,
    struct dj_internal_toc_entries*     _table,
    bool                                _fix,
    struct dj_toc_findings*             _findings
)
{
    bool ok = true;

    // each heading, to the table's line of its number
    for (size_t b = 0u;
         ( (ok) &&
           (b < _body->count) );
         ++b)
    {
        struct dj_internal_toc_entry* const heading = &_body->items[b];

        for (size_t t = 0u; t < _table->count; ++t)
        {
            struct dj_internal_toc_entry* const line = &_table->items[t];

            if ( (!line->matched) &&
                 (d_internal_toc_same(heading,
                                      line)) )
            {
                heading->matched = true;
                heading->partner = t;
                line->matched    = true;
                line->partner    = b;

                break;
            }
        }

        // a heading the table leaves out: mended where it has a name
        if (!heading->matched)
        {
            ok = d_internal_toc_finding(_findings,
                                         (heading->name) ? D_TOC_MISSING
                                                         : D_TOC_UNNAMED,
                                         heading->line,
                                         heading,
                                         ( (_fix) &&
                                           (heading->name != NULL) ));
        }
        else if (!d_internal_toc_agrees(_lines,
                                        &_table->items[heading->partner],
                                        heading))
        {
            ok = d_internal_toc_finding(_findings,
                                         D_TOC_NAME,
                                         _table->items[heading->partner].line,
                                         heading,
                                         false);
        }
    }

    // a table line no heading claimed
    for (size_t t = 0u;
         ( (ok) &&
           (t < _table->count) );
         ++t)
    {
        if (!_table->items[t].matched)
        {
            ok = d_internal_toc_finding(_findings,
                                         D_TOC_ORPHAN,
                                         _table->items[t].line,
                                         &_table->items[t],
                                         false);
        }
    }

    return ok;
}


//==============================================================================
// 8.  WRITING THE TABLE
//==============================================================================

// D_INTERNAL_TOC_ORDINAL
//   constant (internal): the columns an ordinal and its blanks take: `1.  `
// and `10. ` alike.
#define D_INTERNAL_TOC_ORDINAL 4u

// dj_internal_toc_row
//   struct: one line of the table being written: the entry it is written
// for, and whether that entry is a heading of the body or a table line no
// heading claimed.
struct dj_internal_toc_row
{
    const struct dj_internal_toc_entry* entry;
    bool                                body;
};

/**
 * @brief qsort's order for rows: their entries' order.
 *
 * @param[in] _a  the one row.
 * @param[in] _b  the other.
 * @return less than, equal to or greater than 0, as the order has them.
 */
static
int
d_internal_toc_row_order(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_toc_row* const a = _a;
    const struct dj_internal_toc_row* const b = _b;

    return d_internal_toc_order(&a->entry,
                                &b->entry);
}

/**
 * @brief Writes one entry of the table: its indentation, its ordinal and its
 *        name, beneath it each further name in the first one's column, and
 *        for a section the underline beneath the name.
 *
 * @param[in,out] _out        the buffer.
 * @param[in]     _lines      the text's lines, which hold the further names.
 * @param[in]     _entry      the entry: its number and depth.
 * @param[in]     _named      the entry whose names are written.
 * @param[in]     _underline  the underline's length, for a section.
 * @param[in]     _nl         the line end.
 * @return true when written; false when memory runs out.
 */
static
bool
d_internal_toc_write_entry(
    struct dj_internal_toc_buffer*      _out,
    const struct dj_internal_toc_lines* _lines,
    const struct dj_internal_toc_entry* _entry,
    const struct dj_internal_toc_entry* _named,
    size_t                              _underline,
    const char*                         _nl
)
{
    // each depth's indentation: a fourth level's ordinal one column past
    // the first character of its parent item's name
    static const size_t indent[D_INTERNAL_TOC_DEPTH] = { 0u, 4u, 9u, 14u };
    char                ordinal[16]                  = {0};
    const int           wrote                        =
        snprintf(ordinal,
                 sizeof(ordinal),
                 "%u.",
                 _entry->numbers[_entry->depth - 1u]);
    const size_t        width                        =
        (wrote < 0) ? 0u : (size_t)wrote;
    const size_t        pad                          =
        (width + 1u > D_INTERNAL_TOC_ORDINAL) ? 1u
                                               : D_INTERNAL_TOC_ORDINAL - width;
    bool                ok                           =
        ( (d_internal_toc_repeat(_out,
                                 ' ',
                                 indent[_entry->depth - 1u]))  &&
          (d_internal_toc_append(_out,
                                 ordinal,
                                 width))                       &&
          (d_internal_toc_repeat(_out,
                                 ' ',
                                 pad))                         &&
          (d_internal_toc_append(_out,
                                 _named->name,
                                 _named->name_length))         &&
          (d_internal_toc_append(_out,
                                 _nl,
                                 strlen(_nl))) );

    // each further name, in the first one's column
    for (size_t more = 1u;
         ( (ok) &&
           (more <= _named->further) );
         ++more)
    {
        const struct dj_internal_toc_line* const line =
            &_lines->items[_named->line + more];
        const size_t                             from =
            d_internal_toc_indent(line);

        ok = ( (d_internal_toc_repeat(_out,
                                      ' ',
                                      indent[_entry->depth - 1u] +
                                      width + pad))  &&
               (d_internal_toc_append(_out,
                                      line->text + from,
                                      d_internal_toc_trimmed(line) -
                                      from))         &&
               (d_internal_toc_append(_out,
                                      _nl,
                                      strlen(_nl))) );
    }

    // a section's underline, beneath its name
    if ( (ok) &&
         (_entry->depth == 1u) )
    {
        ok = ( (d_internal_toc_repeat(_out,
                                      ' ',
                                      D_INTERNAL_TOC_ORDINAL))  &&
               (d_internal_toc_repeat(_out,
                                      '-',
                                      _underline))              &&
               (d_internal_toc_append(_out,
                                      _nl,
                                      strlen(_nl))) );
    }

    return ok;
}

/**
 * @brief Writes the whole table from the matched lists: each heading, under
 *        its table line's name where it has one, and each table line no
 *        heading claimed, in the order of their numbers.
 *
 * @param[in]     _lines  the text's lines.
 * @param[in]     _body   the headings, matched.
 * @param[in]     _table  the table's entries, matched.
 * @param[in]     _added  whether to write the headings the table left out.
 * @param[in]     _nl     the line end.
 * @param[in,out] _out    receives the table, its opening line to its closing
 *                        one, each line ended.
 * @return true when written; false when memory runs out.
 *
 * Long as it writes the whole table: the rows gathered from both lists and
 * put in order, the opening lines, each row, and the close. The opening and
 * the close are each one chain of appends, laid an argument a line as the
 * guide lays a call.
 */
static
bool
d_internal_toc_write(
    const struct dj_internal_toc_lines*   _lines,
    const struct dj_internal_toc_entries* _body,
    const struct dj_internal_toc_entries* _table,
    bool                                  _added,
    const char*                           _nl,
    struct dj_internal_toc_buffer*        _out
)
{
    const size_t                most  = _body->count + _table->count;
    struct dj_internal_toc_row* rows  =
        malloc(((most) ? most : 1u) * sizeof(*rows));
    size_t                      count = 0u;

    // no room for the rows
    if (!rows)
    {
        return false;
    }

    // the headings, and the table lines no heading claimed
    for (size_t b = 0u; b < _body->count; ++b)
    {
        if ( (_body->items[b].matched) ||
             ( (_added) &&
               (_body->items[b].name != NULL) ) )
        {
            rows[count].entry = &_body->items[b];
            rows[count].body  = true;
            ++count;
        }
    }

    for (size_t t = 0u; t < _table->count; ++t)
    {
        if (!_table->items[t].matched)
        {
            rows[count].entry = &_table->items[t];
            rows[count].body  = false;
            ++count;
        }
    }

    qsort(rows,
          count,
          sizeof(*rows),
          d_internal_toc_row_order);

    bool ok = ( (d_internal_toc_append(_out,
                                       "/*",
                                       2u))                               &&
                (d_internal_toc_append(_out,
                                       _nl,
                                       strlen(_nl)))                      &&
                (d_internal_toc_append(_out,
                                       D_INTERNAL_TOC_TITLE,
                                       strlen(D_INTERNAL_TOC_TITLE)))     &&
                (d_internal_toc_append(_out,
                                       _nl,
                                       strlen(_nl)))                      &&
                (d_internal_toc_append(_out,
                                       D_INTERNAL_TOC_TITLE_UL,
                                       strlen(D_INTERNAL_TOC_TITLE_UL)))  &&
                (d_internal_toc_append(_out,
                                       _nl,
                                       strlen(_nl))) );

    // each row: a heading's table line keeps its name; a section's underline
    // is as long as the heading's own name
    for (size_t at = 0u;
         ( (ok) &&
           (at < count) );
         ++at)
    {
        const struct dj_internal_toc_entry* const row   = rows[at].entry;
        const bool                                body  = rows[at].body;
        const struct dj_internal_toc_entry* const named =
            ( (body) &&
              (row->matched) ) ? &_table->items[row->partner] : row;
        const size_t                              under =
            ( (body) &&
              (row->name) )
            ? d_internal_toc_characters(row->name,
                                        row->name_length)
            : d_internal_toc_characters(named->name,
                                        named->name_length);

        ok = d_internal_toc_write_entry(_out,
                                        _lines,
                                        row,
                                        named,
                                        under,
                                        _nl);
    }

    free(rows);

    return ( (ok)                         &&
             (d_internal_toc_append(_out,
                                    "*/",
                                    2u))  &&
             (d_internal_toc_append(_out,
                                    _nl,
                                    strlen(_nl))) );
}

/**
 * @brief The first line of the table, counted from 0, that differs from the
 *        written one; the table's last line and one when none does.
 *
 * @param[in] _lines    the text's lines.
 * @param[in] _table    where the table stands.
 * @param[in] _written  the table as written, its line ends `_nl`.
 * @param[in] _nl       the line end.
 * @return the line.
 */
static
size_t
d_internal_toc_differs(
    const struct dj_internal_toc_lines*  _lines,
    const struct dj_internal_toc_table*  _table,
    const struct dj_internal_toc_buffer* _written,
    const char*                          _nl
)
{
    const size_t width = strlen(_nl);
    size_t       from  = 0u;

    // each line of the old table against the written line at its place
    for (size_t at = _table->first; at <= _table->last; ++at)
    {
        const struct dj_internal_toc_line* const line = &_lines->items[at];
        const char* const end = (from < _written->length)
                                ? strstr(_written->bytes + from,
                                         _nl)
                                : NULL;

        if (!end)
        {
            return at;
        }

        const size_t length = (size_t)(end - (_written->bytes + from));

        if ( (length != line->length) ||
             (memcmp(line->text,
                     _written->bytes + from,
                     length) != 0) )
        {
            return at;
        }

        from += length + width;
    }

    return (from == _written->length) ? _table->last + 1u : _table->last;
}


//==============================================================================
// 9.  ONE TEXT
//==============================================================================

// dj_internal_toc_run
//   struct: one text's reading: its lines, where its banner and table stand,
// its headings, its table's entries, and its line end.
struct dj_internal_toc_run
{
    struct dj_internal_toc_lines   lines;
    struct dj_internal_toc_table   table;
    struct dj_internal_toc_entries body;
    struct dj_internal_toc_entries entries;
    const char*                    nl;
};

/**
 * @brief Releases a reading.
 *
 * @param[in,out] _run  the reading; left empty.
 */
static
void
d_internal_toc_run_free(
    struct dj_internal_toc_run* _run
)
{
    free(_run->lines.items);
    free(_run->body.items);
    free(_run->entries.items);
    memset(_run,
           0,
           sizeof(*_run));

    return;
}

/**
 * @brief Reads a text: its lines, its banner and table, its headings after
 *        them, and the table's entries.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[out] _run     receives the reading.
 * @return true when read; false when memory runs out.
 */
static
bool
d_internal_toc_read(
    const char*                 _text,
    size_t                      _length,
    struct dj_internal_toc_run* _run
)
{
    memset(_run,
           0,
           sizeof(*_run));

    // no room for the lines
    if (!d_internal_toc_split(_text,
                              _length,
                              &_run->lines))
    {
        return false;
    }

    d_internal_toc_find(&_run->lines,
                        &_run->table);
    _run->nl = ( (_run->lines.count > 0u) &&
                 (_run->lines.items[0].end == 2u) ) ? "\r\n" : "\n";

    // the body starts after the table, else after the banner
    const size_t from = (_run->table.found)
                        ? _run->table.last + 1u
                        : ( (_run->table.banner) ? _run->table.banner_last + 1u
                                                 : 0u );

    return ( (d_internal_toc_body(&_run->lines,
                                  from,
                                  &_run->body)) &&
             ( (!_run->table.found) ||
               (d_internal_toc_entries(&_run->lines,
                                       &_run->table,
                                       &_run->entries)) ) );
}

/**
 * @brief The text with its lines from `_first` to `_last` replaced, or with
 *        bytes put before line `_first` where `_last` is less than it.
 *
 * @param[in]  _text        the text.
 * @param[in]  _length      its length.
 * @param[in]  _lines       its lines.
 * @param[in]  _first       the first line replaced.
 * @param[in]  _last        the last line replaced; `_first` - 1 to insert.
 * @param[in]  _with        the bytes put in their place, ends and all.
 * @param[out] _out         receives the new text, allocated.
 * @param[out] _length_out  receives its length.
 * @return true when made; false when memory runs out.
 */
static
bool
d_internal_toc_splice(
    const char*                          _text,
    size_t                               _length,
    const struct dj_internal_toc_lines*  _lines,
    size_t                               _first,
    size_t                               _last,
    const struct dj_internal_toc_buffer* _with,
    char**                               _out,
    size_t*                              _length_out
)
{
    const size_t from = _lines->items[_first].start;
    const size_t to   = (_last + 1u > _first)
                        ? _lines->items[_last].start +
                          _lines->items[_last].length +
                          _lines->items[_last].end
                        : from;
    const size_t size = from + _with->length + (_length - to);
    char* const  out  = malloc(size + 1u);

    // no room for the text
    if (!out)
    {
        return false;
    }

    memcpy(out,
           _text,
           from);
    memcpy(out + from,
           _with->bytes,
           _with->length);
    memcpy(out + from + _with->length,
           _text + to,
           _length - to);
    out[size]   = '\0';
    *_out        = out;
    *_length_out = size;

    return true;
}

/**
 * @brief Mends a text that has headings and no table: writes one after its
 *        banner and the empty line after it, where it has them and every
 *        heading has a name and a number of its own.
 *
 * @param[in]     _text        the text.
 * @param[in]     _length      its length.
 * @param[in]     _run         the reading.
 * @param[in]     _mendable    whether the headings let a table be written.
 * @param[in]     _fix         whether the run mends.
 * @param[out]    _out         receives the mended text, or `NULL`.
 * @param[out]    _length_out  receives its length.
 * @param[in,out] _findings    receives the finding.
 * @return true when done; false when memory runs out.
 */
static
bool
d_internal_toc_add_table(
    const char*                       _text,
    size_t                            _length,
    const struct dj_internal_toc_run* _run,
    bool                              _mendable,
    bool                              _fix,
    char**                            _out,
    size_t*                           _length_out,
    struct dj_toc_findings*           _findings
)
{
    const size_t banner = _run->table.banner_last;
    const bool   place  = ( (_run->table.banner)               &&
                            (banner + 1u < _run->lines.count)  &&
                            (_run->lines.items[banner + 1u].length == 0u) );
    const bool   mend   = ( (_fix)       &&
                            (_mendable)  &&
                            (place) );

    // the finding, at the first heading
    if (!d_internal_toc_finding(_findings,
                                 D_TOC_NO_TABLE,
                                 _run->body.items[0].line,
                                 NULL,
                                 mend))
    {
        return false;
    }

    if (!mend)
    {
        return true;
    }

    struct dj_internal_toc_buffer table = {0};
    const bool                    ok    =
        ( (d_internal_toc_append(&table,
                                 _run->nl,
                                 strlen(_run->nl)))  &&
          (d_internal_toc_write(&_run->lines,
                                &_run->body,
                                &_run->entries,
                                true,
                                _run->nl,
                                &table))             &&
          (d_internal_toc_splice(_text,
                                 _length,
                                 &_run->lines,
                                 banner + 1u,
                                 banner,
                                 &table,
                                 _out,
                                 _length_out)) );

    free(table.bytes);

    return ok;
}

/**
 * @brief Mends a text whose table leaves out headings or is laid out other
 *        than the guide's way: writes it again, and says where it differed.
 *
 * @param[in]     _text        the text.
 * @param[in]     _length      its length.
 * @param[in]     _run         the reading, matched.
 * @param[in]     _missing     whether the table leaves out a heading it can
 *                             name.
 * @param[in]     _fix         whether the run mends.
 * @param[out]    _out         receives the mended text, or `NULL`.
 * @param[out]    _length_out  receives its length.
 * @param[in,out] _findings    receives a layout finding where there is one.
 * @return true when done; false when memory runs out.
 */
static
bool
d_internal_toc_rewrite(
    const char*                       _text,
    size_t                            _length,
    const struct dj_internal_toc_run* _run,
    bool                              _missing,
    bool                              _fix,
    char**                            _out,
    size_t*                           _length_out,
    struct dj_toc_findings*           _findings
)
{
    struct dj_internal_toc_buffer kept  = {0};
    struct dj_internal_toc_buffer whole = {0};
    bool                          ok    =
        ( (d_internal_toc_write(&_run->lines,
                                &_run->body,
                                &_run->entries,
                                false,
                                _run->nl,
                                &kept)) &&
          (d_internal_toc_write(&_run->lines,
                                &_run->body,
                                &_run->entries,
                                true,
                                _run->nl,
                                &whole)) );
    const size_t                  first =
        (ok) ? d_internal_toc_differs(&_run->lines,
                                      &_run->table,
                                      &kept,
                                      _run->nl)
             : 0u;
    const bool                    laid  = ( (ok) &&
                                            (first <= _run->table.last) );

    // the layout, judged on the lines the table already has
    if (laid)
    {
        ok = d_internal_toc_finding(_findings,
                                     D_TOC_LAYOUT,
                                     first,
                                     NULL,
                                     _fix);
    }

    // a table that changes is written in its place
    if ( (ok)    &&
         (_fix)  &&
         ( (laid) ||
           (_missing) ) )
    {
        ok = d_internal_toc_splice(_text,
                                   _length,
                                   &_run->lines,
                                   _run->table.first,
                                   _run->table.last,
                                   &whole,
                                   _out,
                                   _length_out);
    }

    free(kept.bytes);
    free(whole.bytes);

    return ok;
}

/**
 * @brief Says each heading that has no name line, for a table that would
 *        have to name it.
 *
 * @param[in]     _body      the headings.
 * @param[in,out] _findings  receives a finding for each.
 * @param[out]    _count     receives how many there are.
 * @return true when said; false when memory runs out.
 */
static
bool
d_internal_toc_unnamed(
    const struct dj_internal_toc_entries* _body,
    struct dj_toc_findings*               _findings,
    size_t*                               _count
)
{
    bool ok = true;

    *_count = 0u;

    // each heading with no name
    for (size_t at = 0u;
         ( (ok) &&
           (at < _body->count) );
         ++at)
    {
        if (!_body->items[at].name)
        {
            ++*_count;
            ok = d_internal_toc_finding(_findings,
                                        D_TOC_UNNAMED,
                                        _body->items[at].line,
                                        &_body->items[at],
                                        false);
        }
    }

    return ok;
}

/**
 * @brief qsort's order for findings: by line, then by kind.
 *
 * @param[in] _a  the one finding.
 * @param[in] _b  the other.
 * @return less than, equal to or greater than 0, as the order has them.
 */
static
int
d_internal_toc_finding_order(
    const void* _a,
    const void* _b
)
{
    const struct dj_toc_finding* const a = _a;
    const struct dj_toc_finding* const b = _b;

    // the earlier line first
    if (a->line != b->line)
    {
        return (a->line < b->line) ? -1 : 1;
    }

    return (a->kind < b->kind) ? -1 : ( (a->kind > b->kind) ? 1 : 0 );
}

/**
 * @brief Puts a text's findings, those from `_start` on, in the order of
 *        their lines.
 *
 * @param[in,out] _findings  the findings.
 * @param[in]     _start     the first of the text's.
 */
static
void
d_internal_toc_sort(
    struct dj_toc_findings* _findings,
    size_t                  _start
)
{
    // two or more to order
    if (_findings->count > _start + 1u)
    {
        qsort(_findings->items + _start,
              _findings->count - _start,
              sizeof(struct dj_toc_finding),
              d_internal_toc_finding_order);
    }

    return;
}

/**
 * @brief Holds a text that has headings and no table: says each heading with
 *        no name, and writes a table only where no heading is out of turn
 *        and each has a name.
 *
 * @param[in]     _text        the text.
 * @param[in]     _length      its length.
 * @param[in]     _run         the reading.
 * @param[in]     _in_turn     whether every heading is in turn.
 * @param[in]     _fix         whether the run mends.
 * @param[out]    _out         receives the mended text, or `NULL`.
 * @param[out]    _length_out  receives its length.
 * @param[in,out] _findings    receives the findings.
 * @return true when done; false when memory runs out.
 */
static
bool
d_internal_toc_untabled(
    const char*                       _text,
    size_t                            _length,
    const struct dj_internal_toc_run* _run,
    bool                              _in_turn,
    bool                              _fix,
    char**                            _out,
    size_t*                           _length_out,
    struct dj_toc_findings*           _findings
)
{
    size_t unnamed = 0u;

    return ( (d_internal_toc_unnamed(&_run->body,
                                     _findings,
                                     &unnamed)) &&
             (d_internal_toc_add_table(_text,
                                       _length,
                                       _run,
                                       ( (_in_turn) &&
                                         (unnamed == 0u) ),
                                       _fix,
                                       _out,
                                       _length_out,
                                       _findings)) );
}

/**
 * @brief Holds a text that has a table: matches the table to the headings,
 *        and writes it again where it changes and its lines could all be
 *        read.
 *
 * @param[in]     _text        the text.
 * @param[in]     _length      its length.
 * @param[in,out] _run         the reading; its entries are marked matched.
 * @param[in]     _twice       whether a number is used twice.
 * @param[in]     _fix         whether the run mends.
 * @param[out]    _out         receives the mended text, or `NULL`.
 * @param[out]    _length_out  receives its length.
 * @param[in,out] _findings    receives the findings.
 * @return true when done; false when memory runs out.
 */
static
bool
d_internal_toc_tabled(
    const char*                 _text,
    size_t                      _length,
    struct dj_internal_toc_run* _run,
    bool                        _twice,
    bool                        _fix,
    char**                      _out,
    size_t*                     _length_out,
    struct dj_toc_findings*     _findings
)
{
    const size_t before  = _findings->count;
    const bool   whole   = ( (_twice) ||
                             (_run->table.unread) );
    bool         ok      = d_internal_toc_match(&_run->lines,
                                                &_run->body,
                                                &_run->entries,
                                                ( (_fix) &&
                                                  (!whole) ),
                                                _findings);
    bool         missing = false;

    // whether a heading the table leaves out can be written
    for (size_t at = before; at < _findings->count; ++at)
    {
        missing = ( (missing) ||
                    (_findings->items[at].kind == D_TOC_MISSING) );
    }

    // a table line that cannot be read leaves the table whole
    if ( (ok) &&
         (_run->table.unread) )
    {
        ok = d_internal_toc_finding(_findings,
                                     D_TOC_UNREAD,
                                     _run->table.unread_line,
                                     NULL,
                                     false);
    }

    // a table that could all be read is written again where it changes
    if ( (ok) &&
         (!whole) )
    {
        ok = d_internal_toc_rewrite(_text,
                                    _length,
                                    _run,
                                    missing,
                                    _fix,
                                    _out,
                                    _length_out,
                                    _findings);
    }

    return ok;
}

/*
d_toc_text
  The order is fixed so that a file is either mended whole or left whole:
the reading first, then the numbering, whose repeats leave the file whole;
then a missing table, written only where nothing in the headings is in
doubt; then the matching, and the table written again only where its lines
could all be read.
*/
bool
d_toc_text(
    const char*             _text,
    size_t                  _length,
    bool                    _fix,
    char**                  _out,
    size_t*                 _length_out,
    struct dj_toc_findings* _findings
)
{
    // the arguments
    if ( (!_text)        ||
         (!_out)         ||
         (!_length_out)  ||
         (!_findings) )
    {
        return false;
    }

    *_out        = NULL;
    *_length_out = 0u;

    const size_t               start = _findings->count;
    struct dj_internal_toc_run run   = {0};
    bool                       twice = false;
    bool                       ok    =
        ( (d_internal_toc_read(_text,
                               _length,
                               &run)) &&
          (d_internal_toc_numbering(&run.body,
                                    _findings,
                                    &twice)) );

    // headings and no table
    if ( (ok)                &&
         (!run.table.found)  &&
         (run.body.count > 0u) )
    {
        ok = d_internal_toc_untabled(_text,
                                     _length,
                                     &run,
                                     (_findings->count == start),
                                     _fix,
                                     _out,
                                     _length_out,
                                     _findings);
    }

    // a table, held to the headings
    if ( (ok) &&
         (run.table.found) )
    {
        ok = d_internal_toc_tabled(_text,
                                   _length,
                                   &run,
                                   twice,
                                   _fix,
                                   _out,
                                   _length_out,
                                   _findings);
    }

    d_internal_toc_run_free(&run);
    d_internal_toc_sort(_findings,
                        start);

    return ok;
}


//==============================================================================
// 10. PATHS
//==============================================================================

// dj_internal_toc_walk
//   struct: a walk's state: whether to mend, where to say what, how many
// headers were read and mended, each kind's count left and mended, and
// whether every file was read and written.
struct dj_internal_toc_walk
{
    bool   fix;
    FILE*  out;
    FILE*  report;
    size_t headers;
    size_t with;
    size_t mended;
    size_t left[D_TOC_KIND_COUNT];
    size_t fixed[D_TOC_KIND_COUNT];
    bool   ok;
};

/**
 * @brief Whether a path names a header.
 *
 * @param[in] _path  the path.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_header(
    const char* _path
)
{
    const char* const dot = strrchr(_path,
                                    '.');

    return ( (dot) &&
             ( (strcmp(dot,
                       ".h") == 0)    ||
               (strcmp(dot,
                       ".hpp") == 0)  ||
               (strcmp(dot,
                       ".hh") == 0)   ||
               (strcmp(dot,
                       ".hxx") == 0) ) );
}

/**
 * @brief Whether a text holds a phrase, letters' case aside.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @param[in] _phrase  the phrase, in lower case.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_holds(
    const char* _text,
    size_t      _length,
    const char* _phrase
)
{
    const size_t width = strlen(_phrase);

    // each place the phrase could start
    for (size_t at = 0u; at + width <= _length; ++at)
    {
        size_t same = 0u;

        while ( (same < width) &&
                (tolower((unsigned char)_text[at + same]) ==
                 (unsigned char)_phrase[same]) )
        {
            ++same;
        }

        if (same == width)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a header is a generator's, as check_style.py judges it: its
 *        first 14 lines say auto-generated, generated by, from or with, do
 *        not edit or modify, or made by GNU Bison; or dawk's own marker is
 *        in its first 4 KiB.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_toc_generated(
    const char* _text,
    size_t      _length
)
{
    static const char* const phrases[] =
    {
        "auto-generated",
        "autogenerated",
        "generated by",
        "generated from",
        "generated with",
        "do not edit",
        "do not modify",
        "made by gnu bison"
    };
    size_t                   head    = 0u;
    size_t                   lines   = 0u;

    // the first 14 lines
    while ( (head < _length) &&
            (lines < 14u) )
    {
        lines += (_text[head] == '\n') ? 1u : 0u;
        ++head;
    }

    for (size_t at = 0u; at < sizeof(phrases) / sizeof(phrases[0]); ++at)
    {
        if (d_internal_toc_holds(_text,
                                 head,
                                 phrases[at]))
        {
            return true;
        }
    }

    return d_ext_source_generated(_text,
                                  _length);
}

/**
 * @brief Reads a whole file, with a terminator after it.
 *
 * @param[in]  _path    the path.
 * @param[out] _length  receives the file's length.
 * @return the text, for the caller to free; `NULL` when the file cannot be
 *         read.
 */
static
char*
d_internal_toc_slurp(
    const char* _path,
    size_t*     _length
)
{
    FILE* const in = d_file_open_stream(_path,
                                        "rb");

    // a file that cannot be opened
    if (!in)
    {
        return NULL;
    }

    struct dj_internal_toc_buffer text  = {0};
    char                          chunk[4096];  // filled before it is read
    bool                          ok    = true;

    // the file, a chunk at a time
    while (ok)
    {
        const size_t got = fread(chunk,
                                 1u,
                                 sizeof(chunk),
                                 in);

        if (got == 0u)
        {
            break;
        }

        ok = d_internal_toc_append(&text,
                                   chunk,
                                   got);
    }

    (void)d_file_close_stream(in);

    // an empty file is an empty text
    if ( (ok) &&
         (!text.bytes) )
    {
        ok = d_internal_toc_append(&text,
                                   "",
                                   0u);
    }

    if (!ok)
    {
        free(text.bytes);

        return NULL;
    }

    *_length = text.length;

    return text.bytes;
}

/**
 * @brief Writes a whole file.
 *
 * @param[in] _path    the path.
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @return true when written; false otherwise.
 */
static
bool
d_internal_toc_spill(
    const char* _path,
    const char* _text,
    size_t      _length
)
{
    FILE* const out = d_file_open_stream(_path,
                                         "wb");

    // a file that cannot be opened
    if (!out)
    {
        return false;
    }

    const bool wrote  = (fwrite(_text,
                                1u,
                                _length,
                                out) == _length);
    const bool closed = (d_file_close_stream(out) == 0);

    return ( (wrote) &&
             (closed) );
}

/**
 * @brief Prints a file's findings, and counts them.
 *
 * @param[in,out] _walk      the walk.
 * @param[in]     _path      the path.
 * @param[in]     _findings  the file's findings.
 */
static
void
d_internal_toc_say(
    struct dj_internal_toc_walk*  _walk,
    const char*                   _path,
    const struct dj_toc_findings* _findings
)
{
    // each finding, its number and name where it has them
    for (size_t at = 0u; at < _findings->count; ++at)
    {
        const struct dj_toc_finding* const finding = &_findings->items[at];

        (void)fprintf(_walk->out,
                      "%s:%zu: %s%s%s%s%s%s\n",
                      _path,
                      finding->line,
                      d_toc_kind_name(finding->kind),
                      (finding->mended) ? " (mended)" : "",
                      (finding->number[0]) ? ": " : "",
                      finding->number,
                      (finding->text[0]) ? " " : "",
                      finding->text);

        if (finding->mended)
        {
            ++_walk->fixed[finding->kind];
        }
        else
        {
            ++_walk->left[finding->kind];
        }
    }

    return;
}

/**
 * @brief One header: read, held to its table, said, and written back when
 *        the run mends and the table changed.
 *
 * @param[in,out] _walk  the walk.
 * @param[in]     _path  the path.
 */
static
void
d_internal_toc_file(
    struct dj_internal_toc_walk* _walk,
    const char*                  _path
)
{
    size_t      length = 0u;
    char* const text   = d_internal_toc_slurp(_path,
                                              &length);

    // a file that cannot be read
    if (!text)
    {
        (void)fprintf(_walk->report,
                      "%s: cannot read\n",
                      _path);
        _walk->ok = false;

        return;
    }

    // a generated header is its generator's
    if (d_internal_toc_generated(text,
                                 length))
    {
        free(text);

        return;
    }

    struct dj_toc_findings findings = {0};
    char*                  mended   = NULL;
    size_t                 written  = 0u;

    ++_walk->headers;

    if (!d_toc_text(text,
                    length,
                    _walk->fix,
                    &mended,
                    &written,
                    &findings))
    {
        (void)fprintf(_walk->report,
                      "%s: out of memory\n",
                      _path);
        _walk->ok = false;
    }

    // a mended table, written back
    if ( (mended) &&
         (!d_internal_toc_spill(_path,
                                mended,
                                written)) )
    {
        (void)fprintf(_walk->report,
                      "%s: cannot write\n",
                      _path);
        _walk->ok = false;
    }

    _walk->with   += (findings.count > 0u) ? 1u : 0u;
    _walk->mended += (mended) ? 1u : 0u;
    d_internal_toc_say(_walk,
                       _path,
                       &findings);
    d_toc_findings_free(&findings);
    free(mended);
    free(text);

    return;
}

/**
 * @brief qsort's order for names: as strcmp has them.
 *
 * @param[in] _a  the one name.
 * @param[in] _b  the other.
 * @return less than, equal to or greater than 0, as strcmp has them.
 */
static
int
d_internal_toc_by_name(
    const void* _a,
    const void* _b
)
{
    return strcmp(*(const char* const*)_a,
                  *(const char* const*)_b);
}

/**
 * @brief Every header under a directory, its names in order; a directory
 *        whose name opens with `.` is passed over.
 *
 * @param[in,out] _walk       the walk.
 * @param[in]     _directory  the directory's path.
 */
static
void
d_internal_toc_directory(
    struct dj_internal_toc_walk* _walk,
    const char*                  _directory
)
{
    char** names = NULL;
    size_t count = 0u;

    // a directory that cannot be listed
    if (!d_fs_names(_directory,
                    &names,
                    &count))
    {
        (void)fprintf(_walk->report,
                      "%s: cannot list\n",
                      _directory);
        _walk->ok = false;

        return;
    }

    // names in order, so the report reads the same each run
    if (count > 1u)
    {
        qsort(names,
              count,
              sizeof(char*),
              d_internal_toc_by_name);
    }

    for (size_t at = 0u;
         ( (_walk->ok) &&
           (at < count) );
         ++at)
    {
        const size_t length = strlen(_directory) + strlen(names[at]) + 2u;
        char* const  path   = malloc(length);

        // no room for the path
        if (!path)
        {
            _walk->ok = false;

            break;
        }

        (void)snprintf(path,
                       length,
                       "%s/%s",
                       _directory,
                       names[at]);

        // a directory is walked in turn; a header is read
        if (d_fs_kind_of(path) == D_FS_KIND_DIRECTORY)
        {
            if (names[at][0] != '.')
            {
                d_internal_toc_directory(_walk,
                                         path);
            }
        }
        else if (d_internal_toc_header(path))
        {
            d_internal_toc_file(_walk,
                                path);
        }

        free(path);
    }

    d_fs_names_free(names,
                    count);

    return;
}

/*
d_toc_paths
  Each path in turn, a directory walked and a file read whatever its name;
then the summary: how many headers, how many with findings, and each kind's
count left and mended.
*/
int
d_toc_paths(
    char* const* _paths,
    size_t       _count,
    bool         _fix,
    FILE*        _out,
    FILE*        _report
)
{
    // the arguments
    if ( (!_paths)  ||
         (!_out)    ||
         (!_report) )
    {
        return 2;
    }

    struct dj_internal_toc_walk walk = {0};
    size_t                      left = 0u;

    walk.fix    = _fix;
    walk.out    = _out;
    walk.report = _report;
    walk.ok     = true;

    // each path, a directory walked and a file read
    for (size_t at = 0u;
         ( (walk.ok) &&
           (at < _count) );
         ++at)
    {
        if (d_fs_kind_of(_paths[at]) == D_FS_KIND_DIRECTORY)
        {
            d_internal_toc_directory(&walk,
                                     _paths[at]);
        }
        else
        {
            d_internal_toc_file(&walk,
                                _paths[at]);
        }
    }

    (void)fprintf(_out,
                  "toc: %zu header%s read, %zu with findings, %zu mended\n",
                  walk.headers,
                  (walk.headers == 1u) ? "" : "s",
                  walk.with,
                  walk.mended);

    // each kind's count, where it has one
    for (int kind = 0; kind < (int)D_TOC_KIND_COUNT; ++kind)
    {
        if ( (walk.left[kind] == 0u) &&
             (walk.fixed[kind] == 0u) )
        {
            continue;
        }

        (void)fprintf(_out,
                      "    %-10s %6zu left %6zu mended\n",
                      d_toc_kind_name((enum dj_toc_kind)kind),
                      walk.left[kind],
                      walk.fixed[kind]);
        left += walk.left[kind];
    }

    if (!walk.ok)
    {
        return 2;
    }

    return (left) ? 1 : 0;
}


//==============================================================================
// 11. FINDINGS' NAMES
//==============================================================================

/*
d_toc_kind_name
  One table, in the enumeration's order, so a kind added there without a
word here reads `?` rather than another kind's word.
*/
const char*
d_toc_kind_name(
    enum dj_toc_kind _kind
)
{
    static const char* const names[D_TOC_KIND_COUNT] =
    {
        "no-table",
        "missing",
        "layout",
        "orphan",
        "name",
        "unnamed",
        "unread",
        "numbering"
    };

    // a value out of range
    if ( ((int)_kind < 0) ||
         (_kind >= D_TOC_KIND_COUNT) )
    {
        return "?";
    }

    return names[_kind];
}

/*
d_toc_findings_free
  Zeroes the list after freeing it, so it can be filled again.
*/
void
d_toc_findings_free(
    struct dj_toc_findings* _findings
)
{
    // a list that is not there
    if (!_findings)
    {
        return;
    }

    free(_findings->items);
    memset(_findings,
           0,
           sizeof(*_findings));

    return;
}
