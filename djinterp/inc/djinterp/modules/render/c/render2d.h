/*******************************************************************************
* djinterp [render]                                                   render2d.h
*
* Umbrella for the render module's 2D side: pictures drawn with the processor
* alone, in C.
*   A path (path2d.h) is lines and curves; a pen's shape along one, or a font's
* letter (font2d.h), is a path too. A raster (raster2d.h) fills paths with
* paint on a surface (surface2d.h), smooth at their edges, and png.h writes the
* surface as a file. Places, boxes and transforms are affine2d.h's.
*   It draws the same picture on every machine, asks nothing of a window, a
* screen or a graphics driver, and links nothing outside the tree. The module's
* C++ side has the same as classes (cpp/render2d.hpp), and the third dimension.
*
* HOW TO USE
* ----------
*     struct dj_surface2d page;
*     struct dj_raster2d  raster;
*     struct dj_path2d    path;
*
*     d_surface2d_init(&page, 640u, 400u);
*     d_surface2d_clear(&page, d_paint2d_white());
*     d_raster2d_init(&raster, &page);
*     d_path2d_init(&path);
*     d_path2d_add_ellipse(&path, 320.0, 200.0, 90.0, 60.0);
*
*     struct dj_paint2d blue = d_paint2d_solid(
*                                  d_paint2d_color(40u, 90u, 200u, 255u));
*
*     d_raster2d_fill(&raster, &path, NULL, D_PATH2D_NONZERO, &blue, 1.0);
*     d_png_write(&page, 1.0, sink);
*     ...  // release the path, the raster and the page
*
* OPTIONS
* -------
*   dj_path2d_stroke, how a path is stroked, in path2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/render2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef DJINTERP_C_RENDER_RENDER2D_H
#define DJINTERP_C_RENDER_RENDER2D_H 1

// render
#include "./affine2d.h"        // dj_point2d, dj_rect2d, dj_affine2d
#include "./path2d_options.h"  // dj_path2d_stroke
#include "./path2d.h"          // dj_path2d
#include "./surface2d.h"       // dj_surface2d, dj_mask2d, dj_paint2d
#include "./raster2d.h"        // dj_raster2d
#include "./font2d.h"          // dj_font2d
#include "./png.h"             // d_png_write


#endif  // DJINTERP_C_RENDER_RENDER2D_H
