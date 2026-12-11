/*******************************************************************************
* djinterp [c][text]                                               text_region.c
*
* Implementation of the text regions declared in text_region.h: the name rule,
* the two markers, and a whole region.
*   A marker is written by one routine for both words, which measures before it
* writes, so a buffer too small is never written at all.
*
*
* path:      /src/djinterp/c/text/text_region.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_region.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc
#include <string.h>   // memcpy, strlen
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add


//==============================================================================
// 1.  NAMES
//==============================================================================

/*
d_text_region_name_ok
  Byte by byte: what a comment cannot hold, or a reader would take for the
name's end, is refused wherever it is, and `-` is refused before another
`-` and last, so neither `--` nor `-->` can be made with what follows.
*/
bool
d_text_region_name_ok(
    const char* _name,
    size_t      _length
)
{
    // a name has a first byte
    if ( (!_name) ||
         (_length == 0u) )
    {
        return false;
    }

    // each byte, and each `-` with the byte after it
    for (size_t i = 0u; i < _length; ++i)
    {
        const char c = _name[i];

        // what ends a word, or a comment, or the string
        if ( (c == ' ')  ||
             (c == '\t') ||
             (c == '\r') ||
             (c == '\n') ||
             (c == '>')  ||
             (c == '\0') )
        {
            return false;
        }

        // `--`, or a `-` last
        if ( (c == '-') &&
             ( (i + 1u == _length) ||
               (_name[i + 1u] == '-') ) )
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 2.  MARKERS
//==============================================================================

/**
 * @brief File-local: writes "<!-- WORD NAME -->\n" into `_out` when `_capacity`
 *        holds it and a terminator; gives its length either way, 0 for a bad
 *        name.
 *
 * @param[in]  _word      the marker's word, as "dawk:begin".
 * @param[in]  _name      the region's name.
 * @param[in]  _length    its length in bytes.
 * @param[out] _out       the buffer; may be NULL.
 * @param[in]  _capacity  its size in bytes.
 * @return the marker's length; 0 for a bad name.
 */
static
size_t
d_text_region_internal_marker(
    const char* _word,
    const char* _name,
    size_t      _length,
    char*       _out,
    size_t      _capacity
)
{
    static const char OPEN[]  = "<!-- ";
    static const char CLOSE[] = " -->\n";
    const size_t      word    = strlen(_word);
    size_t            total   = 0u;
    size_t            at      = 0u;

    // a name the rule refuses makes no marker
    if (!d_text_region_name_ok(_name,
                               _length))
    {
        return 0u;
    }

    total = (sizeof(OPEN) - 1u) + word + 1u + _length + (sizeof(CLOSE) - 1u);

    // too small, or no buffer: measured, not written
    if ( (!_out) ||
         (_capacity <= total) )
    {
        return total;
    }

    memcpy(_out + at,
           OPEN,
           sizeof(OPEN) - 1u);
    at += sizeof(OPEN) - 1u;
    memcpy(_out + at,
           _word,
           word);
    at += word;
    _out[at++] = ' ';
    memcpy(_out + at,
           _name,
           _length);
    at += _length;
    memcpy(_out + at,
           CLOSE,
           sizeof(CLOSE) - 1u);
    at += sizeof(CLOSE) - 1u;
    _out[at] = '\0';

    return total;
}

/*
d_text_region_begin
  The begin marker, by the shared routine.
*/
size_t
d_text_region_begin(
    const char* _name,
    size_t      _length,
    char*       _out,
    size_t      _capacity
)
{
    return d_text_region_internal_marker(D_TEXT_REGION_BEGIN,
                                         _name,
                                         _length,
                                         _out,
                                         _capacity);
}

/*
d_text_region_end
  The end marker, by the shared routine.
*/
size_t
d_text_region_end(
    const char* _name,
    size_t      _length,
    char*       _out,
    size_t      _capacity
)
{
    return d_text_region_internal_marker(D_TEXT_REGION_END,
                                         _name,
                                         _length,
                                         _out,
                                         _capacity);
}


//==============================================================================
// 3.  REGIONS
//==============================================================================

/*
d_text_region_write
  Measures the two markers and the text, with the line ending the text may
lack, allocates once, and writes the three in place. The name is in both
markers, so the sum is checked: a region whose size, with its terminator, a
size_t cannot hold is refused as no memory would be.
*/
char*
d_text_region_write(
    const char* _name,
    size_t      _name_length,
    const char* _text,
    size_t      _text_length,
    size_t*     _out_length
)
{
    const size_t begin = d_text_region_begin(_name,
                                             _name_length,
                                             NULL,
                                             0u);
    const size_t end   = d_text_region_end(_name,
                                           _name_length,
                                           NULL,
                                           0u);
    bool         eol   = false;
    size_t       total = 0u;
    size_t       size  = 0u;
    size_t       at    = 0u;
    char*        out   = NULL;

    // nothing is written until everything is known to be good
    if (_out_length)
    {
        *_out_length = 0u;
    }

    // a bad name, or text that is missing
    if ( (begin == 0u) ||
         ( (!_text) &&
           (_text_length > 0u) ) )
    {
        return NULL;
    }

    // the end marker starts a line of its own
    eol   = ( (_text_length > 0u) &&
              (_text[_text_length - 1u] != '\n') );

    // the two markers, the text, its line ending and a terminator, checked
    if ( (d_ckd_add(&total,
                    begin,
                    end))             ||
         (d_ckd_add(&total,
                    total,
                    _text_length))    ||
         (d_ckd_add(&total,
                    total,
                    (eol) ? 1u : 0u)) ||
         (d_ckd_add(&size,
                    total,
                    1u)) )
    {
        return NULL;
    }

    out = (char*)malloc(size);

    // no memory
    if (!out)
    {
        return NULL;
    }

    at = d_text_region_begin(_name,
                             _name_length,
                             out,
                             size);

    // the text as it is, and a line ending it lacks
    if (_text_length > 0u)
    {
        memcpy(out + at,
               _text,
               _text_length);
        at += _text_length;
    }

    if (eol)
    {
        out[at++] = '\n';
    }

    (void)d_text_region_end(_name,
                            _name_length,
                            out + at,
                            size - at);

    if (_out_length)
    {
        *_out_length = total;
    }

    return out;
}
