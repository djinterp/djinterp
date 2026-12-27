/*******************************************************************************
* djinterp [render]                                                     draw.hpp
*
* Pictures of a scene, drawn by the processor: no graphics card, no window, no
* library.
*   draw takes drawables, a camera, a rig and its shadow maps, and gives the
* picture. It is made for pictures of a moderate size - a thumbnail, a file, a
* test, a page on a device without a graphics card - of tens of thousands of
* triangles: it finds what is in front in each pixel first and works out the
* light once a pixel, with everything light.hpp knows. The same scene gives the
* same bytes each time and on each machine.
*   Every surface is seen from both sides; seen from behind, its light is the
* back's. Outlines (ink.hpp) and overlays are drawn as their fields say. Where
* nothing is, the picture is see-through. Edges are not smoothed: draw a picture
* two or three times as large, and make it smaller with shrunk (image.hpp).
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Fill a vector of DDrawables; pose
* them (pose.hpp); make the maps of the rig's shadows with make_shadow_maps; and
* call draw with a camera or a DOrthoCamera. The maps serve every view of a
* pose.
*
* OPTIONS
* -------
*   draw_options.hpp's: whether surfaces shine, and the lift off a surface
* before its shadow is looked up.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/draw.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PICTURES
    --------
    1.  Drawing
         1.  draw
*/

#ifndef DJINTERP_RENDER_DRAW_HPP
#define DJINTERP_RENDER_DRAW_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::upper_bound
#include <array>      // std::array
#include <cstddef>    // std::size_t
#include <limits>     // std::numeric_limits
#include <vector>     // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/matrix.hpp"  // matrix
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, dot_fast
#include "./camera.hpp"                              // camera, viewport
#include "./draw_options.hpp"                        // DDrawOptions
#include "./drawable.hpp"                            // DDrawable, vertex_of
#include "./image.hpp"                               // DImage, texel
#include "./ink.hpp"                                 // is_outline
#include "./light.hpp"                               // surface_shade
#include "./ortho_camera.hpp"                        // DOrthoCamera
#include "./raster.hpp"                              // DCoverage
#include "./shadow.hpp"                              // DShadowMap, lamp_open
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  PICTURES
//==============================================================================

// 1.1    Drawing
//------------------------------------------------------------------------------
NS_INTERNAL

    // DView
    //   struct: a camera as a picture needs it: its matrix, and where the
    // viewer is - a place, or for a camera without perspective a direction.
    template<typename Type>
    struct DView
    {
        using vec3_type = math::linalg::vector<Type, 3>;

        math::linalg::matrix<Type, 4, 4> m_matrix;
        vec3_type                        m_viewer;
        bool                             m_perspective = false;

        // toward
        //   the unit direction from a point to the viewer.
        D_NODISCARD
        vec3_type toward(
            const vec3_type& _point
        ) const noexcept
        {
            return m_perspective ? unit_fast(m_viewer - _point) : m_viewer;
        }
    };

    // make_view
    //   functions: the view of each camera on a picture of a shape.
    template<typename Type>
    D_NODISCARD
    DView<Type>
    make_view(
        const camera<Type>&   _camera,
        const viewport<Type>& _shape
    )
    {
        camera<Type> shaped = _camera;

        shaped.set_viewport(_shape);

        return { shaped.view_projection(), shaped.eye(), true };
    }

    template<typename Type>
    D_NODISCARD
    DView<Type>
    make_view(
        const DOrthoCamera<Type>& _camera,
        const viewport<Type>&     _shape
    )
    {
        DOrthoCamera<Type> shaped = _camera;

        shaped.set_viewport(_shape);

        return { shaped.view_projection(), shaped.toward(), false };
    }

    // DSpot
    //   struct: a place on a triangle: the drawable's, the triangle's first
    // index in it, and the weights of its corners as they lie in the scene.
    template<typename Type>
    struct DSpot
    {
        const DDrawable<Type>* m_from;
        std::size_t            m_at;
        Type                   m_weights[3];

        // mix
        //   a number each vertex has, at this place: the _part-th of _stride.
        template<typename Number>
        D_NODISCARD
        Type mix(
            const std::vector<Number>& _values,
            std::size_t                _stride,
            std::size_t                _part
        ) const noexcept
        {
            Type result = static_cast<Type>(0);

            for (std::size_t i = 0; i < 3; ++i)
            {
                const std::size_t vertex = m_from->m_indices[m_at + i];
                const Number      value  = _values[vertex * _stride + _part];

                result += m_weights[i] * static_cast<Type>(value);
            }

            return result;
        }

        // mix3
        //   three of them, as a vector.
        template<typename Number>
        D_NODISCARD
        math::linalg::vector<Type, 3> mix3(
            const std::vector<Number>& _values,
            std::size_t                _stride
        ) const noexcept
        {
            return math::linalg::vector<Type, 3>(mix(_values,
                                                     _stride,
                                                     0),
                                                 mix(_values,
                                                     _stride,
                                                     1),
                                                 mix(_values,
                                                     _stride,
                                                     2));
        }
    };

    // DPainter
    //   struct: a picture at work: the scene, its light, the view, and where
    // each vertex of each drawable lies in the picture - x and y in pixels, a
    // key that is larger the nearer it is, and 1 over its distance's share in
    // the perspective.
    template<typename Type>
    struct DPainter
    {
        using vec3_type = math::linalg::vector<Type, 3>;

        const std::vector<DDrawable<Type> >&  m_scene;
        const DLightRig<Type>&                m_rig;
        const std::vector<DShadowMap<Type> >& m_shadows;
        const DDrawOptions<Type>&             m_options;
        DView<Type>                           m_view;
        std::vector<std::vector<Type> >       m_places;
        std::vector<std::size_t>              m_starts;

        // place
        //   finds where a drawable's vertices lie. One behind the viewer gets
        // no place, and so no triangle that has it is drawn.
        D_NODISCARD
        std::vector<Type> place(
            const DDrawable<Type>& _from,
            const viewport<Type>&  _shape
        ) const
        {
            const Type        none = std::numeric_limits<Type>::quiet_NaN();
            const Type        one  = static_cast<Type>(1);
            const Type        half = static_cast<Type>(0.5);
            std::vector<Type> result;

            result.reserve(_from.vertex_count() * 4u);

            for (std::size_t i = 0; i < _from.vertex_count(); ++i)
            {
                // an outline is pushed out
                const auto point = vertex_of<Type>(_from.m_positions,
                                                   i) +
                                   vertex_of<Type>(_from.m_normals,
                                                   i) *
                                   _from.m_shell;
                Type       clip[4];  // filled before it is read

                for (std::size_t j = 0; j < 4; ++j)
                {
                    const auto row = m_view.m_matrix.row(j);

                    clip[j] = row[0] * point[0] +
                              row[1] * point[1] +
                              row[2] * point[2] +
                              row[3];
                }

                const bool ahead = (clip[3] > static_cast<Type>(0));
                const Type share = ahead ? (one / clip[3]) : none;
                const Type x     = clip[0] * share * half;
                const Type y     = clip[1] * share * half;

                result.push_back((half + x) * _shape.m_width);
                result.push_back((half - y) * _shape.m_height);
                result.push_back(-clip[2] * share);
                result.push_back(share);
            }

            return result;
        }

        // corners
        //   the places of a triangle's three corners.
        D_NODISCARD
        std::array<const Type*, 3> corners(
            std::size_t _item,
            std::size_t _at
        ) const noexcept
        {
            const re_std::uint32_t* const at = &m_scene[_item].m_indices[_at];
            const Type* const from = m_places[_item].data();

            return { { from + at[0] * 4u,
                       from + at[1] * 4u,
                       from + at[2] * 4u } };
        }

        // behind
        //   whether a triangle is seen from its back.
        D_NODISCARD
        static bool behind(
            const std::array<const Type*, 3>& _corners
        ) noexcept
        {
            const Type* const a  = _corners[0];
            const Type        dx = _corners[1][0] - a[0];
            const Type        dy = _corners[1][1] - a[1];
            const Type        ex = _corners[2][0] - a[0];
            const Type        ey = _corners[2][1] - a[1];

            return (dx * ey - dy * ex > static_cast<Type>(0));
        }

        // shows
        //   whether a triangle is drawn: of an outline, only the far side near
        // the mesh's edge.
        D_NODISCARD
        bool shows(
            std::size_t                       _item,
            std::size_t                       _at,
            const std::array<const Type*, 3>& _corners
        ) const noexcept
        {
            const DDrawable<Type>& from = m_scene[_item];

            // a surface shows from both sides
            if (!(from.m_shell > static_cast<Type>(0)))
            {
                return true;
            }

            const std::size_t vertex = from.m_indices[_at];
            const auto        point  = vertex_of<Type>(from.m_positions,
                                                       vertex);
            const auto        normal = vertex_of<Type>(from.m_normals,
                                                       vertex);
            const auto        toward = m_view.toward(point);

            return ( (behind(_corners)) &&
                     (is_outline(dot_fast(normal,
                                          toward))) );
        }

        // spot
        //   the place a pixel shows of a triangle, its corners' weights freed
        // of the perspective.
        D_NODISCARD
        DSpot<Type> spot(
            std::size_t _item,
            std::size_t _at,
            Type        _t,
            Type        _u
        ) const noexcept
        {
            const auto  corner = corners(_item,
                                         _at);
            const Type  first  = static_cast<Type>(1) - _t - _u;
            DSpot<Type> result = { &m_scene[_item], _at, { first, _t, _u } };
            Type        sum    = static_cast<Type>(0);

            for (std::size_t i = 0; i < 3; ++i)
            {
                result.m_weights[i] *= corner[i][3];
                sum                 += result.m_weights[i];
            }

            for (std::size_t i = 0; i < 3; ++i)
            {
                result.m_weights[i] /= sum;
            }

            return result;
        }

        // lit
        //   a colour under the light at a place.
        D_NODISCARD
        vec3_type lit(
            const DSpot<Type>& _spot,
            const vec3_type&   _color,
            bool               _behind
        ) const
        {
            const Type             none    = static_cast<Type>(0);
            const DDrawable<Type>& from    = *_spot.m_from;
            const DSurface<Type>&  surface = from.m_surface;
            const vec3_type        point   = _spot.mix3(from.m_positions,
                                                        3);
            const vec3_type        toward  = m_view.toward(point);
            vec3_type              normal  = _spot.mix3(from.m_normals,
                                                        3);
            DSeen<Type>            seen;
            Type                   open    = static_cast<Type>(1);

            normal = unit_fast(normal);

            // the back of a surface is lit from its own side
            if ( (_behind) &&
                 (dot_fast(normal,
                           toward) < none) )
            {
                normal = -normal;
            }

            // what the bake found
            if (!from.m_seen.empty())
            {
                const Type byte = static_cast<Type>(255);

                seen.m_all  = _spot.mix(from.m_seen,
                                        4,
                                        0) / byte;
                seen.m_fill = _spot.mix(from.m_seen,
                                        4,
                                        1) / byte;
                seen.m_rim  = _spot.mix(from.m_seen,
                                        4,
                                        2) / byte;
                seen.m_room = _spot.mix(from.m_seen,
                                        4,
                                        3) / byte;
            }

            // shadows matter only where the key lamp reaches
            if ( (!m_shadows.empty()) &&
                 (lamp_reach(m_rig.m_key,
                             normal) > none) )
            {
                // enough where a map's pixels lie steep on the surface
                const Type twice = m_shadows[0].m_bias * static_cast<Type>(2);
                const Type lift  = (m_options.m_lift > none) ? m_options.m_lift
                                                             : twice;

                open = lamp_open(m_shadows,
                                 point + normal * lift);
            }

            const bool shines = ( (m_options.m_gloss) &&
                                  ( (surface.m_specular > none) ||
                                    (surface.m_metal > none) ) );

            // matte
            if (!shines)
            {
                return hadamard(_color,
                                surface_light(m_rig,
                                              normal,
                                              seen,
                                              open));
            }

            const auto gloss = surface_gloss(surface.m_roughness,
                                             surface.m_specular,
                                             surface.m_metal,
                                             _color,
                                             dot_fast(normal,
                                                      toward));

            return surface_shade(m_rig,
                                 normal,
                                 toward,
                                 _color,
                                 gloss,
                                 seen,
                                 open);
        }

        // color
        //   the linear colour a place shows.
        D_NODISCARD
        vec3_type color(
            const DSpot<Type>& _spot,
            bool               _behind
        ) const
        {
            const DDrawable<Type>& from   = *_spot.m_from;
            const Type             byte   = static_cast<Type>(255);
            const DImage* const    map    = from.m_surface.m_map;
            Type                   share  = from.m_surface.m_lit;
            vec3_type              result = from.m_surface.m_color;

            // its texture
            if ( (map != nullptr) &&
                 (!from.m_uvs.empty()) )
            {
                const Type u = _spot.mix(from.m_uvs,
                                         2,
                                         0);
                const Type v = _spot.mix(from.m_uvs,
                                         2,
                                         1);

                result = hadamard(result,
                                  texel(*map,
                                        u,
                                        v));
            }

            // its vertices' own colours
            if (!from.m_tints.empty())
            {
                const vec3_type tint = _spot.mix3(from.m_tints,
                                                  4) / byte;

                result  = hadamard(result,
                                   tint);
                share  *= _spot.mix(from.m_tints,
                                    4,
                                    3) / byte;
            }

            // shown as it is
            if (!(share > static_cast<Type>(0)))
            {
                return result;
            }

            return result * (static_cast<Type>(1) - share) +
                   lit(_spot,
                       result,
                       _behind) * share;
        }

        // cover
        //   finds what is in front in each pixel, overlays aside.
        void cover(
            DCoverage& _coverage
        ) const
        {
            for (std::size_t i = 0; i < m_scene.size(); ++i)
            {
                // laid over the rest later
                if (m_scene[i].m_surface.m_overlay)
                {
                    continue;
                }

                for (std::size_t j = 0; j < m_scene[i].triangle_count(); ++j)
                {
                    const auto corner = corners(i,
                                                j * 3u);

                    const auto number =
                        static_cast<re_std::uint32_t>(m_starts[i] + j);

                    // an outline's near side stays out
                    if (shows(i,
                              j * 3u,
                              corner))
                    {
                        _coverage.offer(number,
                                        corner[0],
                                        corner[1],
                                        corner[2]);
                    }
                }
            }

            return;
        }

        // owner_of
        //   the drawable a triangle's number belongs to.
        D_NODISCARD
        std::size_t owner_of(
            std::size_t _number
        ) const
        {
            const auto after = std::upper_bound(m_starts.begin(),
                                                m_starts.end(),
                                                _number);

            return static_cast<std::size_t>(after - m_starts.begin()) - 1u;
        }

        // paint
        //   colours the pixels something covers.
        void paint(
            const DCoverage& _coverage,
            DImage&          _picture
        ) const
        {
            for (std::size_t i = 0; i < _coverage.m_owner.size(); ++i)
            {
                // nothing there
                if (_coverage.m_owner[i] == 0u)
                {
                    continue;
                }

                const std::size_t number = _coverage.m_owner[i] - 1u;
                const std::size_t item   = owner_of(number);
                const std::size_t at     = (number - m_starts[item]) * 3u;
                const float       t      = _coverage.m_weights[i * 2u];
                const float       u      = _coverage.m_weights[i * 2u + 1u];
                const auto        shown  = spot(item,
                                                at,
                                                static_cast<Type>(t),
                                                static_cast<Type>(u));
                const vec3_type   seen   = color(shown,
                                                 behind(corners(item,
                                                                at)));

                for (std::size_t j = 0; j < 3; ++j)
                {
                    _picture.m_pixels[i * 4u + j] = encode_byte(seen[j]);
                }

                _picture.m_pixels[i * 4u + 3u] = 255u;
            }

            return;
        }

        // blend
        //   lays a colour over a pixel, as a screen does: by its sRGB values.
        static void blend(
            DImage&          _picture,
            std::size_t      _pixel,
            const vec3_type& _color,
            Type             _opacity
        )
        {
            re_std::uint8_t* const at    = &_picture.m_pixels[_pixel * 4u];
            const Type             half  = static_cast<Type>(0.5);
            const Type             byte  = static_cast<Type>(255);
            const Type             there = static_cast<Type>(at[3]) / byte;
            const Type             under = there *
                                           (static_cast<Type>(1) - _opacity);
            const Type             whole = _opacity + under;

            for (std::size_t j = 0; j < 3; ++j)
            {
                const Type over = static_cast<Type>(encode_byte(_color[j]));
                const Type here = static_cast<Type>(at[j]);
                const Type both = (over * _opacity + here * under) / whole;

                at[j] = static_cast<re_std::uint8_t>(both + half);
            }

            at[3] = static_cast<re_std::uint8_t>(whole * byte + half);

            return;
        }

        // overlay
        //   lays one drawable over the rest, once a pixel.
        void overlay(
            std::size_t      _item,
            const DCoverage& _coverage,
            DImage&          _picture
        ) const
        {
            const DDrawable<Type>& from    = m_scene[_item];
            const Type             one     = static_cast<Type>(1);
            const Type             opacity = (from.m_surface.m_opacity < one)
                                                 ? from.m_surface.m_opacity
                                                 : one;
            std::vector<bool>      drawn(_coverage.m_owner.size(),
                                         false);

            // too weak to show
            if (!(opacity > static_cast<Type>(0.002)))
            {
                return;
            }

            for (std::size_t i = 0; i < from.triangle_count() * 3u; i += 3u)
            {
                const auto corner = corners(_item,
                                            i);
                const bool back   = behind(corner);
                const auto lay    = [&](
                    std::size_t _at,
                    Type        _s,
                    Type        _t,
                    Type        _u
                )
                {
                    const Type depth = _s * corner[0][2] +
                                       _t * corner[1][2] +
                                       _u * corner[2][2];
                    const Type front =
                        static_cast<Type>(_coverage.m_depth[_at]);

                    // drawn there already, or hidden
                    if ( (drawn[_at]) ||
                         (!(depth > front)) )
                    {
                        return;
                    }

                    const vec3_type seen = color(spot(_item,
                                                      i,
                                                      _t,
                                                      _u),
                                                 back);

                    drawn[_at] = true;
                    blend(_picture,
                          _at,
                          seen,
                          opacity);

                    return;
                };

                raster_triangle(corner[0],
                                corner[1],
                                corner[2],
                                _coverage.m_width,
                                _coverage.m_height,
                                lay);
            }

            return;
        }
    };

NS_END  // internal

// 1.1.1
// draw
/**
 * @brief Draws a scene.
 *
 * @param[in] _scene    the drawables, posed; those that are overlays are laid
 *                      over the others in their order.
 * @param[in] _camera   a camera, or a DOrthoCamera; its aspect ratio is taken
 *                      from the picture's size.
 * @param[in] _width    the picture's width in pixels.
 * @param[in] _height   its height.
 * @param[in] _rig      the light.
 * @param[in] _shadows  the maps of the key lamp's shadows (make_shadow_maps);
 *                      none for a picture without them.
 * @param[in] _options  whether surfaces shine, and the lift off a surface.
 * @return the picture, see-through where nothing is.
 *
 * A triangle that reaches behind a camera with perspective is left out whole.
 */
template<typename Type,
         template<typename> class Camera>
D_NODISCARD
DImage
draw(
    const std::vector<DDrawable<Type> >&  _scene,
    const Camera<Type>&                   _camera,
    std::size_t                           _width,
    std::size_t                           _height,
    const DLightRig<Type>&                _rig,
    const std::vector<DShadowMap<Type> >& _shadows = {},
    const DDrawOptions<Type>&             _options = DDrawOptions<Type>()
)
{
    DImage result = make_image(_width,
                               _height);

    // no pixels to draw
    if (result.m_pixels.empty())
    {
        return result;
    }

    const viewport<Type>        shape(static_cast<Type>(_width),
                                      static_cast<Type>(_height));
    const internal::DView<Type> view = internal::make_view(_camera,
                                                           shape);
    internal::DPainter<Type>    painter =
    {
        _scene, _rig, _shadows, _options, view, {}, {}
    };
    DCoverage                   coverage(_width,
                                         _height);
    std::size_t                 start = 0;

    for (const DDrawable<Type>& each : _scene)
    {
        painter.m_places.push_back(painter.place(each,
                                                 shape));
        painter.m_starts.push_back(start);
        start += each.triangle_count();
    }

    painter.cover(coverage);
    painter.paint(coverage,
                  result);

    for (std::size_t i = 0; i < _scene.size(); ++i)
    {
        // laid over what is there
        if (_scene[i].m_surface.m_overlay)
        {
            painter.overlay(i,
                            coverage,
                            result);
        }
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_DRAW_HPP
