/*******************************************************************************
* djinterp [render]                                                    stage3d.h
*
* Some meshes, each with how it looks, seen from one side: a stage. It says
* where a point of the space is in the picture before anything is drawn, so that
* axes, words and what a pointer finds can be put over it; and it is a picture
* (picture2d.h), so that a scene of two dimensions has it as it has a
* photograph, and whatever draws that asks for it at the size it needs.
*   A painter draws it. C's own (stage3d_plain.h) needs nothing else; the
* module's 3D renderer (stage3d_fine.h), which is C++ within, has soft shadows
* of one thing on another. What is the same for both is done here: the shadow on
* the paper, the line about what is picked, and one laid over the other.
*
* HOW TO USE
* ----------
*     struct dj_stage3d* stage = d_stage3d_new(NULL);
*     struct dj_stage3d_eye    eye   = d_stage3d_eye_plain();
*     struct dj_mesh3d   ball;
*
*     d_mesh3d_init(&ball);
*     d_mesh3d_add_ball(&ball, 1.0, 24u);
*     d_stage3d_add(stage, &ball, d_stage3d_surface_of(color), false);
*     d_stage3d_look(stage, low, high, &eye, 640.0, 440.0, paper, ink);
*
*     if (d_stage3d_picture(stage, &picture))
*     {
*         d_scene2d_picture(&scene, 0.0, 0.0, 640.0, 440.0, &picture);
*     }
*
*     d_stage3d_free(stage);    // the scene's picture has it still
*
* OPTIONS
* -------
*   dj_stage3d_eye says how the space is looked at.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/stage3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW IT LOOKS
    ------------
    1.  Looking at a space
         1.  dj_stage3d_eye
         2.  d_stage3d_eye_plain
    2.  What a mesh is of
         1.  dj_stage3d_surface
         2.  d_stage3d_surface_of
         3.  d_stage3d_surface_flat
2.  STAGES
    ------
    1.  The types
         1.  dj_stage3d_part
         2.  dj_stage3d
         3.  dj_stage3d_pixels_fn
         4.  dj_stage3d_shades_fn
         5.  dj_stage3d_painter
    2.  Their life
         1.  d_stage3d_new
         2.  d_stage3d_free
    3.  What is on it
         1.  d_stage3d_add
         2.  d_stage3d_colors
         3.  d_stage3d_look
    4.  Asking it
         1.  d_stage3d_place
         2.  d_stage3d_depth
         3.  d_stage3d_order
         4.  d_stage3d_toward
         5.  d_stage3d_outline
3.  PICTURES
    --------
    1.  Drawing
         1.  d_stage3d_draw
    2.  In another picture
         1.  d_stage3d_picture
*/

#ifndef DJINTERP_C_RENDER_STAGE3D_H
#define DJINTERP_C_RENDER_STAGE3D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "./affine2d.h"                       // dj_point2d
#include "./lens3d.h"                         // dj_lens3d
#include "./mesh3d.h"                         // dj_mesh3d
#include "./path2d.h"                         // dj_path2d
#include "./picture2d.h"                      // dj_picture2d
#include "./surface2d.h"                      // dj_surface2d
#include "./vec3d.h"                          // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  HOW IT LOOKS
//==============================================================================

// 1.1    Looking at a space
//------------------------------------------------------------------------------
// 1.1.1
// dj_stage3d_eye
//   struct: how a space is looked at.
struct dj_stage3d_eye
{
    double turn;   // about its upright, in degrees
    double tilt;   // toward the reader, in degrees
    double nigh;   // 1 for all of it in view, less for nearer
    bool   flat;   // from very far away: what is parallel stays so
    bool   floor;  // it stands on something its shadow falls on
    bool   fine;   // its edges and its shadows are smooth
    double edge;   // what is left free on every side, for words
};

// 1.1.2
/**
 * @brief A space as it is looked at where nobody says how.
 *
 * @return from the left and a little above, with all of it in view.
 */
D_STATIC_INLINE
struct dj_stage3d_eye
d_stage3d_eye_plain(void)
{
    struct dj_stage3d_eye eye;  // filled before it is read

    eye.turn  = -35.0;
    eye.tilt  = 24.0;
    eye.nigh  = 1.0;
    eye.flat  = false;
    eye.floor = true;
    eye.fine  = true;
    eye.edge  = 12.0;

    return eye;
}

// 1.2    What a mesh is of
//------------------------------------------------------------------------------
// 1.2.1
// D_STAGE3D_RAMP
//   constant: how many colours a run of them has, for the shades of a mesh.
#define D_STAGE3D_RAMP 256u

// dj_stage3d_surface
//   struct: how a mesh takes the light.
struct dj_stage3d_surface
{
    struct dj_color_rgba_u8 color;
    // 1 for one the lamps light, 0 for its colour alone
    double                  lit;
    double                  roughness;  // 0 for a mirror, 1 for chalk
    // how much of the light it throws back as it is
    double                  specular;
    double                  opacity;
    // laid over what is there, as lines on a landscape
    bool                    over;
};

// 1.2.2
/**
 * @brief A thing of a colour, with a little of the lamps in it.
 *
 * @param[in] _color  the colour.
 * @return its surface.
 */
D_STATIC_INLINE
struct dj_stage3d_surface
d_stage3d_surface_of(
    struct dj_color_rgba_u8 _color
)
{
    struct dj_stage3d_surface surface;  // filled before it is read

    surface.color     = _color;
    surface.lit       = 1.0;
    surface.roughness = 0.55;
    surface.specular  = 0.35;
    surface.opacity   = 1.0;
    surface.over      = false;

    return surface;
}

// 1.2.3
/**
 * @brief What is drawn in its colour, whatever the light.
 *
 * @param[in] _color  the colour.
 * @return its surface.
 */
D_STATIC_INLINE
struct dj_stage3d_surface
d_stage3d_surface_flat(
    struct dj_color_rgba_u8 _color
)
{
    struct dj_stage3d_surface surface = d_stage3d_surface_of(_color);

    surface.lit       = 0.0;
    surface.roughness = 1.0;
    surface.specular  = 0.0;

    return surface;
}


//==============================================================================
// 2.  STAGES
//==============================================================================

// 2.1    The types
//------------------------------------------------------------------------------
// 2.1.1
// dj_stage3d_part
//   struct: a mesh on a stage. One that is picked has a line about it.
struct dj_stage3d_part
{
    struct dj_mesh3d          mesh;
    struct dj_stage3d_surface surface;
    bool                      picked;
};

// 2.1.2
struct dj_stage3d_painter;

// dj_stage3d
//   struct: what is on it, and how it is seen. It is read freely and changed
// by the functions below; once a picture has it, by none.
struct dj_stage3d
{
    struct dj_stage3d_part*          parts;
    uint32_t                         count;
    uint32_t                         capacity;
    struct dj_color_rgba_u8*         ramp;    // D_STAGE3D_RAMP colours, for the
                                              // shades of its meshes; NULL for
                                              // none
    struct dj_vec3d                  low;     // the box that is looked at
    struct dj_vec3d                  high;
    struct dj_stage3d_eye            eye;
    struct dj_lens3d                 lens;    // worked out of it
    double                           width;   // the picture's, in the units of
    double                           height;  // the scene it is in
    struct dj_color_rgba_u8          ink;     // of the line about a picked one
    double                           shadow;  // how dark a full one is, 0 to 1
    const struct dj_stage3d_painter* painter;
    void*                            kept;    // the painter's
};

// 2.1.3
// dj_stage3d_pixels_fn
//   type: draws something of a stage as bytes, as wide and as high as it is
// told, row by row from the top, over what is clear before; false where it
// cannot. It may be called on any thread, and on some at once.
typedef bool (*dj_stage3d_pixels_fn)(const struct dj_stage3d* _stage,
                                   uint8_t*               _out,
                                   size_t                 _width,
                                   size_t                 _height);

// 2.1.4
// dj_stage3d_shades_fn
//   type: the same, as a number a pixel.
typedef bool (*dj_stage3d_shades_fn)(const struct dj_stage3d* _stage,
                                   float*                 _out,
                                   size_t                 _width,
                                   size_t                 _height);

// 2.1.5
// dj_stage3d_painter
//   struct: what draws a stage. Each function writes a picture as wide and as
// high as it is told, row by row from the top, of what is clear before; it
// may be called on any thread, and on some at once.
struct dj_stage3d_painter
{
    // makes what is kept with a stage from when it is looked at; NULL for
    // nothing. What takes long is better left until something is drawn
    void* (*begin)(const struct dj_stage3d* _stage);
    // the parts, four bytes a pixel: red, green, blue, and an alpha the
    // colour is not multiplied by
    dj_stage3d_pixels_fn things;
    // how dark the shadows are on a floor under them, 0 to the stage's shadow
    dj_stage3d_shades_fn shadows;
    // how much of each pixel has a part in it that is picked, whatever is
    // before it, 0 to 255
    dj_stage3d_pixels_fn picked;
    // frees what is kept
    void (*end)(void* _kept);
};

// 2.2    Their life
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Makes a stage with nothing on it.
 *
 * @param[in] _painter  what draws it, which outlives it; NULL for C's own.
 * @return the stage, which d_stage3d_free lets go of; NULL without memory.
 */
struct dj_stage3d*
d_stage3d_new(
    const struct dj_stage3d_painter* _painter
);

// 2.2.2
/**
 * @brief Lets go of a stage: it is freed with the last that has it, its maker
 *        or a picture of it.
 *
 * @param[in,out] _stage  the stage; may be NULL.
 */
void
d_stage3d_free(
    struct dj_stage3d* _stage
);

// 2.3    What is on it
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Puts a mesh on a stage.
 *
 * @param[in,out] _stage    the stage.
 * @param[in,out] _mesh     the mesh, which is the stage's from here on, and is
 *                          left with nothing.
 * @param[in]     _surface  how it looks.
 * @param[in]     _picked   whether a line is drawn about it.
 * @return true, or false without memory.
 */
bool
d_stage3d_add(
    struct dj_stage3d*        _stage,
    struct dj_mesh3d*         _mesh,
    struct dj_stage3d_surface _surface,
    bool                      _picked
);

// 2.3.2
/**
 * @brief Says which colours the shades of the meshes stand for.
 *
 * @param[in,out] _stage  the stage.
 * @param[in]     _ramp   D_STAGE3D_RAMP colours, from a shade of 0 to one of 1.
 * @return true, or false without memory.
 */
bool
d_stage3d_colors(
    struct dj_stage3d*             _stage,
    const struct dj_color_rgba_u8* _ramp
);

// 2.3.3
/**
 * @brief Looks at a stage, once everything is on it.
 *
 * @param[in,out] _stage   the stage.
 * @param[in]     _low     the low corner of the box that is to be seen.
 * @param[in]     _high    its high corner.
 * @param[in]     _eye     how it is looked at.
 * @param[in]     _width   the picture's width, in the units of the scene it is
 *                         in.
 * @param[in]     _height  its height.
 * @param[in]     _paper   what is behind it.
 * @param[in]     _ink     what the line about a picked thing is drawn in.
 */
void
d_stage3d_look(
    struct dj_stage3d*           _stage,
    struct dj_vec3d              _low,
    struct dj_vec3d              _high,
    const struct dj_stage3d_eye* _eye,
    double                       _width,
    double                       _height,
    struct dj_color_rgba_u8      _paper,
    struct dj_color_rgba_u8      _ink
);

// 2.4    Asking it
//------------------------------------------------------------------------------
// 2.4.1
/**
 * @brief Where a point of the space is in the picture.
 *
 * @param[in] _stage  the stage.
 * @param[in] _point  the point.
 * @return it, from the near corner.
 */
struct dj_point2d
d_stage3d_place(
    const struct dj_stage3d* _stage,
    struct dj_vec3d          _point
);

// 2.4.2
/**
 * @brief How far from the eye a point is.
 *
 * @param[in] _stage  the stage.
 * @param[in] _point  the point.
 * @return it, the way the eye looks.
 */
D_STATIC_INLINE
double
d_stage3d_depth(
    const struct dj_stage3d* _stage,
    struct dj_vec3d          _point
)
{
    return d_vec3d_dot(d_vec3d_sub(_point,
                                   _stage->lens.eye),
                       _stage->lens.forward);
}

// 2.4.3
/**
 * @brief Puts points in an order, the farthest from the eye first: what is
 *        drawn for each in that order, or found by a pointer, has the nearest
 *        last, over the others.
 *
 * @param[in]  _stage   the stage.
 * @param[in]  _points  the points.
 * @param[in]  _count   how many.
 * @param[out] _out     receives a point's number for each, the farthest one's
 *                      first.
 * @return true, or false without memory.
 */
bool
d_stage3d_order(
    const struct dj_stage3d* _stage,
    const struct dj_vec3d*   _points,
    uint32_t                 _count,
    uint32_t*                _out
);

// 2.4.4
/**
 * @brief The way from the middle of what is looked at to the eye.
 *
 * @param[in] _stage  the stage.
 * @return it, 1 long.
 */
D_STATIC_INLINE
struct dj_vec3d
d_stage3d_toward(
    const struct dj_stage3d* _stage
)
{
    return d_vec3d_scale(_stage->lens.forward,
                         -1.0);
}

// 2.4.5
/**
 * @brief Adds the outline of a mesh in the picture, as a band would lie about
 *        its points: where a pointer finds it.
 *
 * @param[in]     _stage   the stage.
 * @param[in]     _mesh    the mesh.
 * @param[in]     _corner  the near corner of the stage's picture in what the
 *                         path is drawn in.
 * @param[in,out] _path    the path.
 * @param[out]    _box     receives the box its points are in.
 * @return true, or false without memory.
 */
bool
d_stage3d_outline(
    const struct dj_stage3d* _stage,
    const struct dj_mesh3d*  _mesh,
    struct dj_point2d        _corner,
    struct dj_path2d*        _path,
    struct dj_rect2d*        _box
);


//==============================================================================
// 3.  PICTURES
//==============================================================================

// 3.1    Drawing
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Draws a stage over the whole of a surface, clear where nothing is.
 *
 * @param[in]     _stage  the stage.
 * @param[in,out] _out    the surface.
 * @return true, or false without memory.
 */
bool
d_stage3d_draw(
    const struct dj_stage3d* _stage,
    struct dj_surface2d*     _out
);

// 3.2    In another picture
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Makes a picture of a stage that has been looked at.
 *
 * @param[in,out] _stage  the stage; NULL where there was no memory for one.
 * @param[out]    _out    receives the picture, for d_picture2d_release, or for
 *                        a scene to take.
 * @return true, or false for no stage, and then the picture is none.
 */
bool
d_stage3d_picture(
    struct dj_stage3d*   _stage,
    struct dj_picture2d* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_STAGE3D_H
