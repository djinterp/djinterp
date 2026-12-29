/*******************************************************************************
* djinterp [utility]                                markdown_document_renderer.c
*
* The Markdown renderer, which follows DMarkdownDocumentRenderer step for
* step: the same separators, escapes and emphasis runs, in the same order.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/markdown_document_renderer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/markdown_document_renderer.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // d_doc_attributes_flag
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: STORAGE AND TEXT
//==============================================================================

// D_INTERNAL_DOC_MD_ORDINAL_DIGITS
//   constant: the most digits an ordered item's number may have, to
// CommonMark.
#define D_INTERNAL_DOC_MD_ORDINAL_DIGITS  9u

// dj_internal_doc_md_place
//   enum: where a text is written, which settles what its characters would
// mean there.
enum dj_internal_doc_md_place
{
    // after something on its line: a label, a value, a text in emphasis
    D_INTERNAL_DOC_MD_INLINE  = 0,
    // at a block's start: a paragraph, or an item after its marker
    D_INTERNAL_DOC_MD_BLOCK   = 1,
    // a heading: one line, whose closing '#'s would be no text
    D_INTERNAL_DOC_MD_HEADING = 2,
    // a pipe table's cell: one line
    D_INTERNAL_DOC_MD_CELL    = 3
};

/**
 * @brief Records a failure, and fails; it cannot fail.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 0.
 */
static int32_t
d_internal_doc_md_fail(
    struct dj_doc_markdown_renderer* _md
)
{
    _md->failed = 1;

    return 0;
}

/**
 * @brief Makes room in an array for one more element, doubling it.
 *
 * @param[in,out] _array     the address of the array's pointer,
 *                           of any type.
 * @param[in,out] _capacity  how many elements it has room for.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      an element's size.
 *
 * @return 1, or 0 when memory could not be had, and the array is unchanged.
 */
static int32_t
d_internal_doc_md_room(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    size_t capacity = 0u;
    void*  array    = NULL;
    void*  grown    = NULL;

    if (_count < *_capacity)
    {
        return 1;
    }

    capacity = (*_capacity == 0u) ? 8u : (*_capacity * 2u);
    memcpy(&array,
           _array,
           sizeof(array));
    grown = realloc(array,
                    capacity * _size);

    if (grown == NULL)
    {
        return 0;
    }

    memcpy(_array,
           &grown,
           sizeof(grown));
    *_capacity = capacity;

    return 1;
}

/**
 * @brief Appends bytes to a string; nothing for none.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_put(
    struct dj_string* _out,
    const char*       _text,
    size_t            _length
)
{
    if (_length == 0u)
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  _text,
                                  _length) ? 1 : 0;
}

/**
 * @brief Appends a byte so many times.
 *
 * @param[in,out] _out    the string.
 * @param[in]     _byte   the byte.
 * @param[in]     _count  how many times.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_fill(
    struct dj_string* _out,
    char              _byte,
    size_t            _count
)
{
    size_t i = 0u;

    for (i = 0u; i < _count; ++i)
    {
        if (!d_internal_doc_md_put(_out,
                                   &_byte,
                                   1u))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether a byte is a blank within a line; a carriage return counts,
 *        as one before a line feed ends no line of its own.
 *
 * @param[in] _c  the byte.
 *
 * @return non-zero for a blank.
 */
static int32_t
d_internal_doc_md_blank(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\r') ) ? 1 : 0;
}

/**
 * @brief Whether a byte is an ASCII letter or digit.
 *
 * @param[in] _c  the byte.
 *
 * @return non-zero for one.
 */
static int32_t
d_internal_doc_md_alnum(
    char _c
)
{
    return ( ( (_c >= '0') &&
               (_c <= '9') )  ||
             ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= 'a') &&
               (_c <= 'z') ) ) ? 1 : 0;
}

/**
 * @brief Whether an ampersand begins a character reference, "&amp;" or
 *        "&#65;", which would be written as the character it names.
 *
 * @param[in] _text    the text, from the ampersand on.
 * @param[in] _length  its length.
 *
 * @return non-zero if it does.
 */
static int32_t
d_internal_doc_md_reference(
    const char* _text,
    size_t      _length
)
{
    const size_t first = ( (_length > 1u) &&
                           (_text[1] == '#') ) ? 2u : 1u;
    size_t       i     = first;

    while ( (i < _length) &&
            (d_internal_doc_md_alnum(_text[i])) )
    {
        ++i;
    }

    return ( (i > first)    &&
             (i < _length)  &&
             (_text[i] == ';') ) ? 1 : 0;
}

/**
 * @brief Whether a line is a rule, or would make the line above it a heading
 *        or a table's header.
 *
 * @param[in] _line    the line, from its first byte that is no blank.
 * @param[in] _length  its length.
 * @param[in] _first   non-zero for a block's first line, which has none above
 *                     it.
 *
 * @return non-zero if it is, or would.
 */
static int32_t
d_internal_doc_md_ruled(
    const char* _line,
    size_t      _length,
    int32_t     _first
)
{
    size_t dashes = 0u;
    size_t equals = 0u;
    size_t others = 0u;
    size_t i      = 0u;

    for (i = 0u; i < _length; ++i)
    {
        if (_line[i] == '-')
        {
            ++dashes;
        }
        else if (_line[i] == '=')
        {
            ++equals;
        }
        else if ( (_line[i] == ':') ||
                  (_line[i] == '|') )
        {
            ++others;
        }
        else if (!d_internal_doc_md_blank(_line[i]))
        {
            return 0;
        }
    }

    // three dashes are a rule anywhere; under a line, dashes with or without
    // a table's colons and bars, and equals signs alone, are what it is
    return (_first) ? ( ( (dashes >= 3u)  &&
                          (equals == 0u)  &&
                          (others == 0u) ) ? 1 : 0 )
                    : ( ( ( (dashes > 0u) &&
                            (equals == 0u) )  ||
                          ( (equals > 0u)   &&
                            (dashes == 0u)  &&
                            (others == 0u) ) ) ? 1 : 0 );
}

/**
 * @brief Finds where a line needs a backslash for it to open no block: a
 *        heading, an item, a quote, a rule, an underline that makes the line
 *        above a heading, or the row that makes it a table's header.
 *
 * @note What `*`, `_`, a backtick, `~`, `<` and `[` would open is not looked
 *       for, as each is escaped wherever it stands.
 *
 * @param[in] _line    the text from the line's first byte that is no blank.
 * @param[in] _length  the text's length, the lines after this one included.
 * @param[in] _first   non-zero for a block's first line.
 *
 * @return the offset of the byte to escape; `_length` where there is none.
 */
static size_t
d_internal_doc_md_opener(
    const char* _line,
    size_t      _length,
    int32_t     _first
)
{
    size_t end    = 0u;
    size_t hashes = 0u;
    size_t digits = 0u;

    while ( (end < _length) &&
            (_line[end] != '\n') )
    {
        ++end;
    }

    while ( (hashes < end) &&
            (_line[hashes] == '#') )
    {
        ++hashes;
    }

    while ( (digits < end)          &&
            (_line[digits] >= '0')  &&
            (_line[digits] <= '9') )
    {
        ++digits;
    }

    // a quote, a heading, a bullet, a rule or an underline: its first byte
    if ( (end > 0u) &&
         ( (_line[0] == '>')                                 ||
           ( (hashes > 0u)   &&
             (hashes <= 6u)  &&
             ( (hashes == end) ||
               (d_internal_doc_md_blank(_line[hashes])) ) )  ||
           ( ( (_line[0] == '-') ||
               (_line[0] == '+') ) &&
             ( (end == 1u) ||
               (d_internal_doc_md_blank(_line[1])) ) )       ||
           (d_internal_doc_md_ruled(_line,
                                    end,
                                    _first)) ) )
    {
        return 0u;
    }

    // a number: the period or the parenthesis after it
    if ( (digits > 0u)                                 &&
         (digits <= D_INTERNAL_DOC_MD_ORDINAL_DIGITS)  &&
         (digits < end)                                &&
         ( (_line[digits] == '.') ||
           (_line[digits] == ')') )                    &&
         ( ((digits + 1u) == end) ||
           (d_internal_doc_md_blank(_line[digits + 1u])) ) )
    {
        return digits;
    }

    return _length;
}

/**
 * @brief Finds the run of '#' that would close a heading and be dropped from
 *        it: the last of the text, after a blank or alone.
 *
 * @param[in] _text    the heading's text.
 * @param[in] _length  its length.
 *
 * @return the run's offset; `_length` where there is none.
 */
static size_t
d_internal_doc_md_closing(
    const char* _text,
    size_t      _length
)
{
    size_t last  = _length;
    size_t first = 0u;

    while ( (last > 0u) &&
            (d_internal_doc_md_blank(_text[last - 1u])) )
    {
        --last;
    }

    first = last;

    while ( (first > 0u) &&
            (_text[first - 1u] == '#') )
    {
        --first;
    }

    return ( (first < last) &&
             ( (first == 0u) ||
               (d_internal_doc_md_blank(_text[first - 1u])) ) ) ? first
                                                                : _length;
}

/**
 * @brief Whether a byte changes meaning wherever it stands in a text.
 *
 * @param[in] _c      the byte.
 * @param[in] _place  where the text is written.
 *
 * @return non-zero for a backslash, a backtick, an asterisk, an underscore,
 *         either bracket, '<' and '~', and in a cell for a pipe.
 */
static int32_t
d_internal_doc_md_marks(
    char                          _c,
    enum dj_internal_doc_md_place _place
)
{
    return ( ( (_c == '|') &&
               (_place == D_INTERNAL_DOC_MD_CELL) )  ||
             (_c == '\\')                            ||
             (_c == '`')                             ||
             (_c == '*')                             ||
             (_c == '_')                             ||
             (_c == '[')                             ||
             (_c == ']')                             ||
             (_c == '<')                             ||
             (_c == '~') ) ? 1 : 0;
}

/**
 * @brief Whether a text's first byte is escaped wherever it stands: a mark, or
 *        an ampersand that begins a character reference.
 *
 * @param[in] _text    the text, not empty.
 * @param[in] _length  its length.
 * @param[in] _place   where it is written.
 *
 * @return non-zero if it is.
 */
static int32_t
d_internal_doc_md_escaped(
    const char*                   _text,
    size_t                        _length,
    enum dj_internal_doc_md_place _place
)
{
    return ( (d_internal_doc_md_marks(_text[0],
                                      _place)) ||
             ( (_text[0] == '&') &&
               (d_internal_doc_md_reference(_text,
                                            _length)) ) ) ? 1 : 0;
}

/**
 * @brief Whether a text begins with a word, ASCII letters of either case
 *        alike.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length.
 * @param[in] _word    the word, in lower case.
 *
 * @return the word's length, or 0 when it does not.
 */
static size_t
d_internal_doc_md_begins(
    const char* _text,
    size_t      _length,
    const char* _word
)
{
    const size_t word = strlen(_word);
    size_t       i    = 0u;

    if (_length < word)
    {
        return 0u;
    }

    for (i = 0u; i < word; ++i)
    {
        const char c = ( (_text[i] >= 'A') &&
                         (_text[i] <= 'Z') )
                           ? (char)(_text[i] - 'A' + 'a')
                           : _text[i];

        if (c != _word[i])
        {
            return 0u;
        }
    }

    return word;
}

/**
 * @brief Measures the web address a text begins with, where a byte of it, or
 *        one hard after it, would be escaped.
 *
 * @note GitHub's parser makes a link of a bare address, and takes every byte
 *       up to a blank for it, backslashes too: one with an underscore, escaped,
 *       would read and lead elsewhere. The caller writes it in angle brackets,
 *       within which nothing is escaped. The punctuation that ends a sentence
 *       is no part of it.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[in]  _place   where it is written.
 * @param[out] _scheme  receives the length of what the address begins with,
 *                      its scheme or "www.", or 0 for no address.
 *
 * @return its length; 0 for no address, and for one that needs no brackets.
 */
static size_t
d_internal_doc_md_address(
    const char*                   _text,
    size_t                        _length,
    enum dj_internal_doc_md_place _place,
    size_t*                       _scheme
)
{
    static const char* const schemes[4] =
    {
        "https://", "http://", "ftp://", "www."
    };

    size_t  i     = 0u;
    size_t  end   = 0u;
    int32_t marks = 0;
    int32_t open  = 0;

    *_scheme = 0u;

    for (i = 0u; (i < 4u) && (*_scheme == 0u); ++i)
    {
        *_scheme = d_internal_doc_md_begins(_text,
                                            _length,
                                            schemes[i]);
    }

    if (*_scheme == 0u)
    {
        return 0u;
    }

    // all that GitHub's parser would take, up to a blank; the '<' it stops at
    // is escaped, and its backslash would go with the rest
    for (i = *_scheme;
         (i < _length)                      &&
         ((unsigned char)_text[i] > 0x20u)  &&
         (!marks);
         ++i)
    {
        marks = d_internal_doc_md_escaped(_text + i,
                                          _length - i,
                                          _place);
    }

    if (!marks)
    {
        return 0u;
    }

    // what may stand in angle brackets
    for (end = *_scheme;
         (end < _length)                      &&
         ((unsigned char)_text[end] > 0x20u)  &&
         (_text[end] != '<')                  &&
         (_text[end] != '>');
         ++end)
    {
        open += (_text[end] == '(') ? 1 : ( (_text[end] == ')') ? -1 : 0 );
    }

    while ( (end > *_scheme) &&
            ( (memchr("?!.,:;*_~'\"`]",
                      _text[end - 1u],
                      13u) != NULL)      ||
              ( (_text[end - 1u] == ')') &&
                (open < 0) ) ) )
    {
        open += (_text[end - 1u] == ')') ? 1 : 0;
        --end;
    }

    return (end > *_scheme) ? end : 0u;
}

/**
 * @brief Appends a web address in angle brackets, byte for byte but for a
 *        cell's pipe, which is escaped there as anywhere.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the address.
 * @param[in]     _length  its length.
 * @param[in]     _place   where it is written.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_put_address(
    struct dj_string*             _out,
    const char*                   _text,
    size_t                        _length,
    enum dj_internal_doc_md_place _place
)
{
    size_t i = 0u;

    if (!d_internal_doc_md_put(_out,
                               "<",
                               1u))
    {
        return 0;
    }

    for (i = 0u; i < _length; ++i)
    {
        if ( ( (_text[i] == '|')                   &&
               (_place == D_INTERNAL_DOC_MD_CELL)  &&
               (!d_internal_doc_md_put(_out,
                                       "\\",
                                       1u)) ) ||
             (!d_internal_doc_md_put(_out,
                                     _text + i,
                                     1u)) )
        {
            return 0;
        }
    }

    return d_internal_doc_md_put(_out,
                                 ">",
                                 1u);
}

// dj_internal_doc_md_walk
//   struct: a text on its way to being escaped: where it goes, and how, and
// how far it has come.
struct dj_internal_doc_md_walk
{
    struct dj_string*             out;
    const char*                   text;
    size_t                        length;
    enum dj_internal_doc_md_place place;
    size_t                        indent;    // blanks before its later lines
    size_t                        at;        // the byte under way
    size_t                        mark;      // escaped for what its line would
                                             // open, or close
    size_t                        dot;       // escaped so as to make no link
    int32_t                       one_line;  // whether a break is "<br>"
    int32_t                       opening;   // whether at a line's start
    int32_t                       first;     // whether on the first line
};

/**
 * @brief At a line's start, passes over its blanks, which are left out, and
 *        finds what the line would open; a line with nothing on it is left to
 *        its break.
 *
 * @param[in,out] _walk  the text.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_open_line(
    struct dj_internal_doc_md_walk* _walk
)
{
    while ( (_walk->at < _walk->length) &&
            (d_internal_doc_md_blank(_walk->text[_walk->at])) )
    {
        ++_walk->at;
    }

    if ( (_walk->at == _walk->length) ||
         (_walk->text[_walk->at] == '\n') )
    {
        return 1;
    }

    _walk->mark    = _walk->at +
                     d_internal_doc_md_opener(_walk->text + _walk->at,
                                              _walk->length - _walk->at,
                                              _walk->first);
    _walk->opening = 0;

    return d_internal_doc_md_fill(_walk->out,
                                  ' ',
                                  (_walk->first) ? 0u : _walk->indent);
}

/**
 * @brief Writes a line break: "<br>" where the text has one line, and
 *        otherwise itself.
 *
 * @param[in,out] _walk  the text, at the break.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_break_line(
    struct dj_internal_doc_md_walk* _walk
)
{
    _walk->opening = !_walk->one_line;
    _walk->first   = 0;
    ++_walk->at;

    return d_internal_doc_md_put(_walk->out,
                                 (_walk->one_line) ? "<br>" : "\n",
                                 (_walk->one_line) ? 4u : 1u);
}

/**
 * @brief Writes the web address that begins here, if one does whose bytes
 *        would be escaped; one without a scheme is kept from being a link
 *        instead, by its first period: "www\.".
 *
 * @param[in,out] _walk  the text; past the address when it is written.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_link(
    struct dj_internal_doc_md_walk* _walk
)
{
    const char* const text   = _walk->text + _walk->at;
    size_t            scheme = 0u;
    size_t            length = 0u;

    // an address begins a word
    if ( (_walk->at > 0u) &&
         (d_internal_doc_md_alnum(text[-1])) )
    {
        return 1;
    }

    length = d_internal_doc_md_address(text,
                                       _walk->length - _walk->at,
                                       _walk->place,
                                       &scheme);

    if (length == 0u)
    {
        return 1;
    }

    // "www." has no scheme
    if (scheme == 4u)
    {
        _walk->dot = _walk->at + 3u;

        return 1;
    }

    _walk->at += length;

    return d_internal_doc_md_put_address(_walk->out,
                                         text,
                                         length,
                                         _walk->place);
}

/**
 * @brief Appends text escaped, so that it reads as itself where it is
 *        written.
 *
 * @note A backslash goes before what changes meaning anywhere, before an
 *       ampersand that begins a character reference, and before what would
 *       open a block at a line's start or close a heading at its end. A web
 *       address with something to escape goes in angle brackets instead. The
 *       blanks a line starts with, which Markdown gives no meaning but a code
 *       block's, are left out. A line break is "<br>" where the text has one
 *       line, and otherwise itself, the line after it indented.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _place   where it is written.
 * @param[in]     _indent  the blanks its lines after the first start with.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_escape(
    struct dj_string*             _out,
    const char*                   _text,
    size_t                        _length,
    enum dj_internal_doc_md_place _place,
    size_t                        _indent
)
{
    struct dj_internal_doc_md_walk walk;  // filled before it is read
    size_t                         at = 0u;

    memset(&walk,
           0,
           sizeof(walk));
    walk.out      = _out;
    walk.text     = _text;
    walk.length   = _length;
    walk.place    = _place;
    walk.indent   = _indent;
    walk.mark     = (_place == D_INTERNAL_DOC_MD_HEADING)
                        ? d_internal_doc_md_closing(_text,
                                                    _length)
                        : _length;
    walk.dot      = _length;
    walk.one_line = ( (_place == D_INTERNAL_DOC_MD_HEADING) ||
                      (_place == D_INTERNAL_DOC_MD_CELL) ) ? 1 : 0;
    walk.opening  = (_place == D_INTERNAL_DOC_MD_BLOCK) ? 1 : 0;
    walk.first    = 1;

    while (walk.at < _length)
    {
        if ( (walk.opening) &&
             (!d_internal_doc_md_open_line(&walk)) )
        {
            return 0;
        }

        // nothing was left of the line, or the text, but blanks
        if (walk.at == _length)
        {
            break;
        }

        at = walk.at;

        // the carriage return of a line break is no byte of its own
        if ( (_text[at] == '\r')    &&
             ((at + 1u) < _length)  &&
             (_text[at + 1u] == '\n') )
        {
            ++walk.at;

            continue;
        }

        if ( (_text[at] == '\n') ||
             (_text[at] == '\r') )
        {
            if (!d_internal_doc_md_break_line(&walk))
            {
                return 0;
            }

            continue;
        }

        if (!d_internal_doc_md_link(&walk))
        {
            return 0;
        }

        // an address was written
        if (walk.at != at)
        {
            continue;
        }

        if ( ( ( (at == walk.mark)  ||
                 (at == walk.dot)   ||
                 (d_internal_doc_md_escaped(_text + at,
                                            _length - at,
                                            _place)) ) &&
               (!d_internal_doc_md_put(_out,
                                       "\\",
                                       1u)) ) ||
             (!d_internal_doc_md_put(_out,
                                     _text + at,
                                     1u)) )
        {
            return 0;
        }

        ++walk.at;
    }

    return 1;
}

/**
 * @brief Finds the line break that ends a text's paragraph, the one before a
 *        line with nothing on it.
 *
 * @param[in] _text    the text.
 * @param[in] _from    where the paragraph begins.
 * @param[in] _length  the text's length.
 *
 * @return the break's offset, or `_length` where the paragraph is the last.
 */
static size_t
d_internal_doc_md_paragraph_end(
    const char* _text,
    size_t      _from,
    size_t      _length
)
{
    size_t i    = _from;
    size_t next = 0u;

    for (i = _from; i < _length; ++i)
    {
        if (_text[i] != '\n')
        {
            continue;
        }

        next = i + 1u;

        while ( (next < _length) &&
                (d_internal_doc_md_blank(_text[next])) )
        {
            ++next;
        }

        if ( (next < _length) &&
             (_text[next] == '\n') )
        {
            return i;
        }
    }

    return _length;
}

/**
 * @brief Appends text escaped and wrapped in the emphasis its hints ask for,
 *        bold outside italic, a paragraph of it at a time, as emphasis does
 *        not cross a blank line; the blanks at their ends, beside which an
 *        asterisk is itself, are left out, and nothing is wrapped around
 *        nothing.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints.
 * @param[in]     _place   where it is written.
 * @param[in]     _indent  the blanks its lines after the first start with.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_emphasised(
    struct dj_string*               _out,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs,
    enum dj_internal_doc_md_place   _place,
    size_t                          _indent
)
{
    const int32_t bold     = d_doc_attributes_flag(_attrs,
                                                   D_DOC_ATTR_BOLD,
                                                   0);
    const int32_t italic   = d_doc_attributes_flag(_attrs,
                                                   D_DOC_ATTR_ITALIC,
                                                   0);
    const int32_t one_line = ( (_place == D_INTERNAL_DOC_MD_HEADING) ||
                               (_place == D_INTERNAL_DOC_MD_CELL) ) ? 1 : 0;
    int32_t       written  = 0;
    size_t        at       = 0u;
    size_t        first    = 0u;
    size_t        last     = 0u;

    if ( (!bold) &&
         (!italic) )
    {
        return d_internal_doc_md_escape(_out,
                                        _text,
                                        _length,
                                        _place,
                                        _indent);
    }

    while (at < _length)
    {
        first = at;
        last  = (one_line) ? _length
                           : d_internal_doc_md_paragraph_end(_text,
                                                             at,
                                                             _length);
        at    = last + 1u;

        while ( (first < last) &&
                ( (_text[first] == '\n') ||
                  (d_internal_doc_md_blank(_text[first])) ) )
        {
            ++first;
        }

        while ( (last > first) &&
                ( (_text[last - 1u] == '\n') ||
                  (d_internal_doc_md_blank(_text[last - 1u])) ) )
        {
            --last;
        }

        // emphasising nothing would leave stray delimiters
        if (first == last)
        {
            continue;
        }

        if ( ( (written) &&
               ( (!d_internal_doc_md_put(_out,
                                         "\n\n",
                                         2u)) ||
                 (!d_internal_doc_md_fill(_out,
                                          ' ',
                                          _indent)) ) )  ||
             (!d_internal_doc_md_put(_out,
                                     "**",
                                     bold ? 2u : 0u))    ||
             (!d_internal_doc_md_put(_out,
                                     "*",
                                     italic ? 1u : 0u))  ||
             (!d_internal_doc_md_escape(_out,
                                        _text + first,
                                        last - first,
                                        (one_line)
                                            ? _place
                                            : D_INTERNAL_DOC_MD_INLINE,
                                        _indent))        ||
             (!d_internal_doc_md_put(_out,
                                     "*",
                                     italic ? 1u : 0u))  ||
             (!d_internal_doc_md_put(_out,
                                     "**",
                                     bold ? 2u : 0u)) )
        {
            return 0;
        }

        written = 1;
    }

    return 1;
}

/**
 * @brief Appends bytes to the document, recording a failure.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_out(
    struct dj_doc_markdown_renderer* _md,
    const char*                      _text,
    size_t                           _length
)
{
    return d_internal_doc_md_put(&_md->out,
                                 _text,
                                 _length) ? 1 : d_internal_doc_md_fail(_md);
}

/**
 * @brief Ends the document so far in a blank line, so the next block starts
 *        clear of the last; an empty document is left as it is.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_separate(
    struct dj_doc_markdown_renderer* _md
)
{
    const size_t size = _md->out.size;

    if (size == 0u)
    {
        return 1;
    }

    if ( (_md->out.text[size - 1u] != '\n') &&
         (!d_internal_doc_md_out(_md,
                                 "\n",
                                 1u)) )
    {
        return 0;
    }

    if ( (_md->out.size < 2u) ||
         (_md->out.text[_md->out.size - 2u] != '\n') )
    {
        return d_internal_doc_md_out(_md,
                                     "\n",
                                     1u);
    }

    return 1;
}

/**
 * @brief Appends emphasised text to the document, recording a failure.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints.
 * @param[in]     _place   where it is written.
 * @param[in]     _indent  the blanks its lines after the first start with.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_text(
    struct dj_doc_markdown_renderer* _md,
    const char*                      _text,
    size_t                           _length,
    const struct dj_doc_attributes*  _attrs,
    enum dj_internal_doc_md_place    _place,
    size_t                           _indent
)
{
    return d_internal_doc_md_emphasised(&_md->out,
                                        _text,
                                        _length,
                                        _attrs,
                                        _place,
                                        _indent) ? 1
                                                 : d_internal_doc_md_fail(_md);
}

/**
 * @brief The blanks that put a line inside the current items of the first
 *        lists open: as many as their markers are wide, two for a bullet and
 *        two more than its digits for a number.
 *
 * @param[in] _md     the Markdown renderer.
 * @param[in] _lists  how many of the open lists, the outermost first.
 *
 * @return how many.
 */
static size_t
d_internal_doc_md_margin(
    const struct dj_doc_markdown_renderer* _md,
    size_t                                 _lists
)
{
    size_t margin = 0u;
    size_t i      = 0u;
    size_t number = 0u;

    for (i = 0u; i < _lists; ++i)
    {
        margin += 2u;

        if (!_md->ordered[i])
        {
            continue;
        }

        number = _md->counters[i];

        do
        {
            ++margin;
            number /= 10u;
        }
        while (number != 0u);
    }

    return margin;
}

/**
 * @brief Holds text built into a temporary string, as a held string.
 *
 * @param[out]    _held  the held string.
 * @param[in,out] _tmp   the built text, whose bytes the held string takes.
 */
static void
d_internal_doc_md_take(
    struct dj_doc_text* _held,
    struct dj_string*   _tmp
)
{
    _held->text   = _tmp->text;
    _held->length = _tmp->size;
    memset(_tmp,
           0,
           sizeof(*_tmp));

    // nothing was built: hold the empty string
    if (_held->text == NULL)
    {
        _held->text = (char*)calloc(1u,
                                    1u);
    }

    return;
}

/**
 * @brief Releases held strings and empties the count; it cannot fail.
 *
 * @param[in,out] _texts  the held strings.
 * @param[in,out] _count  how many.
 */
static void
d_internal_doc_md_release(
    struct dj_doc_text* _texts,
    size_t*             _count
)
{
    size_t i = 0u;

    for (i = 0u; i < *_count; ++i)
    {
        free(_texts[i].text);
    }

    *_count = 0u;

    return;
}

/**
 * @brief Drops the table in flight; it cannot fail.
 *
 * @param[in,out] _md  the Markdown renderer.
 */
static void
d_internal_doc_md_clear_table(
    struct dj_doc_markdown_renderer* _md
)
{
    d_internal_doc_md_release(_md->headers,
                              &_md->columns);
    d_internal_doc_md_release(_md->row,
                              &_md->row_count);
    _md->head_open = 0;

    return;
}

/**
 * @brief Appends one pipe row, its bars at both ends, padded with empty
 *        cells to a count.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _cells   the cells.
 * @param[in]     _count   how many.
 * @param[in]     _pad_to  the fewest cells the row is written with.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_emit_row(
    struct dj_doc_markdown_renderer* _md,
    const struct dj_doc_text*        _cells,
    size_t                           _count,
    size_t                           _pad_to
)
{
    const size_t cells = (_count > _pad_to) ? _count : _pad_to;
    size_t       i     = 0u;

    if (!d_internal_doc_md_out(_md,
                               "|",
                               1u))
    {
        return 0;
    }

    for (i = 0u; i < cells; ++i)
    {
        if ( (!d_internal_doc_md_out(_md,
                                     " ",
                                     1u))                    ||
             ( (i < _count) &&
               (!d_internal_doc_md_out(_md,
                                       _cells[i].text,
                                       _cells[i].length)) )  ||
             (!d_internal_doc_md_out(_md,
                                     " |",
                                     2u)) )
        {
            return 0;
        }
    }

    return d_internal_doc_md_out(_md,
                                 "\n",
                                 1u);
}

/**
 * @brief Writes the header row and its delimiter row, once, and only for a
 *        table with columns.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_flush_head(
    struct dj_doc_markdown_renderer* _md
)
{
    const char* delimiter = NULL;
    size_t      i         = 0u;

    if ( (_md->head_open) ||
         (_md->columns == 0u) )
    {
        return 1;
    }

    if ( (!d_internal_doc_md_emit_row(_md,
                                      _md->headers,
                                      _md->columns,
                                      0u)) ||
         (!d_internal_doc_md_out(_md,
                                 "|",
                                 1u)) )
    {
        return 0;
    }

    for (i = 0u; i < _md->columns; ++i)
    {
        delimiter = (_md->aligns[i] == (int32_t)D_TEXT_ALIGN_CENTER)
                        ? " :---: |"
                        : ( (_md->aligns[i] == (int32_t)D_TEXT_ALIGN_RIGHT)
                                ? " ---: |"
                                : " :--- |" );

        if (!d_internal_doc_md_out(_md,
                                   delimiter,
                                   strlen(delimiter)))
        {
            return 0;
        }
    }

    _md->head_open = 1;

    return d_internal_doc_md_out(_md,
                                 "\n",
                                 1u);
}


//==============================================================================
// 2.  INTERNAL: SLOTS
//==============================================================================

/**
 * @brief The paragraph slot: the text, emphasised, and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_paragraph(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    return ( (d_internal_doc_md_text(md,
                                     _text,
                                     _length,
                                     _attrs,
                                     D_INTERNAL_DOC_MD_BLOCK,
                                     0u)) &&
             (d_internal_doc_md_out(md,
                                    "\n\n",
                                    2u)) ) ? 1 : 0;
}

/**
 * @brief The heading slot: clear of the last block, a run of '#' from one to
 *        six, a space, the text emphasised, and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _level    the depth.
 * @param[in]     _text     the title.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_heading(
    void*                           _context,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const size_t level = (_level < 1u) ? 1u : ( (_level > 6u) ? 6u : _level );

    return ( (d_internal_doc_md_separate(md))  &&
             (d_internal_doc_md_out(md,
                                    "###### ",
                                    level))    &&
             (d_internal_doc_md_out(md,
                                    " ",
                                    1u))       &&
             (d_internal_doc_md_text(md,
                                     _text,
                                     _length,
                                     _attrs,
                                     D_INTERNAL_DOC_MD_HEADING,
                                     0u))      &&
             (d_internal_doc_md_out(md,
                                    "\n\n",
                                    2u)) ) ? 1 : 0;
}

/**
 * @brief The key_value slot: the key bold with its colon, then the value
 *        emphasised, and a blank line.
 *
 * @param[in,out] _context       the Markdown renderer.
 * @param[in]     _key           the label.
 * @param[in]     _key_length    its length.
 * @param[in]     _value         the value.
 * @param[in]     _value_length  its length.
 * @param[in]     _attrs         the value's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_key_value(
    void*                           _context,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    size_t first = 0u;

    // a blank after the opening asterisks would leave them as they stand
    while ( (first < _key_length) &&
            (d_internal_doc_md_blank(_key[first])) )
    {
        ++first;
    }

    if ( (!d_internal_doc_md_out(md,
                                 "**",
                                 2u)) ||
         (!d_internal_doc_md_escape(&md->out,
                                    _key + first,
                                    _key_length - first,
                                    D_INTERNAL_DOC_MD_INLINE,
                                    0u)) )
    {
        return d_internal_doc_md_fail(md);
    }

    return ( (d_internal_doc_md_out(md,
                                    ":** ",
                                    4u))   &&
             (d_internal_doc_md_text(md,
                                     _value,
                                     _value_length,
                                     _attrs,
                                     D_INTERNAL_DOC_MD_INLINE,
                                     0u))  &&
             (d_internal_doc_md_out(md,
                                    "\n\n",
                                    2u)) ) ? 1 : 0;
}

/**
 * @brief The rule slot: clear of the last block, "---" and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_rule(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;

    return ( (d_internal_doc_md_separate(md)) &&
             (d_internal_doc_md_out(md,
                                    "---\n\n",
                                    5u)) ) ? 1 : 0;
}

/**
 * @brief The vertical_space slot: a blank line, whatever the amount.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _amount   ignored.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_space(
    void*                           _context,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_amount;
    (void)_attrs;

    return d_internal_doc_md_out((struct dj_doc_markdown_renderer*)_context,
                                 "\n",
                                 1u);
}

/**
 * @brief The page_break slot: clear of the last block, the inline HTML that
 *        breaks the page.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_page_break(
    void* _context
)
{
    static const char breaker[] =
        "<div style=\"page-break-after: always\"></div>\n\n";
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    return ( (d_internal_doc_md_separate(md)) &&
             (d_internal_doc_md_out(md,
                                    breaker,
                                    sizeof(breaker) - 1u)) ) ? 1 : 0;
}

/**
 * @brief Whether a document has nothing but line breaks from an offset on.
 *
 * @param[in] _out   the document.
 * @param[in] _from  the offset.
 *
 * @return non-zero if it has not.
 */
static int32_t
d_internal_doc_md_only_breaks(
    const struct dj_string* _out,
    size_t                  _from
)
{
    size_t i = 0u;

    for (i = _from; i < _out->size; ++i)
    {
        if (_out->text[i] != '\n')
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The begin_list slot: a level of nesting, numbered from none; and,
 *        between two lists of a kind with nothing between them, the empty
 *        comment that keeps Markdown from making them one.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _ordered  non-zero to number its items.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_list(
    void*                           _context,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    size_t capacity = md->depth_capacity;

    (void)_attrs;

    // a list of the same kind straight after one would go on with it
    if ( (md->depth == 0u)                                &&
         (md->list_end > 0u)                              &&
         (md->list_ordered == ((_ordered != 0) ? 1 : 0))  &&
         (d_internal_doc_md_only_breaks(&md->out,
                                        md->list_end))    &&
         (!d_internal_doc_md_out(md,
                                 "<!-- -->\n\n",
                                 10u)) )
    {
        return 0;
    }

    // the two stacks grow together, to one capacity
    if ( (!d_internal_doc_md_room(&md->ordered,
                                  &capacity,
                                  md->depth,
                                  sizeof(*md->ordered))) ||
         (!d_internal_doc_md_room(&md->counters,
                                  &md->depth_capacity,
                                  md->depth,
                                  sizeof(*md->counters))) )
    {
        return d_internal_doc_md_fail(md);
    }

    md->ordered[md->depth]  = (_ordered != 0) ? 1 : 0;
    md->counters[md->depth] = 0u;
    ++md->depth;

    return 1;
}

/**
 * @brief The list_item slot: indented to stand inside the items it is under,
 *        "N. " in an ordered list and "- " otherwise, the text emphasised,
 *        its lines after the first inside the item, and a newline.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the item.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_list_item(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const size_t depth = md->depth;
    char         number[32];  // filled before it is read: by snprintf
    int          written = 0;

    if ( (depth > 0u) &&
         (!d_internal_doc_md_fill(&md->out,
                                  ' ',
                                  d_internal_doc_md_margin(md,
                                                           depth - 1u))) )
    {
        return d_internal_doc_md_fail(md);
    }

    if ( (depth > 0u) &&
         (md->ordered[depth - 1u]) )
    {
        ++md->counters[depth - 1u];
        written = snprintf(number,
                           sizeof(number),
                           "%lu. ",
                           (unsigned long)md->counters[depth - 1u]);

        if (!d_internal_doc_md_out(md,
                                   number,
                                   (size_t)written))
        {
            return 0;
        }
    }
    else if (!d_internal_doc_md_out(md,
                                    "- ",
                                    2u))
    {
        return 0;
    }

    return ( (d_internal_doc_md_text(md,
                                     _text,
                                     _length,
                                     _attrs,
                                     D_INTERNAL_DOC_MD_BLOCK,
                                     (depth > 0u)
                                         ? d_internal_doc_md_margin(md,
                                                                    depth)
                                         : 2u)) &&
             (d_internal_doc_md_out(md,
                                    "\n",
                                    1u)) ) ? 1 : 0;
}

/**
 * @brief The end_list slot: closes the innermost list, if one is open, and
 *        after the outermost a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_list(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    if (md->depth > 0u)
    {
        --md->depth;
        md->list_ordered = md->ordered[md->depth];
        md->list_end     = md->out.size;
    }

    return (md->depth == 0u) ? d_internal_doc_md_out(md,
                                                     "\n",
                                                     1u)
                             : 1;
}

/**
 * @brief The begin_table slot: drops any table in flight, and starts clear
 *        of the last block.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_table(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;
    d_internal_doc_md_clear_table(md);

    return d_internal_doc_md_separate(md);
}

/**
 * @brief The table_column slot: the header, escaped for a cell, and the
 *        column's `align`.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _header   the header.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the column's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_table_column(
    void*                           _context,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    struct dj_string tmp      = { 0u, NULL, 0u };
    size_t           capacity = md->columns_capacity;

    // the two column arrays grow together, to one capacity
    if ( (!d_internal_doc_md_room(&md->headers,
                                  &capacity,
                                  md->columns,
                                  sizeof(*md->headers)))  ||
         (!d_internal_doc_md_room(&md->aligns,
                                  &md->columns_capacity,
                                  md->columns,
                                  sizeof(*md->aligns)))   ||
         (!d_internal_doc_md_escape(&tmp,
                                    _header,
                                    _length,
                                    D_INTERNAL_DOC_MD_CELL,
                                    0u)) )
    {
        d_string_free_contents(&tmp);

        return d_internal_doc_md_fail(md);
    }

    d_internal_doc_md_take(&md->headers[md->columns],
                           &tmp);

    if (md->headers[md->columns].text == NULL)
    {
        return d_internal_doc_md_fail(md);
    }

    md->aligns[md->columns] =
        d_doc_attributes_align(_attrs,
                               (int32_t)D_TEXT_ALIGN_LEFT);
    ++md->columns;

    return 1;
}

/**
 * @brief The begin_row slot: the header, once, then an empty row.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_row(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;
    d_internal_doc_md_release(md->row,
                              &md->row_count);

    return d_internal_doc_md_flush_head(md);
}

/**
 * @brief The cell slot: the text, escaped for a cell and emphasised, held
 *        on the row.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_cell(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    struct dj_string tmp = { 0u, NULL, 0u };

    if ( (!d_internal_doc_md_room(&md->row,
                                  &md->row_capacity,
                                  md->row_count,
                                  sizeof(*md->row))) ||
         (!d_internal_doc_md_emphasised(&tmp,
                                        _text,
                                        _length,
                                        _attrs,
                                        D_INTERNAL_DOC_MD_CELL,
                                        0u)) )
    {
        d_string_free_contents(&tmp);

        return d_internal_doc_md_fail(md);
    }

    d_internal_doc_md_take(&md->row[md->row_count],
                           &tmp);

    if (md->row[md->row_count].text == NULL)
    {
        return d_internal_doc_md_fail(md);
    }

    ++md->row_count;

    return 1;
}

/**
 * @brief The end_row slot: the row, padded to the columns, and a new one.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_row(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const int32_t ok = d_internal_doc_md_emit_row(md,
                                                  md->row,
                                                  md->row_count,
                                                  md->columns);

    d_internal_doc_md_release(md->row,
                              &md->row_count);

    return ok;
}

/**
 * @brief The end_table slot: the header of a table that had no row, the
 *        table dropped, and a newline.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_table(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const int32_t ok = d_internal_doc_md_flush_head(md);

    d_internal_doc_md_clear_table(md);

    return ( (ok) &&
             (d_internal_doc_md_out(md,
                                    "\n",
                                    1u)) ) ? 1 : 0;
}


//==============================================================================
// 3.  THE MARKDOWN RENDERER
//==============================================================================

/*
d_doc_markdown_renderer_init
  The slots DMarkdownDocumentRenderer overrides; write_line is a paragraph.
*/
int32_t
d_doc_markdown_renderer_init(
    struct dj_doc_markdown_renderer* _markdown,
    struct dj_doc_renderer*          _renderer
)
{
    if ( (_markdown == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    memset(_markdown,
           0,
           sizeof(*_markdown));
    memset(_renderer,
           0,
           sizeof(*_renderer));

    _renderer->size           = sizeof(*_renderer);
    _renderer->context        = _markdown;
    _renderer->write_line     = d_internal_doc_md_paragraph;
    _renderer->heading        = d_internal_doc_md_heading;
    _renderer->paragraph      = d_internal_doc_md_paragraph;
    _renderer->key_value      = d_internal_doc_md_key_value;
    _renderer->rule           = d_internal_doc_md_rule;
    _renderer->vertical_space = d_internal_doc_md_space;
    _renderer->page_break     = d_internal_doc_md_page_break;
    _renderer->begin_list     = d_internal_doc_md_begin_list;
    _renderer->list_item      = d_internal_doc_md_list_item;
    _renderer->end_list       = d_internal_doc_md_end_list;
    _renderer->begin_table    = d_internal_doc_md_begin_table;
    _renderer->table_column   = d_internal_doc_md_table_column;
    _renderer->begin_row      = d_internal_doc_md_begin_row;
    _renderer->cell           = d_internal_doc_md_cell;
    _renderer->end_row        = d_internal_doc_md_end_row;
    _renderer->end_table      = d_internal_doc_md_end_table;

    return 1;
}

/*
d_doc_markdown_renderer_free
  The table in flight, the arrays, then the document.
*/
void
d_doc_markdown_renderer_free(
    struct dj_doc_markdown_renderer* _markdown
)
{
    if (_markdown == NULL)
    {
        return;
    }

    d_internal_doc_md_clear_table(_markdown);
    free(_markdown->ordered);
    free(_markdown->counters);
    free(_markdown->headers);
    free(_markdown->aligns);
    free(_markdown->row);
    d_string_free_contents(&_markdown->out);
    memset(_markdown,
           0,
           sizeof(*_markdown));

    return;
}

/*
d_doc_markdown_renderer_clear
  DMarkdownDocumentRenderer::clear, which also forgets a failure.
*/
void
d_doc_markdown_renderer_clear(
    struct dj_doc_markdown_renderer* _markdown
)
{
    d_internal_doc_md_clear_table(_markdown);
    d_string_clear(&_markdown->out);
    _markdown->depth    = 0u;
    _markdown->list_end = 0u;
    _markdown->failed   = 0;

    return;
}

/*
d_doc_markdown_renderer_text
  DMarkdownDocumentRenderer::str.
*/
const char*
d_doc_markdown_renderer_text(
    const struct dj_doc_markdown_renderer* _markdown,
    size_t*                                _length
)
{
    if (_length != NULL)
    {
        *_length = _markdown->out.size;
    }

    return (_markdown->out.text != NULL) ? _markdown->out.text : "";
}

/*
d_doc_markdown_renderer_failed
  Whether a call has failed since the last clear.
*/
int32_t
d_doc_markdown_renderer_failed(
    const struct dj_doc_markdown_renderer* _markdown
)
{
    return _markdown->failed;
}

/*
d_doc_markdown_renderer_write_to
  DMarkdownDocumentRenderer::write_to.
*/
int32_t
d_doc_markdown_renderer_write_to(
    const struct dj_doc_markdown_renderer* _markdown,
    struct dj_ostream*                     _os
)
{
    if ( (_markdown == NULL) ||
         (_os == NULL) )
    {
        return 0;
    }

    if (_markdown->out.size == 0u)
    {
        return 1;
    }

    return d_ostream_write(_os,
                           _markdown->out.text,
                           _markdown->out.size) ? 1 : 0;
}
