/*******************************************************************************
* djinterp [parse.mdoc]                                              mdoc_roff.c
*
* The mdoc reader's roff(7): its lines, a macro line's words, its escapes,
* the strings a page defines, and its requests.
*   LINES. A logical line is the physical lines a trailing backslash or a \#
* joins, its comment cut off at an escaped quote. Its bytes are copied with
* each byte's offset in the page beside it, so every span is the page's.
*   WORDS. A macro line's arguments, as roff(7)'s MACRO SYNTAX splits them:
* at spaces, a quoted word running to the quote that is not doubled, an
* escape never split; in a column list's item, a tab is a word of its own.
*   ESCAPES. Each escape is read once into what it stands for: a character,
* by code point or by name; a string; a font change; nothing, or a break in
* the spacing. Decoding writes the characters as UTF-8, and the flags the
* text earned, twice: once to count the bytes, once to write them, reporting
* only the second time.
*   REQUESTS. Each is an element. Strings are kept; the bodies of .ig and of
* macro definitions, of conditionals, and of tbl and eqn blocks are passed
* over, the last three reported.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/mdoc/mdoc_roff.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_internal.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset, strlen
// djinterp
#include "./mdoc_tables.h"  // the special characters, the predefined strings


//==============================================================================
// 1.  ESCAPES
//==============================================================================

// dj_internal_md_escape_kind
//   enum: what an escape stands for: a character, by code point or by name;
// a string; a font change; nothing, or nothing the end of a sentence sees
// through; a break in the spacing (\c); something the reader does not
// interpret; or an escape the line's end cuts off.
enum dj_internal_md_escape_kind
{
    D_INTERNAL_MD_ESC_CODE        = 0,
    D_INTERNAL_MD_ESC_NAMED       = 1,
    D_INTERNAL_MD_ESC_STRING      = 2,
    D_INTERNAL_MD_ESC_FONT        = 3,
    D_INTERNAL_MD_ESC_NOTHING     = 4,
    D_INTERNAL_MD_ESC_TRANSPARENT = 5,
    D_INTERNAL_MD_ESC_NOSPACE     = 6,
    D_INTERNAL_MD_ESC_UNSUPPORTED = 7,
    D_INTERNAL_MD_ESC_CUT         = 8
};

// dj_internal_md_escape
//   struct: one escape, read: its kind, the bytes it spans, and its code
// point or its name's bytes.
struct dj_internal_md_escape
{
    uint32_t length;
    uint32_t code;
    uint32_t name;
    uint32_t name_size;
    uint8_t  kind;
    uint8_t  reserved[3];
};

// dj_internal_md_sink
//   struct: where decoding writes: room for its bytes, or NULL to count them;
// the flags the text earned; the last character written and whether an
// escape that hides a sentence's end came after it; whether to report; and
// how deep strings are being expanded.
struct dj_internal_md_sink
{
    char*    out;
    uint32_t used;
    uint32_t flags;
    uint32_t last;
    uint32_t from;      // the escape's span, where a string's text is read
    uint32_t to;
    uint8_t  blocked;
    uint8_t  report;
    uint8_t  nospace;
    uint8_t  depth;
};

/**
 * @brief Reads a name in roff's three forms: one character, ( and two, or
 *        [ to ].
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    where the form begins.
 * @param[in]  _size  the bytes' count.
 * @param[out] _out   the name's bytes and the form's length, from `_at`.
 * @return true, or false where the bytes end first.
 */
static
bool
d_internal_md_name_form(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    struct dj_internal_md_escape* _out
)
{
    // nothing left to name
    if (_at >= _size)
    {
        return false;
    }

    // ( and two characters
    if (_buf[_at] == '(')
    {
        // two bytes must follow
        if (_at + 3u > _size)
        {
            return false;
        }

        _out->name      = _at + 1u;
        _out->name_size = 2u;
        _out->length    = 3u;

        return true;
    }

    // [ to the next ]
    if (_buf[_at] == '[')
    {
        uint32_t end = _at + 1u;

        // the closing bracket
        while ( (end < _size) &&
                (_buf[end] != ']') )
        {
            end += 1u;
        }

        // a bracket never closed
        if (end >= _size)
        {
            return false;
        }

        _out->name      = _at + 1u;
        _out->name_size = end - (_at + 1u);
        _out->length    = end + 1u - _at;

        return true;
    }

    _out->name      = _at;
    _out->name_size = 1u;
    _out->length    = 1u;

    return true;
}

/**
 * @brief Reads an argument between two of the same delimiter, as in \w'x'.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the opening delimiter.
 * @param[in]  _size  the bytes' count.
 * @param[out] _out   the argument's bytes and the form's length, from `_at`.
 * @return true, or false where the closing delimiter never comes.
 */
static
bool
d_internal_md_delimited(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    struct dj_internal_md_escape* _out
)
{
    // no delimiter at all
    if (_at >= _size)
    {
        return false;
    }

    const char delimiter = _buf[_at];
    uint32_t   end       = _at + 1u;

    // the closing delimiter, an escape inside passed over whole
    while ( (end < _size) &&
            (_buf[end] != delimiter) )
    {
        end += ( (_buf[end] == '\\') &&
                 (end + 1u < _size) ) ? 2u : 1u;
    }

    // a delimiter never closed
    if (end >= _size)
    {
        return false;
    }

    _out->name      = _at + 1u;
    _out->name_size = end - (_at + 1u);
    _out->length    = end + 1u - _at;

    return true;
}

/**
 * @brief Reads a size change's argument: \s0, \s+1, \s(12, \s[12], \s'12'.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the first byte after the s.
 * @param[in]  _size  the bytes' count.
 * @param[out] _out   the form's length, from `_at`.
 * @return true, or false where the bytes end first.
 */
static
bool
d_internal_md_size_form(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    struct dj_internal_md_escape* _out
)
{
    uint32_t at = _at;

    // a sign before the size
    if ( (at < _size) &&
         ( (_buf[at] == '+') ||
           (_buf[at] == '-') ) )
    {
        at += 1u;
    }

    // a quoted size
    if ( (at < _size) &&
         (_buf[at] == '\'') )
    {
        const bool read = d_internal_md_delimited(_buf,
                                                  at,
                                                  _size,
                                                  _out);

        _out->length += at - _at;

        return read;
    }

    // a bracketed size, or one of two characters after (
    if ( (at < _size) &&
         ( (_buf[at] == '[') ||
           (_buf[at] == '(') ) )
    {
        const bool read = d_internal_md_name_form(_buf,
                                                  at,
                                                  _size,
                                                  _out);

        _out->length += at - _at;

        return read;
    }

    // one digit, two where the first is 1, 2 or 3
    if ( (at < _size)       &&
         (_buf[at] >= '0')  &&
         (_buf[at] <= '9') )
    {
        const bool two = ( (at + 1u < _size)       &&
                           (_buf[at] >= '1')       &&
                           (_buf[at] <= '3')       &&
                           (_buf[at + 1u] >= '0')  &&
                           (_buf[at + 1u] <= '9') );

        _out->length = (at - _at) + (two ? 2u : 1u);

        return true;
    }

    return false;
}

/**
 * @brief Reads \N's number, in decimal, into an escape's code: 0xFFFFFFFF
 *        where it is no number, or past U+10FFFF.
 *
 * @param[in]     _buf   the bytes.
 * @param[in]     _read  whether the number's delimiters were read.
 * @param[in,out] _out   the escape, its name the number.
 */
static
void
d_internal_md_escape_number(
    const char*                   _buf,
    bool                          _read,
    struct dj_internal_md_escape* _out
)
{
    // each digit
    for (uint32_t i = 0u; ( (_read) && (i < _out->name_size) ); ++i)
    {
        const char digit = _buf[_out->name + i];

        // a digit, or the number is no number
        if ( (digit < '0')  ||
             (digit > '9')  ||
             (_out->code > 0x10FFFFu) )
        {
            _out->code = 0xFFFFFFFFu;
            break;
        }

        _out->code = (_out->code * 10u) + (uint32_t)(digit - '0');
    }

    return;
}

/**
 * @brief Reads an escape that names a character or a string: \(xx, \[name],
 *        \C'name', \N'number', \*x and \$x.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the backslash.
 * @param[in]  _size  the bytes' count.
 * @param[out] _read  false where the bytes end inside the escape.
 * @param[out] _out   the escape, readied by d_internal_md_escape_read.
 * @return true where the escape is one of these.
 */
static
bool
d_internal_md_escape_named(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    bool*                         _read,
    struct dj_internal_md_escape* _out
)
{
    const char c    = _buf[_at + 1u];
    bool       read = true;

    // the escapes of this form, by their second character
    switch (c)
    {
        case '(':
        case '[':
            read = d_internal_md_name_form(_buf,
                                           _at + 1u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_NAMED;
            _out->length += 1u;
            break;
        case 'C':
            read = d_internal_md_delimited(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_NAMED;
            _out->length += 2u;
            break;
        case 'N':
            read = d_internal_md_delimited(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_CODE;
            _out->length += 2u;

            d_internal_md_escape_number(_buf,
                                        read,
                                        _out);
            break;
        case '*':
            read = d_internal_md_name_form(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_STRING;
            _out->length += 2u;
            break;
        case '$':
            read = d_internal_md_name_form(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_UNSUPPORTED;
            _out->length += 2u;
            break;
        default:
            return false;
    }

    *_read = read;

    return true;
}

/**
 * @brief Reads an escape that takes an argument the reader does not print:
 *        fonts and the like, \n, \s, and the delimited ones.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the backslash.
 * @param[in]  _size  the bytes' count.
 * @param[out] _read  false where the bytes end inside the escape.
 * @param[out] _out   the escape, readied by d_internal_md_escape_read.
 * @return true where the escape is one of these.
 */
static
bool
d_internal_md_escape_argued(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    bool*                         _read,
    struct dj_internal_md_escape* _out
)
{
    const char c    = _buf[_at + 1u];
    bool       read = true;

    // the escapes of this form, by their second character
    switch (c)
    {
        case 'f':
        case 'F':
        case 'g':
        case 'k':
        case 'm':
        case 'M':
        case 'V':
        case 'Y':
            read = d_internal_md_name_form(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)( (c == 'f')
                                       ? D_INTERNAL_MD_ESC_FONT
                                       : ( ( (c == 'g') ||
                                             (c == 'V') )
                                           ? D_INTERNAL_MD_ESC_UNSUPPORTED
                                           : D_INTERNAL_MD_ESC_NOTHING ) );
            _out->length += 2u;
            break;
        case 'n':
            {
                const uint32_t sign = ( (_at + 2u < _size) &&
                                        ( (_buf[_at + 2u] == '+') ||
                                          (_buf[_at + 2u] == '-') ) )
                                      ? 1u : 0u;

                read = d_internal_md_name_form(_buf,
                                               _at + 2u + sign,
                                               _size,
                                               _out);
                _out->kind    = (uint8_t)D_INTERNAL_MD_ESC_UNSUPPORTED;
                _out->length += 2u + sign;
            }
            break;
        case 's':
            read = d_internal_md_size_form(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->length += 2u;
            break;
        case 'A':
        case 'B':
        case 'b':
        case 'D':
        case 'H':
        case 'h':
        case 'L':
        case 'l':
        case 'o':
        case 'R':
        case 'S':
        case 'v':
        case 'w':
        case 'X':
        case 'x':
        case 'Z':
            read = d_internal_md_delimited(_buf,
                                           _at + 2u,
                                           _size,
                                           _out);
            _out->kind    = (uint8_t)( ( (c == 'A')  ||
                                         (c == 'B')  ||
                                         (c == 'w') )
                                       ? D_INTERNAL_MD_ESC_UNSUPPORTED
                                       : D_INTERNAL_MD_ESC_NOTHING );
            _out->length += 2u;
            break;
        default:
            return false;
    }

    *_read = read;

    return true;
}

/**
 * @brief Reads an escape of one character after its backslash, or a
 *        character escaped to stand for itself.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the backslash.
 * @param[in]  _size  the bytes' count.
 * @param[out] _out   the escape, readied by d_internal_md_escape_read.
 */
static
void
d_internal_md_escape_bare(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    struct dj_internal_md_escape* _out
)
{
    const char c = _buf[_at + 1u];

    // each escape of one character, by that character
    switch (c)
    {
        case '!':
        case '?':
            _out->kind   = (uint8_t)D_INTERNAL_MD_ESC_UNSUPPORTED;
            _out->length = _size - _at;
            break;
        case ')':
            _out->kind = (uint8_t)D_INTERNAL_MD_ESC_TRANSPARENT;
            break;
        case 'c':
            _out->kind = (uint8_t)D_INTERNAL_MD_ESC_NOSPACE;
            break;
        case '&':
        case '%':
        case '|':
        case '^':
        case ',':
        case '/':
        case 'a':
        case 'd':
        case 'p':
        case 'r':
        case 't':
        case 'u':
        case 'z':
        case '{':
        case '}':
            break;
        case '\\':
        case 'E':
            _out->kind = (uint8_t)D_INTERNAL_MD_ESC_CODE;
            _out->code = 0x5Cu;
            break;
        case 'e':
        case ' ':
        case '~':
        case '0':
        case ':':
        case '-':
        case '\'':
        case '`':
        case '_':
            _out->kind      = (uint8_t)D_INTERNAL_MD_ESC_NAMED;
            _out->name      = _at + 1u;
            _out->name_size = 1u;
            break;
        default:
            {
                uint32_t code   = (uint32_t)(unsigned char)c;
                uint32_t length = 1u;

                // a character past ASCII prints itself, whole
                if (code >= 0x80u)
                {
                    length = d_internal_md_utf8(_buf + _at + 1u,
                                                _size - (_at + 1u),
                                                &code);

                    // bytes that are not UTF-8 print as U+FFFD
                    if (length == 0u)
                    {
                        length = 1u;
                        code   = 0xFFFDu;
                    }
                }

                _out->kind   = (uint8_t)D_INTERNAL_MD_ESC_CODE;
                _out->code   = code;
                _out->length = 1u + length;
            }
            break;
    }

    return;
}

/**
 * @brief Reads one escape, at a backslash, into what it stands for.
 *
 * @param[in]  _buf   the bytes.
 * @param[in]  _at    the backslash.
 * @param[in]  _size  the bytes' count.
 * @param[out] _out   the escape.
 */
static
void
d_internal_md_escape_read(
    const char*                   _buf,
    uint32_t                      _at,
    uint32_t                      _size,
    struct dj_internal_md_escape* _out
)
{
    bool read = true;

    memset(_out,
           0,
           sizeof(*_out));
    _out->kind   = (uint8_t)D_INTERNAL_MD_ESC_NOTHING;
    _out->length = 2u;

    // a backslash at the end stands for nothing
    if (_at + 1u >= _size)
    {
        _out->length = 1u;

        return;
    }

    // an escape that names, one that takes an argument, or one character
    if ( (!d_internal_md_escape_named(_buf,
                                      _at,
                                      _size,
                                      &read,
                                      _out)) &&
         (!d_internal_md_escape_argued(_buf,
                                       _at,
                                       _size,
                                       &read,
                                       _out)) )
    {
        d_internal_md_escape_bare(_buf,
                                  _at,
                                  _size,
                                  _out);
    }

    // an escape the bytes end inside
    if (!read)
    {
        _out->kind   = (uint8_t)D_INTERNAL_MD_ESC_CUT;
        _out->length = _size - _at;
    }

    return;
}

/**
 * @brief How many bytes an escape at a backslash spans.
 *
 * @param[in] _buf   the bytes.
 * @param[in] _at    the backslash.
 * @param[in] _size  the bytes' count.
 * @return its bytes, at least 1.
 */
static
uint32_t
d_internal_md_escape_length(
    const char* _buf,
    uint32_t    _at,
    uint32_t    _size
)
{
    struct dj_internal_md_escape escape = {0};

    d_internal_md_escape_read(_buf,
                              _at,
                              _size,
                              &escape);

    return (escape.length == 0u) ? 1u : escape.length;
}


//==============================================================================
// 2.  NAMES
//==============================================================================

/**
 * @brief Orders a name against a NUL-terminated one, byte by byte.
 *
 * @param[in] _name   the name.
 * @param[in] _size   its bytes.
 * @param[in] _other  the other, NUL-terminated.
 * @return less than, equal to or greater than 0, as the name orders.
 */
static
int
d_internal_md_compare(
    const char* _name,
    uint32_t    _size,
    const char* _other
)
{
    const size_t other = strlen(_other);
    const size_t least = ((size_t)_size < other) ? (size_t)_size : other;
    const int    bytes = memcmp(_name,
                                _other,
                                least);

    // the bytes they share decide, then the shorter comes first
    if (bytes != 0)
    {
        return bytes;
    }

    return ((size_t)_size < other) ? -1 : (((size_t)_size > other) ? 1 : 0);
}

/**
 * @brief A special character's code point, by its name: one of roff's names,
 *        uXXXX (with _YYYY parts after, of which the first is taken), or
 *        charN.
 *
 * @param[in] _name  the name.
 * @param[in] _size  its bytes.
 * @return the code point, or 0xFFFFFFFF for a name that names none.
 */
static
uint32_t
d_internal_md_char_find(
    const char* _name,
    uint32_t    _size
)
{
    size_t low  = 0u;
    size_t high =
        sizeof(dj_internal_md_chars) / sizeof(dj_internal_md_chars[0]);

    // u and hexadecimal digits name a code point
    if ( (_size >= 5u) &&
         (_name[0] == 'u') )
    {
        uint32_t code = 0u;
        uint32_t i    = 1u;

        // the digits, up to a _ that begins a composed part
        for (; ( (i < _size) && (_name[i] != '_') ); ++i)
        {
            const char c     = _name[i];
            const int  digit = ( (c >= '0') &&
                                 (c <= '9') ) ? (c - '0')
                             : ( ( (c >= 'A') &&
                                   (c <= 'F') ) ? (c - 'A' + 10) : -1 );

            // not hexadecimal, or past the last plane
            if ( (digit < 0) ||
                 (code > 0x10FFFFu) )
            {
                code = 0xFFFFFFFFu;
                break;
            }

            code = (code << 4) | (uint32_t)digit;
        }

        // a number that is a character
        if ( (code <= 0x10FFFFu) &&
             (i >= 5u) )
        {
            return code;
        }
    }

    // char and decimal digits name a byte
    if ( (_size > 4u) &&
         (memcmp(_name,
                 "char",
                 4u) == 0) )
    {
        uint32_t code = 0u;

        // the digits
        for (uint32_t i = 4u; i < _size; ++i)
        {
            // a digit, below 256
            if ( (_name[i] < '0')  ||
                 (_name[i] > '9')  ||
                 (code > 255u) )
            {
                return 0xFFFFFFFFu;
            }

            code = (code * 10u) + (uint32_t)(_name[i] - '0');
        }

        return (code < 256u) ? code : 0xFFFFFFFFu;
    }

    // halve the table until the name is found or the range is empty
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);
        const int    order  =
            d_internal_md_compare(_name,
                                  _size,
                                  dj_internal_md_chars[middle].name);

        // the name is the middle one's, or lies on one side of it
        if (order == 0)
        {
            return dj_internal_md_chars[middle].code;
        }

        // before the middle, or after it
        if (order < 0)
        {
            high = middle;
        }
        else
        {
            low = middle + 1u;
        }
    }

    return 0xFFFFFFFFu;
}

/**
 * @brief A string the page defined, by its name.
 *
 * @param[in] _p     the parser.
 * @param[in] _name  the name.
 * @param[in] _size  its bytes.
 * @return the string, or NULL.
 */
static
struct dj_internal_md_string*
d_internal_md_string_find(
    const struct dj_internal_md_parser* _p,
    const char*                         _name,
    uint32_t                            _size
)
{
    struct dj_internal_md_string* string = (struct dj_internal_md_string*)
                                           _p->reader->strings;

    // each string the page defined, the newest first
    for (; string != NULL; string = string->next)
    {
        // the same name
        if ( (string->name_size == _size) &&
             (memcmp(string->name,
                     _name,
                     (size_t)_size) == 0) )
        {
            return string;
        }
    }

    return NULL;
}

/**
 * @brief A string mdoc predefines, by its name.
 *
 * @param[in] _name  the name.
 * @param[in] _size  its bytes.
 * @return its text, or NULL.
 */
static
const char*
d_internal_md_predef_find(
    const char* _name,
    uint32_t    _size
)
{
    size_t low  = 0u;
    size_t high = sizeof(dj_internal_md_predefs) /
                  sizeof(dj_internal_md_predefs[0]);

    // halve the table until the name is found or the range is empty
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);
        const int    order  =
            d_internal_md_compare(_name,
                                  _size,
                                  dj_internal_md_predefs[middle].name);

        // the name is the middle one's, or lies on one side of it
        if (order == 0)
        {
            return dj_internal_md_predefs[middle].text;
        }

        // before the middle, or after it
        if (order < 0)
        {
            high = middle;
        }
        else
        {
            low = middle + 1u;
        }
    }

    return NULL;
}


//==============================================================================
// 3.  DECODING
//==============================================================================

/**
 * @brief Where a byte of the page stands: its line's number and start.
 *
 * @param[in]  _p           the parser.
 * @param[in]  _offset      the byte; one before the current line's start is
 *                          counted from the page's.
 * @param[out] _line        its line's number.
 * @param[out] _line_start  where its line begins.
 */
static
void
d_internal_md_locate(
    const struct dj_internal_md_parser* _p,
    uint32_t                            _offset,
    uint32_t*                           _line,
    uint32_t*                           _line_start
)
{
    const bool earlier = (_offset < _p->start);
    uint32_t   line    = earlier ? 1u : _p->number;
    uint32_t   start   = earlier ? 0u : _p->start;

    // each line ending between where the count begins and the byte
    for (uint32_t i = start; ( (i < _offset) && (i < _p->length) ); ++i)
    {
        // a newline begins the next line
        if (_p->text[i] == '\n')
        {
            line  += 1u;
            start  = i + 1u;
        }
    }

    *_line       = line;
    *_line_start = start;

    return;
}

/*
d_internal_md_say
  The span located from the page's own lines, the facts made from their
texts.
*/
void
d_internal_md_say(
    struct dj_internal_md_parser* _p,
    uint16_t                      _code,
    uint32_t                      _from,
    uint32_t                      _to,
    const char* const             _names[2],
    const char* const             _texts[2],
    const uint32_t                _sizes[2]
)
{
    struct dj_parse_diag_fact facts[2]   = {{0}};
    uint16_t                  count      = 0u;
    uint32_t                  line       = 0u;
    uint32_t                  line_start = 0u;

    d_internal_md_locate(_p,
                         _from,
                         &line,
                         &line_start);

    // each fact the code names
    for (uint32_t i = 0u; ( (i < 2u) && (_names[i] != NULL) ); ++i)
    {
        facts[i] = d_parse_diag_fact_text(_names[i],
                                          _texts[i],
                                          _sizes[i]);
        count   += 1u;
    }

    // a note for a blank line; a warning for any other
    d_internal_md_report(_p->reader,
                         (_code == (uint16_t)D_PARSE_MDOC_DIAG_BLANK)
                         ? (int)D_PARSE_SEVERITY_NOTE
                         : (int)D_PARSE_SEVERITY_WARNING,
                         _code,
                         d_internal_md_span(_p->reader,
                                            _from,
                                            _to - _from,
                                            line_start,
                                            line),
                         (count != 0u) ? facts : NULL,
                         count);

    return;
}

/*
d_internal_md_say_opened
  The report a warning, flagged incomplete where the page's end closes the
block; its note over the line of the block's macro, the block's name its
fact.
*/
void
d_internal_md_say_opened(
    struct dj_internal_md_parser*     _p,
    uint16_t                          _code,
    uint32_t                          _from,
    uint32_t                          _to,
    const char* const                 _names[2],
    const char* const                 _texts[2],
    const struct dj_internal_md_node* _block,
    bool                              _incomplete
)
{
    struct dj_parse_diag_report reports[2] = {{0}};
    struct dj_parse_diag_fact   facts[2]   = {{0}};
    uint16_t                    count      = 0u;
    uint32_t                    line       = 0u;
    uint32_t                    line_start = 0u;
    uint32_t                    opener_end = _block->offset;

    d_internal_md_locate(_p,
                         _from,
                         &line,
                         &line_start);

    // each fact the code names
    for (uint32_t i = 0u; ( (i < 2u) && (_names[i] != NULL) ); ++i)
    {
        facts[i] = d_parse_diag_fact_text(_names[i],
                                          _texts[i],
                                          (uint32_t)strlen(_texts[i]));
        count   += 1u;
    }

    // the note spans the opening macro's line, as a macro line's report does
    while ( (opener_end < _p->length) &&
            (_p->text[opener_end] != '\n') )
    {
        opener_end += 1u;
    }

    // a CR before the newline is the line's ending too
    if ( (opener_end > _block->offset) &&
         (_p->text[opener_end - 1u] == '\r') )
    {
        opener_end -= 1u;
    }

    const struct dj_parse_diag_fact name = d_parse_diag_fact_text("name",
                                                                  _block->text,
                                                                  _block->size);

    memset(reports,
           0,
           sizeof(reports));
    reports[0].severity   = (uint8_t)D_PARSE_SEVERITY_WARNING;
    reports[0].flags      = (uint8_t)( (_incomplete)
                                       ? D_PARSE_DIAG_FLAG_INCOMPLETE
                                       : 0u );
    reports[0].code       = _code;
    reports[0].span       = d_internal_md_span(_p->reader,
                                               _from,
                                               _to - _from,
                                               line_start,
                                               line);
    reports[0].facts      = facts;
    reports[0].fact_count = count;
    reports[1].severity   = (uint8_t)D_PARSE_SEVERITY_NOTE;
    reports[1].flags      = (uint8_t)D_PARSE_DIAG_FLAG_CONTINUATION;
    reports[1].code       = (uint16_t)D_PARSE_MDOC_DIAG_OPENED;
    reports[1].span       = d_internal_md_span(_p->reader,
                                               _block->offset,
                                               opener_end - _block->offset,
                                               _block->line_start,
                                               _block->line);
    reports[1].facts      = &name;
    reports[1].fact_count = 1u;

    d_internal_md_send(_p->reader,
                       reports,
                       2u);

    return;
}

/**
 * @brief Reports a run of the page with one fact.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _code  enum dj_parse_mdoc_diag.
 * @param[in]     _from  the run's first byte in the page.
 * @param[in]     _to    one past its last.
 * @param[in]     _name  the fact's name.
 * @param[in]     _text  its text.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_md_say1(
    struct dj_internal_md_parser* _p,
    uint16_t                      _code,
    uint32_t                      _from,
    uint32_t                      _to,
    const char*                   _name,
    const char*                   _text,
    uint32_t                      _size
)
{
    const char* const names[2] = {_name, NULL};
    const char* const texts[2] = {_text, NULL};
    const uint32_t    sizes[2] = {_size, 0u};

    d_internal_md_say(_p,
                      _code,
                      _from,
                      _to,
                      names,
                      texts,
                      sizes);

    return;
}

/**
 * @brief Writes a code point to a sink, or counts it.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _code  the code point.
 */
static
void
d_internal_md_put(
    struct dj_internal_md_sink* _sink,
    uint32_t                    _code
)
{
    const uint32_t length = d_internal_md_put_utf8(_code,
                                                   (_sink->out != NULL)
                                                   ? _sink->out + _sink->used
                                                   : NULL);

    _sink->used    += length;
    _sink->last     = _code;
    _sink->blocked  = 0u;

    return;
}

// forward declarations
/**
 * @brief Decodes a run of bytes into a sink: characters as UTF-8, escapes as
 *        what they stand for, strings expanded.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _sink    the sink.
 * @param[in]     _buf     the bytes: the line's, or a string's.
 * @param[in]     _start   the run's first byte.
 * @param[in]     _end     one past its last.
 * @param[in]     _quoted  true where "" stands for one quote.
 */
static
void
d_internal_md_run(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_sink*   _sink,
    const char*                   _buf,
    uint32_t                      _start,
    uint32_t                      _end,
    bool                          _quoted
);

/**
 * @brief Writes the string an escape names: the page's, or a predefined
 *        one, read as text itself, strings it names in turn to a depth; a
 *        string never defined reads as empty, and is said.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _sink    where the text goes.
 * @param[in]     _buf     the bytes the escape is in.
 * @param[in]     _escape  the escape, \*x, \*(xx or \*[name].
 * @param[in]     _from    the first byte of the text it is written in.
 * @param[in]     _to      one past its last.
 */
static
void
d_internal_md_escape_string(
    struct dj_internal_md_parser*       _p,
    struct dj_internal_md_sink*         _sink,
    const char*                         _buf,
    const struct dj_internal_md_escape* _escape,
    uint32_t                            _from,
    uint32_t                            _to
)
{
    struct dj_internal_md_string* string =
        d_internal_md_string_find(_p,
                                  _buf + _escape->name,
                                  _escape->name_size);
    const char* text = (string != NULL) ? string->value
                     : d_internal_md_predef_find(_buf + _escape->name,
                                                 _escape->name_size);

    // a string never defined reads as empty
    if (text == NULL)
    {
        // said once, where the text is written
        if (_sink->report != 0u)
        {
            d_internal_md_say1(_p,
                               (uint16_t)D_PARSE_MDOC_DIAG_UNDEFINED,
                               _from,
                               _to,
                               "name",
                               _buf + _escape->name,
                               _escape->name_size);
        }

        return;
    }

    // strings that name strings, to a depth
    if (_sink->depth < (uint8_t)D_INTERNAL_MD_STRING_DEPTH)
    {
        const uint32_t from = _sink->from;
        const uint32_t to   = _sink->to;
        const uint32_t size = (string != NULL)
                              ? string->value_size
                              : (uint32_t)strlen(text);

        _sink->depth += 1u;
        _sink->from   = _from;
        _sink->to     = _to;
        d_internal_md_run(_p,
                          _sink,
                          text,
                          0u,
                          size,
                          false);
        _sink->depth -= 1u;
        _sink->from   = from;
        _sink->to     = to;
    }

    return;
}

/**
 * @brief The code point a character escape stands for: by its number, or
 *        by its name where roff has the name; U+FFFD, the text flagged
 *        replaced, for a name roff does not have, said, or a number that is
 *        no character.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _sink    where the text goes.
 * @param[in]     _buf     the bytes the escape is in.
 * @param[in]     _at      its backslash.
 * @param[in]     _escape  the escape.
 * @param[in]     _from    the first byte of the text it is written in.
 * @param[in]     _to      one past its last.
 * @return the code point; the escape's own code for other kinds.
 */
static
uint32_t
d_internal_md_escape_code(
    struct dj_internal_md_parser*       _p,
    struct dj_internal_md_sink*         _sink,
    const char*                         _buf,
    uint32_t                            _at,
    const struct dj_internal_md_escape* _escape,
    uint32_t                            _from,
    uint32_t                            _to
)
{
    uint32_t code = _escape->code;

    // a character by its name: its code point, where roff has the name
    if (_escape->kind == (uint8_t)D_INTERNAL_MD_ESC_NAMED)
    {
        code = d_internal_md_char_find(_buf + _escape->name,
                                       _escape->name_size);

        // a name roff does not have
        if ( (code == 0xFFFFFFFFu) &&
             (_sink->report != 0u) )
        {
            d_internal_md_say1(_p,
                               (uint16_t)D_PARSE_MDOC_DIAG_ESCAPE,
                               _from,
                               _to,
                               "escape",
                               _buf + _at,
                               _escape->length);
        }
    }

    // a character the escape cannot stand for stands as U+FFFD
    if ( ( (_escape->kind == (uint8_t)D_INTERNAL_MD_ESC_NAMED) ||
           (_escape->kind == (uint8_t)D_INTERNAL_MD_ESC_CODE) ) &&
         (code == 0xFFFFFFFFu) )
    {
        code          = 0xFFFDu;
        _sink->flags |= D_PARSE_MDOC_FLAG_REPLACED;
    }

    return code;
}

/**
 * @brief Decodes one escape into a sink.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _sink    the sink.
 * @param[in]     _buf     the bytes the escape is in.
 * @param[in]     _at      its backslash.
 * @param[in]     _escape  the escape, read.
 * @param[in]     _from    its first byte in the page, for a report.
 * @param[in]     _to      one past its last.
 */
static
void
d_internal_md_escape_put(
    struct dj_internal_md_parser*       _p,
    struct dj_internal_md_sink*         _sink,
    const char*                         _buf,
    uint32_t                            _at,
    const struct dj_internal_md_escape* _escape,
    uint32_t                            _from,
    uint32_t                            _to
)
{
    const bool     report = (_sink->report != 0u);
    const uint32_t code   = d_internal_md_escape_code(_p,
                                                      _sink,
                                                      _buf,
                                                      _at,
                                                      _escape,
                                                      _from,
                                                      _to);

    // each kind of escape, as roff(7) gives it
    switch (_escape->kind)
    {
        case D_INTERNAL_MD_ESC_NAMED:
        case D_INTERNAL_MD_ESC_CODE:
            d_internal_md_put(_sink,
                              code);
            break;
        case D_INTERNAL_MD_ESC_STRING:
            d_internal_md_escape_string(_p,
                                        _sink,
                                        _buf,
                                        _escape,
                                        _from,
                                        _to);
            break;
        case D_INTERNAL_MD_ESC_FONT:
            _sink->flags   |= D_PARSE_MDOC_FLAG_FONT;
            _sink->blocked  = 1u;
            break;
        case D_INTERNAL_MD_ESC_TRANSPARENT:
            break;
        case D_INTERNAL_MD_ESC_NOSPACE:
            _sink->nospace = 1u;
            _sink->blocked = 1u;
            break;
        case D_INTERNAL_MD_ESC_UNSUPPORTED:
            // said once, where the text is written
            if (report)
            {
                const char* const names[2] = {"name", "effect"};
                const char* const texts[2] =
                    {_buf + _at, "it reads as nothing"};
                const uint32_t    sizes[2] = {_escape->length, 19u};

                d_internal_md_say(_p,
                                  (uint16_t)D_PARSE_MDOC_DIAG_UNSUPPORTED,
                                  _from,
                                  _to,
                                  names,
                                  texts,
                                  sizes);
            }

            _sink->blocked = 1u;
            break;
        case D_INTERNAL_MD_ESC_CUT:
            // said once, where the text is written
            if (report)
            {
                d_internal_md_say1(_p,
                                   (uint16_t)D_PARSE_MDOC_DIAG_ESCAPE,
                                   _from,
                                   _to,
                                   "escape",
                                   _buf + _at,
                                   _escape->length);
            }

            d_internal_md_put(_sink,
                              0xFFFDu);
            _sink->flags |= D_PARSE_MDOC_FLAG_REPLACED;
            break;
        default:
            _sink->blocked = 1u;
            break;
    }

    _sink->flags |= D_PARSE_MDOC_FLAG_DECODED;

    return;
}

/*
d_internal_md_run
  Each byte or escape in turn; a report's span is the escape's in the page,
or, inside a string, the escape that named the string.
*/
static
void
d_internal_md_run(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_sink*   _sink,
    const char*                   _buf,
    uint32_t                      _start,
    uint32_t                      _end,
    bool                          _quoted
)
{
    const bool line = (_buf == _p->line);
    uint32_t   i    = _start;

    // each byte, or each escape whole
    while (i < _end)
    {
        const unsigned char c    = (unsigned char)_buf[i];
        const uint32_t      from = line ? _p->map[i] : _sink->from;

        // an escape: what it stands for
        if (c == '\\')
        {
            struct dj_internal_md_escape escape = {0};

            d_internal_md_escape_read(_buf,
                                      i,
                                      _end,
                                      &escape);

            const uint32_t to = line ? (_p->map[i + escape.length - 1u] + 1u)
                                     : _sink->to;

            d_internal_md_escape_put(_p,
                                     _sink,
                                     _buf,
                                     i,
                                     &escape,
                                     from,
                                     to);
            i += escape.length;

            continue;
        }

        // "" in a quoted word is one quote
        if ( (_quoted)        &&
             (c == '"')       &&
             (i + 1u < _end)  &&
             (_buf[i + 1u] == '"') )
        {
            d_internal_md_put(_sink,
                              0x22u);
            _sink->flags |= D_PARSE_MDOC_FLAG_DECODED;
            i            += 2u;

            continue;
        }

        // ASCII, but U+0000, is itself
        if ( (c != 0u) &&
             (c < 0x80u) )
        {
            d_internal_md_put(_sink,
                              (uint32_t)c);
            i += 1u;

            continue;
        }

        uint32_t code   = 0u;
        uint32_t length = (c == 0u) ? 0u
                                    : d_internal_md_utf8(_buf + i,
                                                         _end - i,
                                                         &code);

        // U+0000, and bytes that are not UTF-8, stand as U+FFFD
        if (length == 0u)
        {
            // said once, where the text is written
            if (_sink->report != 0u)
            {
                const char* const names[2] = {NULL, NULL};
                const char* const texts[2] = {NULL, NULL};
                const uint32_t    sizes[2] = {0u, 0u};

                d_internal_md_say(_p,
                                  (uint16_t)( (c == 0u)
                                              ? D_PARSE_MDOC_DIAG_NUL
                                              : D_PARSE_MDOC_DIAG_UTF8 ),
                                  from,
                                  from + 1u,
                                  names,
                                  texts,
                                  sizes);
            }

            code          = 0xFFFDu;
            length        = 1u;
            _sink->flags |= ( D_PARSE_MDOC_FLAG_REPLACED |
                              D_PARSE_MDOC_FLAG_DECODED );
        }

        d_internal_md_put(_sink,
                          code);
        i += length;
    }

    return;
}

/*
d_internal_md_decode
  Counted, then written: the bytes the text needs taken once, exactly. A word
ends a sentence where its last character, past closing ) ] ' and ", is a
period, a question mark or an exclamation mark that no zero-width escape
follows.
*/
bool
d_internal_md_decode(
    struct dj_internal_md_parser* _p,
    uint32_t                      _start,
    uint32_t                      _end,
    bool                          _quoted,
    struct dj_internal_md_text*   _out
)
{
    struct dj_internal_md_sink count = {0};
    struct dj_internal_md_sink write = {0};

    d_internal_md_run(_p,
                      &count,
                      _p->line,
                      _start,
                      _end,
                      _quoted);

    char* data = (char*)d_internal_md_take(_p->reader,
                                           count.used + 1u,
                                           "text");

    // no room for the text
    if (data == NULL)
    {
        return false;
    }

    write.out    = data;
    write.report = 1u;
    d_internal_md_run(_p,
                      &write,
                      _p->line,
                      _start,
                      _end,
                      _quoted);
    data[write.used] = '\0';
    _out->data       = data;
    _out->size       = write.used;
    _out->flags      = write.flags;
    _out->joined     = write.nospace;

    uint32_t last = write.used;

    // past closing characters, to the sentence's last
    while ( (last > 0u) &&
            ( (data[last - 1u] == ')')   ||
              (data[last - 1u] == ']')   ||
              (data[last - 1u] == '\'')  ||
              (data[last - 1u] == '"') ) )
    {
        last -= 1u;
    }

    // a period, a question or an exclamation mark, nothing hiding it
    if ( (write.blocked == 0u)  &&
         (last > 0u)            &&
         ( (data[last - 1u] == '.')  ||
           (data[last - 1u] == '?')  ||
           (data[last - 1u] == '!') ) )
    {
        _out->flags |= D_PARSE_MDOC_FLAG_EOS;
    }

    return true;
}


//==============================================================================
// 4.  LINES AND WORDS
//==============================================================================

/*
d_internal_md_prepare
  The longest logical line, its physical lines joined, bounds the room each
line needs: a byte, its offset, and at most a word.
*/
bool
d_internal_md_prepare(
    struct dj_internal_md_parser* _p
)
{
    uint32_t longest = 0u;
    uint32_t length  = 0u;
    bool     joined  = false;

    // each byte, a line's length kept across a joining backslash
    for (uint32_t i = 0u; i < _p->length; ++i)
    {
        const char c = _p->text[i];

        // a \# joins the next line too
        if ( (c == '#')  &&
             (i > 0u)    &&
             (_p->text[i - 1u] == '\\') )
        {
            joined = true;
        }

        // within a line, a byte more
        if (c != '\n')
        {
            length += 1u;

            continue;
        }

        uint32_t at        = i;
        uint32_t backslash = 0u;

        // a carriage return before the newline is the line's ending
        if ( (at > 0u) &&
             (_p->text[at - 1u] == '\r') )
        {
            at -= 1u;
        }

        // the backslashes that end the line
        while ( (at > 0u) &&
                (_p->text[at - 1u] == '\\') )
        {
            backslash += 1u;
            at        -= 1u;
        }

        // an odd count escapes the newline, and joins the next line
        if ( ((backslash % 2u) == 1u) ||
             (joined) )
        {
            joined = false;

            continue;
        }

        longest = (length > longest) ? length : longest;
        length  = 0u;
    }

    longest = (length > longest) ? length : longest;

    const uint32_t capacity = longest + 2u;

    _p->line      = (char*)d_internal_md_take(_p->reader,
                                              capacity,
                                              "lines");
    _p->map       = (uint32_t*)d_internal_md_take(_p->reader,
                                                  capacity * 4u,
                                                  "lines");
    _p->words     = (struct dj_internal_md_word*)
            d_internal_md_take(_p->reader,
                               capacity *
                               (uint32_t)sizeof(struct dj_internal_md_word),
                               "lines");
    _p->capacity  = capacity;
    _p->at        = 0u;
    _p->at_number = 1u;

    // a byte-order mark at the start is no part of the first line
    if ( (_p->length >= 3u)                     &&
         ((unsigned char)_p->text[0] == 0xEFu)  &&
         ((unsigned char)_p->text[1] == 0xBBu)  &&
         ((unsigned char)_p->text[2] == 0xBFu) )
    {
        _p->at = 3u;
    }

    return ( (_p->line != NULL)  &&
             (_p->map != NULL)   &&
             (_p->words != NULL) );
}

/**
 * @brief Finds a comment in the line from a byte on, cutting the line there
 *        and keeping its place in the page.
 *
 * @param[in,out] _p        the parser.
 * @param[in]     _from     the byte to look from.
 * @param[in]     _end      where the comment's physical line ends, in the
 *                          page.
 * @return 0 for no comment, 1 for \", 2 for \#, which joins the next line.
 */
static
int
d_internal_md_comment(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    uint32_t                      _end
)
{
    uint32_t i = _from;

    // each byte, an escape's two passed over together
    while (i < _p->size)
    {
        // not an escape
        if ( (_p->line[i] != '\\') ||
             (i + 1u >= _p->size) )
        {
            i += 1u;

            continue;
        }

        // \" or \#: the rest of the physical line is a comment
        if ( (_p->line[i + 1u] == '"') ||
             (_p->line[i + 1u] == '#') )
        {
            const int kind = (_p->line[i + 1u] == '"') ? 1 : 2;

            // the line's first comment is the one kept
            if (_p->comment_end == 0u)
            {
                _p->comment     = _p->map[i];
                _p->comment_end = _end;
            }

            _p->size = i;

            return kind;
        }

        i += 2u;
    }

    return 0;
}

/*
d_internal_md_next_line
  Physical lines copied with their offsets until one ends the logical line.
*/
bool
d_internal_md_next_line(
    struct dj_internal_md_parser* _p
)
{
    // the page's end
    if (_p->at >= _p->length)
    {
        return false;
    }

    _p->size        = 0u;
    _p->number      = _p->at_number;
    _p->start       = _p->at;
    _p->comment     = 0u;
    _p->comment_end = 0u;

    // one physical line after another, while each joins the next
    for (;;)
    {
        const uint32_t segment = _p->size;
        uint32_t       end     = _p->at;

        // the line's end: a newline, or the page's
        while ( (end < _p->length) &&
                (_p->text[end] != '\n') )
        {
            end += 1u;
        }

        uint32_t content = end;

        // a carriage return before the newline is the line's ending
        if ( (content > _p->at) &&
             (_p->text[content - 1u] == '\r') )
        {
            content -= 1u;
        }

        // each byte, with its place in the page
        for (uint32_t k = _p->at;
             ( (k < content) && (_p->size + 1u < _p->capacity) );
             ++k)
        {
            _p->line[_p->size] = _p->text[k];
            _p->map[_p->size]  = k;
            _p->size          += 1u;
        }

        _p->map[_p->size] = content;

        // past the newline, to the next line
        if (end < _p->length)
        {
            _p->at         = end + 1u;
            _p->at_number += 1u;
        }
        else
        {
            _p->at = _p->length;
        }

        const int comment = d_internal_md_comment(_p,
                                                  segment,
                                                  content);

        // \# joins the next line, where there is one
        if ( (comment == 2) &&
             (_p->at < _p->length) )
        {
            continue;
        }

        uint32_t backslash = 0u;

        // the backslashes that end the line, a comment left aside
        while ( (comment == 0)                    &&
                (backslash < _p->size - segment)  &&
                (_p->line[_p->size - 1u - backslash] == '\\') )
        {
            backslash += 1u;
        }

        // an odd count escapes the newline, and joins the next line
        if ( ((backslash % 2u) == 1u) &&
             (_p->at < _p->length) )
        {
            _p->size -= 1u;

            continue;
        }

        break;
    }

    _p->map[_p->size] = (_p->size > 0u) ? (_p->map[_p->size - 1u] + 1u)
                                        : _p->start;

    return true;
}

/**
 * @brief Reads a quoted word, to its closing quote: a doubled quote one of
 *        its own, an escape passed over whole; a quote never closed runs to
 *        the line's end, and is said.
 *
 * @param[in,out] _p     the parser, its line split.
 * @param[in]     _at    the opening quote.
 * @param[out]    _word  the word: its text inside the quotes.
 * @return where the next word may begin.
 */
static
uint32_t
d_internal_md_quoted(
    struct dj_internal_md_parser* _p,
    uint32_t                      _at,
    struct dj_internal_md_word*   _word
)
{
    uint32_t j = _at + 1u;

    // to a quote not doubled, an escape passed over whole
    while (j < _p->size)
    {
        // a doubled quote is one quote of the word's
        if ( (_p->line[j] == '"')  &&
             (j + 1u < _p->size)   &&
             (_p->line[j + 1u] == '"') )
        {
            j += 2u;

            continue;
        }

        // the closing quote
        if (_p->line[j] == '"')
        {
            break;
        }

        j += (_p->line[j] == '\\')
             ? d_internal_md_escape_length(_p->line,
                                           j,
                                           _p->size)
             : 1u;
    }

    _word->quoted = 1u;
    _word->start  = _at + 1u;
    _word->end    = (j < _p->size) ? j : _p->size;
    _word->to     = (j < _p->size) ? (j + 1u) : _p->size;

    // a quote never closed runs to the line's end
    if (j >= _p->size)
    {
        const char* const names[2] = {NULL, NULL};
        const char* const texts[2] = {NULL, NULL};
        const uint32_t    sizes[2] = {0u, 0u};

        d_internal_md_say(_p,
                          (uint16_t)D_PARSE_MDOC_DIAG_QUOTE,
                          _p->map[_at],
                          _p->map[_p->size],
                          names,
                          texts,
                          sizes);
    }

    return _word->to;
}

/**
 * @brief Reads a word that is not quoted, to a space or a tab, an escape
 *        passed over whole.
 *
 * @param[in]  _p     the parser, its line split.
 * @param[in]  _at    the word's first byte.
 * @param[out] _word  the word.
 * @return where the next word may begin.
 */
static
uint32_t
d_internal_md_bare_word(
    const struct dj_internal_md_parser* _p,
    uint32_t                            _at,
    struct dj_internal_md_word*         _word
)
{
    uint32_t j = _at;

    // to a space, or a tab, an escape passed over whole
    while ( (j < _p->size)        &&
            (_p->line[j] != ' ')  &&
            (_p->line[j] != '\t') )
    {
        j += (_p->line[j] == '\\')
             ? d_internal_md_escape_length(_p->line,
                                           j,
                                           _p->size)
             : 1u;
    }

    j            = (j < _p->size) ? j : _p->size;
    _word->start = _at;
    _word->end   = j;
    _word->to    = j;

    return j;
}

/*
d_internal_md_split
  Words, as roff(7)'s MACRO SYNTAX gives them: a quote after a space opens a
quoted word, which runs to the next quote that is not doubled, or to the
line's end; an escape is never split, so \ (a backslash and a space) stays
in its word.
*/
void
d_internal_md_split(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    bool                          _tabs
)
{
    uint32_t i     = _from;
    uint32_t count = 0u;

    // word after word, to the line's end
    while (count + 1u < _p->capacity)
    {
        // the spaces between words; a tab too, but in a column list's item
        while ( (i < _p->size) &&
                ( (_p->line[i] == ' ') ||
                  ( (!_tabs) &&
                    (_p->line[i] == '\t') ) ) )
        {
            i += 1u;
        }

        // the line's end
        if (i >= _p->size)
        {
            break;
        }

        struct dj_internal_md_word* word = &_p->words[count];

        memset(word,
               0,
               sizeof(*word));
        word->from = i;

        // a tab in an item's line ends a cell
        if (_p->line[i] == '\t')
        {
            word->tab   = 1u;
            word->start = i;
            word->end   = i;
            word->to    = i + 1u;
            i          += 1u;
            count      += 1u;

            continue;
        }

        // a quoted word, to its closing quote; else to a space or a tab
        i = (_p->line[i] == '"') ? d_internal_md_quoted(_p,
                                                        i,
                                                        word)
                                 : d_internal_md_bare_word(_p,
                                                           i,
                                                           word);

        // a word a tab touches calls no macro
        word->bare = (uint8_t)( (_tabs)                                &&
                                ( ( (word->from > 0u) &&
                                    (_p->line[word->from - 1u] == '\t') ) ||
                                  ( (word->to < _p->size) &&
                                    (_p->line[word->to] == '\t') ) ) );
        count += 1u;
    }

    _p->word_count = count;

    return;
}


//==============================================================================
// 5.  REQUESTS
//==============================================================================

/**
 * @brief Reports a request the reader does not interpret, and what it does
 *        instead.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _name    the request's name's first byte in the line.
 * @param[in]     _after   one past it.
 * @param[in]     _effect  what the reader does, NUL-terminated.
 */
static
void
d_internal_md_unsupported(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _after,
    const char*                   _effect
)
{
    char           name[16] = {0};
    const uint32_t size     =
        ((_after - _name) < 14u) ? (_after - _name) : 14u;
    const char*    names[2] = {"name", "effect"};
    const char*    texts[2] = {name, _effect};
    uint32_t       sizes[2] = {size + 1u, (uint32_t)strlen(_effect)};

    name[0] = '.';
    memcpy(name + 1,
           _p->line + _name,
           (size_t)size);
    d_internal_md_say(_p,
                      (uint16_t)D_PARSE_MDOC_DIAG_UNSUPPORTED,
                      _p->map[0],
                      _p->map[_p->size],
                      names,
                      texts,
                      sizes);

    return;
}

/**
 * @brief Whether the line is a control line naming one name: the end of an
 *        .ig or a definition, or of a tbl or eqn block.
 *
 * @param[in] _p     the parser, a line read.
 * @param[in] _name  the name after the control character, NUL-terminated.
 * @return true where it is.
 */
static
bool
d_internal_md_ends(
    const struct dj_internal_md_parser* _p,
    const char*                         _name
)
{
    const uint32_t size = (uint32_t)strlen(_name);
    uint32_t       at   = 1u;

    // a control character first
    if ( (_p->size == 0u) ||
         ( (_p->line[0] != '.') &&
           (_p->line[0] != '\'') ) )
    {
        return false;
    }

    // spaces may come between it and the name
    while ( (at < _p->size) &&
            ( (_p->line[at] == ' ') ||
              (_p->line[at] == '\t') ) )
    {
        at += 1u;
    }

    // the name, then the line's end or a space
    return ( (at + size <= _p->size)      &&
             (memcmp(_p->line + at,
                     _name,
                     (size_t)size) == 0)  &&
             ( (at + size == _p->size)       ||
               (_p->line[at + size] == ' ')  ||
               (_p->line[at + size] == '\t') ) );
}

/**
 * @brief Passes over lines up to and including one that ends a body.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _name  the name that ends it, NUL-terminated.
 */
static
void
d_internal_md_skip_to(
    struct dj_internal_md_parser* _p,
    const char*                   _name
)
{
    // each line until the one that ends the body, or the page's end
    while (d_internal_md_next_line(_p))
    {
        // the body's last line
        if (d_internal_md_ends(_p,
                               _name))
        {
            break;
        }
    }

    return;
}

/**
 * @brief Passes over a conditional's body: the rest of its line, and, where
 *        a \{ opens it, the lines to the \} that closes it.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _from  the first byte after the request's name.
 */
static
void
d_internal_md_skip_body(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from
)
{
    int      depth = 0;
    uint32_t i     = _from;

    // each line of the body, the first the request's own
    for (;;)
    {
        // each brace escape on the line
        for (; i + 1u < _p->size; ++i)
        {
            // \{ opens, \} closes, any other escape is passed over
            if (_p->line[i] == '\\')
            {
                depth += (_p->line[i + 1u] == '{') ? 1
                       : ((_p->line[i + 1u] == '}') ? -1 : 0);
                i     += 1u;
            }
        }

        // the body closed, or the page ended inside it
        if ( (depth <= 0) ||
             (!d_internal_md_next_line(_p)) )
        {
            break;
        }

        i = 0u;
    }

    return;
}

/**
 * @brief Keeps a string a page defines (.ds, .as), or changes one (.rm, .rn).
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _name    the request's name's first byte in the line.
 * @param[in]     _after   one past it.
 */
static
void
d_internal_md_strings(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _after
)
{
    const bool append = ( (_p->line[_name] == 'a') );
    uint32_t   at     = _after;

    // the spaces before the string's name
    while ( (at < _p->size) &&
            (_p->line[at] == ' ') )
    {
        at += 1u;
    }

    const uint32_t name = at;

    // the string's name, to a space
    while ( (at < _p->size) &&
            (_p->line[at] != ' ') )
    {
        at += 1u;
    }

    const uint32_t name_size = at - name;

    // a request that names no string does nothing
    if (name_size == 0u)
    {
        return;
    }

    // the spaces before the value
    while ( (at < _p->size) &&
            (_p->line[at] == ' ') )
    {
        at += 1u;
    }

    // a leading quote, which the value does not keep
    if ( (at < _p->size) &&
         (_p->line[at] == '"') )
    {
        at += 1u;
    }

    struct dj_internal_md_string* string =
        d_internal_md_string_find(_p,
                                  _p->line + name,
                                  name_size);
    const uint32_t                old    = ( (append) &&
                                             (string != NULL) )
                                           ? string->value_size : 0u;
    const uint32_t                size   = old + (_p->size - at);
    char*                         value  = (char*)
        d_internal_md_take(_p->reader,
                           size + 1u,
                           "strings");

    // no room for the string
    if (value == NULL)
    {
        return;
    }

    // .as adds to what the string held
    if (old != 0u)
    {
        memcpy(value,
               string->value,
               (size_t)old);
    }

    memcpy(value + old,
           _p->line + at,
           (size_t)(_p->size - at));

    // a new string, newest first
    if (string == NULL)
    {
        string = (struct dj_internal_md_string*)
            d_internal_md_take(_p->reader,
                               (uint32_t)sizeof(*string),
                               "strings");

        // no room for the string
        if (string == NULL)
        {
            return;
        }

        string->name        = d_internal_md_copy(_p->reader,
                                                 _p->line + name,
                                                 name_size);
        string->name_size   = name_size;
        string->next        = (struct dj_internal_md_string*)_p->reader->strings;
        _p->reader->strings = string;
    }

    string->value      = value;
    string->value_size = size;

    return;
}

/**
 * @brief Removes the strings a .rm names, or renames one for a .rn.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _rename  true for .rn.
 */
static
void
d_internal_md_strings_change(
    struct dj_internal_md_parser* _p,
    bool                          _rename
)
{
    // each name the request gives
    for (uint32_t w = 0u; w < _p->word_count; ++w)
    {
        const struct dj_internal_md_word* word   = &_p->words[w];
        struct dj_internal_md_string*     string =
            d_internal_md_string_find(_p,
                                      _p->line + word->start,
                                      word->end - word->start);

        // a name no string has
        if (string == NULL)
        {
            continue;
        }

        // .rn gives the first its second word's name
        if (_rename)
        {
            // a rename needs the new name
            if (w + 1u < _p->word_count)
            {
                const struct dj_internal_md_word* to = &_p->words[w + 1u];

                string->name      = d_internal_md_copy(_p->reader,
                                                       _p->line + to->start,
                                                       to->end - to->start);
                string->name_size = (string->name != NULL)
                                    ? (to->end - to->start) : 0u;
            }

            return;
        }

        // .rm: the name no longer names it
        string->name_size = 0u;
    }

    return;
}

// D_INTERNAL_MD_DO_*
//   constant: what the reader does for a request: keep it alone (KEEP), set
// or add to a string (STRING), remove or rename one (CHANGE), stop or start
// filling (NOFILL, FILL), pass over its body quietly (IGNORE), or say it is
// not run and pass over what it governs (DEFINE, CONDITION, TABLE,
// EQUATION), or say it alone (SOURCE, CHARACTERS).
#define D_INTERNAL_MD_DO_KEEP        0u
#define D_INTERNAL_MD_DO_STRING      1u
#define D_INTERNAL_MD_DO_CHANGE      2u
#define D_INTERNAL_MD_DO_NOFILL      3u
#define D_INTERNAL_MD_DO_FILL        4u
#define D_INTERNAL_MD_DO_IGNORE      5u
#define D_INTERNAL_MD_DO_DEFINE      6u
#define D_INTERNAL_MD_DO_CONDITION   7u
#define D_INTERNAL_MD_DO_TABLE       8u
#define D_INTERNAL_MD_DO_EQUATION    9u
#define D_INTERNAL_MD_DO_SOURCE      10u
#define D_INTERNAL_MD_DO_CHARACTERS  11u

// dj_internal_md_effect
//   struct: one request the reader does more than keep: its name, and what
// it does.
struct dj_internal_md_effect
{
    const char* name;
    uint8_t     action;
};

// dj_internal_md_effects
//   constant: the requests the reader does more than keep.
static const struct dj_internal_md_effect dj_internal_md_effects[] =
{
    { "EQ",   D_INTERNAL_MD_DO_EQUATION },
    { "TS",   D_INTERNAL_MD_DO_TABLE },
    { "am",   D_INTERNAL_MD_DO_DEFINE },
    { "am1",  D_INTERNAL_MD_DO_DEFINE },
    { "ami",  D_INTERNAL_MD_DO_DEFINE },
    { "ami1", D_INTERNAL_MD_DO_DEFINE },
    { "as",   D_INTERNAL_MD_DO_STRING },
    { "as1",  D_INTERNAL_MD_DO_STRING },
    { "c2",   D_INTERNAL_MD_DO_CHARACTERS },
    { "cc",   D_INTERNAL_MD_DO_CHARACTERS },
    { "de",   D_INTERNAL_MD_DO_DEFINE },
    { "de1",  D_INTERNAL_MD_DO_DEFINE },
    { "dei",  D_INTERNAL_MD_DO_DEFINE },
    { "dei1", D_INTERNAL_MD_DO_DEFINE },
    { "ds",   D_INTERNAL_MD_DO_STRING },
    { "ds1",  D_INTERNAL_MD_DO_STRING },
    { "ec",   D_INTERNAL_MD_DO_CHARACTERS },
    { "el",   D_INTERNAL_MD_DO_CONDITION },
    { "eo",   D_INTERNAL_MD_DO_CHARACTERS },
    { "fi",   D_INTERNAL_MD_DO_FILL },
    { "ie",   D_INTERNAL_MD_DO_CONDITION },
    { "if",   D_INTERNAL_MD_DO_CONDITION },
    { "ig",   D_INTERNAL_MD_DO_IGNORE },
    { "mso",  D_INTERNAL_MD_DO_SOURCE },
    { "nf",   D_INTERNAL_MD_DO_NOFILL },
    { "rm",   D_INTERNAL_MD_DO_CHANGE },
    { "rn",   D_INTERNAL_MD_DO_CHANGE },
    { "so",   D_INTERNAL_MD_DO_SOURCE },
    { "tr",   D_INTERNAL_MD_DO_CHARACTERS }
};

/**
 * @brief What the reader does for a request, by its name.
 *
 * @param[in] _name  the name, as written.
 * @param[in] _size  its bytes.
 * @return D_INTERNAL_MD_DO_*; KEEP for a request it does no more with.
 */
static
uint8_t
d_internal_md_effect_find(
    const char* _name,
    uint32_t    _size
)
{
    // each request the reader does more than keep
    for (size_t i = 0u;
         i < sizeof(dj_internal_md_effects) / sizeof(dj_internal_md_effects[0]);
         ++i)
    {
        // this one
        if (d_internal_md_compare(_name,
                                  _size,
                                  dj_internal_md_effects[i].name) == 0)
        {
            return dj_internal_md_effects[i].action;
        }
    }

    return (uint8_t)D_INTERNAL_MD_DO_KEEP;
}

/**
 * @brief Splits a request's words at spaces and tabs alone, a request
 *        taking no quotes, and adds each as text.
 *
 * @param[in,out] _p      the parser, its line read.
 * @param[in]     _after  one past the request's name.
 */
static
void
d_internal_md_request_words(
    struct dj_internal_md_parser* _p,
    uint32_t                      _after
)
{
    uint32_t at    = _after;
    uint32_t count = 0u;

    // the words, to the line's end
    while (count + 1u < _p->capacity)
    {
        // the spaces between words
        while ( (at < _p->size) &&
                ( (_p->line[at] == ' ') ||
                  (_p->line[at] == '\t') ) )
        {
            at += 1u;
        }

        // the line's end
        if (at >= _p->size)
        {
            break;
        }

        struct dj_internal_md_word* word = &_p->words[count];

        memset(word,
               0,
               sizeof(*word));
        word->start = at;
        word->from  = at;

        // to a space, an escape passed over whole
        while ( (at < _p->size)        &&
                (_p->line[at] != ' ')  &&
                (_p->line[at] != '\t') )
        {
            at += (_p->line[at] == '\\')
                  ? d_internal_md_escape_length(_p->line,
                                                at,
                                                _p->size)
                  : 1u;
        }

        at        = (at < _p->size) ? at : _p->size;
        word->end = at;
        word->to  = at;
        count    += 1u;
        (void)d_internal_md_text(_p,
                                 word,
                                 0u,
                                 0u,
                                 0u);
    }

    _p->word_count = count;

    return;
}

/**
 * @brief Does what a request does, past keeping it: its strings, filling,
 *        and what it governs passed over, each request not run said.
 *
 * @param[in,out] _p       the parser, the request's words read.
 * @param[in]     _name    the request's name in the line.
 * @param[in]     _after   one past it.
 */
static
void
d_internal_md_request_run(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _after
)
{
    const uint8_t action = d_internal_md_effect_find(_p->line + _name,
                                                     _after - _name);

    // what each kind of request does
    switch (action)
    {
        case D_INTERNAL_MD_DO_STRING:
            d_internal_md_strings(_p,
                                  _name,
                                  _after);
            break;
        case D_INTERNAL_MD_DO_CHANGE:
            d_internal_md_strings_change(_p,
                                         _p->line[_name + 1u] == 'n');
            break;
        case D_INTERNAL_MD_DO_NOFILL:
        case D_INTERNAL_MD_DO_FILL:
            _p->nofill = (uint8_t)( (action == D_INTERNAL_MD_DO_NOFILL)
                                    ? 1u : 0u );
            break;
        case D_INTERNAL_MD_DO_IGNORE:
            d_internal_md_skip_to(_p,
                                  ".");
            break;
        case D_INTERNAL_MD_DO_DEFINE:
            d_internal_md_unsupported(_p,
                                      _name,
                                      _after,
                                      "its body is passed over, and a call "
                                      "of it reads as an unknown macro");
            d_internal_md_skip_to(_p,
                                  ".");
            break;
        case D_INTERNAL_MD_DO_CONDITION:
            d_internal_md_unsupported(_p,
                                      _name,
                                      _after,
                                      (_p->line[_name] == 'e')
                                      ? "the .ie it answers is not tested, "
                                        "and its body is passed over"
                                      : "its condition is not tested, and "
                                        "its body is passed over");
            d_internal_md_skip_body(_p,
                                    _after);
            break;
        case D_INTERNAL_MD_DO_TABLE:
        case D_INTERNAL_MD_DO_EQUATION:
            d_internal_md_unsupported(_p,
                                      _name,
                                      _after,
                                      (action == D_INTERNAL_MD_DO_TABLE)
                                      ? "tbl(7) is not read; the table is "
                                        "passed over"
                                      : "eqn(7) is not read; the equation "
                                        "is passed over");
            d_internal_md_skip_to(_p,
                                  (action == D_INTERNAL_MD_DO_TABLE)
                                  ? "TE" : "EN");
            break;
        case D_INTERNAL_MD_DO_SOURCE:
            d_internal_md_unsupported(_p,
                                      _name,
                                      _after,
                                      "the file it names is not read");
            break;
        case D_INTERNAL_MD_DO_CHARACTERS:
            d_internal_md_unsupported(_p,
                                      _name,
                                      _after,
                                      "the page is read on with roff's own "
                                      "characters");
            break;
        default:
            break;
    }

    return;
}

/*
d_internal_md_request
  The element first, its words as they stand; then what the request does:
strings kept, modes set, bodies passed over.
*/
void
d_internal_md_request(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _after
)
{
    struct dj_internal_md_node* node =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                          (uint16_t)D_PARSE_MDOC_MACRO_ROFF,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (node == NULL)
    {
        return;
    }

    node->text   = d_internal_md_copy(_p->reader,
                                      _p->line + _name,
                                      _after - _name);
    node->size   = (node->text != NULL) ? (_after - _name) : 0u;
    node->flags |= D_PARSE_MDOC_FLAG_LINE;
    d_internal_md_request_words(_p,
                                _after);
    d_internal_md_close(_p,
                        _p->size);
    d_internal_md_request_run(_p,
                              _name,
                              _after);

    return;
}
