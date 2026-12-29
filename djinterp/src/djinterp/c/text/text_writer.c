/*******************************************************************************
* djinterp [text]                                                  text_writer.c
*
*   The room before the sink, and the spellings that formats share
* (text_writer.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_writer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_writer.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/float_text.h"   // its writers
#include "../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode_ex


//==============================================================================
// 1.  WRITERS
//==============================================================================

/*
d_text_writer_begin
  Nothing waits yet.
*/
void
d_text_writer_begin(
    struct dj_text_writer* _out,
    struct dj_pack_sink    _sink
)
{
    _out->sink = _sink;
    _out->used = 0u;
    _out->lost = false;

    return;
}

/*
d_text_writer_flush
  Unless it has refused some already.
*/
void
d_text_writer_flush(
    struct dj_text_writer* _out
)
{
    if ( (_out->used > 0u) &&
         (!_out->lost) )
    {
        _out->lost = !d_sink_emit(_out->sink,
                                  _out->room,
                                  _out->used);
    }

    _out->used = 0u;

    return;
}

/*
d_text_writer_end
  What waits, and the answer.
*/
bool
d_text_writer_end(
    struct dj_text_writer* _out
)
{
    d_text_writer_flush(_out);

    return !_out->lost;
}

/*
d_text_writer_put_bytes
  Into the room, which is emptied first where they do not fit.
*/
void
d_text_writer_put_bytes(
    struct dj_text_writer* _out,
    const char*            _bytes,
    size_t                 _size
)
{
    if (_size > (sizeof(_out->room) - _out->used))
    {
        d_text_writer_flush(_out);
    }

    // more than waits goes past the room
    if (_size > sizeof(_out->room))
    {
        _out->lost = ( (_out->lost) ||
                       (!d_sink_emit(_out->sink,
                                     _bytes,
                                     _size)) );

        return;
    }

    if (_size > 0u)
    {
        memcpy(_out->room + _out->used,
               _bytes,
               _size);
        _out->used += _size;
    }

    return;
}

/*
d_text_writer_put
  Measured, and written.
*/
void
d_text_writer_put(
    struct dj_text_writer* _out,
    const char*            _text
)
{
    d_text_writer_put_bytes(_out,
                            _text,
                            strlen(_text));

    return;
}

/*
d_text_writer_put_integer
  Its digits from the last to the first.
*/
void
d_text_writer_put_integer(
    struct dj_text_writer* _out,
    int64_t                _value
)
{
    char     digits[24];  // filled before it is read
    size_t   at   = sizeof(digits);
    uint64_t left = (_value < 0) ? (0u - (uint64_t)_value) : (uint64_t)_value;

    do
    {
        digits[--at] = (char)('0' + (char)(left % 10u));
        left        /= 10u;
    }
    while (left > 0u);

    if (_value < 0)
    {
        digits[--at] = '-';
    }

    d_text_writer_put_bytes(_out,
                            digits + at,
                            sizeof(digits) - at);

    return;
}

/*
d_text_writer_put_real
  float_text.h's text of it.
*/
void
d_text_writer_put_real(
    struct dj_text_writer* _out,
    double                 _value
)
{
    char text[D_FLOAT_TEXT_MAX];  // filled before it is read

    d_text_writer_put_bytes(_out,
                            text,
                            d_float_text_write_double(_value,
                                                      0,
                                                      text));

    return;
}

/*
d_text_writer_put_fixed
  float_text.h's text of it, trimmed.
*/
void
d_text_writer_put_fixed(
    struct dj_text_writer* _out,
    double                 _value,
    int                    _places
)
{
    char text[D_FLOAT_TEXT_FIXED_MAX];  // filled before it is read

    d_text_writer_put_bytes(_out,
                            text,
                            d_float_text_write_fixed_double(_value,
                                                            _places,
                                                            true,
                                                            text,
                                                            sizeof(text)));

    return;
}

/*
d_text_writer_put_spelled
  What is its own spelling goes on in runs.
*/
void
d_text_writer_put_spelled(
    struct dj_text_writer*     _out,
    const char*                _text,
    size_t                     _size,
    dj_text_writer_spelling_fn _spelling
)
{
    size_t from = 0u;

    for (size_t at = 0u; at < _size; )
    {
        size_t      taken = 1u;
        const char* other = _spelling(_text + at,
                                      _size - at,
                                      &taken);

        if (other)
        {
            d_text_writer_put_bytes(_out,
                                    _text + from,
                                    at - from);
            d_text_writer_put(_out,
                              other);
            from = at + taken;
        }

        at += taken;
    }

    d_text_writer_put_bytes(_out,
                            _text + from,
                            _size - from);

    return;
}

/**
 * @brief How a letter is spelled in XML.
 *
 * @param[in]  _at     its first byte.
 * @param[in]  _left   how many there are.
 * @param[out] _taken  receives how many of them it is.
 * @return its spelling, or NULL where it is its own.
 *
 * XML has no letter for the control characters but a tab and the two that end a
 * line, nor for U+FFFE and U+FFFF, and no way to write them by a number. One of
 * them ends the reading of the whole document, as a byte that is not UTF-8
 * does, so that U+FFFD stands for each.
 */
static
const char*
d_internal_text_writer_xml(
    const char* _at,
    size_t      _left,
    size_t*     _taken
)
{
    uint32_t letter = 0u;

    *_taken = d_utf8_decode_ex(_at,
                               _left,
                               D_UTF_REPLACE,
                               &letter);

    if ( ( (letter < 0x20u)   &&
           (letter != 0x09u)  &&
           (letter != 0x0Au)  &&
           (letter != 0x0Du) )                    ||
         (letter == D_UTF_REPLACEMENT_CHARACTER)  ||
         (letter == 0xFFFEu)                      ||
         (letter == 0xFFFFu) )
    {
        return "\xEF\xBF\xBD";
    }

    switch (*_at)
    {
        case '&':
            return "&amp;";

        case '<':
            return "&lt;";

        case '>':
            return "&gt;";

        case '"':
            return "&quot;";

        default:
            return NULL;
    }
}

/*
d_text_writer_put_xml
  Four characters by their names, and U+FFFD for what XML cannot hold.
*/
void
d_text_writer_put_xml(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
)
{
    d_text_writer_put_spelled(_out,
                              _text,
                              _size,
                              &d_internal_text_writer_xml);

    return;
}

/**
 * @brief How a byte is spelled in a JSON string that stands in a page's script.
 *
 * @param[in]  _at     the byte, and those after it.
 * @param[in]  _left   how many there are.
 * @param[out] _taken  how many are spelled, where that is not one.
 * @return its spelling, or NULL where it is its own.
 */
static
const char*
d_internal_text_writer_json(
    const char* _at,
    size_t      _left,
    size_t*     _taken
)
{
    static const char* const CONTROLS[32] =
        { "\\u0000", "\\u0001", "\\u0002", "\\u0003", "\\u0004", "\\u0005",
          "\\u0006", "\\u0007", "\\u0008", "\\t", "\\n", "\\u000b", "\\u000c",
          "\\r", "\\u000e", "\\u000f", "\\u0010", "\\u0011", "\\u0012",
          "\\u0013", "\\u0014", "\\u0015", "\\u0016", "\\u0017", "\\u0018",
          "\\u0019", "\\u001a", "\\u001b", "\\u001c", "\\u001d", "\\u001e",
          "\\u001f" };
    const unsigned char      byte         = (unsigned char)*_at;

    if (byte < 32u)
    {
        return CONTROLS[byte];
    }

    switch (*_at)
    {
        case '"':
            return "\\\"";

        case '\\':
            return "\\\\";

        // a script ends at "</script", and "<!--" changes how one is read
        case '<':
            return "\\u003c";

        case '>':
            return "\\u003e";

        case '&':
            return "\\u0026";

        default:
            break;
    }

    // U+2028 and U+2029 end a line of an old script
    if ( (_left > 2u) &&
         ( (memcmp(_at,
                   "\xE2\x80\xA8",
                   3u) == 0) ||
           (memcmp(_at,
                   "\xE2\x80\xA9",
                   3u) == 0) ) )
    {
        *_taken = 3u;

        return (_at[2] == '\xA8') ? "\\u2028" : "\\u2029";
    }

    return NULL;
}

/*
d_text_writer_put_json
  Between quotes, what JSON will not have and what a script may not spelled
out.
*/
void
d_text_writer_put_json(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
)
{
    d_text_writer_put_bytes(_out,
                            "\"",
                            1u);
    d_text_writer_put_json_part(_out,
                                _text,
                                _size);
    d_text_writer_put_bytes(_out,
                            "\"",
                            1u);

    return;
}

/*
d_text_writer_put_json_part
  Spelled as a whole one is.
*/
void
d_text_writer_put_json_part(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
)
{
    d_text_writer_put_spelled(_out,
                              _text,
                              _size,
                              &d_internal_text_writer_json);

    return;
}
