/*******************************************************************************
* djinterp [render]                                                     plot3d.h
*
* A space in a picture: its title and its keys over it, the room that is left
* for what stands in the space, the axes about it, and words over it where there
* is room. What stands there is a stage's (stage3d.h): numbers as heights
* (heights3d.h), dots (dots3d.h), or a program's own meshes.
*
* HOW TO USE
* ----------
*     struct dj_plot3d plot;
*
*     d_plot3d_init(&plot, &look, d_rect2d_make(20.0, 20.0, 600.0, 400.0));
*     plot.title    = "Rainfall";
*     plot.axes[0]  = d_axis3d_names(months, 12u);
*     plot.axes[1]  = d_axis3d_numbers(land.scale);
*     plot.axes[2]  = d_axis3d_names(places, 4u);
*     plot.low      = land.low;
*     plot.high     = land.high;
*     d_plot3d_head(&plot, NULL, 0u, &scene);
*
*     if (d_heights3d_stand(&land, &look.palette, true, stage))
*     {
*         d_plot3d_look(&plot, stage);
*         d_plot3d_frame(&plot, stage, &scene);
*         d_plot3d_show(&plot, stage, &scene);
*     }
*
*     d_plot3d_release(&plot);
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
* path:      /inc/djinterp/modules/render/c/plot3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A SPACE IN A PICTURE
    --------------------
    1.  The type
         1.  dj_plot3d
    2.  Its life
         1.  d_plot3d_init
         2.  d_plot3d_release
2.  WHAT IS ABOUT IT
    ----------------
    1.  Over the space
         1.  d_plot3d_head
    2.  Where the space is
         1.  d_plot3d_look
         2.  d_plot3d_place
3.  DRAWING IT
    ----------
    1.  In a scene
         1.  d_plot3d_frame
         2.  d_plot3d_show
         3.  d_plot3d_word
         4.  d_plot3d_outline
*/

#ifndef DJINTERP_C_RENDER_PLOT3D_H
#define DJINTERP_C_RENDER_PLOT3D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
#include "./axes3d.h"             // dj_axis3d
#include "./captions2d.h"         // dj_key2d
#include "./labels2d.h"           // dj_labels2d
#include "./look2d.h"             // dj_look2d
#include "./mesh3d.h"             // dj_mesh3d
#include "./scene2d.h"            // dj_scene2d
#include "./stage3d.h"            // dj_stage3d
#include "./vec3d.h"              // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A SPACE IN A PICTURE
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_plot3d
//   struct: a space in a picture. Its words are the program's.
struct dj_plot3d
{
    struct dj_look2d      look;
    const char*           title;    // "" for none
    const char*           about;    // what is said under it
    struct dj_rect2d      whole;    // all the room there is
    struct dj_rect2d      room;     // found: what is left for the space
    struct dj_stage3d_eye eye;      // from where it is looked at
    struct dj_vec3d       low;      // the corners of the space
    struct dj_vec3d       high;
    struct dj_axis3d      axes[3];  // what runs along, up and nearer
    struct dj_labels2d    words;    // where there are some
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins a plot of a space of numbers: twice as wide and as deep as it
 *        is a little more than high, its axes from 0 to 1.
 *
 * @param[out] _out    the plot, which d_plot3d_release frees.
 * @param[in]  _look   what it looks like, which is copied.
 * @param[in]  _whole  all the room there is for it.
 */
void
d_plot3d_init(
    struct dj_plot3d*       _out,
    const struct dj_look2d* _look,
    struct dj_rect2d        _whole
);

// 1.2.2
/**
 * @brief Frees what a plot holds; what is drawn is the scene's.
 *
 * @param[in,out] _plot  the plot.
 */
void
d_plot3d_release(
    struct dj_plot3d* _plot
);


//==============================================================================
// 2.  WHAT IS ABOUT IT
//==============================================================================

// 2.1    Over the space
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws the title of a plot, what is said under it, and its keys, and
 *        leaves the rest of the room to the space.
 *
 * @param[in,out] _plot   the plot.
 * @param[in]     _keys   the keys; may be NULL for none.
 * @param[in]     _count  how many.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 */
void
d_plot3d_head(
    struct dj_plot3d*      _plot,
    const struct dj_key2d* _keys,
    uint32_t               _count,
    struct dj_scene2d*     _scene
);

// 2.2    Where the space is
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Looks at a stage in the room a plot has for it.
 *
 * @param[in]     _plot   the plot.
 * @param[in,out] _stage  the stage.
 */
D_STATIC_INLINE
void
d_plot3d_look(
    const struct dj_plot3d* _plot,
    struct dj_stage3d*      _stage
)
{
    const double wide = _plot->room.x1 - _plot->room.x0;
    const double high = _plot->room.y1 - _plot->room.y0;

    d_stage3d_look(_stage,
                   _plot->low,
                   _plot->high,
                   &_plot->eye,
                   wide,
                   high,
                   _plot->look.palette.paper,
                   _plot->look.palette.ink);

    return;
}

// 2.2.2
/**
 * @brief Where a point of the space is in the scene.
 *
 * @param[in] _plot   the plot.
 * @param[in] _stage  the stage, looked at.
 * @param[in] _point  the point.
 * @return it.
 */
D_STATIC_INLINE
struct dj_point2d
d_plot3d_place(
    const struct dj_plot3d*  _plot,
    const struct dj_stage3d* _stage,
    struct dj_vec3d          _point
)
{
    struct dj_point2d place = d_stage3d_place(_stage,
                                              _point);

    place.x += _plot->room.x0;
    place.y += _plot->room.y0;

    return place;
}


//==============================================================================
// 3.  DRAWING IT
//==============================================================================

// 3.1    In a scene
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Draws the floor and the walls behind a space of numbers, and what is
 *        written along its sides; before the picture, which hides what is
 *        behind it.
 *
 * @param[in,out] _plot   the plot.
 * @param[in]     _stage  the stage, looked at.
 * @param[in,out] _scene  the scene.
 */
void
d_plot3d_frame(
    struct dj_plot3d*        _plot,
    const struct dj_stage3d* _stage,
    struct dj_scene2d*       _scene
);

// 3.1.2
/**
 * @brief Puts the picture of a stage in its room; what is drawn from here on is
 *        over the space.
 *
 * @param[in]     _plot   the plot.
 * @param[in,out] _stage  the stage, looked at, which may be let go of after.
 * @param[in,out] _scene  the scene.
 * @return its item, good until the next is added; NULL without memory.
 */
struct dj_scene2d_item*
d_plot3d_show(
    const struct dj_plot3d* _plot,
    struct dj_stage3d*      _stage,
    struct dj_scene2d*      _scene
);

// 3.1.3
/**
 * @brief Writes a word over a point of the picture, on a little paper, where
 *        there is room.
 *
 * @param[in,out] _plot   the plot.
 * @param[in]     _at     the point, in the scene.
 * @param[in]     _text   the word, terminated.
 * @param[in,out] _scene  the scene.
 * @return true if there was some.
 */
bool
d_plot3d_word(
    struct dj_plot3d*  _plot,
    struct dj_point2d  _at,
    const char*        _text,
    struct dj_scene2d* _scene
);

// 3.1.4
/**
 * @brief Adds the outline of a mesh in the picture, as a band would lie about
 *        its points: where a pointer finds it.
 *
 * @param[in]     _plot   the plot.
 * @param[in]     _stage  the stage, looked at.
 * @param[in]     _mesh   the mesh.
 * @param[out]    _box    receives the box its points are in.
 * @param[in,out] _scene  the scene.
 * @return the item, which is not seen; NULL without memory.
 */
struct dj_scene2d_item*
d_plot3d_outline(
    const struct dj_plot3d*  _plot,
    const struct dj_stage3d* _stage,
    const struct dj_mesh3d*  _mesh,
    struct dj_rect2d*        _box,
    struct dj_scene2d*       _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PLOT3D_H
