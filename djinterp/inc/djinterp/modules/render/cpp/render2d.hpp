/*******************************************************************************
* djinterp [render]                                                 render2d.hpp
*
* Umbrella for the render2d subframework: pictures of the plane, drawn with the
* processor alone.
*   Paths, pens, paints, letters and PNG files, each a value over the C face
* that does the work (modules/render/c). A surface and render3d's image become
* one another, so a scene drawn in three dimensions is framed and lettered here,
* and a page drawn here is a texture there.
*   A DScene2D is a picture as what is in it, drawn as pixels, written as SVG or
* put in a terminal's cells, through a camera where one looks at a part of it.
* Scales, palettes, looks, axes, titles, keys and room for labels are what a
* picture of data is made with.
*   A DChart2D is a program's own numbers, drawn as DBars2D, DLines2D, DDots2D,
* DParts2D or a DHeat2D. A DDiagram2D lays out things and the lines between
* them, a DArcs2D has them in a row under arcs, and a DMatrix2D is a table of
* what is tied to what. DNodes2D are nodes with sockets and a row for each
* value, as a node editor shows them.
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
* DStroke2D's, in path2d_options.hpp; how a scene is drawn, written and put in
* cells is in scene2d_draw_options.hpp, scene2d_svg_options.hpp and
* cells2d_options.hpp; how a diagram or nodes are laid out, and what is chosen
* of each kind of chart, is in an options header of its own.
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
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_RENDER_RENDER2D_HPP
#define DJINTERP_RENDER_RENDER2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// render2d
#include "./point2d.hpp"               // DPoint2D
#include "./affine2d.hpp"              // DAffine2D
#include "./path2d_options.hpp"        // DStroke2D
#include "./path2d.hpp"                // DPath2D
#include "./surface2d.hpp"             // DSurface2D, DMask2D, DPaint2D
#include "./font2d.hpp"                // DFont2D
#include "./raster2d.hpp"              // DRaster2D
#include "./png.hpp"                   // png
#include "./text2d.hpp"                // text2d_width
#include "./scale2d.hpp"               // DScale2D
#include "./labels2d.hpp"              // DLabels2D
#include "./palette2d.hpp"             // DPalette2D
#include "./camera2d.hpp"              // DCamera2D
#include "./picture2d.hpp"             // DPicture2D
#include "./scene2d.hpp"               // DScene2D
#include "./look2d.hpp"                // DLook2D
#include "./captions2d.hpp"            // captions2d_title
#include "./axes2d.hpp"                // DAxes2D
#include "./chart2d_options.hpp"       // DChart2DOptions
#include "./chart2d.hpp"               // DChart2D
#include "./bins2d.hpp"                // DBins2D
#include "./bars2d_options.hpp"        // DBars2DOptions
#include "./bars2d.hpp"                // DBars2D
#include "./lines2d_options.hpp"       // DLines2DOptions
#include "./lines2d.hpp"               // DLines2D
#include "./dots2d_options.hpp"        // DDots2DOptions
#include "./dots2d.hpp"                // DDots2D
#include "./parts2d_options.hpp"       // DParts2DOptions
#include "./parts2d.hpp"               // DParts2D
#include "./heat2d_options.hpp"        // DHeat2DOptions
#include "./heat2d.hpp"                // DHeat2D
#include "./diagram2d_options.hpp"     // DDiagram2DOptions
#include "./diagram2d.hpp"             // DDiagram2D
#include "./nodes2d_options.hpp"       // DNodes2DOptions
#include "./nodes2d.hpp"               // DNodes2D
#include "./arcs2d_options.hpp"        // DArcs2DOptions
#include "./arcs2d.hpp"                // DArcs2D
#include "./matrix2d_options.hpp"      // DMatrix2DOptions
#include "./matrix2d.hpp"              // DMatrix2D
#include "./scene2d_draw_options.hpp"  // DScene2DDrawOptions
#include "./scene2d_draw.hpp"          // to_surface
#include "./scene2d_svg_options.hpp"   // DScene2DSvgOptions
#include "./scene2d_svg.hpp"           // svg
#include "./cells2d_options.hpp"       // DCells2DOptions
#include "./cells2d.hpp"               // DCells2D

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_RENDER2D_HPP
