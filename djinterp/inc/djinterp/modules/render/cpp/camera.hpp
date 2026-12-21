/*******************************************************************************
* djinterp [render]                                                   camera.hpp
*
* A viewport and an orbit (turntable) camera.
*   The orbit camera is the common interactive 3D camera for inspecting a
* scene. It orbits a target at a distance with yaw / pitch, builds the view and
* projection matrices, and supports the three standard gestures (orbit, zoom,
* pan). project() maps a world point to screen pixels; pick_ray() builds the
* world-space ray under a screen pixel for hit-testing. The pick ray is
* assembled from the camera basis directly, so no matrix inverse is required.
* frame() aims the camera at a box and backs off until all of it is in view.
*   Positions and directions are linalg::vector<T, 3>; the matrices are
* linalg::matrix<T, 4, 4> from render3d::projections. pick_ray returns a
* math::ray, so the geometry subframework's intersection predicates apply
* directly to what the camera produces.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Make a camera, give it the
* render target's shape with set_viewport, and drive it with orbit, zoom and
* pan; frame(box) fits a box in view. project maps a world point to pixels,
* pick_ray a pixel to a world ray, and view_projection gives the matrix.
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
* path:      /inc/djinterp/modules/render/cpp/camera.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VIEWPORT
    --------
2.  ORBIT CAMERA
    ------------
*/

#ifndef DJINTERP_RENDER_CAMERA_HPP
#define DJINTERP_RENDER_CAMERA_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cmath>  // std::cos, std::sin, std::tan, std::atan, std::sqrt
// djinterp
#include "../../../cpp/djinterp.hpp"                    // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"     // vector, normalize
#include "../../math/cpp/linear_algebra/matrix.hpp"     // matrix
#include "../../math/cpp/linear_algebra/transform.hpp"  // to_array
#include "../../math/cpp/geometry/geometry_common.hpp"  // math::aabb (frame)
#include "../../math/cpp/geometry/ray.hpp"              // math::ray
#include "./projections.hpp"                            // look_at, perspective


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  VIEWPORT
//==============================================================================

// viewport
//   struct: the pixel dimensions of the render target. Width and height are
// stored as T so the aspect ratio is exact.
template<typename T = double>
struct viewport
{
    // ---- type aliases -------------------------------------------------------

    using value_type = T;

    // ---- construction -------------------------------------------------------

    /**
     * @brief A viewport of 1 by 1.
     */
    constexpr
    viewport() noexcept
        : m_width(static_cast<T>(1)),
          m_height(static_cast<T>(1))
    {}

    /**
     * @brief A viewport of the given size.
     *
     * @param[in] _width   its width.
     * @param[in] _height  its height.
     */
    constexpr
    viewport(
        T _width,
        T _height
    ) noexcept
        : m_width(_width),
          m_height(_height)
    {}

    // ---- queries ------------------------------------------------------------

    /**
     * @brief The width-to-height ratio.
     *
     * @return m_width / m_height.
     */
    D_NODISCARD constexpr
    T aspect() const noexcept
    {
        return m_width / m_height;
    }

    // ---- data ---------------------------------------------------------------

    T m_width;
    T m_height;
};


//==============================================================================
// 2.  ORBIT CAMERA
//==============================================================================

// camera
//   struct: an orbit camera. The eye sits at distance m_distance from
// m_target, in the direction given by m_yaw (about the world +y axis) and
// m_pitch (elevation). World up is +y.
template<typename T = double>
struct camera
{
    // ---- type aliases -------------------------------------------------------

    using value_type  = T;
    using vec3_type   = math::linalg::vector<T, 3>;
    using vec4_type   = math::linalg::vector<T, 4>;
    using matrix_type = math::linalg::matrix<T, 4, 4>;
    using ray_type    = math::ray<T>;

    // ---- construction -------------------------------------------------------

    /**
     * @brief A camera 5 units from the origin, pitched 0.3 radians, with a
     *        vertical field of view of 60 degrees, an aspect ratio of 1, and
     *        clip planes at 0.1 and 1000.
     */
    camera() noexcept
        : m_target{},
          m_distance(static_cast<T>(5)),
          m_yaw(static_cast<T>(0)),
          m_pitch(static_cast<T>(0.3)),
          m_fov_y(static_cast<T>(1.0471975511965976)),   // 60 degrees
          m_aspect(static_cast<T>(1)),
          m_z_near(static_cast<T>(0.1)),
          m_z_far(static_cast<T>(1000))
    {}

    // ---- basis --------------------------------------------------------------

    /**
     * @brief The world up direction.
     *
     * @return +y.
     */
    D_NODISCARD constexpr
    vec3_type world_up() const noexcept
    {
        return vec3_type(static_cast<T>(0),
                         static_cast<T>(1),
                         static_cast<T>(0));
    }

    /**
     * @brief The camera's position in world space.
     *
     * @return the point m_distance from m_target in the direction m_yaw and
     *         m_pitch give.
     */
    D_NODISCARD
    vec3_type eye() const noexcept
    {
        const T cp = std::cos(m_pitch);
        const T sp = std::sin(m_pitch);
        const T cy = std::cos(m_yaw);
        const T sy = std::sin(m_yaw);

        const vec3_type offset(m_distance * cp * sy,
                               m_distance * sp,
                               m_distance * cp * cy);

        return m_target + offset;
    }

    /**
     * @brief The unit direction from the eye toward the target.
     *
     * @return the forward direction.
     */
    D_NODISCARD
    vec3_type forward() const noexcept
    {
        return normalize(m_target - eye());
    }

    /**
     * @brief The unit rightward direction.
     *
     * @return forward crossed with world up, normalised.
     */
    D_NODISCARD
    vec3_type right() const noexcept
    {
        return normalize(cross(forward(),
                               world_up()));
    }

    /**
     * @brief The unit upward direction, orthogonal to forward and right.
     *
     * @return right crossed with forward.
     */
    D_NODISCARD
    vec3_type up() const noexcept
    {
        return cross(right(),
                     forward());
    }

    // ---- transforms ---------------------------------------------------------

    /**
     * @brief The view matrix.
     *
     * @return the matrix that maps world space to view space.
     */
    D_NODISCARD
    matrix_type view() const noexcept
    {
        return look_at(eye(),
                       m_target,
                       world_up());
    }

    /**
     * @brief The perspective projection matrix.
     *
     * @return the matrix that maps view space to clip space.
     */
    D_NODISCARD
    matrix_type projection() const noexcept
    {
        return perspective(m_fov_y,
                           m_aspect,
                           m_z_near,
                           m_z_far);
    }

    /**
     * @brief The combined view and projection matrix.
     *
     * @return the matrix that maps world space to clip space.
     */
    D_NODISCARD
    matrix_type view_projection() const noexcept
    {
        return projection() * view();
    }

    // ---- interaction --------------------------------------------------------

    /**
     * @brief Takes the aspect ratio from a viewport.
     *
     * @param[in] _vp  the render target.
     */
    void set_viewport(
        const viewport<T>& _vp
    ) noexcept
    {
        m_aspect = _vp.aspect();

        return;
    }

    /**
     * @brief Rotates the camera about the target.
     *
     * @param[in] _d_yaw    the change in yaw, in radians.
     * @param[in] _d_pitch  the change in pitch, in radians.
     *
     * Pitch is clamped just short of the poles to keep the up vector
     * well-defined.
     */
    void orbit(
        T _d_yaw,
        T _d_pitch
    ) noexcept
    {
        const T limit =
            static_cast<T>(1.5707963267948966) - static_cast<T>(0.01);

        m_yaw   += _d_yaw;
        m_pitch += _d_pitch;

        // short of the upper pole
        if (m_pitch > limit)
        {
            m_pitch = limit;
        }

        // short of the lower pole
        if (m_pitch < -limit)
        {
            m_pitch = -limit;
        }

        return;
    }

    /**
     * @brief Scales the orbit distance.
     *
     * @param[in] _factor  the scale, e.g. 0.9 to move closer.
     *
     * The distance is clamped to a small positive minimum, 1e-3.
     */
    void zoom(
        T _factor
    ) noexcept
    {
        m_distance *= _factor;

        // never at or through the target
        if (m_distance < static_cast<T>(1e-3))
        {
            m_distance = static_cast<T>(1e-3);
        }

        return;
    }

    /**
     * @brief Slides the target within the camera plane.
     *
     * @param[in] _dx  the rightward slide.
     * @param[in] _dy  the upward slide.
     *
     * The deltas are scaled by distance so the gesture feels consistent at any
     * zoom level.
     */
    void pan(
        T _dx,
        T _dy
    ) noexcept
    {
        const vec3_type r = right();
        const vec3_type u = up();

        m_target = m_target +
                   r * (_dx * m_distance) +
                   u * (_dy * m_distance);

        return;
    }

    // ---- framing ------------------------------------------------------------

    /**
     * @brief Aims the camera at a box's centre and backs off until all of it
     *        is in view, keeping the current yaw and pitch.
     *
     * @param[in] _box     the box; an empty one leaves the camera unchanged.
     * @param[in] _margin  scales the distance: 1 just fits; the default leaves
     *                     a tenth spare.
     * @pre set_viewport has given the aspect ratio.
     *
     * The fit uses the box's bounding sphere against the narrower of the
     * vertical and horizontal fields of view. The clip planes move with the
     * box so small and large scenes are not clipped.
     */
    void frame(
        const math::aabb<3, T>& _box,
        T                       _margin = static_cast<T>(1.1)
    ) noexcept
    {
        // nothing to aim at
        if (_box.is_empty())
        {
            return;
        }

        const auto c = _box.center();
        m_target = vec3_type(c[0],
                             c[1],
                             c[2]);

        T r2 = static_cast<T>(0);

        for (std::size_t i = 0; i < 3; ++i)
        {
            const T half = _box.extent(i) / static_cast<T>(2);
            r2 += half * half;
        }

        // a single point still needs somewhere to stand back from
        const T radius = (r2 > static_cast<T>(0))
                              ? std::sqrt(r2)
                              : static_cast<T>(0.5);
        const T half_v = m_fov_y / static_cast<T>(2);
        const T half_h = std::atan(std::tan(half_v) * m_aspect);
        const T half   = (half_h < half_v) ? half_h : half_v;

        m_distance = (radius / std::sin(half)) * _margin;
        m_z_far    = (m_distance + radius) * static_cast<T>(2);
        m_z_near   = ((m_distance > (radius * static_cast<T>(1.01)))
                          ? (m_distance - radius)
                          : (m_distance * static_cast<T>(0.01))) *
                     static_cast<T>(0.5);

        return;
    }

    // ---- screen mapping -----------------------------------------------------

    /**
     * @brief Maps a world point to screen space.
     *
     * @param[in] _world  the point.
     * @param[in] _vp     the render target.
     * @return x and y in pixels, the origin top-left, and z the NDC depth in
     *         [-1, 1].
     */
    D_NODISCARD
    vec3_type project(
        const vec3_type&   _world,
        const viewport<T>& _vp
    ) const noexcept
    {
        const matrix_type vp   = view_projection();
        const vec4_type   clip = vp * vec4_type(_world[0],
                                                _world[1],
                                                _world[2],
                                                static_cast<T>(1));

        T w = clip[3];

        // a point on the eye's plane: no division by zero
        if (w == static_cast<T>(0))
        {
            w = static_cast<T>(1);
        }

        const T ndc_x = clip[0] / w;
        const T ndc_y = clip[1] / w;
        const T ndc_z = clip[2] / w;

        const T sx = (ndc_x * static_cast<T>(0.5) + static_cast<T>(0.5)) *
                      _vp.m_width;
        const T sy = (static_cast<T>(1) -
                       (ndc_y * static_cast<T>(0.5) + static_cast<T>(0.5))) *
                      _vp.m_height;

        return vec3_type(sx,
                         sy,
                         ndc_z);
    }

    /**
     * @brief The world-space ray through a screen pixel, from the eye.
     *
     * @param[in] _sx  the pixel's x.
     * @param[in] _sy  its y, the origin top-left.
     * @param[in] _vp  the render target.
     * @return the ray, its direction unit length.
     *
     * Built from the camera basis, so no matrix inverse is used.
     */
    D_NODISCARD
    ray_type pick_ray(
        T                  _sx,
        T                  _sy,
        const viewport<T>& _vp
    ) const noexcept
    {
        const T ndc_x = static_cast<T>(2) * _sx / _vp.m_width -
                        static_cast<T>(1);
        const T ndc_y = static_cast<T>(1) -
                        static_cast<T>(2) * _sy / _vp.m_height;

        const T tan_half = std::tan(m_fov_y / static_cast<T>(2));

        const vec3_type f = forward();
        const vec3_type r = right();
        const vec3_type u = up();

        const vec3_type dir = r * (ndc_x * tan_half * m_aspect) +
                              u * (ndc_y * tan_half) +
                              f;

        // bridge linalg vectors to the ray's std::array point_type
        return ray_type(to_array(eye()),
                        to_array(normalize(dir)));
    }

    // ---- data ---------------------------------------------------------------

    vec3_type m_target;
    T         m_distance;
    T         m_yaw;
    T         m_pitch;
    T         m_fov_y;
    T         m_aspect;
    T         m_z_near;
    T         m_z_far;
};

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_CAMERA_HPP
