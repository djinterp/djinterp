/*******************************************************************************
* djinterp [render]                                                     text2d.h
*
* How wide a line of text is, from a fixed table, so that a picture is laid out
* alike on every platform: how wide a box is, where a label is cut, where a name
* is best broken in two. A platform draws the text in the room the table gave
* it, whatever its letters; no font is asked. Where the letters are djinterp's
* own or a file's, font2d.h measures those.
*   The table is a sans face's distances (close to Roboto's and Inter's), in
* ems, for ASCII; a letter with a mark takes its base letter's, and a character
* of the wide scripts one em.
*
* HOW TO USE
* ----------
*     double wide = d_text2d_width("Set Position", 12u, 13.0, 600);
*
*     // as much of a label as fits, with room for the ellipsis it then needs
*     bool   cut  = false;
*     size_t size = d_text2d_fit(label, strlen(label), 13.0, 90.0, 400, &cut);
*
*     // where a name goes to a second line
*     size_t space = d_text2d_break(name, strlen(name), 12.0, 400, &wide);
*
* OPTIONS
* -------
*   The weight, 400 for regular to 700 for bold: a heavier one is a little
* wider.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/text2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WIDTHS
    ------
    1.  Of a text
         1.  D_TEXT2D_ELLIPSIS
         2.  d_text2d_width
         3.  d_text2d_fit
    2.  In two lines
         1.  d_text2d_break
*/

#ifndef DJINTERP_C_RENDER_TEXT2D_H
#define DJINTERP_C_RENDER_TEXT2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WIDTHS
//==============================================================================

// 1.1    Of a text
//------------------------------------------------------------------------------
// 1.1.1
// D_TEXT2D_ELLIPSIS
//   constant: what stands for the rest of a text that is cut.
#define D_TEXT2D_ELLIPSIS "\xE2\x80\xA6"

// 1.1.2
/**
 * @brief How wide a line of text is.
 *
 * @param[in] _text    the text, UTF-8; may be NULL only where _size is 0.
 * @param[in] _size    its length in bytes.
 * @param[in] _em      an em.
 * @param[in] _weight  the weight, 100 to 900.
 * @return its width, in the unit of _em.
 */
double
d_text2d_width(
    const char* _text,
    size_t      _size,
    double      _em,
    int         _weight
);

// 1.1.3
/**
 * @brief How much of a line of text fits in a width.
 *
 * @param[in]  _text    the text, UTF-8; may be NULL only where _size is 0.
 * @param[in]  _size    its length in bytes.
 * @param[in]  _em      an em.
 * @param[in]  _width   the width there is, in the unit of _em.
 * @param[in]  _weight  the weight, 100 to 900.
 * @param[out] _cut     receives whether some was left out, which is when an
 *                      ellipsis is due.
 * @return how many of its bytes do; all of them, or as many as leave room for
 *         the ellipsis that is to follow.
 */
size_t
d_text2d_fit(
    const char* _text,
    size_t      _size,
    double      _em,
    double      _width,
    int         _weight,
    bool*       _cut
);

// 1.2    In two lines
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Where a line of text is best broken in two: at the space that makes
 *        the longer line the shortest.
 *
 * @param[in]  _text    the text, UTF-8; may be NULL only where _size is 0.
 * @param[in]  _size    its length in bytes.
 * @param[in]  _em      an em.
 * @param[in]  _weight  the weight, 100 to 900.
 * @param[out] _width   receives how wide the longer line is.
 * @return where the space is, which neither line has; _size where the text is
 *         better whole.
 */
size_t
d_text2d_break(
    const char* _text,
    size_t      _size,
    double      _em,
    int         _weight,
    double*     _width
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_TEXT2D_H
