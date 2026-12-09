/*******************************************************************************
* djinterp [cpp][tools]                                                types.hpp
*
*   Foundational, UI-framework-agnostic types shared across the djinterp::ui
* visualization module: the `scalar` value type, the `rgb`/`rgba` colour types
* (re-exported from the djinterp colour module), and the small enumerations
* describing coordinate systems, shape primitives, line styles, and lens modes.
*   The geometry types are aliases onto the math and render3d subframeworks -
* `vec`, `aabb3`, `camera`, `viewport` and `ray` - so the module has no vector
* or camera code of its own.
*
* HOW TO USE
* ----------
*   Nothing to call: the module's vocabulary. scalar is every continuous
* quantity; rgb and rgba are the colour module's, with its lerp; vec<N>, aabb3,
* camera, viewport and ray are the math and render subframeworks' types under
* the ui's names, and to_point gives a vec<3> as the point math::aabb and
* math::ray take.
*
* OPTIONS
* -------
*   The four enumerations are the values of a config's choices:
* DCoordinateSystem (cartesian, polar, spherical), DShapeKind (cube,
* tetrahedron, octahedron; the draw layer draws every cell as a cube),
* DLineStyle (solid, dashed, dotted) and DLensMode (slice, projection, flatten,
* heatmap, parametric; slice and heatmap have lenses).
*
* CONFIGURATION
* -------------
*   None of its own: no knob or macro changes it. Below C++17 the file is empty
* rather than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* path:      /inc/djinterp/tools/ui/types.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.10.01
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_TYPES_HPP
#define DJINTERP_TOOLS_UI_TYPES_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <array>    // std::array
#include <cstddef>  // std::size_t
// djinterp
#include "../../cpp/djinterp.hpp"                       // framework root
#include "../../cpp/util/color/color_rgb.hpp"      // rgb, rgba, lerp, channel_t
#include "../../modules/math/cpp/linear_algebra/vector.hpp"     // linalg::vector
#include "../../modules/math/cpp/linear_algebra/transform.hpp"  // linalg::to_array
#include "../../modules/math/cpp/geometry/geometry_common.hpp"  // math::aabb
#include "../../modules/math/cpp/geometry/ray.hpp"              // math::ray, intersect_aabb
#include "../../modules/render/cpp/camera.hpp"                      // render3d::camera, viewport


NS_DJINTERP
NS_UI

// DScalar
//   type: the real-number value type used for coordinates, sizes, metrics,
// and every other continuous quantity throughout the visualization module.
using DScalar = double;

// DRgb
//   type: the linear-RGB colour the visualization layer paints with,
// re-exported from the djinterp colour module. Its channels are the module's
// `channel_t` (float), independent of `DScalar`.
using DRgb = ::djinterp::rgb;

// DRgba
//   type: the straight-alpha transport colour, re-exported from the djinterp
// colour module, its alpha doubling as opacity. It default-constructs to
// transparent black, so colours are always set explicitly rather than left
// to default.
using DRgba = ::djinterp::rgba;

// DVec
//   type: a fixed-size vector: the math subframework's linalg::vector, with
// the dimension first, as the ui spells it.
template<std::size_t N,
         typename    T = DScalar>
using DVec = ::djinterp::math::linalg::vector<T, N>;

// DAabb3
//   type: a three-dimensional axis-aligned box from the math subframework.
// Start from DAabb3<T>::empty() and include() points to bound a scene.
template<typename T = DScalar>
using DAabb3 = ::djinterp::math::aabb<3, T>;

// DCamera
//   type: the render3d subframework's orbit camera.
template<typename T = DScalar>
using DCamera = ::djinterp::render3d::camera<T>;

// DViewport
//   type: the render3d subframework's render target.
template<typename T = DScalar>
using DViewport = ::djinterp::render3d::viewport<T>;

// DRay
//   type: the math subframework's ray, which DCamera's pick_ray returns.
template<typename T = DScalar>
using DRay = ::djinterp::math::ray<T>;

/**
 * @brief A DVec<3> as the std::array point that math::aabb, math::ray and the
 *        coordinate systems take.
 *
 * @param[in] _v  the vector.
 * @return the point.
 */
D_NODISCARD
inline
std::array<DScalar, 3>
to_point(
    const DVec<3, DScalar>& _v
) noexcept
{
    return ::djinterp::math::linalg::to_array(_v);
}

// DCoordinateSystem
//   enum: the spatial frame the grid of shapes is laid out in.
enum class DCoordinateSystem
{
    cartesian,
    polar,
    spherical
};

// DShapeKind
//   enum: the primitive drawn for each cell of the grid.
enum class DShapeKind
{
    cube,
    tetrahedron,
    octahedron
};

// DLineStyle
//   enum: the stroke pattern of a gridline or path segment.
enum class DLineStyle
{
    solid,
    dashed,
    dotted
};

// DLensMode
//   enum: the mapping applied from the n-dimensional state space onto the
// (at most three) rendered spatial dimensions.
enum class DLensMode
{
    slice,
    projection,
    flatten,
    heatmap,
    parametric
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_TYPES_HPP
