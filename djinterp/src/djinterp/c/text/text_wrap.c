/*******************************************************************************
* djinterp [text]                                                    text_wrap.c
*
*   Words read as `>>` reads them, and rejoined; indents written a space at a
* time from a short run of spaces. A sink's refusal stops the writing.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_wrap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_wrap.h"  // corresponding header


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_text_wrap_spaces
//   constant: a run of spaces an indent is written from.
static const char dj_internal_text_wrap_spaces[] = "                ";

/**
 * @brief Whether a byte is one of the C locale's six spaces.
 *
 * @param[in] _c  the byte.
 * @return true for space, tab, line feed, vertical tab, form feed or carriage
 *         return.
 */
static bool
d_internal_text_wrap_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\v')  ||
             (_c == '\f')  ||
             (_c == '\r') );
}

/**
 * @brief Writes bytes through the sink.
 *
 * @param[in] _sink    the sink.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return true when the sink took them.
 */
static bool
d_internal_text_wrap_write(
    struct dj_pack_sink _sink,
    const char*         _bytes,
    size_t              _length
)
{
    return ( (_length == 0u) ||
             (d_sink_emit(_sink,
                          _bytes,
                          _length) == 1) );
}

/**
 * @brief Writes a number of spaces.
 *
 * @param[in] _sink   the sink.
 * @param[in] _count  how many.
 * @return true when the sink took them.
 */
static bool
d_internal_text_wrap_spaces(
    struct dj_pack_sink _sink,
    size_t              _count
)
{
    bool written = true;

    // a run at a time
    while ( (written) &&
            (_count > 0u) )
    {
        const size_t run = (_count < (sizeof(dj_internal_text_wrap_spaces) -
                                      1u))
                           ? _count
                           : (sizeof(dj_internal_text_wrap_spaces) - 1u);

        written = d_internal_text_wrap_write(_sink,
                                             dj_internal_text_wrap_spaces,
                                             run);
        _count -= run;
    }

    return written;
}


//==============================================================================
// 1.  WORDS
//==============================================================================

/*
d_text_next_word
  Past the spaces, then over the word.
*/
struct dj_pack_text
d_text_next_word(
    struct dj_pack_text _line,
    size_t*             _at
)
{
    const size_t length = (_line.data != NULL) ? _line.length : 0u;

    // the spaces before the word
    while ( (*_at < length) &&
            (d_internal_text_wrap_space(_line.data[*_at])) )
    {
        (*_at)++;
    }

    const size_t start = *_at;

    // the word itself
    while ( (*_at < length) &&
            (!d_internal_text_wrap_space(_line.data[*_at])) )
    {
        (*_at)++;
    }

    return d_pack_text_tail(d_pack_text_head(_line,
                                             *_at),
                            start);
}


//==============================================================================
// 2.  WRAPPING AND INDENTING
//==============================================================================

/*
d_text_wrap_words
  Each word after a space, or after a line feed and the indent where it would
not fit; the count of a line's bytes starts again after the indent.
*/
bool
d_text_wrap_words(
    struct dj_pack_sink _sink,
    struct dj_pack_text _line,
    size_t              _width,
    size_t              _indent
)
{
    size_t              written = 0u;
    size_t              at      = 0u;
    struct dj_pack_text word    = d_text_next_word(_line,
                                                   &at);
    bool                taken   = true;

    // each word in turn
    while ( (taken) &&
            (word.length > 0u) )
    {
        // a word that does not fit after what the line holds starts another
        if ( (written > 0u) &&
             ((word.length + 1u + written) > _width) )
        {
            taken   = ( (d_internal_text_wrap_write(_sink,
                                                    "\n",
                                                    1u))  &&
                        (d_internal_text_wrap_spaces(_sink,
                                                     _indent)) );
            written = 0u;
        }

        taken    = ( (taken)                               &&
                     ( (written == 0u) ||
                       (d_internal_text_wrap_write(_sink,
                                                   " ",
                                                   1u)) )  &&
                     (d_internal_text_wrap_write(_sink,
                                                 word.data,
                                                 word.length)) );
        written += (written > 0u) ? (word.length + 1u) : word.length;
        word     = d_text_next_word(_line,
                                    &at);
    }

    return taken;
}

/*
d_text_indent
  Each line with its line feed, the indent before it where it holds a byte.
*/
bool
d_text_indent(
    struct dj_pack_sink _sink,
    struct dj_pack_text _text,
    size_t              _indent
)
{
    const size_t length = (_text.data != NULL) ? _text.length : 0u;
    size_t       at     = 0u;
    bool         taken  = true;

    // each line, with its line feed
    while ( (taken) &&
            (at < length) )
    {
        const size_t feed = d_pack_text_find(_text,
                                             '\n',
                                             at);
        const size_t end  = (feed != D_PACK_TEXT_NPOS) ? (feed + 1u) : length;

        taken = ( ( (_text.data[at] == '\n') ||
                    (d_internal_text_wrap_spaces(_sink,
                                                 _indent)) )  &&
                  (d_internal_text_wrap_write(_sink,
                                              _text.data + at,
                                              end - at)) );
        at    = end;
    }

    return taken;
}
