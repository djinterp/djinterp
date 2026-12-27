/*******************************************************************************
* djinterp [render]                                                   render2d.h
*
* Umbrella for the render module's 2D side: pictures drawn with the processor
* alone, in C.
*   A path (path2d.h) is lines and curves; a pen's shape along one, or a font's
* letter (font2d.h), is a path too. A raster (raster2d.h) fills paths with
* paint on a surface (surface2d.h), smooth at their edges, and png.h writes the
* surface as a file. Places, boxes and transforms are affine2d.h's.
*   A scene (scene2d.h) is a picture as what is in it: boxes, circles, paths,
* text and pictures (picture2d.h), in groups. It is drawn as pixels
* (scene2d_draw.h), written as SVG (scene2d_svg.h), or put in the cells of a
* terminal (scene2d_cells.h, cells2d.h), through a camera where one looks at a
* part of it (camera2d.h).
*   And what a picture of data is made with: its colours (palette2d.h) and what
* its words and lines look like (look2d.h), scales and their ticks (scale2d.h),
* two axes about a plot (axes2d.h), titles and keys (captions2d.h), how wide
* text is (text2d.h), room for labels (labels2d.h), and the shapes of its lines
* and links (path2d_shapes.h).
*   Charts are drawn whole of a program's own numbers (chart2d.h): bars
* (bars2d.h, bins2d.h), lines and areas (lines2d.h), dots (dots2d.h), the parts
* of a whole (parts2d.h), and heat maps (heat2d.h). Things and the lines between
* them are laid out by diagram2d.h and drawn by diagram2d_draw.h, or stand in a
* row under arcs (arcs2d.h), or are a table of what is tied to what
* (matrix2d.h). Nodes with sockets and a row for each value, as a node editor
* shows them, are nodes2d.h's, placed by nodes2d_tidy.h and drawn by
* nodes2d_draw.h.
*   It draws the same picture on every machine, asks nothing of a window, a
* screen or a graphics driver, and links nothing outside the tree. The third
* dimension is render3d.h's; the module's C++ side has both as classes
* (cpp/render2d.hpp, cpp/render3d.hpp).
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
*   dj_path2d_stroke, how a path is stroked, in path2d_options.h; how a scene is
* drawn, written and put in cells, in scene2d_draw_options.h,
* scene2d_svg_options.h and cells2d_options.h; how a diagram is laid out, in
* diagram2d_options.h, and nodes, in nodes2d_options.h; and what is chosen of a
* chart, in chart2d_options.h and the options header of its kind.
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
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_C_RENDER_RENDER2D_H
#define DJINTERP_C_RENDER_RENDER2D_H 1

// render
#include "./affine2d.h"              // dj_point2d, dj_rect2d, dj_affine2d
#include "./path2d_options.h"        // dj_path2d_stroke
#include "./path2d.h"                // dj_path2d
#include "./path2d_shapes.h"         // d_path2d_add_course
#include "./surface2d.h"             // dj_surface2d, dj_mask2d, dj_paint2d
#include "./raster2d.h"              // dj_raster2d
#include "./font2d.h"                // dj_font2d
#include "./png.h"                   // d_png_write
#include "./text2d.h"                // d_text2d_width
#include "./scale2d.h"               // dj_scale2d
#include "./labels2d.h"              // dj_labels2d
#include "./palette2d.h"             // dj_palette2d
#include "./camera2d.h"              // dj_camera2d
#include "./picture2d.h"             // dj_picture2d
#include "./scene2d.h"               // dj_scene2d
#include "./look2d.h"                // dj_look2d
#include "./captions2d.h"            // d_captions2d_title
#include "./axes2d.h"                // dj_axes2d
#include "./chart2d_options.h"       // dj_chart2d_options
#include "./chart2d.h"               // dj_chart2d
#include "./bins2d.h"                // d_bins2d_of
#include "./bars2d_options.h"        // dj_bars2d_options
#include "./bars2d.h"                // dj_bars2d
#include "./lines2d_options.h"       // dj_lines2d_options
#include "./lines2d.h"               // dj_lines2d
#include "./dots2d_options.h"        // dj_dots2d_options
#include "./dots2d.h"                // dj_dots2d
#include "./parts2d_options.h"       // dj_parts2d_options
#include "./parts2d.h"               // dj_parts2d
#include "./heat2d_options.h"        // dj_heat2d_options
#include "./heat2d.h"                // dj_heat2d
#include "./diagram2d_options.h"     // dj_diagram2d_options
#include "./diagram2d.h"             // dj_diagram2d
#include "./diagram2d_draw.h"        // d_diagram2d_draw
#include "./nodes2d_options.h"       // dj_nodes2d_options
#include "./nodes2d.h"               // dj_nodes2d
#include "./nodes2d_tidy.h"          // d_nodes2d_tidy, d_nodes2d_arrange
#include "./nodes2d_draw.h"          // d_nodes2d_draw
#include "./arcs2d_options.h"        // dj_arcs2d_options
#include "./arcs2d.h"                // dj_arcs2d
#include "./matrix2d_options.h"      // dj_matrix2d_options
#include "./matrix2d.h"              // dj_matrix2d
#include "./scene2d_draw_options.h"  // dj_scene2d_draw_options
#include "./scene2d_draw.h"          // d_scene2d_draw
#include "./scene2d_svg_options.h"   // dj_scene2d_svg_options
#include "./scene2d_svg.h"           // d_scene2d_write_svg
#include "./cells2d_options.h"       // dj_cells2d_options
#include "./cells2d.h"               // dj_cells2d
#include "./scene2d_cells.h"         // d_scene2d_draw_cells


#endif  // DJINTERP_C_RENDER_RENDER2D_H
