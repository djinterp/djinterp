/*******************************************************************************
* djinterp [render]                                           render3d_tests.hpp
*
* Shared declarations and fixtures for the render3d unit tests.
*   Covers render3d's cameras, its box projection, the quaternion its umbrella
* re-exports, and its renderer: light, shadow, poses, rays, the bake, ink, the
* pictures drawn and the files written.
*   The suite is a module of DTest's C face: each test below is a
* dj_test_case_spec's function, and checks with D_TEST_EXPECT.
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
#include <cmath>    // std::fabs, std::sin, std::cos
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <limits>   // std::numeric_limits
#include <utility>  // std::swap
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/render/cpp/render3d.hpp"  // render3d
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


namespace djinterp
{
namespace testing
{

namespace la = ::djinterp::math::linalg;
namespace r3 = ::djinterp::render3d;

using vec3     = la::vector<double, 3>;
using matrix4  = la::matrix<double, 4, 4>;
using drawable = r3::DDrawable<double>;
using scene    = std::vector<drawable>;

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
 * @brief Gives a corner of a box.
 *
 * @param[in] _box  the box.
 * @param[in] _i    the corner, 0 to 7: bit 0 chooses +x, bit 1 +y, bit 2 +z.
 * @return the corner's position.
 */
inline
vec3
corner_of(
    const ::djinterp::math::aabb<3, double>& _box,
    int                                      _i
)
{
    return vec3((_i & 1) ? _box.m_max[0] : _box.m_min[0],
                (_i & 2) ? _box.m_max[1] : _box.m_min[1],
                (_i & 4) ? _box.m_max[2] : _box.m_min[2]);
}

/**
 * @brief Makes a square on the ground that faces up.
 *
 * @param[in] _half  half its side.
 * @return the mesh: four corners, the first at -x and -z, without normals.
 */
inline
r3::mesh<double>
floor_mesh(
    double _half
)
{
    r3::mesh<double> result;

    result.m_positions = { vec3(-_half,
                                0.0,
                                -_half),
                           vec3(_half,
                                0.0,
                                -_half),
                           vec3(_half,
                                0.0,
                                _half),
                           vec3(-_half,
                                0.0,
                                _half) };
    result.m_indices   = { 0u, 2u, 1u, 0u, 3u, 2u };

    return result;
}

/**
 * @brief Makes a cube whose sides face out, each with corners of its own.
 *
 * @param[in] _half  half its side.
 * @return the mesh: 24 corners with normals.
 */
inline
r3::mesh<double>
cube_mesh(
    double _half
)
{
    r3::mesh<double> result;

    for (std::size_t side = 0; side < 6; ++side)
    {
        const std::size_t axis = side / 2u;
        const double      sign = (side % 2u == 0u) ? 1.0 : -1.0;
        vec3              out;
        vec3              across;

        out[axis]                = sign;
        across[(axis + 1u) % 3u] = 1.0;

        const vec3 along = la::cross(out,
                                     across);
        const auto base  = static_cast<re_std::uint32_t>(side * 4u);

        for (int i = 0; i < 4; ++i)
        {
            const double x = ( (i == 1) ||
                               (i == 2) ) ? 1.0 : -1.0;
            const double y = (i < 2) ? -1.0 : 1.0;

            const vec3 corner = out + across * x + along * y;

            result.m_positions.push_back(corner * _half);
            result.m_normals.push_back(out);
        }

        for (const re_std::uint32_t each : { 0u, 1u, 2u, 0u, 2u, 3u })
        {
            result.m_indices.push_back(base + each);
        }
    }

    return result;
}

/**
 * @brief Makes a ball about the origin.
 *
 * @param[in] _radius  its radius.
 * @param[in] _rings   how many rings it has from pole to pole; twice as many
 *                     sectors around.
 * @return the mesh, its normals the ball's.
 */
inline
r3::mesh<double>
ball_mesh(
    double _radius,
    int    _rings
)
{
    const double     half = 3.14159265358979323846 / _rings;
    const int        wide = 2 * _rings + 1;
    r3::mesh<double> result;

    for (int i = 0; i < (_rings + 1) * wide; ++i)
    {
        const double down   = half * (i / wide);
        const double around = half * (i % wide % (2 * _rings));
        // the poles lie on the axis itself, so that the ball is closed
        const double flat   = (i / wide % _rings == 0) ? 0.0 : std::sin(down);
        const vec3   out(flat * std::sin(around),
                         std::cos(down),
                         flat * std::cos(around));

        result.m_positions.push_back(out * _radius);
        result.m_normals.push_back(out);
    }

    for (int i = 0; i < _rings * wide; ++i)
    {
        // the last column closes the ring
        if (i % wide == wide - 1)
        {
            continue;
        }

        for (const int each : { 0, wide, wide + 1, 0, wide + 1, 1 })
        {
            result.m_indices.push_back(static_cast<re_std::uint32_t>(i + each));
        }
    }

    return result;
}

/**
 * @brief Makes a rig to try things in: a key lamp from the upper left, a weaker
 *        fill from the right, a rim lamp from behind, and a dim room.
 *
 * @return the rig.
 */
inline
r3::DLightRig<double>
studio()
{
    const r3::DLamp<double> key(vec3(-0.5,
                                     0.6,
                                     0.62),
                                vec3(0.6,
                                     0.6,
                                     0.6),
                                0.28);
    const r3::DLamp<double> fill(vec3(0.55,
                                      0.1,
                                      0.83),
                                 vec3(0.18,
                                      0.19,
                                      0.2),
                                 0.44);
    const r3::DLamp<double> rim(vec3(0.86,
                                     0.43,
                                     -0.26),
                                vec3(0.56,
                                     0.55,
                                     0.52),
                                0.35);
    const auto              room = r3::room_from<double>([](const vec3& _way)
    {
        return vec3(0.2,
                    0.2,
                    0.2) * (1.0 + 0.5 * _way[1]);
    });

    return r3::make_light_rig(key,
                              fill,
                              rim,
                              room);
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

/**
 * @brief Tests framing a box with the camera that has no perspective.
 *
 * @return whether every check held.
 */
bool
tests_ortho_camera_frame();

/**
 * @brief Tests the camera's three ways from the scene to the picture.
 *
 * @return whether every check held.
 */
bool
tests_ortho_camera_projection();

/**
 * @brief Tests moving the view by drags, pinches and the wheel.
 *
 * @return whether every check held.
 */
bool
tests_ortho_camera_gestures();

/**
 * @brief Tests the limits of the camera's moves.
 *
 * @return whether every check held.
 */
bool
tests_ortho_camera_limits();

/**
 * @brief Tests going from bytes to light and back.
 *
 * @return whether every check held.
 */
bool
tests_image_codes();

/**
 * @brief Tests making a picture smaller.
 *
 * @return whether every check held.
 */
bool
tests_image_shrunk();

/**
 * @brief Tests looking a colour up in a texture.
 *
 * @return whether every check held.
 */
bool
tests_image_texel();

/**
 * @brief Tests multiplying a picture by a colour.
 *
 * @return whether every check held.
 */
bool
tests_image_tinted();

/**
 * @brief Tests which pixels a triangle has, and their weights.
 *
 * @return whether every check held.
 */
bool
tests_raster_triangle();

/**
 * @brief Tests keeping what is in front.
 *
 * @return whether every check held.
 */
bool
tests_raster_coverage();

/**
 * @brief Tests making a drawable from a mesh.
 *
 * @return whether every check held.
 */
bool
tests_drawable_buffers();

/**
 * @brief Tests a lamp's light on a matte surface.
 *
 * @return whether every check held.
 */
bool
tests_light_lamp();

/**
 * @brief Tests a room's light and glow.
 *
 * @return whether every check held.
 */
bool
tests_light_room();

/**
 * @brief Tests setting up a rig.
 *
 * @return whether every check held.
 */
bool
tests_light_rig();

/**
 * @brief Tests how a surface shines.
 *
 * @return whether every check held.
 */
bool
tests_light_gloss();

/**
 * @brief Tests what a shadow map leaves of the light.
 *
 * @return whether every check held.
 */
bool
tests_shadow_plate();

/**
 * @brief Tests the joints' matrices.
 *
 * @return whether every check held.
 */
bool
tests_pose_joints();

/**
 * @brief Tests posing a drawable.
 *
 * @return whether every check held.
 */
bool
tests_pose_skin();

/**
 * @brief Tests finding what a ray meets.
 *
 * @return whether every check held.
 */
bool
tests_triangle_tree_hits();

/**
 * @brief Tests what a place sees of the light.
 *
 * @return whether every check held.
 */
bool
tests_bake_places();

/**
 * @brief Tests the parts of outlines and lines that show.
 *
 * @return whether every check held.
 */
bool
tests_ink_lines();

/**
 * @brief Tests drawing one surface.
 *
 * @return whether every check held.
 */
bool
tests_draw_surface();

/**
 * @brief Tests that what is in front is seen.
 *
 * @return whether every check held.
 */
bool
tests_draw_order();

/**
 * @brief Tests the light in a picture.
 *
 * @return whether every check held.
 */
bool
tests_draw_light();

/**
 * @brief Tests what is drawn over and around the rest.
 *
 * @return whether every check held.
 */
bool
tests_draw_ink();

/**
 * @brief Tests writing numbers with a set count of digits.
 *
 * @return whether every check held.
 */
bool
tests_obj_numbers();

/**
 * @brief Tests writing a scene as an OBJ file.
 *
 * @return whether every check held.
 */
bool
tests_obj_scene();

/**
 * @brief Tests the materials and textures a tint makes.
 *
 * @return whether every check held.
 */
bool
tests_obj_tints();

}  // namespace testing
}  // namespace djinterp

// d_tests_render3d_module
//   constant: the suite, as a module of DTest's C face.
extern const struct dj_test_module_spec d_tests_render3d_module;


#endif  // DJINTERP_TESTS_3D_RENDER3D_TESTS_HPP
