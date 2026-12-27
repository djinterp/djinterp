/*******************************************************************************
* djinterp [render]                                                 render2d.hpp
*
* Umbrella for the render2d subframework: pictures of the plane, drawn with the
* processor alone.
*   Paths, pens, paints, letters and PNG files, each a value over the C face
* that does the work (modules/render/c). A surface and render3d's image become
* one another, so a scene drawn in three dimensions is framed and lettered here,
* and a page drawn here is a texture there.
*
* HOW TO USE
* ----------
*     using namespace djinterp::render2d;
*
*     DSurface2D page(640u, 400u);
*     DRaster2D  raster(page);
*
*     page.clear(d_paint2d_white());
*     raster.stroke(DPath2D().move_to(40.0, 40.0).line_to(600.0, 360.0),
*                   DStroke2D(6.0, D_PATH2D_CAP_ROUND),
*                   d_paint2d_color(200u, 60u, 40u, 255u));
*
*     std::vector<re_std::uint8_t> file = png(page);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. How a path is stroked is
* DStroke2D's, in path2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/render2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef DJINTERP_RENDER_RENDER2D_HPP
#define DJINTERP_RENDER_RENDER2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// render2d
#include "./affine2d.hpp"        // DAffine2D
#include "./path2d_options.hpp"  // DStroke2D
#include "./path2d.hpp"          // DPath2D
#include "./surface2d.hpp"       // DSurface2D, DMask2D, DPaint2D
#include "./font2d.hpp"          // DFont2D
#include "./raster2d.hpp"        // DRaster2D
#include "./png.hpp"             // png

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_RENDER2D_HPP
