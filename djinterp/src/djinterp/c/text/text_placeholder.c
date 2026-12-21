/*******************************************************************************
* djinterp [text]                                             text_placeholder.c
*
* The placeholder scan, DPlaceholderParser's step for step, rendering as it
* goes: a run of literal text is appended when a brace ends it, an escaped
* brace as one brace, and a key through the lookup.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_placeholder.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_placeholder.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


/**
 * @brief Tells whether a byte is ASCII whitespace, as the C++'s is_space;
 *        it cannot fail.
 *
 * @param[in] _c  the byte.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_text_ph_is_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\r')  ||
             (_c == '\f')  ||
             (_c == '\v') ) ? 1 : 0;
}

/**
 * @brief Appends a span of the format, when it is not empty.
 *
 * @param[in,out] _out    the string.
 * @param[in]     _from   where the span starts.
 * @param[in]     _count  its length.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_text_ph_put(
    struct dj_string* _out,
    const char*       _from,
    size_t            _count
)
{
    if (_count == 0u)
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  _from,
                                  _count) ? 1 : 0;
}

/**
 * @brief Renders the key between a `{` and the `}` that closes it, trimmed.
 *
 * @param[in]     _key      the first byte after the `{`.
 * @param[in]     _length   the bytes before the `}`.
 * @param[in]     _lookup   the lookup, or NULL.
 * @param[in]     _context  what the lookup is given.
 * @param[in,out] _out      the string.
 *
 * @return 1, or 0 when the lookup failed.
 */
static int32_t
d_internal_text_ph_key(
    const char*            _key,
    size_t                 _length,
    dj_text_placeholder_fn _lookup,
    void*                  _context,
    struct dj_string*      _out
)
{
    size_t begin = 0u;
    size_t end   = _length;

    while ( (begin < end) &&
            (d_internal_text_ph_is_space(_key[begin])) )
    {
        ++begin;
    }

    while ( (end > begin) &&
            (d_internal_text_ph_is_space(_key[end - 1u])) )
    {
        --end;
    }

    if (_lookup == NULL)
    {
        return 1;
    }

    return _lookup(_context,
                   _key + begin,
                   end - begin,
                   _out);
}

/*
d_text_placeholder_render
  DPlaceholderParser::scan, rendering each segment as it is found.
*/
int32_t
d_text_placeholder_render(
    const char*            _format,
    size_t                 _length,
    dj_text_placeholder_fn _lookup,
    void*                  _context,
    struct dj_string*      _out
)
{
    size_t i     = 0u;
    size_t j     = 0u;
    size_t start = 0u;

    if (_out == NULL)
    {
        return 0;
    }

    if (_format == NULL)
    {
        return 1;
    }

    while (i < _length)
    {
        // an escaped brace is one literal brace
        if ( ( (_format[i] == '{') ||
               (_format[i] == '}') )  &&
             ((i + 1u) < _length)     &&
             (_format[i + 1u] == _format[i]) )
        {
            if ( (!d_internal_text_ph_put(_out,
                                          _format + start,
                                          i - start)) ||
                 (!d_internal_text_ph_put(_out,
                                          _format + i,
                                          1u)) )
            {
                return 0;
            }

            i    += 2u;
            start = i;

            continue;
        }

        if (_format[i] == '{')
        {
            // the first '}' after it closes the key
            for (j = i + 1u; j < _length; ++j)
            {
                if (_format[j] == '}')
                {
                    break;
                }
            }

            if (j < _length)
            {
                if ( (!d_internal_text_ph_put(_out,
                                              _format + start,
                                              i - start)) ||
                     (!d_internal_text_ph_key(_format + i + 1u,
                                              j - i - 1u,
                                              _lookup,
                                              _context,
                                              _out)) )
                {
                    return 0;
                }

                i     = j + 1u;
                start = i;

                continue;
            }
        }

        // a brace unclosed, a brace alone, and every other byte stay literal
        ++i;
    }

    return d_internal_text_ph_put(_out,
                                  _format + start,
                                  _length - start);
}

/*
d_text_placeholder_render_z
  d_text_placeholder_render over the string's length.
*/
int32_t
d_text_placeholder_render_z(
    const char*            _format,
    dj_text_placeholder_fn _lookup,
    void*                  _context,
    struct dj_string*      _out
)
{
    return d_text_placeholder_render(_format,
                                     (_format != NULL) ? strlen(_format) : 0u,
                                     _lookup,
                                     _context,
                                     _out);
}
