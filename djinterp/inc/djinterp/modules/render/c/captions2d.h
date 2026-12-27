/*******************************************************************************
* djinterp [render]                                                 captions2d.h
*
* The words about a picture: its title with a line under it, the keys that say
* what its colours are, one by one or from the least to the most, and a name
* over a thing in it.
*   A title and keys are drawn from a corner in the width they are given, and
* say how high they were, so that what comes after goes under them; with no
* scene they are measured and not drawn.
*
* HOW TO USE
* ----------
*     double top = d_captions2d_title(scene, &look, 0.0, 0.0, 600.0, "Sales",
*                                     "by region, 2026");
*
*     top += d_captions2d_keys(scene, &look, 0.0, top, 600.0, keys, 3u);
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
* path:      /inc/djinterp/modules/render/c/captions2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TITLES
    ------
    1.  Above a picture
         1.  d_captions2d_title
2.  KEYS
    ----
    1.  What a colour is
         1.  dj_key2d_mark
         2.  dj_key2d
         3.  d_captions2d_keys
    2.  From the least to the most
         1.  D_CAPTIONS2D_RANGE
         2.  d_captions2d_range
3.  NAMES
    -----
    1.  Over a thing
         1.  d_captions2d_name
*/

#ifndef DJINTERP_C_RENDER_CAPTIONS2D_H
#define DJINTERP_C_RENDER_CAPTIONS2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_point2d
#include "./labels2d.h"           // dj_labels2d
#include "./look2d.h"             // dj_look2d
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TITLES
//==============================================================================

// 1.1    Above a picture
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a title, and what is said under it.
 *
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @param[in]     _look   the look.
 * @param[in]     _x      their near corner, across.
 * @param[in]     _y      the same, down.
 * @param[in]     _width  how wide they may be.
 * @param[in]     _title  the title; "" for none.
 * @param[in]     _about  what is said under it; "" for nothing.
 * @return how high they are, with the room after them; 0 for neither.
 */
double
d_captions2d_title(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    double                  _x,
    double                  _y,
    double                  _width,
    const char*             _title,
    const char*             _about
);


//==============================================================================
// 2.  KEYS
//==============================================================================

// 2.1    What a colour is
//------------------------------------------------------------------------------
// 2.1.1
// dj_key2d_mark
//   enum: what is drawn beside a key's words: what the picture draws of it. A
// symbol is D_KEY2D_SYMBOL and which of dj_path2d_symbol it is.
enum dj_key2d_mark
{
    D_KEY2D_BOX    = 0,
    D_KEY2D_LINE   = 1,
    D_KEY2D_DOT    = 2,
    D_KEY2D_SYMBOL = 16
};

// 2.1.2
// dj_key2d
//   struct: a colour of the picture and what it stands for.
struct dj_key2d
{
    const char*             label;
    struct dj_scene2d_paint paint;
    enum dj_key2d_mark      mark;
};

// 2.1.3
/**
 * @brief Draws keys in rows, as many to a row as it has room for.
 *
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @param[in]     _look   the look.
 * @param[in]     _x      their near corner, across.
 * @param[in]     _y      the same, down.
 * @param[in]     _width  how wide a row may be.
 * @param[in]     _keys   the keys.
 * @param[in]     _count  how many.
 * @return how high they are, with the room after them; 0 for none.
 */
double
d_captions2d_keys(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    double                  _x,
    double                  _y,
    double                  _width,
    const struct dj_key2d*  _keys,
    uint32_t                _count
);

// 2.2    From the least to the most
//------------------------------------------------------------------------------
// 2.2.1
// D_CAPTIONS2D_RANGE
//   constant: how many colours the key of a range is drawn with, the first the
// least's and the last the most's.
#define D_CAPTIONS2D_RANGE 9u

// 2.2.2
/**
 * @brief Draws the key of a range: its colours from the least to the most, and
 *        what those are at its ends.
 *
 * @param[in,out] _scene   the scene; NULL to measure it alone.
 * @param[in]     _look    the look.
 * @param[in]     _x       its near corner, across.
 * @param[in]     _y       the same, down.
 * @param[in]     _colors  D_CAPTIONS2D_RANGE colours, evenly spread.
 * @param[in]     _least   what the least is, written.
 * @param[in]     _most    what the most is.
 * @return how high it is.
 */
double
d_captions2d_range(
    struct dj_scene2d*             _scene,
    const struct dj_look2d*        _look,
    double                         _x,
    double                         _y,
    const struct dj_color_rgba_u8* _colors,
    const char*                    _least,
    const char*                    _most
);


//==============================================================================
// 3.  NAMES
//==============================================================================

// 3.1    Over a thing
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Writes a name over a point, on a little paper for it to be read on
 *        anything, where there is room for it.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _look    the look.
 * @param[in,out] _labels  where there are words already, and which box they are
 *                         kept in.
 * @param[in]     _at      the point.
 * @param[in]     _text    the name, terminated.
 * @return true if there was room, which is now taken.
 */
bool
d_captions2d_name(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    struct dj_labels2d*     _labels,
    struct dj_point2d       _at,
    const char*             _text
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CAPTIONS2D_H
