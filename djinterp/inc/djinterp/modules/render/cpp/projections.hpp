/*******************************************************************************
* djinterp [render]                                              projections.hpp
*
* The projective and view transforms a camera needs, built as 4x4 linalg
* matrices.
*   look_at is a right-handed world -> view transform; perspective and
* orthographic are right-handed view -> clip projections mapping depth to the
* NDC range [-1, 1]. These are the pieces the linear-algebra subframework
* deliberately leaves out: linalg::transform covers the affine builders
* (scaling, rotation, translation, the homogeneous embedding), while the
* camera-specific projective transforms live here, next to their only
* consumer.
*   The convention is row-major storage with column vectors: a point is
* transformed as M * p, and the translation lives in the fourth column, as in
* linalg::matrix and linalg::transform_point. orthographic is D_CONSTEXPR, pure
* arithmetic; look_at and perspective need a square root or a tangent, and so
* are ordinary runtime functions.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone, and build the matrices from a
* camera's state: perspective(fov_y, aspect, z_near, z_far) * look_at(eye,
* target, up) maps a world point to clip space. camera.hpp does this for an
* orbit camera.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/projections.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VIEW TRANSFORM
    --------------
    1.  look_at
2.  PROJECTIONS
    -----------
    1.  perspective
    2.  orthographic
*/

#ifndef DJINTERP_RENDER_PROJECTIONS_HPP
#define DJINTERP_RENDER_PROJECTIONS_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but
// math/linear_algebra/linalg_common.hpp, which it reaches, needs C++14. The
// owner's ruling: compile at every level first; port down only where something
// needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cmath>    // std::tan
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, cross, dot
#include "../../math/cpp/linear_algebra/matrix.hpp"  // matrix


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  VIEW TRANSFORM
//==============================================================================

// 1.1    look_at
//------------------------------------------------------------------------------
/**
 * @brief A right-handed view matrix: the camera at `_eye`, looking toward
 *        `_target`.
 *
 * @param[in] _eye     the camera's position.
 * @param[in] _target  the point it looks toward.
 * @param[in] _up      the approximate up direction.
 * @return the matrix that maps world space into the camera's view space.
 */
template<typename T>
D_NODISCARD
math::linalg::matrix<T, 4, 4>
look_at(
    const math::linalg::vector<T, 3>& _eye,
    const math::linalg::vector<T, 3>& _target,
    const math::linalg::vector<T, 3>& _up
) noexcept
{
    // the camera's basis: forward, right and true up
    const math::linalg::vector<T, 3> f = normalize(_target - _eye);
    const math::linalg::vector<T, 3> s = normalize(cross(f,
                                                         _up));
    const math::linalg::vector<T, 3> u = cross(s,
                                               f);

    math::linalg::matrix<T, 4, 4> r = math::linalg::matrix<T, 4, 4>::identity();

    r(0, 0) = s[0];
    r(0, 1) = s[1];
    r(0, 2) = s[2];
    r(0, 3) = -dot(s,
                   _eye);

    r(1, 0) = u[0];
    r(1, 1) = u[1];
    r(1, 2) = u[2];
    r(1, 3) = -dot(u,
                   _eye);

    r(2, 0) = -f[0];
    r(2, 1) = -f[1];
    r(2, 2) = -f[2];
    r(2, 3) = dot(f,
                  _eye);

    return r;
}


//==============================================================================
// 2.  PROJECTIONS
//==============================================================================

// 2.1    perspective
//------------------------------------------------------------------------------
/**
 * @brief A right-handed perspective projection, mapping depth to NDC [-1, 1].
 *
 * @param[in] _fovy    the vertical field of view, in radians.
 * @param[in] _aspect  width / height.
 * @param[in] _z_near  the near clip plane's distance; positive.
 * @param[in] _z_far   the far clip plane's distance; positive.
 * @return the matrix that maps view space to clip space.
 */
template<typename T>
D_NODISCARD
math::linalg::matrix<T, 4, 4>
perspective(
    T _fovy,
    T _aspect,
    T _z_near,
    T _z_far
) noexcept
{
    const T tan_half = std::tan(_fovy / static_cast<T>(2));

    math::linalg::matrix<T, 4, 4> r = math::linalg::matrix<T, 4, 4>::zeros();

    r(0, 0) = static_cast<T>(1) / (_aspect * tan_half);
    r(1, 1) = static_cast<T>(1) / tan_half;
    r(2, 2) = -(_z_far + _z_near) / (_z_far - _z_near);
    r(2, 3) = -(static_cast<T>(2) * _z_far * _z_near) / (_z_far - _z_near);
    r(3, 2) = static_cast<T>(-1);

    return r;
}

// 2.2    orthographic
//------------------------------------------------------------------------------
/**
 * @brief A right-handed orthographic projection of the box
 *        [_left, _right] x [_bottom, _top] x [_z_near, _z_far] onto
 *        NDC [-1, 1].
 *
 * @param[in] _left    the box's least x.
 * @param[in] _right   its greatest x.
 * @param[in] _bottom  its least y.
 * @param[in] _top     its greatest y.
 * @param[in] _z_near  the near clip plane's distance.
 * @param[in] _z_far   the far clip plane's distance.
 * @return the matrix that maps view space to clip space.
 */
template<typename T>
D_NODISCARD D_CONSTEXPR_CPP14
math::linalg::matrix<T, 4, 4>
orthographic(
    T _left,
    T _right,
    T _bottom,
    T _top,
    T _z_near,
    T _z_far
) noexcept
{
    math::linalg::matrix<T, 4, 4> r = math::linalg::matrix<T, 4, 4>::zeros();

    r(0, 0) = static_cast<T>(2) / (_right - _left);
    r(1, 1) = static_cast<T>(2) / (_top - _bottom);
    r(2, 2) = static_cast<T>(-2) / (_z_far - _z_near);

    r(0, 3) = -(_right + _left)   / (_right - _left);
    r(1, 3) = -(_top   + _bottom) / (_top   - _bottom);
    r(2, 3) = -(_z_far + _z_near) / (_z_far - _z_near);
    r(3, 3) = static_cast<T>(1);

    return r;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_PROJECTIONS_HPP
