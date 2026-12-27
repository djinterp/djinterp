/*******************************************************************************
* djinterp [render]                                                  picture2d.h
*
* Something that is drawn at the size it is asked for, and is given as pixels: a
* picture inside another.
*   A photograph, a heat map and a view of a solid are one to what draws them: a
* box, and a way to fill it. The way is a struct dj_picture2d_ops, so what is
* behind it may be an image that is scaled, or a renderer that draws again,
* sharp, for every size a page or a screen wants.
*
* HOW TO USE
* ----------
*   An image's pixels:
*     struct dj_picture2d picture;
*
*     d_picture2d_of_surface(&pixels, true, &picture);
*     ...
*     d_picture2d_draw(&picture, &surface);  // over all of it, at its size
*     d_picture2d_release(&picture);
*   Anything else gives its own ops, and what they work on.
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
* path:      /inc/djinterp/modules/render/c/picture2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PICTURES
    --------
    1.  The types
         1.  dj_picture2d_ops
         2.  dj_picture2d
    2.  Using one
         1.  d_picture2d_draw
         2.  d_picture2d_copy
         3.  d_picture2d_release
    3.  An image
         1.  d_picture2d_of_surface
*/

#ifndef DJINTERP_C_RENDER_PICTURE2D_H
#define DJINTERP_C_RENDER_PICTURE2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./surface2d.h"          // dj_surface2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PICTURES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_picture2d_ops
//   struct: what can be asked of a picture's state.
struct dj_picture2d_ops
{
    // draws it over the whole of a surface; false where it cannot
    bool (*draw)(const void* _state, struct dj_surface2d* _out);
    // another of it, for what holds it to be copied; NULL without memory
    void* (*copy)(const void* _state);
    // frees it
    void (*release)(void* _state);
};

// 1.1.2
// dj_picture2d
//   struct: a picture: its ops, what they work on, which is its own, and the
// size in pixels it is best drawn at, 0 by 0 where any is as good. A scene
// that takes one gives it a serial, which no other has but its copies: what
// keeps its pixels, as a window does, knows it by that.
struct dj_picture2d
{
    const struct dj_picture2d_ops* ops;
    void*                          state;
    uint32_t                       width;
    uint32_t                       height;
    uint32_t                       serial;
};

// 1.2    Using one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Draws a picture over the whole of a surface.
 *
 * @param[in]     _picture  the picture.
 * @param[in,out] _out      the surface, whose size it is drawn at.
 * @return true, or false where it cannot be, or there is none.
 */
D_STATIC_INLINE
bool
d_picture2d_draw(
    const struct dj_picture2d* _picture,
    struct dj_surface2d*       _out
)
{
    return ( (_picture->state != NULL) &&
             (_picture->ops->draw(_picture->state,
                                  _out)) );
}

// 1.2.2
/**
 * @brief Makes another of a picture, which has its size and its serial.
 *
 * @param[out] _out   receives the copy, for d_picture2d_release.
 * @param[in]  _from  the picture.
 * @return true, or false without memory, there being no picture then.
 */
D_STATIC_INLINE
bool
d_picture2d_copy(
    struct dj_picture2d*       _out,
    const struct dj_picture2d* _from
)
{
    *_out       = *_from;
    _out->state = (_from->state) ? _from->ops->copy(_from->state) : NULL;

    return ( (_out->state != NULL) ||
             (_from->state == NULL) );
}

// 1.2.3
/**
 * @brief Frees a picture, and leaves none.
 *
 * @param[in,out] _picture  the picture; one that is none stays so.
 */
D_STATIC_INLINE
void
d_picture2d_release(
    struct dj_picture2d* _picture
)
{
    if (_picture->state)
    {
        _picture->ops->release(_picture->state);
    }

    _picture->state = NULL;

    return;
}

// 1.3    An image
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Makes a picture of an image's pixels.
 *
 * @param[in]  _pixels  the pixels, which are copied.
 * @param[in]  _smooth  whether they are blended where the picture is drawn
 *                      larger; false for a table of squares.
 * @param[out] _out     receives the picture, for d_picture2d_release, or for a
 *                      scene to take.
 * @return true, or false without memory.
 */
bool
d_picture2d_of_surface(
    const struct dj_surface2d* _pixels,
    bool                       _smooth,
    struct dj_picture2d*       _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PICTURE2D_H
