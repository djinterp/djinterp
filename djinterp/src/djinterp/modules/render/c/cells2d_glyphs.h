/*******************************************************************************
* djinterp [render]                                             cells2d_glyphs.h
*
* What a cell of a terminal can look like: the characters that fill some of one,
* those that are lines, and how many cells a character of a text takes. Nothing
* installs it.
*
* HOW TO USE
* ----------
*     // the character that is most like what a shape covers of a cell
*     glyph = d_cells2d_internal_glyph_like(parts, false);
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
* path:      /src/djinterp/modules/render/c/cells2d_glyphs.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHAPES
    ------
    1.  The parts of a cell
         1.  D_CELLS2D_INTERNAL_PART
         2.  dj_cells2d_glyph
         3.  d_cells2d_internal_parts_count
         4.  d_cells2d_internal_glyph_like
    2.  Lines
         1.  d_cells2d_internal_line_sides
         2.  d_cells2d_internal_line_of
2.  TEXT
    ----
    1.  How much room it takes
         1.  d_cells2d_internal_code_width
         2.  d_cells2d_internal_text_next
         3.  d_cells2d_internal_text_cells
    2.  Where it is
         1.  D_CELLS2D_INTERNAL_FARTHEST
         2.  d_cells2d_internal_cell
*/

#ifndef DJINTERP_C_RENDER_CELLS2D_GLYPHS_H
#define DJINTERP_C_RENDER_CELLS2D_GLYPHS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SHAPES
//==============================================================================

// 1.1    The parts of a cell
//------------------------------------------------------------------------------
// 1.1.1
// D_CELLS2D_INTERNAL_PART, _ALL, _UPPER
//   constants: how many parts a cell has across and down where what covers it
// is looked at. A cell's parts are the bits of a number, its first row the
// first eight; all of them, and those of its upper half.
#define D_CELLS2D_INTERNAL_PART  8
#define D_CELLS2D_INTERNAL_ALL   UINT64_C(0xFFFFFFFFFFFFFFFF)
#define D_CELLS2D_INTERNAL_UPPER UINT64_C(0x00000000FFFFFFFF)

// 1.1.2
// dj_cells2d_glyph
//   struct: a character that fills some of its cell, and which parts. One that
// is turned is drawn in the colour behind it, on its own.
struct dj_cells2d_glyph
{
    uint32_t code;
    uint64_t parts;
    bool     turned;
};

// 1.1.3
/**
 * @brief Counts the parts of a cell that are set.
 *
 * @param[in] _parts  the parts.
 * @return how many.
 */
uint32_t
d_cells2d_internal_parts_count(
    uint64_t _parts
);

// 1.1.4
/**
 * @brief Finds the character that is most like a shape.
 *
 * @param[in] _shape  the parts the shape covers.
 * @param[in] _ascii  whether only what ASCII has will do.
 * @return it; one with no part, or with all.
 */
struct dj_cells2d_glyph
d_cells2d_internal_glyph_like(
    uint64_t _shape,
    bool     _ascii
);

// 1.2    Lines
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Which sides of a cell a character of lines goes to.
 *
 * @param[in] _code  the character.
 * @return them, a bit for each; 0 for one of no lines.
 */
uint32_t
d_cells2d_internal_line_sides(
    uint32_t _code
);

// 1.2.2
/**
 * @brief The character of a line that goes from the middle of a cell to some of
 *        its sides.
 *
 * @param[in] _sides  them, a bit for each: the near one, the far one, up, down.
 * @return it.
 */
uint32_t
d_cells2d_internal_line_of(
    uint32_t _sides
);


//==============================================================================
// 2.  TEXT
//==============================================================================

// 2.1    How much room it takes
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief How many cells a character takes: two for those of the scripts that
 *        are written in squares, and for most small pictures.
 *
 * @param[in] _code  the character.
 * @return 0 for one that is written on the one before, 1 or 2.
 */
uint32_t
d_cells2d_internal_code_width(
    uint32_t _code
);

// 2.1.2
/**
 * @brief Reads the next character of a text that has a cell of its own.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  how much of it is left.
 * @param[out] _code  receives the character; 0 for none.
 * @return how many bytes it took, those before it that have none among them.
 */
size_t
d_cells2d_internal_text_next(
    const char* _text,
    size_t      _size,
    uint32_t*   _code
);

// 2.1.3
/**
 * @brief How many cells a text takes.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its length.
 * @return how many.
 */
long
d_cells2d_internal_text_cells(
    const char* _text,
    size_t      _size
);

// 2.2    Where it is
//------------------------------------------------------------------------------
// 2.2.1
// D_CELLS2D_INTERNAL_FARTHEST
//   constant: how many cells off a thing may be before it is taken to be that
// far: no paper is as wide, and a sum of a few of these is still a long.
#define D_CELLS2D_INTERNAL_FARTHEST 1e6

// 2.2.2
/**
 * @brief Which column or row a place is in.
 *
 * @param[in] _place  the place, in cells.
 * @return it, held to D_CELLS2D_INTERNAL_FARTHEST either way; the last for a
 *         NaN.
 */
long
d_cells2d_internal_cell(
    double _place
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CELLS2D_GLYPHS_H
