/*******************************************************************************
* djinterp [parse.man]                                               man_write.c
*
* A page written: definitions for man.h's d_parse_man_write, as mdoc(7), as
* man(7) and as the wiki's Markdown.
*   MDOC. Each section a .Sh, each subsection a .Ss, each paragraph after a
* .Pp, each list a .Bl, a literal block a .Bd -literal, a quote a .Bd
* -ragged -offset indent. A code span is its kind's macro, on a line of its
* own: text a word touches before it is given by .Pf, and the word or the
* punctuation that touches it after follows it on its line, punctuation as
* mdoc's delimiters, a word after Ns. Each sentence starts a line, as
* mdoc(7) asks. A page read from mdoc is written as it was read.
*   MAN. The same, in man(7)'s macros: .TH, .SH, .SS, .PP, .IP and .TP, .RS
* and .RE, .UR and .UE, a kind's font by \fB and \fI.
*   THE WIKI. CommonMark: a section a heading of level 2, a subsection of
* level 3; a tagged list a list of its heads, each with its body below it; a
* code span as a code span.
*   TEXT. Roff's backslash is \e, a line that would begin with a dot or an
* apostrophe begins with \&, and a character past ASCII is \[uXXXX]. The
* wiki's text escapes what CommonMark would read as markup.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man_write.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // corresponding header
// std
#include <string.h>  // memchr, memcmp, memcpy, strchr, strlen
// djinterp
#include "./man_internal.h"  // the page

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  OUTPUT
//==============================================================================

// D_INTERNAL_MAN_PREFIX_MAX
//   constant: the most bytes of the wiki's line prefix: its nesting's
// indentation and quote marks.
#define D_INTERNAL_MAN_PREFIX_MAX  256u

// dj_internal_man_writer
//   struct: a page being written: the page, where its bytes go, whether
// every byte was taken, whether a line is open and how long it is, whether a
// space is held until a word follows it on its line, how much of the next
// text a macro's line took already, and, for the wiki, the
// prefix each line takes and the marker the next line takes in place of its
// last part.
struct dj_internal_man_writer
{
    const struct dj_parse_man_page* page;
    dj_parse_man_out                out;
    void*                           ctx;
    char                            prefix[D_INTERNAL_MAN_PREFIX_MAX];
    uint32_t                        prefix_size;
    char                            marker[16];
    uint32_t                        marker_size;
    uint32_t                        column;
    uint32_t                        skip;
    uint8_t                         ok;
    uint8_t                         open;
    uint8_t                         blank;
    uint8_t                         space;
};

/**
 * @brief Hands bytes to the output, once nothing has failed.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   their count.
 */
static
void
d_internal_man_put(
    struct dj_internal_man_writer* _w,
    const char*                    _bytes,
    size_t                         _size
)
{
    uint32_t columns = 0u;
    size_t   i       = 0u;

    // nothing more once the output refused
    if ( (_w->ok == 0u) ||
         (_size == 0u) )
    {
        return;
    }

    // the wiki's prefix before a line's first byte
    if ( (_w->open == 0u) &&
         (_bytes[0] != '\n') )
    {
        if ( (_w->prefix_size > _w->marker_size) &&
             (!_w->out(_w->ctx,
                       _w->prefix,
                       (size_t)(_w->prefix_size - _w->marker_size))) )
        {
            _w->ok = 0u;

            return;
        }

        if ( (_w->marker_size != 0u) &&
             (!_w->out(_w->ctx,
                       _w->marker,
                       (size_t)_w->marker_size)) )
        {
            _w->ok = 0u;

            return;
        }

        _w->marker_size = 0u;
    }

    // a held space, now that something follows it on its line
    if ( (_w->space != 0u) &&
         (_bytes[0] != '\n') )
    {
        _w->space   = 0u;
        _w->column += 1u;

        if (!_w->out(_w->ctx,
                     " ",
                     1u))
        {
            _w->ok = 0u;

            return;
        }
    }

    if (!_w->out(_w->ctx,
                 _bytes,
                 _size))
    {
        _w->ok = 0u;

        return;
    }

    // the columns the bytes fill: a character's bytes after its first fill
    // none
    for (i = 0u; i < _size; ++i)
    {
        columns += ( ((unsigned char)_bytes[i] & 0xC0u) != 0x80u ) ? 1u : 0u;
    }

    _w->open   = (uint8_t)((_bytes[_size - 1u] != '\n') ? 1u : 0u);
    _w->blank  = 0u;
    _w->column = (_w->open != 0u) ? _w->column + columns : 0u;

    return;
}

/**
 * @brief Hands a NUL-terminated string to the output.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _text  the string.
 */
static
void
d_internal_man_puts(
    struct dj_internal_man_writer* _w,
    const char*                    _text
)
{
    d_internal_man_put(_w,
                       _text,
                       strlen(_text));

    return;
}

/**
 * @brief Ends the open line, if one is open.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_end_line(
    struct dj_internal_man_writer* _w
)
{
    // a held space goes with the line
    _w->space = 0u;

    // a line to end
    if (_w->open != 0u)
    {
        d_internal_man_put(_w,
                           "\n",
                           1u);
    }

    return;
}

// D_INTERNAL_MAN_WIDTH
//   constant: the columns a written line keeps within, where its words let
// it, a character a column: mandoc(1) asks no more of a page's lines.
#define D_INTERNAL_MAN_WIDTH  80u

/**
 * @brief Ends the line at its held space where what follows the space would
 *        carry the line past D_INTERNAL_MAN_WIDTH columns.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _width  the bytes of what follows.
 */
static
void
d_internal_man_fit(
    struct dj_internal_man_writer* _w,
    uint32_t                       _width
)
{
    // a held space, and too little room after it, the wiki's prefix counted
    if ( (_w->space != 0u) &&
         (_w->prefix_size + _w->column + 1u + _width > D_INTERNAL_MAN_WIDTH) )
    {
        d_internal_man_end_line(_w);
    }

    return;
}

/**
 * @brief How many bytes the word at a position of a text has, to its next
 *        space or line's end.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    the word's first byte.
 * @return its bytes.
 */
static
uint32_t
d_internal_man_word(
    const char* _text,
    uint32_t    _size,
    uint32_t    _at
)
{
    uint32_t end = _at;

    while ( (end < _size)        &&
            (_text[end] != ' ')  &&
            (_text[end] != '\n') )
    {
        ++end;
    }

    return end - _at;
}

/**
 * @brief Decodes one UTF-8 character.
 *
 * @param[in]  _text  the text, at the character's first byte.
 * @param[in]  _size  the bytes left.
 * @param[out] _cp    the code point; U+FFFD for bytes that are no UTF-8.
 * @return the character's bytes, at least 1.
 */
static
uint32_t
d_internal_man_utf8(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _cp
)
{
    const unsigned char c     = (unsigned char)_text[0];
    uint32_t            need  = 0u;
    uint32_t            value = 0u;
    uint32_t            i     = 1u;

    // the lead byte's length and bits
    if (c < 0x80u)
    {
        *_cp = c;

        return 1u;
    }
    else if ((c & 0xE0u) == 0xC0u)
    {
        need  = 2u;
        value = c & 0x1Fu;
    }
    else if ((c & 0xF0u) == 0xE0u)
    {
        need  = 3u;
        value = c & 0x0Fu;
    }
    else if ((c & 0xF8u) == 0xF0u)
    {
        need  = 4u;
        value = c & 0x07u;
    }

    // no lead byte, or too few continuations
    if ( (need == 0u) ||
         (need > _size) )
    {
        *_cp = 0xFFFDu;

        return 1u;
    }

    for (i = 1u; i < need; ++i)
    {
        const unsigned char next = (unsigned char)_text[i];

        if ((next & 0xC0u) != 0x80u)
        {
            *_cp = 0xFFFDu;

            return 1u;
        }

        value = (value << 6) | (next & 0x3Fu);
    }

    *_cp = value;

    return need;
}

/**
 * @brief Writes a code point as roff's \[uXXXX].
 *
 * @param[in,out] _w   the writer.
 * @param[in]     _cp  the code point.
 */
static
void
d_internal_man_roff_cp(
    struct dj_internal_man_writer* _w,
    uint32_t                       _cp
)
{
    static const char hex[]  = "0123456789ABCDEF";
    char              out[12];  // filled before it is read
    uint32_t          used   = 0u;
    uint32_t          digits = (_cp > 0xFFFFu) ? 5u : 4u;
    uint32_t          i      = 0u;

    // a code point past five digits' reach has six
    if (_cp > 0xFFFFFu)
    {
        digits = 6u;
    }

    out[used++] = '\\';
    out[used++] = '[';
    out[used++] = 'u';

    for (i = digits; i > 0u; --i)
    {
        out[used++] = hex[(_cp >> ((i - 1u) * 4u)) & 0xFu];
    }

    out[used++] = ']';
    d_internal_man_put(_w,
                       out,
                       (size_t)used);

    return;
}


//==============================================================================
// 2.  ROFF TEXT
//==============================================================================

// D_INTERNAL_MAN_ROFF_SENTENCES
//   constant: a text line ends after each sentence, as mdoc(7) asks.
#define D_INTERNAL_MAN_ROFF_SENTENCES  0x01u
// D_INTERNAL_MAN_ROFF_ARGUMENT
//   constant: text is a macro's argument: a double quote is \(dq.
#define D_INTERNAL_MAN_ROFF_ARGUMENT   0x02u
// D_INTERNAL_MAN_ROFF_MINUS
//   constant: a hyphen is roff's minus, \-, as an option's is.
#define D_INTERNAL_MAN_ROFF_MINUS      0x04u

/**
 * @brief Whether a space in text for roff ends a sentence, where sentences
 *        are asked for: after a period, a question mark or an exclamation
 *        mark, before a capital.
 *
 * @param[in] _text   the text.
 * @param[in] _size   its bytes.
 * @param[in] _at     where the space stands.
 * @param[in] _flags  D_INTERNAL_MAN_ROFF_* bits.
 * @return true where it does.
 */
static
bool
d_internal_man_sentence_end(
    const char* _text,
    uint32_t    _size,
    uint32_t    _at,
    unsigned    _flags
)
{
    return ( ((_flags & D_INTERNAL_MAN_ROFF_SENTENCES) != 0u)  &&
             (_at > 0u)                                        &&
             ( (_text[_at - 1u] == '.')  ||
               (_text[_at - 1u] == '?')  ||
               (_text[_at - 1u] == '!') )                      &&
             (_at + 1u < _size)                                &&
             (_text[_at + 1u] >= 'A')                          &&
             (_text[_at + 1u] <= 'Z') );
}

/**
 * @brief Writes one character of text for roff, escaped where roff reads
 *        it otherwise: a dot or an apostrophe beginning a line, a
 *        backslash, a double quote in an argument, a hyphen that is a
 *        minus, a character past ASCII.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _text   the text.
 * @param[in]     _size   its bytes.
 * @param[in]     _at     where the character begins.
 * @param[in]     _flags  D_INTERNAL_MAN_ROFF_* bits.
 * @return the character's bytes, at least 1.
 */
static
uint32_t
d_internal_man_roff_char(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size,
    uint32_t                       _at,
    unsigned                       _flags
)
{
    const char c    = _text[_at];
    uint32_t   cp   = 0u;
    uint32_t   used = 1u;

    // a dot or an apostrophe at a line's start would be a request
    if ( ( (c == '.') ||
           (c == '\'') ) &&
         (_w->open == 0u) )
    {
        d_internal_man_put(_w,
                           "\\&",
                           2u);
    }

    if (c == '\\')
    {
        d_internal_man_put(_w,
                           "\\e",
                           2u);
    }
    else if ( (c == '"') &&
              ((_flags & D_INTERNAL_MAN_ROFF_ARGUMENT) != 0u) )
    {
        d_internal_man_put(_w,
                           "\\(dq",
                           4u);
    }
    else if ( (c == '-') &&
              ((_flags & D_INTERNAL_MAN_ROFF_MINUS) != 0u) )
    {
        d_internal_man_put(_w,
                           "\\-",
                           2u);
    }
    // past ASCII: roff's escape for the code point
    else if ((unsigned char)c >= 0x80u)
    {
        used = d_internal_man_utf8(_text + _at,
                                   _size - _at,
                                   &cp);
        d_internal_man_roff_cp(_w,
                               cp);
    }
    else
    {
        d_internal_man_put(_w,
                           &_text[_at],
                           1u);
    }

    return used;
}

/**
 * @brief Writes text for roff: its backslashes, its line-leading dots and
 *        apostrophes, its characters past ASCII escaped; a line ended after
 *        each sentence where asked, and no line begun with a space.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _text   the text.
 * @param[in]     _size   its bytes.
 * @param[in]     _flags  D_INTERNAL_MAN_ROFF_* bits.
 */
static
void
d_internal_man_roff(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size,
    unsigned                       _flags
)
{
    uint32_t i = 0u;

    while (i < _size)
    {
        const char c = _text[i];

        // no line begins with a space, which would break it
        if ( ( (c == ' ') ||
               (c == '\n') )   &&
             (_w->open == 0u)  &&
             ((_flags & D_INTERNAL_MAN_ROFF_ARGUMENT) == 0u) )
        {
            ++i;

            continue;
        }

        // a space in text is held until a word follows it, so no line ends
        // with one; past 64 columns, it ends the line instead
        if ( (c == ' ')                                       &&
             ((_flags & D_INTERNAL_MAN_ROFF_ARGUMENT) == 0u)  &&
             (!d_internal_man_sentence_end(_text,
                                           _size,
                                           i,
                                           _flags)) )
        {
            if (_w->column >= 64u)
            {
                d_internal_man_end_line(_w);
            }
            else
            {
                _w->space = 1u;
            }

            ++i;

            continue;
        }

        // a sentence's end ends its line
        if ( (c == ' ') &&
             (d_internal_man_sentence_end(_text,
                                          _size,
                                          i,
                                          _flags)) )
        {
            d_internal_man_end_line(_w);
            ++i;

            continue;
        }

        // a soft break is a new line, which roff fills
        if (c == '\n')
        {
            d_internal_man_end_line(_w);
            ++i;

            continue;
        }

        // a word after a held space: on this line where it fits, its
        // escapes counted at a byte each more
        if ( (_w->space != 0u) &&
             ((_flags & D_INTERNAL_MAN_ROFF_ARGUMENT) == 0u) )
        {
            const uint32_t word = d_internal_man_word(_text,
                                                      _size,
                                                      i);

            d_internal_man_fit(_w,
                               word + (word / 8u));
        }

        i += d_internal_man_roff_char(_w,
                                      _text,
                                      _size,
                                      i,
                                      _flags);
    }

    return;
}

/**
 * @brief Whether a word is all mdoc delimiters: . , : ; ? ! ) ] and ( [.
 *
 * @param[in] _text  the word.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_delimiters(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 0u;

    // an empty word is none
    if (_size == 0u)
    {
        return false;
    }

    for (i = 0u; i < _size; ++i)
    {
        if (strchr(".,:;?!)]([",
                   _text[i]) == NULL)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Writes one macro argument: quoted where it holds a space or is
 *        empty, escaped as roff text, and kept from being read as a macro's
 *        name or as a delimiter where it would be.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _text   the argument.
 * @param[in]     _size   its bytes.
 * @param[in]     _flags  D_INTERNAL_MAN_ROFF_* bits besides ARGUMENT.
 */
static
void
d_internal_man_arg(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size,
    unsigned                       _flags
)
{
    const bool quote = ( (_size == 0u) ||
                         (memchr(_text,
                                 ' ',
                                 (size_t)_size) != NULL) );

    d_internal_man_put(_w,
                       " ",
                       1u);

    // a word mdoc would read as a macro's name, or as a delimiter
    if ( ( (_size >= 2u)      &&
           (_size <= 3u)      &&
           (_text[0] >= 'A')  &&
           (_text[0] <= 'Z')  &&
           (_text[1] >= 'a')  &&
           (_text[1] <= 'z') ) ||
         (d_internal_man_delimiters(_text,
                                    _size)) )
    {
        d_internal_man_put(_w,
                           "\\&",
                           2u);
    }

    if (quote)
    {
        d_internal_man_put(_w,
                           "\"",
                           1u);
    }

    d_internal_man_roff(_w,
                        _text,
                        _size,
                        _flags | D_INTERNAL_MAN_ROFF_ARGUMENT);

    if (quote)
    {
        d_internal_man_put(_w,
                           "\"",
                           1u);
    }

    return;
}

/**
 * @brief How many bytes of an option's span are its name: those before its
 *        = or [=, or all of them where it has neither. A bracket that no =
 *        follows is the name's own.
 *
 * @param[in] _text  the span: "-o", "--output=FILE", "--color[=WHEN]".
 * @param[in] _size  its bytes.
 * @return the name's bytes.
 */
static
uint32_t
d_internal_man_option_name(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t name = 0u;

    while ( (name < _size)        &&
            (_text[name] != '=')  &&
            ( (_text[name] != '[')  ||
              (name + 1u >= _size)  ||
              (_text[name + 1u] != '=') ) )
    {
        ++name;
    }

    return name;
}


//==============================================================================
// 3.  MDOC
//==============================================================================

/**
 * @brief Writes an option's span as mdoc's macros on the line open: Fl and
 *        its name, a value after = as Ar for a placeholder or Cm for a
 *        value, an optional one in Op.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _text  the span: "-o", "--output=FILE", "--color[=WHEN]".
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_man_mdoc_opt(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size
)
{
    const uint32_t name     = d_internal_man_option_name(_text,
                                                         _size);
    uint32_t       i        = 0u;
    bool           optional = false;

    d_internal_man_puts(_w,
                        "Fl");
    d_internal_man_arg(_w,
                       _text + 1u,
                       (name > 0u) ? name - 1u : 0u,
                       D_INTERNAL_MAN_ROFF_MINUS);

    // no value
    if (name >= _size)
    {
        return;
    }

    optional = (_text[name] == '[');
    i        = name + (optional ? 2u : 1u);

    // the value, its brackets' close left off
    {
        uint32_t   end   = (optional && (_text[_size - 1u] == ']'))
                           ? _size - 1u
                           : _size;
        const bool upper = ( (i < end)          &&
                             (_text[i] >= 'A')  &&
                             (_text[i] <= 'Z') );

        d_internal_man_puts(_w,
                            optional ? " Ns Op = Ns " : " Ns = Ns ");
        d_internal_man_puts(_w,
                            upper ? "Ar" : "Cm");
        d_internal_man_arg(_w,
                           _text + i,
                           end - i,
                           0u);
    }

    return;
}

/**
 * @brief Writes a code span's macro and arguments on the line open.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _kind  enum dj_parse_man_kind.
 * @param[in]     _text  the span.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_man_mdoc_code(
    struct dj_internal_man_writer* _w,
    uint8_t                        _kind,
    const char*                    _text,
    uint32_t                       _size
)
{
    static const char* const macros[] =
    {
        "Li",  // plain
        "Fl",  // opt
        "Va",  // set
        "Ev",  // env
        "Cm",  // cmd
        "Pa",  // file
        "Ar",  // arg
        "Va",  // djin
        "Cm",  // val
        "Li"   // lit
    };
    uint32_t start = 0u;
    uint32_t i     = 0u;

    // an option has its own form
    if (_kind == (uint8_t)D_PARSE_MAN_KIND_OPT)
    {
        d_internal_man_mdoc_opt(_w,
                                _text,
                                _size);

        return;
    }

    // a setting with a value: the name, =, the value
    if ( (_kind == (uint8_t)D_PARSE_MAN_KIND_SET) &&
         (memchr(_text,
                 '=',
                 (size_t)_size) != NULL) )
    {
        const uint32_t equals = (uint32_t)((const char*)memchr(_text,
                                                               '=',
                                                               (size_t)_size)
                                           - _text);

        d_internal_man_puts(_w,
                            "Va");
        d_internal_man_arg(_w,
                           _text,
                           equals,
                           0u);
        d_internal_man_puts(_w,
                            " Ns = Ns Cm");
        d_internal_man_arg(_w,
                           _text + equals + 1u,
                           _size - equals - 1u,
                           0u);

        return;
    }

    d_internal_man_puts(_w,
                        macros[(_kind <= (uint8_t)D_PARSE_MAN_KIND_LIT)
                               ? _kind
                               : 0u]);

    // a command path: each word an argument
    if (_kind == (uint8_t)D_PARSE_MAN_KIND_CMD)
    {
        for (i = 0u; i <= _size; ++i)
        {
            if ( (i == _size) ||
                 (_text[i] == ' ') )
            {
                if (i > start)
                {
                    d_internal_man_arg(_w,
                                       _text + start,
                                       i - start,
                                       0u);
                }

                start = i + 1u;
            }
        }

        return;
    }

    d_internal_man_arg(_w,
                       _text,
                       _size,
                       0u);

    return;
}

/**
 * @brief Writes an inline's text, run together, as the words of a macro's
 *        arguments: emphasis's, strong emphasis's, a link's.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the inline.
 */
static
void
d_internal_man_mdoc_words(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = page->nodes[_node].first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node  = &page->nodes[at];
        const char*                          text  = page->text + node->text;
        uint32_t                             start = 0u;
        uint32_t                             i     = 0u;

        // a nested inline's words, and a break's space
        if ( (node->type != (uint8_t)D_PARSE_MAN_NODE_TEXT) &&
             (node->type != (uint8_t)D_PARSE_MAN_NODE_CODE) )
        {
            d_internal_man_mdoc_words(_w,
                                      at);
            at = node->next;

            continue;
        }

        // each word of a text an argument
        for (i = 0u; i <= node->size; ++i)
        {
            if ( (i == node->size)  ||
                 (text[i] == ' ')   ||
                 (text[i] == '\n') )
            {
                if (i > start)
                {
                    d_internal_man_arg(_w,
                                       text + start,
                                       i - start,
                                       0u);
                }

                start = i + 1u;
            }
        }

        at = node->next;
    }

    return;
}

/**
 * @brief Writes an inline that is a macro, on the line open: a code span, a
 *        cross-reference, emphasis, a link.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the inline.
 */
static
void
d_internal_man_mdoc_macro(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_node];
    const char*                          text = page->text + node->text;

    switch (node->type)
    {
        case D_PARSE_MAN_NODE_CODE:
            d_internal_man_mdoc_code(_w,
                                     node->kind,
                                     text,
                                     node->size);
            break;

        case D_PARSE_MAN_NODE_XREF:
            d_internal_man_puts(_w,
                                "Xr");
            d_internal_man_arg(_w,
                               text,
                               node->size,
                               0u);
            d_internal_man_arg(_w,
                               page->text + node->info,
                               node->info_size,
                               0u);
            break;

        case D_PARSE_MAN_NODE_EMPH:
            d_internal_man_puts(_w,
                                "Em");
            d_internal_man_mdoc_words(_w,
                                      _node);
            break;

        case D_PARSE_MAN_NODE_STRONG:
            d_internal_man_puts(_w,
                                "Sy");
            d_internal_man_mdoc_words(_w,
                                      _node);
            break;

        case D_PARSE_MAN_NODE_LINK:
            // an address as Mt, mailto: left off
            if ((node->flags & D_PARSE_MAN_FLAG_EMAIL) != 0u)
            {
                const uint32_t skip = ( (node->size > 7u) &&
                                        (memcmp(text,
                                                "mailto:",
                                                7u) == 0) )
                                      ? 7u
                                      : 0u;

                d_internal_man_puts(_w,
                                    "Mt");
                d_internal_man_arg(_w,
                                   text + skip,
                                   node->size - skip,
                                   0u);

                break;
            }

            d_internal_man_puts(_w,
                                "Lk");
            d_internal_man_arg(_w,
                               text,
                               node->size,
                               0u);
            d_internal_man_mdoc_words(_w,
                                      _node);
            break;

        default:
            break;
    }

    return;
}

/**
 * @brief Whether an inline is written as a macro.
 *
 * @param[in] _type  enum dj_parse_man_node.
 * @return true where it is.
 */
static
bool
d_internal_man_is_macro(
    uint8_t _type
)
{
    return ( (_type == (uint8_t)D_PARSE_MAN_NODE_CODE)    ||
             (_type == (uint8_t)D_PARSE_MAN_NODE_XREF)    ||
             (_type == (uint8_t)D_PARSE_MAN_NODE_EMPH)    ||
             (_type == (uint8_t)D_PARSE_MAN_NODE_STRONG)  ||
             (_type == (uint8_t)D_PARSE_MAN_NODE_LINK) );
}

/**
 * @brief How many bytes at a text's end are one word, touching what comes
 *        after it.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the word's bytes.
 */
static
uint32_t
d_internal_man_tail_word(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t n = 0u;

    while ( (n < _size)                     &&
            (_text[_size - n - 1u] != ' ')  &&
            (_text[_size - n - 1u] != '\n') )
    {
        ++n;
    }

    return n;
}

/**
 * @brief How many bytes at a text's start are one word, touching what comes
 *        before it.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the word's bytes.
 */
static
uint32_t
d_internal_man_head_word(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t n = 0u;

    while ( (n < _size)        &&
            (_text[n] != ' ')  &&
            (_text[n] != '\n') )
    {
        ++n;
    }

    return n;
}

/**
 * @brief Writes a text inline in mdoc: all of it but its last word where a
 *        macro after it touches that word, which goes before the macro on
 *        a .Pf line.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the text.
 * @param[in]     _skip  the bytes at its start that a macro before it took.
 * @return true where a .Pf line was opened for the macro after.
 */
static
bool
d_internal_man_mdoc_text(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node,
    uint32_t                       _skip
)
{
    const struct dj_parse_man_page*      page  = _w->page;
    const struct dj_parse_man_page_node* node  = &page->nodes[_node];
    const char*                          text  = page->text + node->text;
    const uint32_t                       next  = node->next;
    uint32_t                             keep  = node->size - _skip;
    uint32_t                             touch = 0u;

    if ( (next != D_PARSE_MAN_NO_NODE) &&
         (d_internal_man_is_macro(page->nodes[next].type)) )
    {
        touch = d_internal_man_tail_word(text + _skip,
                                         keep);
    }

    d_internal_man_roff(_w,
                        text + _skip,
                        keep - touch,
                        D_INTERNAL_MAN_ROFF_SENTENCES);

    // the touching word goes with the macro, by Pf
    if (touch != 0u)
    {
        d_internal_man_end_line(_w);
        d_internal_man_puts(_w,
                            ".Pf");
        d_internal_man_arg(_w,
                           text + node->size - touch,
                           touch,
                           0u);
        d_internal_man_put(_w,
                           " ",
                           1u);
    }

    return (touch != 0u);
}

/**
 * @brief Writes on a macro's line what touches the macro after it:
 *        punctuation, each a delimiter; a word, after Ns; another macro,
 *        after Ns, and what touches that one in turn.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _macro  the macro written last.
 * @param[out]    _skip   receives the bytes of the text after that went on
 *                        the line; left as it is where none did.
 * @return the last macro written on the line.
 */
static
uint32_t
d_internal_man_mdoc_after(
    struct dj_internal_man_writer* _w,
    uint32_t                       _macro,
    uint32_t*                      _skip
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        last = _macro;

    while (page->nodes[last].next != D_PARSE_MAN_NO_NODE)
    {
        const uint32_t                       at   = page->nodes[last].next;
        const struct dj_parse_man_page_node* next = &page->nodes[at];

        if (next->type == (uint8_t)D_PARSE_MAN_NODE_TEXT)
        {
            const char*    ntext = page->text + next->text;
            const uint32_t word  = d_internal_man_head_word(ntext,
                                                            next->size);
            uint32_t       i     = 0u;

            // nothing touches it
            if (word == 0u)
            {
                break;
            }

            // punctuation, each a delimiter; a word after Ns
            if (d_internal_man_delimiters(ntext,
                                          word))
            {
                for (i = 0u; i < word; ++i)
                {
                    d_internal_man_put(_w,
                                       " ",
                                       1u);
                    d_internal_man_put(_w,
                                       ntext + i,
                                       1u);
                }
            }
            else
            {
                d_internal_man_puts(_w,
                                    " Ns");
                d_internal_man_arg(_w,
                                   ntext,
                                   word,
                                   0u);
            }

            *_skip = word;

            break;
        }

        // another macro touching it
        if (d_internal_man_is_macro(next->type))
        {
            d_internal_man_puts(_w,
                                " Ns ");
            d_internal_man_mdoc_macro(_w,
                                      at);
            last = at;

            continue;
        }

        break;
    }

    return last;
}

/**
 * @brief Writes a run of inlines as mdoc: text on text lines, each macro on
 *        a line of its own, with what touches it on either side.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _first  the first inline.
 */
static
void
d_internal_man_mdoc_inlines(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = _first;
    uint32_t                        skip = 0u;
    bool                            pf   = false;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node = &page->nodes[at];

        // text: all of it but a word a macro after it touches
        if (node->type == (uint8_t)D_PARSE_MAN_NODE_TEXT)
        {
            pf   = d_internal_man_mdoc_text(_w,
                                            at,
                                            skip);
            skip = 0u;
            at   = node->next;

            continue;
        }

        // a break
        if (node->type == (uint8_t)D_PARSE_MAN_NODE_SOFTBREAK)
        {
            d_internal_man_end_line(_w);
            at = node->next;

            continue;
        }

        if (node->type == (uint8_t)D_PARSE_MAN_NODE_LINEBREAK)
        {
            d_internal_man_end_line(_w);
            d_internal_man_puts(_w,
                                ".br\n");
            at = node->next;

            continue;
        }

        // a macro, on its own line unless a Pf opened it
        if (!pf)
        {
            d_internal_man_end_line(_w);
            d_internal_man_puts(_w,
                                ".");
        }

        pf = false;

        d_internal_man_mdoc_macro(_w,
                                  at);

        // what touches it after: punctuation, a word, another macro
        at = d_internal_man_mdoc_after(_w,
                                       at,
                                       &skip);
        d_internal_man_end_line(_w);

        // past every macro that wrote
        at = page->nodes[at].next;
    }

    d_internal_man_end_line(_w);

    return;
}

/**
 * @brief Writes one word of a heading's text in mdoc: punctuation as mdoc's
 *        delimiters, bare; any other word as No's argument.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _word  the word.
 * @param[in]     _size  its bytes, at least 1.
 */
static
void
d_internal_man_mdoc_head_word(
    struct dj_internal_man_writer* _w,
    const char*                    _word,
    uint32_t                       _size
)
{
    uint32_t j = 0u;

    // punctuation is mdoc's delimiters, written bare
    if (d_internal_man_delimiters(_word,
                                  _size))
    {
        for (j = 0u; j < _size; ++j)
        {
            d_internal_man_put(_w,
                               " ",
                               1u);
            d_internal_man_put(_w,
                               _word + j,
                               1u);
        }
    }
    else
    {
        d_internal_man_puts(_w,
                            " No");
        d_internal_man_arg(_w,
                           _word,
                           _size,
                           0u);
    }

    return;
}

/**
 * @brief Writes a text inline of a heading in mdoc: each word an argument,
 *        the first after Ns where it touches what was before it.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _node   the text.
 * @param[in]     _space  whether a space ended what was before it.
 * @return whether a space, or an opening bracket, ends the text.
 */
static
bool
d_internal_man_mdoc_head_text(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node,
    bool                           _space
)
{
    const struct dj_parse_man_page_node* node  = &_w->page->nodes[_node];
    const char*                          text  = _w->page->text + node->text;
    uint32_t                             start = 0u;
    uint32_t                             i     = 0u;

    for (i = 0u; i <= node->size; ++i)
    {
        if ( (i != node->size) &&
             (text[i] != ' ') )
        {
            continue;
        }

        // a word touching what was before it
        if ( (i > start)    &&
             (start == 0u)  &&
             (!_space)      &&
             (!d_internal_man_delimiters(text,
                                         i)) )
        {
            d_internal_man_puts(_w,
                                " Ns");
        }

        if (i > start)
        {
            d_internal_man_mdoc_head_word(_w,
                                          text + start,
                                          i - start);
        }

        start = i + 1u;
    }

    return ( (node->size != 0u) &&
             ( (text[node->size - 1u] == ' ')  ||
               (text[node->size - 1u] == '(')  ||
               (text[node->size - 1u] == '[') ) );
}

/**
 * @brief Writes a run of inlines on one macro line, as a tag's head: each
 *        word of text an argument, each macro after its name.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _first  the first inline.
 */
static
void
d_internal_man_mdoc_head(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
)
{
    const struct dj_parse_man_page* page  = _w->page;
    uint32_t                        at    = _first;
    bool                            space = true;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node = &page->nodes[at];

        // text: each word an argument; one touching a macro after Ns
        if (node->type == (uint8_t)D_PARSE_MAN_NODE_TEXT)
        {
            space = d_internal_man_mdoc_head_text(_w,
                                                  at,
                                                  space);
            at    = node->next;

            continue;
        }

        // a macro, Ns where it touches the text before it
        if ( (!space) &&
             (at != _first) )
        {
            d_internal_man_puts(_w,
                                " Ns");
        }

        d_internal_man_put(_w,
                           " ",
                           1u);
        d_internal_man_mdoc_macro(_w,
                                  at);
        space = false;
        at    = node->next;
    }

    d_internal_man_end_line(_w);

    return;
}

static
void
d_internal_man_mdoc_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first,
    bool                           _lead
);

/**
 * @brief Writes a synopsis line's option as mdoc: Fl, in Op where it is
 *        optional, and its value after = or beside it.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _part  the option, a part of the line.
 */
static
void
d_internal_man_mdoc_syn_option(
    struct dj_internal_man_writer* _w,
    uint32_t                       _part
)
{
    const struct dj_parse_man_page*      page     = _w->page;
    const struct dj_parse_man_page_node* node     = &page->nodes[_part];
    const char*                          text     = page->text + node->text;
    const bool                           optional =
        ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL) != 0u);
    const bool                           upper    =
        ( (node->info_size != 0u)          &&
          (page->text[node->info] >= 'A')  &&
          (page->text[node->info] <= 'Z') );

    d_internal_man_puts(_w,
                        optional ? ".Op Fl" : ".Fl");
    d_internal_man_arg(_w,
                       text + 1u,
                       (node->size > 0u) ? node->size - 1u : 0u,
                       D_INTERNAL_MAN_ROFF_MINUS);

    // its value: after = where optional or so written, else
    // beside it
    if (node->info_size != 0u)
    {
        d_internal_man_puts(
            _w,
            ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL_VALUE) != 0u)
            ? " Ns Oo = Ns "
            : ( ((node->flags & D_PARSE_MAN_FLAG_EQUALS) != 0u)
                ? " Ns = Ns "
                : " " ));
        d_internal_man_puts(_w,
                            upper ? "Ar" : "Cm");
        d_internal_man_arg(_w,
                           page->text + node->info,
                           node->info_size,
                           0u);

        if ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL_VALUE) != 0u)
        {
            d_internal_man_puts(_w,
                                " Oc");
        }
    }

    d_internal_man_end_line(_w);

    return;
}

/**
 * @brief Writes a synopsis line: the command's name with Nm and its path's
 *        words with Cm, each option with Fl in Op where optional, each
 *        argument with Ar.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _line  the SYNOPSIS node.
 */
static
void
d_internal_man_mdoc_synopsis(
    struct dj_internal_man_writer* _w,
    uint32_t                       _line
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = page->nodes[_line].first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node     = &page->nodes[at];
        const char*                          text     = page->text + node->text;
        const bool                           optional =
            ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL) != 0u);

        switch (node->type)
        {
            case D_PARSE_MAN_NODE_SYN_NAME:
            {
                const uint32_t space = (uint32_t)
                    ( (memchr(text,
                              ' ',
                              (size_t)node->size) != NULL)
                      ? (uint32_t)((const char*)memchr(text,
                                                       ' ',
                                                       (size_t)node->size)
                                   - text)
                      : node->size );

                d_internal_man_puts(_w,
                                    ".Nm");
                d_internal_man_arg(_w,
                                   text,
                                   space,
                                   0u);
                d_internal_man_end_line(_w);

                // the path's other words
                if (space < node->size)
                {
                    d_internal_man_puts(_w,
                                        ".");
                    d_internal_man_mdoc_code(_w,
                                             (uint8_t)D_PARSE_MAN_KIND_CMD,
                                             text + space + 1u,
                                             node->size - space - 1u);
                    d_internal_man_end_line(_w);
                }

                break;
            }

            case D_PARSE_MAN_NODE_SYN_OPTION:
                d_internal_man_mdoc_syn_option(_w,
                                               at);
                break;

            case D_PARSE_MAN_NODE_SYN_ARG:
                d_internal_man_puts(_w,
                                    optional ? ".Op Ar" : ".Ar");
                d_internal_man_arg(_w,
                                   text,
                                   node->size,
                                   0u);

                if ((node->flags & D_PARSE_MAN_FLAG_REPEATS) != 0u)
                {
                    d_internal_man_puts(_w,
                                        " ...");
                }

                d_internal_man_end_line(_w);

                break;

            default:
                break;
        }

        at = node->next;
    }

    return;
}

static
void
d_internal_man_mdoc_block(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block,
    bool                           _lead
);

/**
 * @brief Writes a quote as mdoc: each run of its blocks in a display held
 *        in by its depth, a quote inside it closing the display before it and
 *        opening another after it, since displays do not nest portably.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _quote  the QUOTE.
 * @param[in]     _depth  how many quotes it is inside, itself among them.
 */
static
void
d_internal_man_mdoc_quote(
    struct dj_internal_man_writer* _w,
    uint32_t                       _quote,
    uint32_t                       _depth
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = page->nodes[_quote].first;
    bool                            open = false;
    bool                            lead = true;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        // a quote inside: this display closed, that one written deeper
        if (page->nodes[at].type == (uint8_t)D_PARSE_MAN_NODE_QUOTE)
        {
            if (open)
            {
                d_internal_man_puts(_w,
                                    ".Ed\n");
                open = false;
            }

            d_internal_man_mdoc_quote(_w,
                                      at,
                                      _depth + 1u);
            at = page->nodes[at].next;

            continue;
        }

        // a display for this run, held in by the depth
        if (!open)
        {
            d_internal_man_puts(_w,
                                (_depth == 1u)
                                ? ".Bd -ragged -offset indent\n"
                                : ".Bd -ragged -offset indent-two\n");
            open = true;
            lead = true;
        }

        d_internal_man_mdoc_block(_w,
                                  at,
                                  lead);
        lead = false;
        at   = page->nodes[at].next;
    }

    if (open)
    {
        d_internal_man_puts(_w,
                            ".Ed\n");
    }

    return;
}

/**
 * @brief Writes a list as mdoc: a .Bl of its kind, each item an .It.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_mdoc_list(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page    = _w->page;
    const struct dj_parse_man_page_node* node    = &page->nodes[_block];
    uint32_t                             at      = node->first;
    const bool                           ordered =
        ((node->flags & D_PARSE_MAN_FLAG_ORDERED) != 0u);
    const bool                           numbers = ( (ordered) &&
                                                     (node->start != 1u) );
    uint32_t                             number  = node->start;

    // an ordered list from 1 is mdoc's -enum; from elsewhere, its
    // numbers are written, as tags
    d_internal_man_puts(_w,
                        numbers ? ".Bl -tag -width 4n"
                                : ( ordered ? ".Bl -enum"
                                            : ".Bl -bullet" ));

    if ((node->flags & D_PARSE_MAN_FLAG_TIGHT) != 0u)
    {
        d_internal_man_puts(_w,
                            " -compact");
    }

    d_internal_man_puts(_w,
                        "\n");

    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_puts(_w,
                            ".It");

        if (numbers)
        {
            char     digits[16];  // filled before it is read
            uint32_t used  = 0u;
            uint32_t value = number;
            char     out[16];     // filled before it is read
            uint32_t i     = 0u;

            // the number, then its dot
            do
            {
                digits[used++] = (char)('0' + (value % 10u));
                value         /= 10u;
            } while ( (value != 0u) &&
                      (used < 10u) );

            for (i = 0u; i < used; ++i)
            {
                out[i] = digits[used - i - 1u];
            }

            out[used] = '.';
            d_internal_man_put(_w,
                               " ",
                               1u);
            d_internal_man_put(_w,
                               out,
                               (size_t)used + 1u);
            number += 1u;
        }

        d_internal_man_puts(_w,
                            "\n");
        d_internal_man_mdoc_blocks(_w,
                                   page->nodes[at].first,
                                   true);
        at = page->nodes[at].next;
    }

    d_internal_man_puts(_w,
                        ".El\n");

    return;
}

/**
 * @brief Writes literal text as mdoc: a .Bd -literal display, each line
 *        escaped as roff needs.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_mdoc_literal(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    uint32_t                             size = node->size;

    // its last line's ending is the block's
    if ( (size != 0u) &&
         (page->text[node->text + size - 1u] == '\n') )
    {
        size -= 1u;
    }

    d_internal_man_puts(_w,
                        ".Bd -literal -offset indent\n");

    {
        const char* text  = page->text + node->text;
        uint32_t    start = 0u;
        uint32_t    i     = 0u;

        // each line on its own, a leading space kept
        for (i = 0u; i <= size; ++i)
        {
            if ( (i == size) ||
                 (text[i] == '\n') )
            {
                // an empty line in a literal block
                if (i == start)
                {
                    d_internal_man_puts(_w,
                                        "\n");
                }
                else
                {
                    d_internal_man_roff(_w,
                                        text + start,
                                        i - start,
                                        D_INTERNAL_MAN_ROFF_ARGUMENT);
                    d_internal_man_end_line(_w);
                }

                start = i + 1u;
            }
        }
    }

    d_internal_man_puts(_w,
                        ".Ed\n");

    return;
}

/**
 * @brief Writes one block as mdoc.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 * @param[in]     _lead   whether a paragraph here leads its container, so
 *                        needs no .Pp before it.
 */
static
void
d_internal_man_mdoc_block(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block,
    bool                           _lead
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    uint32_t                             at   = node->first;

    switch (node->type)
    {
        case D_PARSE_MAN_NODE_PARAGRAPH:
            if (!_lead)
            {
                d_internal_man_puts(_w,
                                    ".Pp\n");
            }

            d_internal_man_mdoc_inlines(_w,
                                        node->first);
            break;

        case D_PARSE_MAN_NODE_SUBSECTION:
            d_internal_man_puts(_w,
                                ".Ss");
            d_internal_man_arg(_w,
                               page->text + node->text,
                               node->size,
                               0u);
            d_internal_man_end_line(_w);
            d_internal_man_mdoc_blocks(_w,
                                       node->first,
                                       true);
            break;

        case D_PARSE_MAN_NODE_LIST:
            d_internal_man_mdoc_list(_w,
                                     _block);
            break;

        case D_PARSE_MAN_NODE_TAGS:
            d_internal_man_puts(_w,
                                ".Bl -tag -width Ds\n");

            while (at != D_PARSE_MAN_NO_NODE)
            {
                const struct dj_parse_man_page_node* tag  = &page->nodes[at];
                const uint32_t                       head = tag->first;

                d_internal_man_puts(_w,
                                    ".It");

                if (head != D_PARSE_MAN_NO_NODE)
                {
                    d_internal_man_mdoc_head(_w,
                                             page->nodes[head].first);
                    d_internal_man_mdoc_blocks(_w,
                                               page->nodes[head].next,
                                               true);
                }
                else
                {
                    d_internal_man_end_line(_w);
                }

                at = tag->next;
            }

            d_internal_man_puts(_w,
                                ".El\n");

            break;

        case D_PARSE_MAN_NODE_QUOTE:
            d_internal_man_mdoc_quote(_w,
                                      _block,
                                      1u);
            break;

        case D_PARSE_MAN_NODE_LITERAL:
            d_internal_man_mdoc_literal(_w,
                                        _block);
            break;

        case D_PARSE_MAN_NODE_SYNOPSIS:
            d_internal_man_mdoc_synopsis(_w,
                                         _block);
            break;

        default:
            break;
    }

    return;
}

/*
d_internal_man_mdoc_blocks
  Each block of a run, the first leading where asked.
*/
static
void
d_internal_man_mdoc_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first,
    bool                           _lead
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = _first;
    bool                            lead = _lead;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_mdoc_block(_w,
                                  at,
                                  lead);
        lead = (page->nodes[at].type == (uint8_t)D_PARSE_MAN_NODE_SYNOPSIS);
        at   = page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes an mdoc page's prologue and its NAME section: .Dd with the
 *        date, .Dt with the title in upper case and the section, .Os, then
 *        .Nm and .Nd.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_mdoc_prologue(
    struct dj_internal_man_writer* _w
)
{
    const struct dj_parse_man_page* page = _w->page;
    const struct dj_parse_man_page_node* root = &page->nodes[page->root];
    const char*                     name = page->text + root->text;
    char                            upper[128];  // filled before it is read
    char                            section[4];  // filled before it is read
    uint32_t                        size = (root->size < 127u)
                                           ? root->size
                                           : 127u;
    uint32_t                        i    = 0u;

    // the title in upper case
    for (i = 0u; i < size; ++i)
    {
        upper[i] = ( (name[i] >= 'a') &&
                     (name[i] <= 'z') )
                   ? (char)(name[i] - 'a' + 'A')
                   : name[i];
    }

    section[0] = (char)('0' + (root->start % 10u));
    d_internal_man_puts(_w,
                        ".Dd");

    if (page->date_size != 0u)
    {
        d_internal_man_put(_w,
                           " ",
                           1u);
        d_internal_man_roff(_w,
                            page->text + page->date,
                            page->date_size,
                            D_INTERNAL_MAN_ROFF_ARGUMENT);
    }
    else
    {
        d_internal_man_puts(_w,
                            " $Mdocdate$");
    }

    d_internal_man_puts(_w,
                        "\n.Dt");
    d_internal_man_arg(_w,
                       upper,
                       size,
                       0u);
    d_internal_man_arg(_w,
                       section,
                       1u,
                       0u);
    d_internal_man_puts(_w,
                        "\n.Os");

    if (page->os_size != 0u)
    {
        d_internal_man_put(_w,
                           " ",
                           1u);
        d_internal_man_roff(_w,
                            page->text + page->os,
                            page->os_size,
                            D_INTERNAL_MAN_ROFF_ARGUMENT);
    }

    d_internal_man_puts(_w,
                        "\n.Sh NAME\n.Nm");
    d_internal_man_arg(_w,
                       name,
                       root->size,
                       0u);
    d_internal_man_puts(_w,
                        "\n.Nd");
    d_internal_man_put(_w,
                       " ",
                       1u);
    d_internal_man_roff(_w,
                        page->text + root->info,
                        root->info_size,
                        D_INTERNAL_MAN_ROFF_ARGUMENT);
    d_internal_man_puts(_w,
                        "\n");

    return;
}

/**
 * @brief Writes the page as mdoc: its prologue, NAME, then each section.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_mdoc(
    struct dj_internal_man_writer* _w
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* root = &page->nodes[page->root];
    uint32_t                             at   = root->first;

    // a page read from mdoc is its text, as written
    if ((root->flags & D_PARSE_MAN_FLAG_WRITTEN) != 0u)
    {
        d_internal_man_put(_w,
                           page->text + page->written,
                           (size_t)page->written_size);

        return;
    }

    d_internal_man_mdoc_prologue(_w);

    // each section
    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_puts(_w,
                            ".Sh");
        d_internal_man_arg(_w,
                           page->text + page->nodes[at].text,
                           page->nodes[at].size,
                           0u);
        d_internal_man_end_line(_w);
        d_internal_man_mdoc_blocks(_w,
                                   page->nodes[at].first,
                                   true);
        at = page->nodes[at].next;
    }

    return;
}


//==============================================================================
// 4.  MAN
//==============================================================================

/**
 * @brief The font a code span is written in by man(7): bold for what is
 *        typed as it stands, italic for what stands for something.
 *
 * @param[in] _kind  enum dj_parse_man_kind.
 * @return "\\fB" or "\\fI".
 */
static
const char*
d_internal_man_man_font(
    uint8_t _kind
)
{
    return ( (_kind == (uint8_t)D_PARSE_MAN_KIND_ARG) ||
             (_kind == (uint8_t)D_PARSE_MAN_KIND_FILE) )
           ? "\\fI"
           : "\\fB";
}

static
void
d_internal_man_man_inline(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
);

/**
 * @brief Writes a run of inlines as man(7) text.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _first  the first inline.
 */
static
void
d_internal_man_man_inlines(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_man_inline(_w,
                                  at);
        at = _w->page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes a code span as man(7): in its kind's font.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the inline.
 */
static
void
d_internal_man_man_code(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page* page   = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_node];
    const char*                     text   = page->text + node->text;
    const uint32_t                  equals =
        (node->kind == (uint8_t)D_PARSE_MAN_KIND_OPT)
        ? d_internal_man_option_name(text,
                                     node->size)
        : node->size;

    d_internal_man_fit(_w,
                       node->size + 6u);
    d_internal_man_puts(_w,
                        d_internal_man_man_font(node->kind));
    d_internal_man_roff(_w,
                        text,
                        equals,
                        (node->kind == (uint8_t)D_PARSE_MAN_KIND_OPT)
                        ? D_INTERNAL_MAN_ROFF_MINUS
                        : 0u);

    // an option's value, in italic after its =
    if (equals < node->size)
    {
        const uint32_t value = equals + ((text[equals] == '[') ? 2u
                                                               : 1u);
        const uint32_t end   = ( (text[equals] == '[') &&
                                 (text[node->size - 1u] == ']') )
                               ? node->size - 1u
                               : node->size;

        d_internal_man_puts(_w,
                            (text[equals] == '[') ? "\\fR[=\\fI"
                                                  : "\\fR=\\fI");
        d_internal_man_roff(_w,
                            text + value,
                            end - value,
                            0u);

        if (text[equals] == '[')
        {
            d_internal_man_puts(_w,
                                "\\fR]");
        }
    }

    d_internal_man_puts(_w,
                        "\\fR");

    return;
}

/**
 * @brief Writes a link as man(7): its text, then its address in a
 *        .UR and .UE pair.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the inline.
 */
static
void
d_internal_man_man_link(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page*      page  = _w->page;
    const struct dj_parse_man_page_node* node  = &page->nodes[_node];
    const char*                          text  = page->text + node->text;
    const bool                           email =
        ((node->flags & D_PARSE_MAN_FLAG_EMAIL) != 0u);
    const uint32_t                       skip  = ( (email)            &&
                                                   (node->size > 7u)  &&
                                                   (memcmp(text,
                                                           "mailto:",
                                                           7u) == 0) )
                                                 ? 7u
                                                 : 0u;

    // an autolink is its destination, between angle quotes
    if ((node->flags & D_PARSE_MAN_FLAG_AUTOLINK) != 0u)
    {
        d_internal_man_fit(_w,
                           node->size - skip + 8u);
        d_internal_man_puts(_w,
                            "\\(la");
        d_internal_man_roff(_w,
                            text + skip,
                            node->size - skip,
                            0u);
        d_internal_man_puts(_w,
                            "\\(ra");

        return;
    }

    d_internal_man_end_line(_w);
    d_internal_man_puts(_w,
                        email ? ".MT " : ".UR ");
    d_internal_man_roff(_w,
                        text + skip,
                        node->size - skip,
                        D_INTERNAL_MAN_ROFF_ARGUMENT);
    d_internal_man_puts(_w,
                        "\n");
    d_internal_man_man_inlines(_w,
                               node->first);
    d_internal_man_end_line(_w);
    d_internal_man_puts(_w,
                        email ? ".ME" : ".UE");

    // punctuation after it goes on the .UE line
    if ( (node->next != D_PARSE_MAN_NO_NODE) &&
         (page->nodes[node->next].type ==
          (uint8_t)D_PARSE_MAN_NODE_TEXT) )
    {
        const struct dj_parse_man_page_node* next  =
            &page->nodes[node->next];
        const char*                          ntext = page->text +
                                                     next->text;

        if ( (next->size != 0u) &&
             (strchr(".,:;?!)",
                     ntext[0]) != NULL) )
        {
            d_internal_man_put(_w,
                               " ",
                               1u);
            d_internal_man_put(_w,
                               ntext,
                               1u);
            _w->skip = 1u;
        }
    }

    d_internal_man_puts(_w,
                        "\n");

    return;
}

/*
d_internal_man_man_inline
  One inline: text as roff text; a code span in its kind's font, an option's
value in italic; emphasis in italic, strong in bold; a link as .UR and .UE
or .MT and .ME on their own lines.
*/
static
void
d_internal_man_man_inline(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_node];
    const char*                          text = page->text + node->text;

    switch (node->type)
    {
        case D_PARSE_MAN_NODE_TEXT:
        {
            const uint32_t skip = (_w->skip < node->size) ? _w->skip
                                                          : node->size;

            _w->skip = 0u;
            d_internal_man_roff(_w,
                                text + skip,
                                node->size - skip,
                                D_INTERNAL_MAN_ROFF_SENTENCES);

            break;
        }

        case D_PARSE_MAN_NODE_SOFTBREAK:
            d_internal_man_end_line(_w);
            break;

        case D_PARSE_MAN_NODE_LINEBREAK:
            d_internal_man_end_line(_w);
            d_internal_man_puts(_w,
                                ".br\n");
            break;

        case D_PARSE_MAN_NODE_CODE:
            d_internal_man_man_code(_w,
                                    _node);
            break;

        case D_PARSE_MAN_NODE_XREF:
            d_internal_man_fit(_w,
                               node->size + node->info_size + 8u);
            d_internal_man_puts(_w,
                                "\\fB");
            d_internal_man_roff(_w,
                                text,
                                node->size,
                                0u);
            d_internal_man_puts(_w,
                                "\\fR(");
            d_internal_man_roff(_w,
                                page->text + node->info,
                                node->info_size,
                                0u);
            d_internal_man_puts(_w,
                                ")");
            break;

        case D_PARSE_MAN_NODE_EMPH:
        case D_PARSE_MAN_NODE_STRONG:
            d_internal_man_puts(_w,
                                (node->type ==
                                 (uint8_t)D_PARSE_MAN_NODE_EMPH)
                                ? "\\fI"
                                : "\\fB");
            d_internal_man_man_inlines(_w,
                                       node->first);
            d_internal_man_puts(_w,
                                "\\fR");
            break;

        case D_PARSE_MAN_NODE_LINK:
            d_internal_man_man_link(_w,
                                    _node);
            break;

        default:
            break;
    }

    return;
}

static
void
d_internal_man_man_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first,
    bool                           _lead
);

/**
 * @brief Writes a synopsis line's option as man(7): in bold, then its
 *        value in italic, after = or beside it, in brackets where the value
 *        is optional.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _part  the option, a part of the line.
 */
static
void
d_internal_man_man_syn_option(
    struct dj_internal_man_writer* _w,
    uint32_t                       _part
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_part];
    const char*                          text = page->text + node->text;

    d_internal_man_puts(_w,
                        "\\fB");
    d_internal_man_roff(_w,
                        text,
                        node->size,
                        D_INTERNAL_MAN_ROFF_MINUS);
    d_internal_man_puts(_w,
                        "\\fR");

    // its value
    if (node->info_size != 0u)
    {
        d_internal_man_puts(
            _w,
            ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL_VALUE) != 0u)
            ? "[=\\fI"
            : ( ((node->flags & D_PARSE_MAN_FLAG_EQUALS) != 0u)
                ? "=\\fI"
                : " \\fI" ));
        d_internal_man_roff(_w,
                            page->text + node->info,
                            node->info_size,
                            0u);
        d_internal_man_puts(
            _w,
            ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL_VALUE) != 0u)
            ? "\\fR]"
            : "\\fR");
    }

    return;
}

/**
 * @brief Writes a synopsis line as man(7): the path in bold, each option in
 *        brackets where optional, each argument in italic.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _line  the SYNOPSIS node.
 */
static
void
d_internal_man_man_synopsis(
    struct dj_internal_man_writer* _w,
    uint32_t                       _line
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = page->nodes[_line].first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node     = &page->nodes[at];
        const char*                          text     = page->text + node->text;
        const bool                           optional =
            ((node->flags & D_PARSE_MAN_FLAG_OPTIONAL) != 0u);

        // a space between parts, held so a part that does not fit begins
        // the next line, which roff fills
        if (at != page->nodes[_line].first)
        {
            _w->space = 1u;
            d_internal_man_fit(_w,
                               node->size + node->info_size + 12u);
        }

        if (optional)
        {
            d_internal_man_put(_w,
                               "[",
                               1u);
        }

        switch (node->type)
        {
            case D_PARSE_MAN_NODE_SYN_NAME:
                d_internal_man_puts(_w,
                                    "\\fB");
                d_internal_man_roff(_w,
                                    text,
                                    node->size,
                                    0u);
                d_internal_man_puts(_w,
                                    "\\fR");
                break;

            case D_PARSE_MAN_NODE_SYN_OPTION:
                d_internal_man_man_syn_option(_w,
                                              at);
                break;

            case D_PARSE_MAN_NODE_SYN_ARG:
                d_internal_man_puts(_w,
                                    "\\fI");
                d_internal_man_roff(_w,
                                    text,
                                    node->size,
                                    0u);
                d_internal_man_puts(_w,
                                    "\\fR");

                if ((node->flags & D_PARSE_MAN_FLAG_REPEATS) != 0u)
                {
                    d_internal_man_puts(_w,
                                        " ...");
                }

                break;

            default:
                break;
        }

        if (optional)
        {
            d_internal_man_put(_w,
                               "]",
                               1u);
        }

        at = node->next;
    }

    d_internal_man_end_line(_w);

    return;
}

/**
 * @brief Writes a list as man(7): each item a tagged paragraph behind its
 *        number or a bullet.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_man_list(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page    = _w->page;
    const struct dj_parse_man_page_node* node    = &page->nodes[_block];
    uint32_t                             at      = node->first;
    const bool                           ordered =
        ((node->flags & D_PARSE_MAN_FLAG_ORDERED) != 0u);
    uint32_t                             number  = node->start;

    // an item's mark, then its blocks, held in from it
    while (at != D_PARSE_MAN_NO_NODE)
    {
        if (ordered)
        {
            char     digits[16];  // filled before it is read
            uint32_t used  = 0u;
            uint32_t value = number;

            do
            {
                digits[used++] = (char)('0' + (value % 10u));
                value         /= 10u;
            } while ( (value != 0u) &&
                      (used < 10u) );

            d_internal_man_puts(_w,
                                ".IP ");

            while (used > 0u)
            {
                used -= 1u;
                d_internal_man_put(_w,
                                   &digits[used],
                                   1u);
            }

            d_internal_man_puts(_w,
                                ". 4\n");
            number += 1u;
        }
        else
        {
            d_internal_man_puts(_w,
                                ".IP \\(bu 2\n");
        }

        d_internal_man_man_blocks(_w,
                                  page->nodes[at].first,
                                  true);
        at = page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes literal text as man(7): an .EX display, each line
 *        escaped as roff needs.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 * @param[in]     _lead   whether it leads its section, with no break
 */
static
void
d_internal_man_man_literal(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block,
    bool                           _lead
)
{
    const struct dj_parse_man_page*      page  = _w->page;
    const struct dj_parse_man_page_node* node  = &page->nodes[_block];
    const char*                          text  = page->text + node->text;
    uint32_t                             size  = node->size;
    uint32_t                             start = 0u;
    uint32_t                             i     = 0u;

    // its last line's ending is the block's
    if ( (size != 0u) &&
         (text[size - 1u] == '\n') )
    {
        size -= 1u;
    }

    d_internal_man_puts(_w,
                        _lead ? ".RS 4\n.nf\n" : ".PP\n.RS 4\n.nf\n");

    for (i = 0u; i <= size; ++i)
    {
        if ( (i == size) ||
             (text[i] == '\n') )
        {
            if (i == start)
            {
                d_internal_man_puts(_w,
                                    "\n");
            }
            else
            {
                d_internal_man_roff(_w,
                                    text + start,
                                    i - start,
                                    D_INTERNAL_MAN_ROFF_ARGUMENT);
                d_internal_man_end_line(_w);
            }

            start = i + 1u;
        }
    }

    d_internal_man_puts(_w,
                        ".fi\n.RE\n");

    return;
}

/**
 * @brief Writes a tagged list as man(7): each tag a .TP, its head on the
 *        line after, then its blocks.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_man_tags(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    uint32_t                             at   = node->first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const uint32_t head = page->nodes[at].first;

        d_internal_man_puts(_w,
                            ".TP\n");

        if (head != D_PARSE_MAN_NO_NODE)
        {
            d_internal_man_man_inlines(_w,
                                       page->nodes[head].first);
            d_internal_man_end_line(_w);
            d_internal_man_man_blocks(_w,
                                      page->nodes[head].next,
                                      true);
        }

        at = page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes one block as man(7).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 * @param[in]     _lead   whether it leads its container, so needs no
 *                        paragraph macro before it.
 */
static
void
d_internal_man_man_block(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block,
    bool                           _lead
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];

    switch (node->type)
    {
        case D_PARSE_MAN_NODE_PARAGRAPH:
            if (!_lead)
            {
                d_internal_man_puts(_w,
                                    ".PP\n");
            }

            d_internal_man_man_inlines(_w,
                                       node->first);
            d_internal_man_end_line(_w);
            break;

        case D_PARSE_MAN_NODE_SUBSECTION:
            d_internal_man_puts(_w,
                                ".SS ");
            d_internal_man_roff(_w,
                                page->text + node->text,
                                node->size,
                                D_INTERNAL_MAN_ROFF_ARGUMENT);
            d_internal_man_puts(_w,
                                "\n");
            d_internal_man_man_blocks(_w,
                                      node->first,
                                      true);
            break;

        case D_PARSE_MAN_NODE_LIST:
            d_internal_man_man_list(_w,
                                    _block);
            break;

        case D_PARSE_MAN_NODE_TAGS:
            d_internal_man_man_tags(_w,
                                    _block);
            break;

        case D_PARSE_MAN_NODE_QUOTE:
            d_internal_man_puts(_w,
                                _lead ? ".RS 4\n" : ".PP\n.RS 4\n");
            d_internal_man_man_blocks(_w,
                                      node->first,
                                      true);
            d_internal_man_puts(_w,
                                ".RE\n");
            break;

        case D_PARSE_MAN_NODE_LITERAL:
            d_internal_man_man_literal(_w,
                                       _block,
                                       _lead);
            break;

        case D_PARSE_MAN_NODE_SYNOPSIS:
            if (!_lead)
            {
                d_internal_man_puts(_w,
                                    ".br\n");
            }

            d_internal_man_man_synopsis(_w,
                                        _block);
            break;

        default:
            break;
    }

    return;
}

/*
d_internal_man_man_blocks
  Each block of a run: the first leading where asked; a list or a tagged
list inside an item or a tag held in by .RS.
*/
static
void
d_internal_man_man_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first,
    bool                           _lead
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = _first;
    bool                            lead = _lead;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const uint8_t  type   = page->nodes[at].type;
        const uint32_t parent = page->nodes[at].parent;
        const bool nested = ( ( (type == (uint8_t)D_PARSE_MAN_NODE_LIST) ||
                                (type == (uint8_t)D_PARSE_MAN_NODE_TAGS) )  &&
                              (parent != D_PARSE_MAN_NO_NODE)               &&
                              ( (page->nodes[parent].type ==
                                 (uint8_t)D_PARSE_MAN_NODE_ITEM) ||
                                (page->nodes[parent].type ==
                                 (uint8_t)D_PARSE_MAN_NODE_TAG) ) );

        if (nested)
        {
            d_internal_man_puts(_w,
                                ".RS\n");
        }

        d_internal_man_man_block(_w,
                                 at,
                                 lead);

        if (nested)
        {
            d_internal_man_puts(_w,
                                ".RE\n");
        }

        lead = false;
        at   = page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes the page as man(7): .TH, NAME, then each section.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_man(
    struct dj_internal_man_writer* _w
)
{
    const struct dj_parse_man_page* page = _w->page;
    const struct dj_parse_man_page_node* root = &page->nodes[page->root];
    const char*                     name = page->text + root->text;
    char                            section[2];  // filled before it is read
    uint32_t                        i    = 0u;
    uint32_t                        at   = root->first;

    section[0] = (char)('0' + (root->start % 10u));
    section[1] = '\0';
    d_internal_man_puts(_w,
                        ".TH ");

    // the title in upper case
    for (i = 0u; i < root->size; ++i)
    {
        const char c = ( (name[i] >= 'a') &&
                         (name[i] <= 'z') )
                       ? (char)(name[i] - 'a' + 'A')
                       : name[i];

        d_internal_man_roff(_w,
                            &c,
                            1u,
                            D_INTERNAL_MAN_ROFF_ARGUMENT |
                            D_INTERNAL_MAN_ROFF_MINUS);
    }

    d_internal_man_puts(_w,
                        " ");
    d_internal_man_puts(_w,
                        section);
    d_internal_man_puts(_w,
                        " \"");
    d_internal_man_roff(_w,
                        page->text + page->date,
                        page->date_size,
                        D_INTERNAL_MAN_ROFF_ARGUMENT);
    d_internal_man_puts(_w,
                        "\" \"");
    d_internal_man_roff(_w,
                        page->text + page->os,
                        page->os_size,
                        D_INTERNAL_MAN_ROFF_ARGUMENT);
    d_internal_man_puts(_w,
                        "\"\n.SH NAME\n");
    d_internal_man_roff(_w,
                        name,
                        root->size,
                        D_INTERNAL_MAN_ROFF_ARGUMENT |
                        D_INTERNAL_MAN_ROFF_MINUS);
    d_internal_man_puts(_w,
                        " \\- ");
    d_internal_man_roff(_w,
                        page->text + root->info,
                        root->info_size,
                        D_INTERNAL_MAN_ROFF_ARGUMENT);
    d_internal_man_puts(_w,
                        "\n");

    // each section
    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_puts(_w,
                            ".SH ");
        d_internal_man_roff(_w,
                            page->text + page->nodes[at].text,
                            page->nodes[at].size,
                            D_INTERNAL_MAN_ROFF_ARGUMENT);
        d_internal_man_puts(_w,
                            "\n");
        d_internal_man_man_blocks(_w,
                                  page->nodes[at].first,
                                  true);
        at = page->nodes[at].next;
    }

    return;
}


//==============================================================================
// 5.  THE WIKI
//==============================================================================

/**
 * @brief Writes text for CommonMark, escaping what it would read as markup:
 *        a backslash, *, _, `, [, ], <, >, and a line-leading #, -, +, or
 *        number and dot.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _text  the text.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_man_md_text(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size
)
{
    uint32_t i = 0u;

    for (i = 0u; i < _size; ++i)
    {
        const char c = _text[i];

        // a soft break is a new line, the prefix again
        if (c == '\n')
        {
            d_internal_man_end_line(_w);

            continue;
        }

        // a space is held until a word follows it on its line, none at a
        // line's start
        if (c == ' ')
        {
            _w->space = (_w->open != 0u) ? 1u : 0u;

            continue;
        }

        // a word after a held space: on this line where it fits
        if (_w->space != 0u)
        {
            const uint32_t word = d_internal_man_word(_text,
                                                      _size,
                                                      i);

            d_internal_man_fit(_w,
                               word + (word / 8u));
        }

        if ( (strchr("\\*_`[]<>",
                     c) != NULL) ||
             ( (_w->open == 0u) &&
               (strchr("#-+=~",
                       c) != NULL) ) )
        {
            d_internal_man_put(_w,
                               "\\",
                               1u);
        }

        // a number and a dot at a line's start would be a list
        if ( (_w->open == 0u)  &&
             (c >= '0')        &&
             (c <= '9') )
        {
            uint32_t j = i;

            while ( (j < _size)        &&
                    (_text[j] >= '0')  &&
                    (_text[j] <= '9') )
            {
                ++j;
            }

            if ( (j < _size) &&
                 ( (_text[j] == '.') ||
                   (_text[j] == ')') ) )
            {
                d_internal_man_put(_w,
                                   _text + i,
                                   (size_t)(j - i));
                d_internal_man_put(_w,
                                   "\\",
                                   1u);
                i = j - 1u;

                continue;
            }
        }

        d_internal_man_put(_w,
                           &_text[i],
                           1u);
    }

    return;
}

/**
 * @brief How many bytes a run of inlines' text has, as near as a line's
 *        fitting needs: its texts, code spans and the text inside its
 *        emphasis.
 *
 * @param[in] _page   the page.
 * @param[in] _first  the run's first node.
 * @return the bytes.
 */
static
uint32_t
d_internal_man_md_width(
    const struct dj_parse_man_page* _page,
    uint32_t                        _first
)
{
    uint32_t width = 0u;
    uint32_t at    = _first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node = &_page->nodes[at];

        width += node->size + 2u;

        if (node->first != D_PARSE_MAN_NO_NODE)
        {
            width += d_internal_man_md_width(_page,
                                             node->first);
        }

        at = node->next;
    }

    return width;
}

/**
 * @brief Writes a code span as CommonMark: backticks one more than its
 *        longest run of them, a space inside each where it begins or ends
 *        with one.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _text  the span.
 * @param[in]     _size  its bytes.
 */
static
void
d_internal_man_md_code(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size
)
{
    uint32_t longest = 0u;
    uint32_t run     = 0u;
    uint32_t i       = 0u;
    bool     pad     = false;

    for (i = 0u; i < _size; ++i)
    {
        run     = (_text[i] == '`') ? run + 1u : 0u;
        longest = (run > longest) ? run : longest;
    }

    pad = ( (_size != 0u) &&
            ( (_text[0] == '`') ||
              (_text[_size - 1u] == '`') ) );

    for (i = 0u; i <= longest; ++i)
    {
        d_internal_man_put(_w,
                           "`",
                           1u);
    }

    if (pad)
    {
        d_internal_man_put(_w,
                           " ",
                           1u);
    }

    d_internal_man_put(_w,
                       _text,
                       (size_t)_size);

    if (pad)
    {
        d_internal_man_put(_w,
                           " ",
                           1u);
    }

    for (i = 0u; i <= longest; ++i)
    {
        d_internal_man_put(_w,
                           "`",
                           1u);
    }

    return;
}

static
void
d_internal_man_md_inlines(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
);

/**
 * @brief Writes a link as CommonMark: an autolink between angle brackets,
 *        any other as its text in brackets and its address after.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _node  the inline.
 */
static
void
d_internal_man_md_link(
    struct dj_internal_man_writer* _w,
    uint32_t                       _node
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_node];
    const char*                          text = page->text + node->text;

    // an autolink as one, an address without its mailto:
    if ((node->flags & D_PARSE_MAN_FLAG_AUTOLINK) != 0u)
    {
        const uint32_t skip =
            ( ((node->flags & D_PARSE_MAN_FLAG_EMAIL) != 0u)  &&
              (node->size > 7u)                               &&
              (memcmp(text,
                      "mailto:",
                      7u) == 0) )
            ? 7u
            : 0u;

        d_internal_man_fit(_w,
                           node->size - skip + 2u);
        d_internal_man_puts(_w,
                            "<");
        d_internal_man_put(_w,
                           text + skip,
                           (size_t)(node->size - skip));
        d_internal_man_puts(_w,
                            ">");

        return;
    }

    // a link short enough is kept on one line
    d_internal_man_fit(_w,
                       d_internal_man_md_width(page,
                                               node->first) +
                       node->size + 4u);
    d_internal_man_puts(_w,
                        "[");
    d_internal_man_md_inlines(_w,
                              node->first);
    d_internal_man_puts(_w,
                        "](");
    d_internal_man_put(_w,
                       text,
                       (size_t)node->size);
    d_internal_man_puts(_w,
                        ")");

    return;
}

/**
 * @brief Writes a run of inlines as CommonMark.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _first  the first inline.
 */
static
void
d_internal_man_md_inlines(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
)
{
    const struct dj_parse_man_page* page = _w->page;
    uint32_t                        at   = _first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node = &page->nodes[at];
        const char*                          text = page->text + node->text;

        switch (node->type)
        {
            case D_PARSE_MAN_NODE_TEXT:
                d_internal_man_md_text(_w,
                                       text,
                                       node->size);
                break;

            case D_PARSE_MAN_NODE_SOFTBREAK:
                d_internal_man_end_line(_w);
                break;

            case D_PARSE_MAN_NODE_LINEBREAK:
                d_internal_man_put(_w,
                                   "\\",
                                   1u);
                d_internal_man_end_line(_w);
                break;

            case D_PARSE_MAN_NODE_CODE:
                d_internal_man_fit(_w,
                                   node->size + 2u);
                d_internal_man_md_code(_w,
                                       text,
                                       node->size);
                break;

            case D_PARSE_MAN_NODE_XREF:
                d_internal_man_fit(_w,
                                   node->size + node->info_size + 6u);
                d_internal_man_puts(_w,
                                    "**");
                d_internal_man_md_text(_w,
                                       text,
                                       node->size);
                d_internal_man_puts(_w,
                                    "**(");
                d_internal_man_md_text(_w,
                                       page->text + node->info,
                                       node->info_size);
                d_internal_man_puts(_w,
                                    ")");
                break;

            case D_PARSE_MAN_NODE_EMPH:
            case D_PARSE_MAN_NODE_STRONG:
            {
                const char* mark = (node->type ==
                                    (uint8_t)D_PARSE_MAN_NODE_EMPH)
                                   ? "*"
                                   : "**";

                d_internal_man_puts(_w,
                                    mark);
                d_internal_man_md_inlines(_w,
                                          node->first);
                d_internal_man_puts(_w,
                                    mark);

                break;
            }

            case D_PARSE_MAN_NODE_LINK:
                d_internal_man_md_link(_w,
                                       at);
                break;

            default:
                break;
        }

        at = node->next;
    }

    return;
}

/**
 * @brief Ends a block: its line, then an empty one, the prefix's marks kept
 *        and its spaces left off.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_md_gap(
    struct dj_internal_man_writer* _w
)
{
    uint32_t keep = _w->prefix_size;

    d_internal_man_end_line(_w);

    // one empty line between blocks
    if (_w->blank != 0u)
    {
        return;
    }

    // a quote's marks, without the spaces after them
    while ( (keep > 0u) &&
            (_w->prefix[keep - 1u] == ' ') )
    {
        keep -= 1u;
    }

    if ( (keep != 0u) &&
         (!_w->out(_w->ctx,
                   _w->prefix,
                   (size_t)keep)) )
    {
        _w->ok = 0u;
    }

    if ( (_w->ok != 0u) &&
         (!_w->out(_w->ctx,
                   "\n",
                   1u)) )
    {
        _w->ok = 0u;
    }

    _w->blank = 1u;

    return;
}

/**
 * @brief Adds to the prefix every line takes.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _text  what is added.
 * @param[in]     _size  its bytes.
 * @return the prefix's size before, to restore it.
 */
static
uint32_t
d_internal_man_md_push(
    struct dj_internal_man_writer* _w,
    const char*                    _text,
    uint32_t                       _size
)
{
    const uint32_t before = _w->prefix_size;

    // as much as fits
    if (_size > D_INTERNAL_MAN_PREFIX_MAX - _w->prefix_size)
    {
        _size = D_INTERNAL_MAN_PREFIX_MAX - _w->prefix_size;
    }

    memcpy(_w->prefix + _w->prefix_size,
           _text,
           (size_t)_size);
    _w->prefix_size += _size;

    return before;
}

static
void
d_internal_man_md_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
);

/**
 * @brief Writes a list item's or a tag's blocks, held in by its marker's
 *        width, the marker on its first line.
 *
 * @param[in,out] _w       the writer.
 * @param[in]     _marker  the marker: "- ", "7. ".
 * @param[in]     _first   the first block.
 * @param[in]     _head    a tag's head, written first as its own line; or
 *                         D_PARSE_MAN_NO_NODE.
 */
static
void
d_internal_man_md_item(
    struct dj_internal_man_writer* _w,
    const char*                    _marker,
    uint32_t                       _first,
    uint32_t                       _head
)
{
    const uint32_t size   = (uint32_t)strlen(_marker);
    const uint32_t before = d_internal_man_md_push(_w,
                                                   "          ",
                                                   size);

    memcpy(_w->marker,
           _marker,
           (size_t)size);
    _w->marker_size = size;

    // a tag's head, then its body below it
    if (_head != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_md_inlines(_w,
                                  _w->page->nodes[_head].first);
        d_internal_man_md_gap(_w);
    }

    d_internal_man_md_blocks(_w,
                             _first);

    // an item with nothing in it still has its marker
    if (_w->marker_size != 0u)
    {
        d_internal_man_put(_w,
                           "",
                           0u);
        _w->marker_size = 0u;
        (void)_w->out(_w->ctx,
                      _marker,
                      (size_t)size);
        d_internal_man_puts(_w,
                            "\n");
    }

    _w->prefix_size = before;

    return;
}

/**
 * @brief Writes a list as CommonMark: each item behind its number and a
 *        dot, or behind a dash.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_md_list(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page    = _w->page;
    const struct dj_parse_man_page_node* node    = &page->nodes[_block];
    uint32_t                             at      = node->first;
    const bool                           ordered =
        ((node->flags & D_PARSE_MAN_FLAG_ORDERED) != 0u);
    uint32_t                             number  = node->start;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        char     marker[16];  // filled before it is read
        uint32_t used = 0u;

        // its number and a dot, or a dash
        if (ordered)
        {
            char     digits[12];  // filled before it is read
            uint32_t count = 0u;
            uint32_t value = number;

            do
            {
                digits[count++] = (char)('0' + (value % 10u));
                value          /= 10u;
            } while ( (value != 0u) &&
                      (count < 10u) );

            while (count > 0u)
            {
                count         -= 1u;
                marker[used++] = digits[count];
            }

            marker[used++] = '.';
            number        += 1u;
        }
        else
        {
            marker[used++] = '-';
        }

        marker[used++] = ' ';
        marker[used]   = '\0';
        d_internal_man_md_item(_w,
                               marker,
                               page->nodes[at].first,
                               D_PARSE_MAN_NO_NODE);
        at = page->nodes[at].next;
    }

    d_internal_man_md_gap(_w);

    return;
}

/**
 * @brief Writes literal text as CommonMark: a fenced block, its fence
 *        longer than any run of backticks in it.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_md_literal(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page    = _w->page;
    const struct dj_parse_man_page_node* node    = &page->nodes[_block];
    const char*                          text    = page->text + node->text;
    uint32_t                             longest = 2u;
    uint32_t                             run     = 0u;
    uint32_t                             i       = 0u;
    uint32_t                             start   = 0u;
    uint32_t                             size    = node->size;

    // a fence longer than any run of backticks in it
    for (i = 0u; i < size; ++i)
    {
        run     = (text[i] == '`') ? run + 1u : 0u;
        longest = (run > longest) ? run : longest;
    }

    if ( (size != 0u) &&
         (text[size - 1u] == '\n') )
    {
        size -= 1u;
    }

    for (i = 0u; i <= longest; ++i)
    {
        d_internal_man_put(_w,
                           "`",
                           1u);
    }

    d_internal_man_put(_w,
                       page->text + node->info,
                       (size_t)node->info_size);
    d_internal_man_end_line(_w);

    for (i = 0u; i <= size; ++i)
    {
        if ( (i == size) ||
             (text[i] == '\n') )
        {
            if (i > start)
            {
                d_internal_man_put(_w,
                                   text + start,
                                   (size_t)(i - start));
            }

            d_internal_man_put(_w,
                               "\n",
                               1u);
            start = i + 1u;
        }
    }

    for (i = 0u; i <= longest; ++i)
    {
        d_internal_man_put(_w,
                           "`",
                           1u);
    }

    d_internal_man_md_gap(_w);

    return;
}

/**
 * @brief Writes a synopsis line as CommonMark: its parts, bold or
 *        italic, with their brackets and values.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_md_synopsis(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    uint32_t                             part = node->first;

    while (part != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* p        = &page->nodes[part];
        const bool                           optional =
            ((p->flags & D_PARSE_MAN_FLAG_OPTIONAL) != 0u);

        // a space between parts, held so a part that does not fit
        // begins the next line of the paragraph
        if (part != node->first)
        {
            _w->space = 1u;
            d_internal_man_fit(_w,
                               p->size + p->info_size + 10u);
        }

        d_internal_man_puts(_w,
                            optional ? "\\[" : "");
        d_internal_man_puts(_w,
                            (p->type ==
                             (uint8_t)D_PARSE_MAN_NODE_SYN_ARG)
                            ? "*"
                            : "**");
        d_internal_man_md_text(_w,
                               page->text + p->text,
                               p->size);
        d_internal_man_puts(_w,
                            (p->type ==
                             (uint8_t)D_PARSE_MAN_NODE_SYN_ARG)
                            ? "*"
                            : "**");

        // an option's value
        if (p->info_size != 0u)
        {
            const bool after  =
                ((p->flags & D_PARSE_MAN_FLAG_OPTIONAL_VALUE) != 0u);
            const bool equals =
                ((p->flags & D_PARSE_MAN_FLAG_EQUALS) != 0u);

            d_internal_man_puts(_w,
                                after ? "\\[=*"
                                      : (equals ? "=*" : " *"));
            d_internal_man_md_text(_w,
                                   page->text + p->info,
                                   p->info_size);
            d_internal_man_puts(_w,
                                after ? "*\\]" : "*");
        }

        if ((p->flags & D_PARSE_MAN_FLAG_REPEATS) != 0u)
        {
            d_internal_man_puts(_w,
                                " ...");
        }

        d_internal_man_puts(_w,
                            optional ? "\\]" : "");
        part = p->next;
    }

    d_internal_man_md_gap(_w);

    return;
}

/**
 * @brief Writes a paragraph as CommonMark: its inlines, then an empty
 *        line, or, in a tight list, none.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_md_paragraph(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    const uint32_t item  = node->parent;
    const bool     tight =
        ( (item != D_PARSE_MAN_NO_NODE)                               &&
          (page->nodes[item].type == (uint8_t)D_PARSE_MAN_NODE_ITEM)  &&
          ((page->nodes[page->nodes[item].parent].flags &
            D_PARSE_MAN_FLAG_TIGHT) != 0u) );

    d_internal_man_md_inlines(_w,
                              node->first);

    // a tight list's paragraphs stand without a line between
    if (tight)
    {
        d_internal_man_end_line(_w);
    }
    else
    {
        d_internal_man_md_gap(_w);
    }

    return;
}

/**
 * @brief Writes one block as CommonMark.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _block  the block.
 */
static
void
d_internal_man_md_block(
    struct dj_internal_man_writer* _w,
    uint32_t                       _block
)
{
    const struct dj_parse_man_page*      page = _w->page;
    const struct dj_parse_man_page_node* node = &page->nodes[_block];
    uint32_t                             at   = node->first;

    switch (node->type)
    {
        case D_PARSE_MAN_NODE_PARAGRAPH:
            d_internal_man_md_paragraph(_w,
                                        _block);
            break;

        case D_PARSE_MAN_NODE_SUBSECTION:
            d_internal_man_puts(_w,
                                "### ");
            d_internal_man_md_text(_w,
                                   page->text + node->text,
                                   node->size);
            d_internal_man_md_gap(_w);
            d_internal_man_md_blocks(_w,
                                     node->first);
            break;

        case D_PARSE_MAN_NODE_LIST:
            d_internal_man_md_list(_w,
                                   _block);
            break;

        case D_PARSE_MAN_NODE_TAGS:
            while (at != D_PARSE_MAN_NO_NODE)
            {
                const uint32_t head = page->nodes[at].first;

                d_internal_man_md_item(_w,
                                       "- ",
                                       (head != D_PARSE_MAN_NO_NODE)
                                       ? page->nodes[head].next
                                       : D_PARSE_MAN_NO_NODE,
                                       head);
                at = page->nodes[at].next;
            }

            break;

        case D_PARSE_MAN_NODE_QUOTE:
        {
            const uint32_t before = d_internal_man_md_push(_w,
                                                           "> ",
                                                           2u);

            d_internal_man_md_blocks(_w,
                                     node->first);
            _w->prefix_size = before;

            // a line without the quote's mark ends it, else the next block
            // would continue it
            _w->blank = 0u;
            d_internal_man_md_gap(_w);

            break;
        }

        case D_PARSE_MAN_NODE_LITERAL:
            d_internal_man_md_literal(_w,
                                      _block);
            break;

        case D_PARSE_MAN_NODE_SYNOPSIS:
            d_internal_man_md_synopsis(_w,
                                       _block);
            break;

        default:
            break;
    }

    return;
}

/*
d_internal_man_md_blocks
  Each block of a run, in turn.
*/
static
void
d_internal_man_md_blocks(
    struct dj_internal_man_writer* _w,
    uint32_t                       _first
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_md_block(_w,
                                at);
        at = _w->page->nodes[at].next;
    }

    return;
}

/**
 * @brief Writes the page as the wiki's CommonMark: its title, NAME, then
 *        each section.
 *
 * @param[in,out] _w  the writer.
 */
static
void
d_internal_man_md(
    struct dj_internal_man_writer* _w
)
{
    const struct dj_parse_man_page* page    = _w->page;
    const struct dj_parse_man_page_node* root = &page->nodes[page->root];
    const char                      section = (char)('0' + (root->start % 10u));
    uint32_t                        at      = root->first;

    d_internal_man_puts(_w,
                        "# ");
    d_internal_man_md_text(_w,
                           page->text + root->text,
                           root->size);
    d_internal_man_put(_w,
                       "(",
                       1u);
    d_internal_man_put(_w,
                       &section,
                       1u);
    d_internal_man_put(_w,
                       ")",
                       1u);
    d_internal_man_md_gap(_w);
    d_internal_man_puts(_w,
                        "## NAME");
    d_internal_man_md_gap(_w);
    d_internal_man_puts(_w,
                        "**");
    d_internal_man_md_text(_w,
                           page->text + root->text,
                           root->size);
    d_internal_man_puts(_w,
                        "** - ");
    d_internal_man_md_text(_w,
                           page->text + root->info,
                           root->info_size);
    d_internal_man_md_gap(_w);

    // each section
    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_man_puts(_w,
                            "## ");
        d_internal_man_md_text(_w,
                               page->text + page->nodes[at].text,
                               page->nodes[at].size);
        d_internal_man_md_gap(_w);
        d_internal_man_md_blocks(_w,
                                 page->nodes[at].first);
        at = page->nodes[at].next;
    }

    return;
}


//==============================================================================
// 6.  WRITING
//==============================================================================

/*
d_parse_man_write
  The page's form's writer, over a writer of its own.
*/
bool
d_parse_man_write(
    const struct dj_parse_man_page* _page,
    enum dj_parse_man_format        _format,
    dj_parse_man_out                _out,
    void*                           _ctx
)
{
    struct dj_internal_man_writer w = { 0 };

    // an empty or failed page is no page to write
    if ( (_page->count == 0u)   ||
         (_page->failed != 0u)  ||
         (_out == NULL) )
    {
        return false;
    }

    w.page  = _page;
    w.out   = _out;
    w.ctx   = _ctx;
    w.ok    = 1u;
    w.blank = 1u;

    switch (_format)
    {
        case D_PARSE_MAN_FORMAT_MDOC:
            d_internal_man_mdoc(&w);
            break;

        case D_PARSE_MAN_FORMAT_MAN:
            d_internal_man_man(&w);
            break;

        case D_PARSE_MAN_FORMAT_WIKI:
            d_internal_man_md(&w);
            break;

        default:
            return false;
    }

    d_internal_man_end_line(&w);

    return (w.ok != 0u);
}


#endif  // D_INTERNAL_PARSE_MAN
