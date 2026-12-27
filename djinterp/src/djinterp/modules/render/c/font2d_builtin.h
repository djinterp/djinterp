/*******************************************************************************
* djinterp [render]                                             font2d_builtin.h
*
*   The module's own letters, for font2d.c alone. Nothing installs it.
*   A letter is a width and a skeleton: SVG path data, a hundredth of an em to
* the unit, y down from the baseline, drawn where the middle of the pen goes.
* An accented letter is a letter and a mark set over its middle.
*
* HOW TO USE
* ----------
*   d_font2d_internal_find gives a letter's entry, or the box that stands for
* one there is none of.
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
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/font2d_builtin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LETTERS
    -------
    1.  The entry
         1.  dj_font2d_letter
    2.  Finding one
         1.  d_font2d_internal_find
*/

#ifndef DJINTERP_C_RENDER_FONT2D_BUILTIN_H
#define DJINTERP_C_RENDER_FONT2D_BUILTIN_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  LETTERS
//==============================================================================

// 1.1    The entry
//------------------------------------------------------------------------------
// 1.1.1
// dj_font2d_letter
//   struct: a letter: what the pen draws, and the mark over it, if any.
struct dj_font2d_letter
{
    const char* draws;    // path data, or NULL for nothing
    const char* mark;     // path data about the letter's middle, or NULL
    double      advance;  // hundredths of an em
    double      lift;     // how far up the mark goes
};

// 1.2    Finding one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Finds a letter.
 *
 * @param[in]  _code_point  the letter.
 * @param[out] _out         receives its entry; the box's where there is none.
 * @return true, or false where there is none.
 */
bool
d_font2d_internal_find(
    uint32_t                 _code_point,
    struct dj_font2d_letter* _out
);


#endif  // DJINTERP_C_RENDER_FONT2D_BUILTIN_H
