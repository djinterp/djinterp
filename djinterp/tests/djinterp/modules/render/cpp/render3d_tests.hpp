/*******************************************************************************
* djinterp [render]                                           render3d_tests.hpp
*
* Shared declarations for the render3d unit tests.
*   Covers what the render3d subframework gained with the ui port: the
* quaternion its umbrella re-exports, camera framing, and box projection.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP
#define DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP 1

// std
#include <cmath>  // std::fabs
// djinterp
#include <djinterp/modules/render/cpp/render3d.hpp>  // box, quaternion, camera
#ifdef DTEST_SPEC_MODE
    #include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec
#endif


namespace djinterp
{
namespace testing
{

namespace la = ::djinterp::math::linalg;
namespace r3 = ::djinterp::render3d;
#ifdef DTEST_SPEC_MODE
    namespace dt = ::djinterp::test;
#endif

using vec3 = la::vector<double, 3>;

// near
//   helper: whether two numbers agree to within _eps.
inline
bool near(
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
bool near_vec(
    const vec3& _a,
    const vec3& _b,
    double      _eps = 1e-9
)
{
    return ( (near(_a[0], _b[0], _eps))  &&
             (near(_a[1], _b[1], _eps))  &&
             (near(_a[2], _b[2], _eps)) );
}

// quaternion
bool tests_quaternion_rotation();
bool tests_quaternion_slerp();

// camera
bool tests_camera_frame();
bool tests_camera_frame_degenerate();

// box
bool tests_box_topology();
bool tests_box_projection();

#ifdef DTEST_SPEC_MODE

// render3d_spec
//   function: the suite's description: one block per section, one row per
// tests_* body.
inline
dt::DModuleSpec render3d_spec()
{
    return dt::DModuleSpec{
        "render3d",
        "The quaternion, the camera and the box that render3d draws with.",
        {
            dt::DBlockSpec{
                "quaternion",
                "Rotation, and the way between two.",
                {
                    { "tests_quaternion_rotation",
                      "rotating a vector, composing and undoing",
                      &tests_quaternion_rotation },
                    { "tests_quaternion_slerp",
                      "the ends and the middle of a slerp",
                      &tests_quaternion_slerp },
                }
            },
            dt::DBlockSpec{
                "camera",
                "The frame a camera looks through.",
                {
                    { "tests_camera_frame",
                      "an orthonormal frame about the line of sight",
                      &tests_camera_frame },
                    { "tests_camera_frame_degenerate",
                      "a line of sight along the up vector",
                      &tests_camera_frame_degenerate },
                }
            },
            dt::DBlockSpec{
                "box",
                "The box's corners, edges and faces, and their projection.",
                {
                    { "tests_box_topology",
                      "the corner, edge and face tables describe a cube",
                      &tests_box_topology },
                    { "tests_box_projection",
                      "a box projected, and the faces that show",
                      &tests_box_projection },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

}  // namespace testing
}  // namespace djinterp


#endif  // DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP
