/*******************************************************************************
* djinterp [utility]                                                color_text.h
*
* A color of eight bits a channel as the text a style sheet, an SVG or a file of
* settings has it as: "#rrggbb", and "#rrggbbaa" where it can be seen through.
*
* HOW TO USE
* ----------
*     char                    text[D_COLOR_TEXT_MAX];
*     struct dj_color_rgba_u8 color;
*
*     d_color_rgba_u8_write_text(blue, text);                   // "#257de0"
*
*     if (d_color_rgba_u8_read_text("#257DE080", 9u, &color))   // half clear
*     {
*         ...
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/color/color_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COLORS AS TEXT
    --------------
    1.  How long one is
         1.  D_COLOR_TEXT_MAX
    2.  Writing and reading
         1.  d_color_rgba_u8_write_text
         2.  d_color_rgba_u8_read_text
*/

#ifndef DJINTERP_C_UTIL_COLOR_TEXT_H
#define DJINTERP_C_UTIL_COLOR_TEXT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../djinterp.h"  // framework root
#include "./color_rgb.h"     // dj_color_rgba_u8


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  COLORS AS TEXT
//==============================================================================

// 1.1    How long one is
//------------------------------------------------------------------------------
// 1.1.1
// D_COLOR_TEXT_MAX
//   constant: the room the longest of them takes, its terminator counted.
#define D_COLOR_TEXT_MAX 10u

// 1.2    Writing and reading
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Writes a color as "#rrggbb", or "#rrggbbaa" where it is not opaque.
 *
 * @param[in]  _color  the color.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_color_rgba_u8_write_text(
    struct dj_color_rgba_u8 _color,
    char                    _out[D_COLOR_TEXT_MAX]
);

// 1.2.2
/**
 * @brief Reads a color that is written as "#rrggbb" or "#rrggbbaa", in small
 *        letters or large.
 *
 * @param[in]  _text  the text; may be NULL only where _size is 0.
 * @param[in]  _size  its length.
 * @param[out] _out   receives the color.
 * @return true, or false where it is no such text, _out left as it was.
 */
bool
d_color_rgba_u8_read_text(
    const char*              _text,
    size_t                   _size,
    struct dj_color_rgba_u8* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COLOR_TEXT_H
