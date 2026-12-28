/*******************************************************************************
* djinterp [utility]                                                color_text.c
*
*   Two digits a channel, out and in (color_text.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/color/color_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/color/color_text.h"  // corresponding header
// std
#include <string.h>  // strchr
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  COLORS AS TEXT
//==============================================================================

/*
d_color_rgba_u8_write_text
  Two digits a channel, small letters.
*/
size_t
d_color_rgba_u8_write_text(
    struct dj_color_rgba_u8 _color,
    char                    _out[D_COLOR_TEXT_MAX]
)
{
    static const char DIGITS[] = "0123456789abcdef";
    const uint8_t     bytes[4] = { _color.r, _color.g, _color.b, _color.a };
    const size_t      count    = (_color.a == 255u) ? 3u : 4u;

    _out[0] = '#';

    for (size_t at = 0u; at < count; ++at)
    {
        _out[1u + (2u * at)] = DIGITS[bytes[at] >> 4];
        _out[2u + (2u * at)] = DIGITS[bytes[at] & 15u];
    }

    _out[1u + (2u * count)] = '\0';

    return 1u + (2u * count);
}

/*
d_color_rgba_u8_read_text
  A digit at a time, each pair a channel.
*/
bool
d_color_rgba_u8_read_text(
    const char*              _text,
    size_t                   _size,
    struct dj_color_rgba_u8* _out
)
{
    static const char DIGITS[] = "0123456789abcdefABCDEF";
    uint8_t           bytes[4] = { 0u, 0u, 0u, 255u };

    if ( ( (_size != 7u) &&
           (_size != 9u) ) ||
         (_text[0] != '#') )
    {
        return false;
    }

    for (size_t at = 1u; at < _size; ++at)
    {
        const char* found = (_text[at] == '\0') ? NULL : strchr(DIGITS,
                                                                _text[at]);

        if (!found)
        {
            return false;
        }

        const int digit = (int)(found - DIGITS);
        const int high  = ((at % 2u) == 1u) ? 0 : (bytes[(at - 1u) / 2u] << 4);

        bytes[(at - 1u) / 2u] =
            (uint8_t)(high + ((digit < 16) ? digit : (digit - 6)));
    }

    *_out = d_color_rgba_u8_make(bytes[0],
                                 bytes[1],
                                 bytes[2],
                                 bytes[3]);

    return true;
}
