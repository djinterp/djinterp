/*******************************************************************************
* djinterp [render]                                                     lens3d.h
*
* Where a space is looked at from: an eye that goes round a point, and what of
* the space it sees. It sees what the C++ side's camera does (render3d's
* camera.hpp), so that what is written over a picture stands where that renderer
* draws.
*
* HOW TO USE
* ----------
*     struct dj_lens3d lens;
*
*     d_lens3d_frame(&lens, low, high, yaw, pitch, 0.45, 640.0, 440.0, 12.0);
*
*     const struct dj_vec3d seen = d_lens3d_project(&lens, point, 640.0, 440.0);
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
* path:      /inc/djinterp/modules/render/c/lens3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LENSES
    ------
    1.  The type
         1.  dj_lens3d
    2.  Aiming one
         1.  d_lens3d_aim
         2.  d_lens3d_frame
    3.  Looking
         1.  d_lens3d_project
*/

#ifndef DJINTERP_C_RENDER_LENS3D_H
#define DJINTERP_C_RENDER_LENS3D_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./vec3d.h"              // dj_vec3d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LENSES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_lens3d
//   struct: an eye that looks at a point from some way off, and what is worked
// out of where it is (d_lens3d_aim).
struct dj_lens3d
{
    struct dj_vec3d target;
    double          distance;  // from the eye to it
    double          yaw;       // how far round it, about the upright, in
                               // radians
    double          pitch;     // how far over it
    double          fov;       // what it sees from top to bottom, in radians
    double          aspect;    // how wide that is over how high
    double          least;     // the nearest it sees, and the farthest
    double          most;
    struct dj_vec3d eye;
    struct dj_vec3d forward;
    struct dj_vec3d right;
    struct dj_vec3d up;
};

// 1.2    Aiming one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Works out where a lens's eye is, and which ways it looks.
 *
 * @param[in,out] _lens  the lens, its first eight fields said.
 */
void
d_lens3d_aim(
    struct dj_lens3d* _lens
);

// 1.2.2
/**
 * @brief Looks at a box from some side, as near as all of it can be seen from
 *        however it is turned about its upright: what it sweeps then is round,
 *        and is held between the edges of the picture.
 *
 * @param[out] _lens    the lens; least and most are its maker's to say.
 * @param[in]  _low     the box's low corner.
 * @param[in]  _high    its high corner.
 * @param[in]  _yaw     from how far round, in radians.
 * @param[in]  _pitch   from how far over it.
 * @param[in]  _fov     what is seen from top to bottom, in radians.
 * @param[in]  _width   the picture's width.
 * @param[in]  _height  its height.
 * @param[in]  _edge    what is left free on every side.
 */
void
d_lens3d_frame(
    struct dj_lens3d* _lens,
    struct dj_vec3d   _low,
    struct dj_vec3d   _high,
    double            _yaw,
    double            _pitch,
    double            _fov,
    double            _width,
    double            _height,
    double            _edge
);

// 1.3    Looking
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Where a point is in a picture.
 *
 * @param[in] _lens    the lens.
 * @param[in] _point   the point.
 * @param[in] _width   the picture's width.
 * @param[in] _height  its height.
 * @return across and down from its near corner; and how far from the eye it is,
 *         less than 0 for a point behind it.
 */
struct dj_vec3d
d_lens3d_project(
    const struct dj_lens3d* _lens,
    struct dj_vec3d         _point,
    double                  _width,
    double                  _height
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_LENS3D_H
