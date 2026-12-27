/*******************************************************************************
* djinterp [render]                                             ortho_camera.hpp
*
* An orthographic orbit camera: a view without perspective, turned, zoomed and
* moved about a subject.
*   It is the camera of a product or character viewer and of a drafting view. It
* turns about its target as camera does, by yaw and pitch, but shows a box of
* the world, m_height units high at zoom 1, in which things keep their size
* however far away they are.
*   The gestures are a pointer's. drag moves the picture so that the point under
* the pointer stays under it; pinch does so for the middle of two fingers while
* they spread; hold keeps a part of the subject in the picture, so that a view
* cannot be lost. frame aims at a box and fits its projected corners, not its
* bounding sphere, so a long or flat box fills the view.
*   Positions, directions and matrices are camera.hpp's, and project and
* pick_ray mean the same, so what draws or picks through one draws or picks
* through the other.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Make a DOrthoCamera, give it the
* render target's shape with set_viewport, and frame the subject's box; then
* drive it with orbit, zoom, drag and pinch, and call hold after each.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The camera's limits are
* its members: m_pitch_min, m_pitch_max, m_zoom_min and m_zoom_max.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/ortho_camera.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ORTHOGRAPHIC ORBIT CAMERA
    -------------------------
*/

#ifndef DJINTERP_RENDER_ORTHO_CAMERA_HPP
#define DJINTERP_RENDER_ORTHO_CAMERA_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but camera.hpp, which it reaches, needs
// C++17. The owner's ruling: compile at every level first; port down only where
// something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cmath>    // std::cos, std::sin, std::fabs
#include <cstddef>  // std::size_t
// djinterp
#include "../../../cpp/djinterp.hpp"                    // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"     // vector, dot, norm
#include "../../math/cpp/linear_algebra/matrix.hpp"     // matrix
#include "../../math/cpp/linear_algebra/transform.hpp"  // to_array
#include "../../math/cpp/geometry/geometry_common.hpp"  // math::aabb (frame)
#include "../../math/cpp/geometry/ray.hpp"              // math::ray
#include "./camera.hpp"                                 // viewport
#include "./projections.hpp"                            // orthographic


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  ORTHOGRAPHIC ORBIT CAMERA
//==============================================================================

// DOrthoCamera
//   struct: an orthographic orbit camera. The view is centred on m_target moved
// by m_shift, seen from the direction m_yaw (about the world +y axis) and
// m_pitch (elevation) give, m_height / m_zoom world units high, and m_reach
// deep before and behind its centre. World up is +y.
template<typename Type = double>
struct DOrthoCamera
{
    // ---- type aliases -------------------------------------------------------

    using value_type    = Type;
    using vec3_type     = math::linalg::vector<Type, 3>;
    using vec4_type     = math::linalg::vector<Type, 4>;
    using matrix_type   = math::linalg::matrix<Type, 4, 4>;
    using ray_type      = math::ray<Type>;
    using box_type      = math::aabb<3, Type>;
    using viewport_type = viewport<Type>;

    // ---- construction -------------------------------------------------------

    /**
     * @brief A camera on the origin, pitched 0.3 radians, that sees 5 units of
     *        height and 100 before and behind, zooms between a hundredth and a
     *        hundred times and stops short of the poles.
     */
    DOrthoCamera() noexcept
        : m_target{},
          m_shift{},
          m_yaw(static_cast<Type>(0)),
          m_pitch(static_cast<Type>(0.3)),
          m_pitch_min(static_cast<Type>(-1.5607963267948966)),
          m_pitch_max(static_cast<Type>(1.5607963267948966)),
          m_zoom(static_cast<Type>(1)),
          m_zoom_min(static_cast<Type>(0.01)),
          m_zoom_max(static_cast<Type>(100)),
          m_height(static_cast<Type>(5)),
          m_aspect(static_cast<Type>(1)),
          m_reach(static_cast<Type>(100))
    {}

    // ---- basis --------------------------------------------------------------

    /**
     * @brief The unit direction from the subject toward the viewer.
     *
     * @return the direction m_yaw and m_pitch give, as camera's eye lies.
     */
    D_NODISCARD
    vec3_type toward() const noexcept
    {
        const Type cp = std::cos(m_pitch);

        return vec3_type(cp * std::sin(m_yaw),
                         std::sin(m_pitch),
                         cp * std::cos(m_yaw));
    }

    /**
     * @brief The unit direction the view looks in.
     *
     * @return toward, turned around.
     */
    D_NODISCARD
    vec3_type forward() const noexcept
    {
        return -toward();
    }

    /**
     * @brief The unit rightward direction of the picture.
     *
     * @return a direction in the ground plane, whatever the pitch.
     */
    D_NODISCARD
    vec3_type right() const noexcept
    {
        return vec3_type(std::cos(m_yaw),
                         static_cast<Type>(0),
                         -std::sin(m_yaw));
    }

    /**
     * @brief The unit upward direction of the picture.
     *
     * @return the direction orthogonal to toward and right.
     */
    D_NODISCARD
    vec3_type up() const noexcept
    {
        const Type sp = std::sin(m_pitch);

        return vec3_type(-std::sin(m_yaw) * sp,
                         std::cos(m_pitch),
                         -std::cos(m_yaw) * sp);
    }

    /**
     * @brief The point in the middle of the picture.
     *
     * @return m_target moved by m_shift.
     */
    D_NODISCARD
    vec3_type center() const noexcept
    {
        return m_target + m_shift;
    }

    /**
     * @brief The camera's position: the middle of its near plane.
     *
     * @return the point m_reach from the centre toward the viewer.
     */
    D_NODISCARD
    vec3_type eye() const noexcept
    {
        return center() + toward() * m_reach;
    }

    // ---- size ---------------------------------------------------------------

    /**
     * @brief The height of the world the picture shows.
     *
     * @return m_height over m_zoom.
     */
    D_NODISCARD
    Type span() const noexcept
    {
        return m_height / m_zoom;
    }

    /**
     * @brief The size of a pixel in the world.
     *
     * @param[in] _vp  the render target.
     * @return the span over the target's height.
     */
    D_NODISCARD
    Type pixel(
        const viewport_type& _vp
    ) const noexcept
    {
        return span() / _vp.m_height;
    }

    // ---- transforms ---------------------------------------------------------

    /**
     * @brief The view matrix.
     *
     * @return the matrix that maps world space to view space, the eye at its
     *         origin.
     */
    D_NODISCARD
    matrix_type view() const noexcept
    {
        const vec3_type axes[3] = { right(), up(), toward() };
        const vec3_type from    = eye();
        matrix_type     result  = matrix_type::identity();

        for (std::size_t i = 0; i < 3; ++i)
        {
            result(i,
                   0) = axes[i][0];
            result(i,
                   1) = axes[i][1];
            result(i,
                   2) = axes[i][2];
            result(i,
                   3) = -dot(axes[i],
                             from);
        }

        return result;
    }

    /**
     * @brief The orthographic projection matrix.
     *
     * @return the matrix that maps view space to clip space.
     */
    D_NODISCARD
    matrix_type projection() const noexcept
    {
        const Type half_h = span() * static_cast<Type>(0.5);
        const Type half_w = half_h * m_aspect;

        return orthographic(-half_w,
                            half_w,
                            -half_h,
                            half_h,
                            static_cast<Type>(0),
                            m_reach * static_cast<Type>(2));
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
        const viewport_type& _vp
    ) noexcept
    {
        m_aspect = _vp.aspect();

        return;
    }

    /**
     * @brief Turns the view about its target.
     *
     * @param[in] _d_yaw    the change in yaw, in radians.
     * @param[in] _d_pitch  the change in pitch, in radians; the pitch stays
     *                      between m_pitch_min and m_pitch_max.
     */
    void orbit(
        Type _d_yaw,
        Type _d_pitch
    ) noexcept
    {
        m_yaw   += _d_yaw;
        m_pitch  = bounded(m_pitch + _d_pitch,
                           m_pitch_min,
                           m_pitch_max);

        return;
    }

    /**
     * @brief Changes the zoom about the middle of the picture.
     *
     * @param[in] _factor  the scale, e.g. 1.1 to see a tenth closer; the zoom
     *                     stays between m_zoom_min and m_zoom_max.
     */
    void zoom(
        Type _factor
    ) noexcept
    {
        m_zoom = bounded(m_zoom * _factor,
                         m_zoom_min,
                         m_zoom_max);

        return;
    }

    /**
     * @brief Moves and zooms the picture as two fingers do: what lay under the
     *        first point lies under the second after.
     *
     * @param[in] _from_x  the first point's x in pixels, the origin top-left.
     * @param[in] _from_y  its y.
     * @param[in] _to_x    the second point's x.
     * @param[in] _to_y    its y.
     * @param[in] _factor  the scale: how far the fingers have spread; 1 moves
     *                     the picture alone.
     * @param[in] _vp      the render target.
     */
    void pinch(
        Type                 _from_x,
        Type                 _from_y,
        Type                 _to_x,
        Type                 _to_y,
        Type                 _factor,
        const viewport_type& _vp
    ) noexcept
    {
        const Type half   = static_cast<Type>(0.5);
        const Type before = pixel(_vp);

        zoom(_factor);

        const Type after = pixel(_vp);
        const Type across = (_from_x - half * _vp.m_width) * before -
                            (_to_x - half * _vp.m_width) * after;
        const Type along  = (half * _vp.m_height - _from_y) * before -
                            (half * _vp.m_height - _to_y) * after;

        m_shift = m_shift + right() * across + up() * along;

        return;
    }

    /**
     * @brief Moves the picture with a pointer: the point under it stays there.
     *
     * @param[in] _dx  the pointer's way to the right, in pixels.
     * @param[in] _dy  its way down.
     * @param[in] _vp  the render target.
     */
    void drag(
        Type                 _dx,
        Type                 _dy,
        const viewport_type& _vp
    ) noexcept
    {
        const Type size = pixel(_vp);

        m_shift = m_shift + right() * (-_dx * size) + up() * (_dy * size);

        return;
    }

    /**
     * @brief Moves the picture back so far that a box cannot leave it: along
     *        each direction of the picture its middle stays on the box, or a
     *        share of the box stays in sight.
     *
     * @param[in] _box    the subject; an empty box holds nothing.
     * @param[in] _share  the share of its size to keep in sight.
     */
    void hold(
        const box_type& _box,
        Type            _share = static_cast<Type>(0.6)
    ) noexcept
    {
        // nothing to keep in sight
        if (_box.is_empty())
        {
            return;
        }

        const Type half = span() * static_cast<Type>(0.5);

        hold_along(right(),
                   half * m_aspect,
                   _box,
                   _share);
        hold_along(up(),
                   half,
                   _box,
                   _share);

        return;
    }

    /**
     * @brief Undoes every move and zoom; yaw and pitch stay.
     */
    void home() noexcept
    {
        m_shift = vec3_type();
        m_zoom  = bounded(static_cast<Type>(1),
                          m_zoom_min,
                          m_zoom_max);

        return;
    }

    // ---- framing ------------------------------------------------------------

    /**
     * @brief Sets the height seen at zoom 1 so that a frame is inside the
     *        picture whatever its shape.
     *
     * @param[in] _width   the frame's width in world units.
     * @param[in] _height  its height; both 0 leaves the camera unchanged.
     * @pre set_viewport has given the aspect ratio.
     */
    void fit(
        Type _width,
        Type _height
    ) noexcept
    {
        const Type wide = _width / m_aspect;
        const Type most = (wide > _height) ? wide : _height;

        // nothing to fit
        if (most > static_cast<Type>(0))
        {
            m_height = most;
        }

        return;
    }

    /**
     * @brief Aims at a box's centre, undoes moves and zoom, and fits the box as
     *        it is seen from the current yaw and pitch.
     *
     * @param[in] _box     the box; an empty one leaves the camera unchanged.
     * @param[in] _margin  scales the height seen: 1 just fits; the default
     *                     leaves a tenth spare.
     * @pre set_viewport has given the aspect ratio.
     *
     * The depth seen takes in the box from every side, moved anywhere hold
     * lets it be.
     */
    void frame(
        const box_type& _box,
        Type            _margin = static_cast<Type>(1.1)
    ) noexcept
    {
        // nothing to aim at
        if (_box.is_empty())
        {
            return;
        }

        const Type across = norm(_box.m_max - _box.m_min);

        m_target = _box.center();
        home();

        // a single point still needs a view of some size
        if (!(across > static_cast<Type>(0)))
        {
            m_height = static_cast<Type>(1);
            m_reach  = static_cast<Type>(1);

            return;
        }

        const Type width  = seen_size(_box,
                                      right());
        const Type height = seen_size(_box,
                                      up());

        fit(width * _margin,
            height * _margin);
        m_reach = across * static_cast<Type>(2);

        return;
    }

    // ---- screen mapping -----------------------------------------------------

    /**
     * @brief Maps a world point to screen space, as camera::project does.
     *
     * @param[in] _world  the point.
     * @param[in] _vp     the render target.
     * @return x and y in pixels, the origin top-left, and z the NDC depth in
     *         [-1, 1].
     */
    D_NODISCARD
    vec3_type project(
        const vec3_type&     _world,
        const viewport_type& _vp
    ) const noexcept
    {
        const vec3_type from  = _world - center();
        const Type      x     = dot(from,
                                    right());
        const Type      y     = dot(from,
                                    up());
        const Type      z     = dot(from,
                                    toward());
        const Type      scale = _vp.m_height / span();
        const Type      half  = static_cast<Type>(0.5);

        return vec3_type(half * _vp.m_width + x * scale,
                         half * _vp.m_height - y * scale,
                         -z / m_reach);
    }

    /**
     * @brief The world-space ray through a screen pixel, from the near plane.
     *
     * @param[in] _sx  the pixel's x.
     * @param[in] _sy  its y, the origin top-left.
     * @param[in] _vp  the render target.
     * @return the ray, its direction unit length and the same for each pixel.
     */
    D_NODISCARD
    ray_type pick_ray(
        Type                 _sx,
        Type                 _sy,
        const viewport_type& _vp
    ) const noexcept
    {
        const Type size = pixel(_vp);
        const Type half = static_cast<Type>(0.5);
        const Type x    = (_sx - half * _vp.m_width) * size;
        const Type y    = (half * _vp.m_height - _sy) * size;

        return ray_type(eye() + right() * x + up() * y,
                        forward());
    }

    // ---- helpers ------------------------------------------------------------

    /**
     * @brief A number kept between two bounds.
     *
     * @param[in] _value  the number.
     * @param[in] _least  the lower bound.
     * @param[in] _most   the upper bound.
     * @return _value, or the bound it passed.
     */
    D_NODISCARD
    static Type bounded(
        Type _value,
        Type _least,
        Type _most
    ) noexcept
    {
        return (_value < _least) ? _least
                                 : ((_value > _most) ? _most : _value);
    }

    /**
     * @brief The length of a box as it is seen along a direction of the
     *        picture.
     *
     * @param[in] _box   the box.
     * @param[in] _axis  the direction, of unit length.
     * @return the distance between its outermost corners along _axis.
     */
    D_NODISCARD
    static Type seen_size(
        const box_type&  _box,
        const vec3_type& _axis
    ) noexcept
    {
        return _box.extent(0) * std::fabs(_axis[0]) +
               _box.extent(1) * std::fabs(_axis[1]) +
               _box.extent(2) * std::fabs(_axis[2]);
    }

    /**
     * @brief Keeps a box in sight along one direction of the picture.
     *
     * @param[in] _axis   the direction, of unit length.
     * @param[in] _half   half the picture's size along it.
     * @param[in] _box    the box.
     * @param[in] _share  the share of it to keep in sight.
     */
    void hold_along(
        const vec3_type& _axis,
        Type             _half,
        const box_type&  _box,
        Type             _share
    ) noexcept
    {
        const Type size  = seen_size(_box,
                                     _axis);
        const Type half  = size * static_cast<Type>(0.5);
        const Type apart = _half + half - size * _share;
        const Type most  = (apart > half) ? apart : half;
        const Type from  = dot(_box.center() - m_target,
                               _axis);
        const Type at    = dot(m_shift,
                               _axis);
        const Type held  = bounded(at,
                                   from - most,
                                   from + most);

        m_shift = m_shift + _axis * (held - at);

        return;
    }

    // ---- data ---------------------------------------------------------------

    vec3_type m_target;
    vec3_type m_shift;
    Type      m_yaw;
    Type      m_pitch;
    Type      m_pitch_min;
    Type      m_pitch_max;
    Type      m_zoom;
    Type      m_zoom_min;
    Type      m_zoom_max;
    Type      m_height;
    Type      m_aspect;
    Type      m_reach;
};

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_ORTHO_CAMERA_HPP
