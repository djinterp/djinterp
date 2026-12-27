/*******************************************************************************
* djinterp [render]                                                 render3d.hpp
*
* Umbrella for the render3d subframework.
*   Cameras, meshes and light, and a renderer that draws them with the processor
* alone, all built on the math subframework. Including this header pulls in the
* render3d types plus the math pieces a 3D renderer works with - vectors,
* matrices, transforms, quaternions, rays, and axis-aligned boxes - so a
* frontend needs only this one include. render.hpp includes the same.
*   The cameras orbit a target, with perspective (camera.hpp) or without
* (ortho_camera.hpp). A drawable is a mesh and its surface; pose.hpp turns its
* joints, ink.hpp outlines it. light.hpp is a studio's lamps and room, bake.hpp
* and shadow.hpp what a place sees of them, and draw.hpp the picture. Rays go
* through triangle_tree.hpp, and obj.hpp writes a scene for other programs.
*   A stage (stage3d.hpp) is some solids (mesh3d.hpp) seen from one side, as a
* picture for a scene of two dimensions; a landscape (heights3d.hpp) or dots
* (dots3d.hpp) with axes about them are a plot (plot3d.hpp). It is the module's
* C side, which what uses it links; this renderer is one of the painters it may
* have.
*   The rest depends on math, and for the sRGB curve on color, and nothing else.
* It is deliberately free of any UI, windowing, or drawing-backend dependency:
* a picture is a vector of bytes, and the scene-to-draw-list layer that consumes
* a camera lives above this, in the UI framework.
*
* HOW TO USE
* ----------
*   Include it, and use djinterp::render3d's cameras, mesh, light and draw with
* math's vectors and boxes; each header's banner says how.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The headers it includes
* have theirs in shadow_options.hpp, bake_options.hpp, draw_options.hpp and
* obj_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/render3d.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_RENDER_RENDER3D_HPP
#define DJINTERP_RENDER_RENDER3D_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp: the math this subframework builds on, re-exported
#include "../../math/cpp/linear_algebra/vector.hpp"      // linalg::vector
#include "../../math/cpp/linear_algebra/matrix.hpp"      // linalg::matrix
#include "../../math/cpp/linear_algebra/transform.hpp"   // transform_point
#include "../../math/cpp/linear_algebra/quaternion.hpp"  // linalg::quaternion
#include "../../math/cpp/geometry/geometry_common.hpp"   // math::aabb
#include "../../math/cpp/geometry/ray.hpp"               // math::ray
// render3d
#include "./projections.hpp"     // look_at, perspective, orthographic
#include "./camera.hpp"          // viewport, camera
#include "./ortho_camera.hpp"    // DOrthoCamera
#include "./mesh.hpp"            // mesh, make_mesh
#include "./box.hpp"             // project_box, box_edges, box_faces
#include "./image.hpp"           // DImage, texel, shrunk, tinted
#include "./drawable.hpp"        // DDrawable, DSurface, make_drawable
#include "./pose.hpp"            // DJoint, skin_matrices, posed
#include "./light.hpp"           // DLamp, DRoom, DLightRig, surface_shade
#include "./light_glsl.hpp"      // light_glsl
#include "./raster.hpp"          // raster_triangle, DCoverage
#include "./triangle_tree.hpp"   // DTriangleTree
#include "./shadow_options.hpp"  // DShadowOptions
#include "./shadow.hpp"          // make_shadow_maps, lamp_open
#include "./bake_options.hpp"    // DBakeOptions
#include "./bake.hpp"            // bake_seen, seen_bytes
#include "./ink.hpp"             // make_outline, facing_opacity
#include "./draw_options.hpp"    // DDrawOptions
#include "./draw.hpp"            // draw
#include "./obj_options.hpp"     // DObjOptions
#include "./obj.hpp"             // DObjPart, to_obj
#include "./vec3d.hpp"           // DVec3D
#include "./mesh3d.hpp"          // DMesh3D
#include "./lens3d.hpp"          // DLens3D
#include "./stage3d.hpp"         // DStage3D
#include "./heights3d.hpp"       // DHeights3D
#include "./axes3d.hpp"          // DAxis3D
#include "./plot3d.hpp"          // DPlot3D
#include "./dots3d.hpp"          // DDots3DDot

#endif  // floor, for now


#endif  // DJINTERP_RENDER_RENDER3D_HPP
