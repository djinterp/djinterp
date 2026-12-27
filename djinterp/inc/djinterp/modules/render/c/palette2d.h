/*******************************************************************************
* djinterp [render]                                                  palette2d.h
*
* The colours a picture of data is drawn in: its paper and its inks, eight hues
* for what is told apart by name, a run of one hue for what is more or less, and
* a pair for what is above or below something.
*   The hues are told apart by people who see no red or no green when they are
* next to each other, on white and on near black, and are given in their order:
* a ninth series is not another hue but grey, as is all that does not matter.
* Colour follows the thing: ask for a series by its place in the data, not in
* what is shown of it.
*   Every field can be set to another colour once a palette is made; what is
* asked of it goes by what it then has.
*
* HOW TO USE
* ----------
*     const struct dj_palette2d look = d_palette2d_of_paper(white);
*
*     scene.background = d_scene2d_paint_solid(look.paper, 0u);
*     bar->fill = d_scene2d_paint_solid(d_palette2d_series(&look, 0u), 0u);
*     text->fill = d_scene2d_paint_solid(look.quiet, 0u);
*     cell->fill = d_scene2d_paint_solid(d_palette2d_ramp(&look, 0.8), 0u);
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
* path:      /inc/djinterp/modules/render/c/palette2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PALETTES
    --------
    1.  The type
         1.  D_PALETTE2D_SERIES
         2.  dj_palette2d
    2.  Making one
         1.  d_palette2d_make
         2.  d_palette2d_of_paper
    3.  Asking one
         1.  d_palette2d_series
         2.  d_palette2d_ramp
         3.  d_palette2d_diverging
         4.  d_palette2d_ink_on
*/

#ifndef DJINTERP_C_RENDER_PALETTE2D_H
#define DJINTERP_C_RENDER_PALETTE2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PALETTES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// D_PALETTE2D_SERIES
//   constant: how many series have a hue of their own.
#define D_PALETTE2D_SERIES 8u

// 1.1.2
// dj_palette2d
//   struct: the colours of a picture.
struct dj_palette2d
{
    bool                    dark;    // it is light on dark
    struct dj_color_rgba_u8 paper;
    struct dj_color_rgba_u8 ink;     // what is read first
    struct dj_color_rgba_u8 quiet;   // what is read second
    struct dj_color_rgba_u8 grid;    // what is behind everything
    struct dj_color_rgba_u8 axis;    // where a scale stands
    struct dj_color_rgba_u8 other;   // what has no hue of its own
    struct dj_color_rgba_u8 low;     // far below something
    struct dj_color_rgba_u8 middle;  // about there
    struct dj_color_rgba_u8 high;    // far above it
    bool                    ramped;  // amounts go from little to much, and not
                                     // by the hue there is for them
    struct dj_color_rgba_u8 little;  // none of an amount
    struct dj_color_rgba_u8 much;    // the most of it
    struct dj_color_rgba_u8 series[D_PALETTE2D_SERIES];
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The colours that go with a paper and an ink.
 *
 * @param[in] _paper  the paper.
 * @param[in] _ink    the ink.
 * @return the palette.
 */
struct dj_palette2d
d_palette2d_make(
    struct dj_color_rgba_u8 _paper,
    struct dj_color_rgba_u8 _ink
);

// 1.2.2
/**
 * @brief The colours that go with a paper, its ink the one that is read on it.
 *
 * @param[in] _paper  the paper.
 * @return the palette.
 */
struct dj_palette2d
d_palette2d_of_paper(
    struct dj_color_rgba_u8 _paper
);

// 1.3    Asking one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The colour of a series, or of a group.
 *
 * @param[in] _palette  the palette.
 * @param[in] _at       which, from 0, by its place in the data.
 * @return it; one grey for all that come after the last with a hue.
 */
D_STATIC_INLINE
struct dj_color_rgba_u8
d_palette2d_series(
    const struct dj_palette2d* _palette,
    uint32_t                   _at
)
{
    return (_at < D_PALETTE2D_SERIES) ? _palette->series[_at] : _palette->other;
}

// 1.3.2
/**
 * @brief The colour of an amount.
 *
 * @param[in] _palette  the palette.
 * @param[in] _t        how much of the most there is, 0 to 1.
 * @return it: one hue, near the paper for little and far from it for much; or
 *         between the two colours the palette has for them.
 */
struct dj_color_rgba_u8
d_palette2d_ramp(
    const struct dj_palette2d* _palette,
    double                     _t
);

// 1.3.3
/**
 * @brief The colour of an amount above or below something.
 *
 * @param[in] _palette  the palette.
 * @param[in] _t        how far, -1 for the most below to 1 for the most above.
 * @return it.
 */
struct dj_color_rgba_u8
d_palette2d_diverging(
    const struct dj_palette2d* _palette,
    double                     _t
);

// 1.3.4
/**
 * @brief What is written on a colour, so that it can be read.
 *
 * @param[in] _color  what is behind the words.
 * @return white, or near black.
 */
struct dj_color_rgba_u8
d_palette2d_ink_on(
    struct dj_color_rgba_u8 _color
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PALETTE2D_H
