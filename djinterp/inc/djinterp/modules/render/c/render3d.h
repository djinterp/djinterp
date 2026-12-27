/*******************************************************************************
* djinterp [render]                                                   render3d.h
*
* Umbrella for the third dimension in C: solids, seen from one side, as a
* picture.
*   A mesh (mesh3d.h) is a solid as faces; a lens (lens3d.h) is an eye that goes
* round a point. A stage (stage3d.h) is some meshes, each with how it looks,
* seen through a lens: it says where a point of the space is in the picture, and
* is a picture2d.h picture, so that a scene of two dimensions has it among its
* items.
*   Numbers over a floor are a landscape (heights3d.h), and three numbers of
* each of many things are dots (dots3d.h). A space of numbers has a floor, two
* walls and three axes about it (axes3d.h); with its title and its keys it is a
* plot (plot3d.h).
*   Two painters draw a stage. C's own (stage3d_plain.h) is a stage's unless it
* is given another; the module's 3D renderer (stage3d_fine.h) is C++ within, and
* in a library of its own. That renderer's own face, with cameras, lamps,
* shadows and files, is the module's C++ side (cpp/render3d.hpp).
*
* HOW TO USE
* ----------
*     struct dj_mesh3d         ring;
*     struct dj_stage3d*       stage = d_stage3d_new(NULL);
*     struct dj_stage3d_eye    eye   = d_stage3d_eye_plain();
*
*     d_mesh3d_init(&ring);
*     d_mesh3d_add_ring(&ring, 1.0, 0.3, 48u);
*     d_stage3d_add(stage, &ring, d_stage3d_surface_of(blue), false);
*     d_stage3d_look(stage, low, high, &eye, 640.0, 440.0, paper, ink);
*     d_stage3d_draw(stage, &surface);
*     ...  // free the stage, which has the mesh now
*
* OPTIONS
* -------
*   dj_stage3d_eye, how a space is looked at, in stage3d.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/render3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_C_RENDER_RENDER3D_H
#define DJINTERP_C_RENDER_RENDER3D_H 1

// render
#include "./vec3d.h"          // dj_vec3d
#include "./mesh3d.h"         // dj_mesh3d
#include "./lens3d.h"         // dj_lens3d
#include "./stage3d.h"        // dj_stage3d
#include "./stage3d_plain.h"  // d_stage3d_painter_plain
#include "./stage3d_fine.h"   // d_stage3d_painter_fine
#include "./heights3d.h"      // dj_heights3d
#include "./axes3d.h"         // dj_axis3d
#include "./plot3d.h"         // dj_plot3d
#include "./dots3d.h"         // dj_dots3d_dot


#endif  // DJINTERP_C_RENDER_RENDER3D_H
