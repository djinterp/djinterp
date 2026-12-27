/*******************************************************************************
* djinterp [render]                                                     font2d.h
*
* Letters as paths.
*   A font here is one of two things. A TrueType file's bytes, read as they
* lie: its outlines, its widths and the kerning of its kern table. Or the
* module's own letters, which need no file: skeletons, drawn by a round pen of
* any weight, that cover ASCII, the accented letters of western Europe, and the
* marks a chart uses. A picture that has no font still has words.
*   Text is laid out one line at a time, left to right, a glyph after a glyph:
* there is no shaping, so a script that joins its letters is not served.
* Lengths are in ems: a width of 0.5 is half the size asked for.
*
* HOW TO USE
* ----------
*     struct dj_font2d font;
*
*     d_font2d_init_builtin(&font, D_FONT2D_REGULAR);
*     d_font2d_add_text(&font, "Cost", 4, 14.0, 20.0, 40.0, &path);
*     ...  // fill the path by the nonzero rule
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The module's own
* letters take their pen's weight when they are readied.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/font2d.h
* link(s):   https://learn.microsoft.com/typography/opentype/spec/
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Fonts
         1.  D_FONT2D_REGULAR
         2.  D_FONT2D_BOLD
         3.  dj_font2d_status
         4.  dj_font2d
2.  OPERATIONS
    ----------
    1.  Making one
         1.  d_font2d_init_builtin
         2.  d_font2d_init_truetype
    2.  Letters
         1.  d_font2d_has
         2.  d_font2d_advance
         3.  d_font2d_kern
         4.  d_font2d_add_glyph
    3.  Lines of text
         1.  d_font2d_text_width
         2.  d_font2d_add_text
*/

#ifndef DJINTERP_C_RENDER_FONT2D_H
#define DJINTERP_C_RENDER_FONT2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./path2d.h"             // dj_path2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Fonts
//------------------------------------------------------------------------------
// 1.1.1
// D_FONT2D_REGULAR
//   constant: the pen of the module's own letters for running text, in ems.
#define D_FONT2D_REGULAR 0.085

// 1.1.2
// D_FONT2D_BOLD
//   constant: their pen for a heading, in ems.
#define D_FONT2D_BOLD 0.13

// 1.1.3
// dj_font2d_status
//   enum: what became of a font's bytes.
enum dj_font2d_status
{
    D_FONT2D_OK          = 0,
    D_FONT2D_NOT_A_FONT  = 1,  // no TrueType font, or not that many in a
                               // collection
    D_FONT2D_DAMAGED     = 2,  // a table it cannot do without is missing or
                               // runs past the end
    D_FONT2D_NO_OUTLINES = 3   // its outlines are not TrueType's: a CFF font,
                               // or one of pictures
};

// 1.1.4
// dj_font2d
//   struct: a font. A program reads its first four measures, in ems, and
// leaves the rest to the functions below.
struct dj_font2d
{
    double         ascent;    // how far above the baseline its letters reach
    double         descent;   // how far below it
    double         line_gap;  // what it asks for between lines besides
    double         x_height;  // how high a letter with nothing above it is
    double         weight;    // the pen of the module's own letters; 0 for a
                              // file's
    const uint8_t* bytes;     // a file's; NULL for the module's own
    size_t         length;
    uint32_t       cmap;      // where each table begins; 0 for none
    uint32_t       glyf;
    uint32_t       hmtx;
    uint32_t       kern;
    uint32_t       loca;
    uint32_t       glyphs;    // how many it has
    uint32_t       metrics;   // how many have a width of their own
    uint32_t       units;     // of its own to an em
    bool           wide;      // its glyphs' places take four bytes
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Making one
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Readies the module's own letters. They hold no memory, and there is
 *        nothing to release.
 *
 * @param[out] _font    the font.
 * @param[in]  _weight  the pen's width in ems: D_FONT2D_REGULAR,
 *                      D_FONT2D_BOLD, or between a hair's and 0.2; held to
 *                      that.
 */
void
d_font2d_init_builtin(
    struct dj_font2d* _font,
    double            _weight
);

// 2.1.2
/**
 * @brief Readies a TrueType font from its file's bytes. Nothing read from them
 *        is trusted: a glyph that points outside them is empty.
 *
 * @param[out] _font    the font; the module's own letters on a failure.
 * @param[in]  _bytes   the file, which outlives the font.
 * @param[in]  _length  its length.
 * @param[in]  _index   which font of a collection; 0 for a file of one.
 * @return D_FONT2D_OK, or why the bytes cannot be used.
 */
enum dj_font2d_status
d_font2d_init_truetype(
    struct dj_font2d* _font,
    const uint8_t*    _bytes,
    size_t            _length,
    uint32_t          _index
);

// 2.2    Letters
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Whether a font has a letter.
 *
 * @param[in] _font        the font.
 * @param[in] _code_point  the letter.
 * @return true if it does; a box stands for one it does not.
 */
bool
d_font2d_has(
    const struct dj_font2d* _font,
    uint32_t                _code_point
);

// 2.2.2
/**
 * @brief How far the next letter is from a letter.
 *
 * @param[in] _font        the font.
 * @param[in] _code_point  the letter.
 * @return the distance, in ems.
 */
double
d_font2d_advance(
    const struct dj_font2d* _font,
    uint32_t                _code_point
);

// 2.2.3
/**
 * @brief How much nearer, or farther, a pair of letters is set.
 *
 * @param[in] _font   the font.
 * @param[in] _left   the first letter.
 * @param[in] _right  the second.
 * @return what is added to the distance, in ems; 0 for most pairs.
 */
double
d_font2d_kern(
    const struct dj_font2d* _font,
    uint32_t                _left,
    uint32_t                _right
);

// 2.2.4
/**
 * @brief Adds a letter to a path, to be filled by the nonzero rule.
 *
 * @param[in]     _font        the font.
 * @param[in]     _code_point  the letter.
 * @param[in]     _size        its size: an em, in the path's unit.
 * @param[in]     _x           where it begins.
 * @param[in]     _y           its baseline.
 * @param[in,out] _path        receives the letter; lost where memory runs out.
 */
void
d_font2d_add_glyph(
    const struct dj_font2d* _font,
    uint32_t                _code_point,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
);

// 2.3    Lines of text
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief How wide a line of text is.
 *
 * @param[in] _font    the font.
 * @param[in] _text    the text, UTF-8; what is not is taken a byte at a time
 *                     as letters the font does not have.
 * @param[in] _length  its length in bytes.
 * @param[in] _size    an em, in the unit asked for.
 * @return the width.
 */
double
d_font2d_text_width(
    const struct dj_font2d* _font,
    const char*             _text,
    size_t                  _length,
    double                  _size
);

// 2.3.2
/**
 * @brief Adds a line of text to a path, to be filled by the nonzero rule.
 *
 * @param[in]     _font    the font.
 * @param[in]     _text    the text, as d_font2d_text_width takes it.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _size    an em, in the path's unit.
 * @param[in]     _x       where it begins.
 * @param[in]     _y       its baseline.
 * @param[in,out] _path    receives the letters; lost where memory runs out.
 * @return the line's width.
 */
double
d_font2d_add_text(
    const struct dj_font2d* _font,
    const char*             _text,
    size_t                  _length,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_FONT2D_H
