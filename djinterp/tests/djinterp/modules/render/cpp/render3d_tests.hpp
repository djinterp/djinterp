/*******************************************************************************
* djinterp [render]                                           render3d_tests.hpp
*
* Shared declarations and fixtures for the render3d unit tests.
*   Covers what the render3d subframework gained with the ui port: the
* quaternion its umbrella re-exports, camera framing, and box projection.
*   The suite is a module of DTest's C face: each test below is a
* dj_test_case_spec's function.
*
* HOW TO USE
* ----------
*   The leaf's runner hands d_tests_render3d_module to d_test_run_modules; each
* test can be run alone, as a dj_test_case_spec's function.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A test takes no
* arguments.
*
* CONFIGURATION
* -------------
*   C++17, below which render3d's headers are empty.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP
#define DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP 1

// std
#include <cmath>  // std::fabs
// djinterp
#include "../../../../../inc/djinterp/modules/render/cpp/render3d.hpp"  // render3d
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


namespace djinterp
{
namespace testing
{

namespace la = ::djinterp::math::linalg;
namespace r3 = ::djinterp::render3d;

using vec3 = la::vector<double, 3>;

// near
//   helper: whether two numbers agree to within _eps.
inline
bool
near(
    double _a,
    double _b,
    double _eps = 1e-9
)
{
    return (std::fabs(_a - _b) <= _eps);
}

// near_vec
//   helper: whether two vectors agree component by component.
inline
bool
near_vec(
    const vec3& _a,
    const vec3& _b,
    double      _eps = 1e-9
)
{
    return ( (near(_a[0],
                   _b[0],
                   _eps))  &&
             (near(_a[1],
                   _b[1],
                   _eps))  &&
             (near(_a[2],
                   _b[2],
                   _eps)) );
}

/**
 * @brief Tests turning vectors with the quaternion the umbrella re-
 *        exports.
 *
 * @return whether every check held.
 */
bool
tests_quaternion_rotation();

/**
 * @brief Tests going from one turn to another.
 *
 * @return whether every check held.
 */
bool
tests_quaternion_slerp();

/**
 * @brief Tests framing a box with the camera that has perspective.
 *
 * @return whether every check held.
 */
bool
tests_camera_frame();

/**
 * @brief Tests the edges of framing: empty boxes, points, flat boxes,
 *        narrow views.
 *
 * @return whether every check held.
 */
bool
tests_camera_frame_degenerate();

/**
 * @brief Tests that a box's corner, edge and face tables describe a
 *        cube.
 *
 * @return whether every check held.
 */
bool
tests_box_topology();

/**
 * @brief Tests projecting a box.
 *
 * @return whether every check held.
 */
bool
tests_box_projection();

}  // namespace testing
}  // namespace djinterp

// d_tests_render3d_module
//   constant: the suite, as a module of DTest's C face.
extern const struct dj_test_module_spec d_tests_render3d_module;


#endif  // DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP
