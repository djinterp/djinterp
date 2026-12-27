/*******************************************************************************
* djinterp [render]                                                     axes3d.h
*
* The three axes about a space of numbers: a floor and the two walls the reader
* looks at from within, with lines at every number, and what they are written
* along the sides that are nearest.
*   They are drawn in a scene, for a stage that has been looked at (stage3d.h)
* and before its picture, which hides what is behind it. However the space is
* turned, the walls are those at the back and the words stand outside; where two
* would lie over each other one is left out.
*
* HOW TO USE
* ----------
*     struct dj_axis3d axes[3];
*
*     axes[0] = d_axis3d_numbers(d_scale2d_linear(0.0, 40.0, 5u, true));
*     axes[1] = d_axis3d_numbers(land.scale);
*     axes[2] = d_axis3d_names(names, 4u);
*     axes[1].label = "Height";
*     d_axes3d_draw(axes, &look, stage, corner, land.low, land.high, &labels,
*                   scene);
*     d_stage3d_picture(stage, &picture);          // over them
*
* OPTIONS
* -------
*   A dj_axis3d's fields, once it is made.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/axes3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AN AXIS
    -------
    1.  The types
         1.  dj_axis3d_name_fn
         2.  dj_axis3d
    2.  Making one
         1.  d_axis3d_numbers
         2.  d_axis3d_names
         3.  d_axis3d_over
    3.  Asking it
         1.  d_axis3d_count
         2.  d_axis3d_place
         3.  d_axis3d_text
2.  ABOUT A SPACE
    -------------
    1.  Drawing them
         1.  d_axes3d_draw
*/

#ifndef DJINTERP_C_RENDER_AXES3D_H
#define DJINTERP_C_RENDER_AXES3D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "./affine2d.h"                           // dj_point2d
#include "./labels2d.h"                           // dj_labels2d
#include "./look2d.h"                             // dj_look2d
#include "./scale2d.h"                            // dj_scale2d
#include "./scene2d.h"                            // dj_scene2d
#include "./stage3d.h"                            // dj_stage3d
#include "./vec3d.h"                              // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  AN AXIS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_axis3d_name_fn
//   type: what a name along an axis says, terminated: one there is, or one it
// writes in the room it is given.
typedef const char* (*dj_axis3d_name_fn)(const void* _state,
                                         uint32_t    _at,
                                         char        _room[D_NUMBER_TEXT_MAX]);

// 1.1.2
// dj_axis3d
//   struct: what runs along a side of a space: numbers by a scale, whose places
// are 0 to 1 along it; or names, each at the number it has, from 0.
struct dj_axis3d
{
    struct dj_scale2d     scale;
    struct dj_number_text format;  // how its numbers are written; their
                                   // decimals are the scale's
    const char*           label;   // what it is of; "" for nothing
    dj_axis3d_name_fn     name;    // NULL for numbers
    const void*           state;   // the name's own, which outlives it
    uint32_t              count;   // how many names; 0 for numbers
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief An axis of numbers.
 *
 * @param[in] _scale  where they are, from 0 to 1 along it, as a scale is made.
 * @return it.
 */
struct dj_axis3d
d_axis3d_numbers(
    struct dj_scale2d _scale
);

// 1.2.2
/**
 * @brief An axis of names, the first at its beginning and the last at its end.
 *
 * @param[in] _names  the names, terminated, which outlive it.
 * @param[in] _count  how many.
 * @return it.
 */
struct dj_axis3d
d_axis3d_names(
    const char* const* _names,
    uint32_t           _count
);

// 1.2.3
/**
 * @brief An axis over some numbers, from where a person would begin to where
 *        they would end.
 *
 * @param[in] _least  the least of them.
 * @param[in] _most   the most.
 * @param[in] _ticks  about how many are said.
 * @param[in] _whole  whether none of them has a fraction.
 * @param[in] _held   whether it goes from the least to the most, and no
 *                    further.
 * @return it.
 */
struct dj_axis3d
d_axis3d_over(
    double   _least,
    double   _most,
    uint32_t _ticks,
    bool     _whole,
    bool     _held
);

// 1.3    Asking it
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief How many things an axis says.
 *
 * @param[in] _axis  the axis.
 * @return how many.
 */
D_STATIC_INLINE
uint32_t
d_axis3d_count(
    const struct dj_axis3d* _axis
)
{
    return (_axis->count > 0u)
           ? _axis->count
           : d_scale2d_tick_count(&_axis->scale);
}

// 1.3.2
/**
 * @brief Where one of them is.
 *
 * @param[in] _axis  the axis.
 * @param[in] _at    which.
 * @return it, 0 to 1 along the axis.
 */
D_STATIC_INLINE
double
d_axis3d_place(
    const struct dj_axis3d* _axis,
    uint32_t                _at
)
{
    const double value = (_axis->count > 0u) ? (double)_at : d_scale2d_tick(
                                                                 &_axis->scale,
                                                                 _at);

    return d_scale2d_place(&_axis->scale,
                           value);
}

// 1.3.3
/**
 * @brief What one of them says.
 *
 * @param[in]  _axis  the axis.
 * @param[in]  _at    which.
 * @param[out] _room  may receive it.
 * @return the text, terminated.
 */
const char*
d_axis3d_text(
    const struct dj_axis3d* _axis,
    uint32_t                _at,
    char                    _room[D_NUMBER_TEXT_MAX]
);


//==============================================================================
// 2.  ABOUT A SPACE
//==============================================================================

// 2.1    Drawing them
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws the floor and the walls behind a space of numbers, and what is
 *        written along its sides.
 *
 * @param[in]     _axes    what runs along, up and nearer.
 * @param[in]     _look    what they look like.
 * @param[in]     _stage   the stage, looked at.
 * @param[in]     _corner  the near corner of the stage's picture in the scene.
 * @param[in]     _low     the low corner of the space.
 * @param[in]     _high    its high corner.
 * @param[in,out] _labels  where there are words already; theirs are added.
 * @param[in,out] _scene   the scene.
 */
void
d_axes3d_draw(
    const struct dj_axis3d   _axes[3],
    const struct dj_look2d*  _look,
    const struct dj_stage3d* _stage,
    struct dj_point2d        _corner,
    struct dj_vec3d          _low,
    struct dj_vec3d          _high,
    struct dj_labels2d*      _labels,
    struct dj_scene2d*       _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_AXES3D_H
