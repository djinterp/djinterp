/*******************************************************************************
* djinterp [render]                                                 render3d.hpp
*
* Umbrella for the render3d subframework.
*   An orbit camera, projective view transforms, a runtime render mesh, and box
* projection, all built on the math subframework. Including this header pulls
* in the render3d types plus the math pieces a 3D renderer works with -
* vectors, matrices, transforms, quaternions, rays, and axis-aligned boxes - so
* a frontend needs only this one include. render.hpp includes the same.
*   render3d depends on math and nothing else. It is deliberately free of any
* UI, windowing, or drawing-backend dependency; the scene-to-draw-list layer
* that consumes a camera lives above this, in the UI framework.
*
* HOW TO USE
* ----------
*   Include it, and use djinterp::render3d's camera, viewport, mesh and
* project_box with math's vectors and boxes; each header's banner says how.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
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
*                                                            revised: 2026.12.21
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
#include "./projections.hpp"  // look_at, perspective, orthographic
#include "./camera.hpp"       // viewport, camera
#include "./mesh.hpp"         // mesh, make_mesh
#include "./box.hpp"          // project_box, box_edges, box_faces

#endif  // floor, for now


#endif  // DJINTERP_RENDER_RENDER3D_HPP
