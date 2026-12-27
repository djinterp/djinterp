/*******************************************************************************
* djinterp [render]                                                   shadow.hpp
*
* Shadow maps: a scene seen from a lamp, and how much of the lamp a point sees.
*   A map holds, for each pixel of a view from the lamp's direction, how near
* the nearest surface is; a point that lies behind that is in the shadow. It
* takes in all of the scene and does not depend on the camera, so one is made
* for a pose and serves every view of it.
*   A lamp has a size (light.hpp), and a shadow's edge is as soft as the lamp is
* wide: make_shadow_maps makes a map for each of a rig's points, and lamp_open
* answers with the share of them that a place sees.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Give make_shadow_maps the scene
* and its rig, and hand the maps to draw (draw.hpp), or ask lamp_open about a
* point: the share of the key lamp that surface_light takes.
*
* OPTIONS
* -------
*   shadow_options.hpp's: a map's size, its bias and its blur.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/shadow.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHADOW MAPS
    -----------
    1.  The type
         1.  DShadowMap
    2.  Making them
         1.  make_shadow_map
         2.  make_shadow_maps
    3.  Reading them
         1.  lamp_open
*/

#ifndef DJINTERP_RENDER_SHADOW_HPP
#define DJINTERP_RENDER_SHADOW_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cmath>    // std::floor
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, dot_fast, norm
#include "./drawable.hpp"                            // DDrawable, bounds_of,
                                                     // vertex_of
#include "./light.hpp"                               // DLightRig, level_side
#include "./raster.hpp"                              // raster_triangle
#include "./shadow_options.hpp"                      // DShadowOptions


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  SHADOW MAPS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DShadowMap
//   struct: a scene seen from a direction. m_side, m_up and m_toward are the
// view's directions, m_center the point in its middle, m_scale its pixels a
// unit, and m_depth, m_size pixels square, how far toward the lamp the nearest
// surface lies, minus infinity for none.
template<typename Type = double>
struct DShadowMap
{
    // ---- type aliases -------------------------------------------------------

    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;

    // ---- queries ------------------------------------------------------------

    /**
     * @brief Where a point lies on the map.
     *
     * @param[in] _point  the point.
     * @return x and y in pixels, y down, and how far it lies toward the lamp.
     */
    D_NODISCARD
    vec3_type place(
        const vec3_type& _point
    ) const noexcept
    {
        const vec3_type from = _point - m_center;
        const Type      half = static_cast<Type>(m_size) / static_cast<Type>(2);
        const Type      x    = dot_fast(from,
                                        m_side) * m_scale;
        const Type      y    = dot_fast(from,
                                        m_up) * m_scale;

        return vec3_type(half + x,
                         half - y,
                         dot_fast(from,
                                  m_toward));
    }

    /**
     * @brief How much of the lamp a point sees.
     *
     * @param[in] _point  the point; one on a surface is lifted off it first, or
     *                    it hides from itself.
     * @return the share of nine places around the point's own pixel that lie
     *         open, from 0 to 1; what lies outside the map is open.
     */
    D_NODISCARD
    Type open(
        const vec3_type& _point
    ) const noexcept
    {
        const vec3_type at     = place(_point);
        const Type      size   = static_cast<Type>(m_size);
        const Type      behind = at[2] + m_bias;
        int             result = 0;

        for (int i = 0; i < 9; ++i)
        {
            const Type right = static_cast<Type>(i % 3 - 1) * m_blur;
            const Type down  = static_cast<Type>(i / 3 - 1) * m_blur;
            const Type x     = std::floor(at[0] + right);
            const Type y     = std::floor(at[1] + down);

            // outside the map nothing stands before the lamp
            if ( (!(x >= static_cast<Type>(0)))  ||
                 (!(y >= static_cast<Type>(0)))  ||
                 (!(x < size))                   ||
                 (!(y < size)) )
            {
                ++result;

                continue;
            }

            const std::size_t row   = static_cast<std::size_t>(y) * m_size;
            const std::size_t pixel = row + static_cast<std::size_t>(x);

            // nothing nearer to the lamp there
            if (!(static_cast<Type>(m_depth[pixel]) > behind))
            {
                ++result;
            }
        }

        return static_cast<Type>(result) / static_cast<Type>(9);
    }

    // ---- data ---------------------------------------------------------------

    vec3_type          m_toward;
    vec3_type          m_side;
    vec3_type          m_up;
    vec3_type          m_center;
    Type               m_scale = static_cast<Type>(1);
    Type               m_bias  = static_cast<Type>(0);
    Type               m_blur  = static_cast<Type>(1.2);
    std::size_t        m_size  = 0;
    std::vector<float> m_depth;
};

// 1.2    Making them
//------------------------------------------------------------------------------
NS_INTERNAL

    // shadow_fill
    //   function: draws a drawable's triangles into a map, the nearest to the
    // lamp in each pixel.
    template<typename Type>
    void
    shadow_fill(
        DShadowMap<Type>&      _map,
        const DDrawable<Type>& _from
    )
    {
        using vec3_type = math::linalg::vector<Type, 3>;

        std::vector<vec3_type> places;

        places.reserve(_from.vertex_count());

        for (std::size_t i = 0; i < _from.vertex_count(); ++i)
        {
            places.push_back(
                _map.place(vertex_of<Type>(_from.m_positions,
                                           i)));
        }

        for (std::size_t i = 0; i < _from.triangle_count(); ++i)
        {
            const vec3_type& a = places[_from.m_indices[i * 3u]];
            const vec3_type& b = places[_from.m_indices[i * 3u + 1u]];
            const vec3_type& c = places[_from.m_indices[i * 3u + 2u]];
            const auto keep = [&](
                std::size_t _at,
                Type        _s,
                Type        _t,
                Type        _u
            )
            {
                const Type depth = _s * a[2] + _t * b[2] + _u * c[2];

                // nearer to the lamp than what is there
                if (depth > static_cast<Type>(_map.m_depth[_at]))
                {
                    _map.m_depth[_at] = static_cast<float>(depth);
                }

                return;
            };

            raster_triangle(a.data(),
                            b.data(),
                            c.data(),
                            _map.m_size,
                            _map.m_size,
                            keep);
        }

        return;
    }

NS_END  // internal

// 1.2.1
// make_shadow_map
/**
 * @brief A map of a scene, seen from a direction.
 *
 * @param[in] _scene    the drawables; outlines and overlays cast no shadow.
 * @param[in] _toward   the direction to the lamp, of unit length.
 * @param[in] _options  its size, its bias and its blur.
 * @return the map; every point lies open in one of an empty scene.
 */
template<typename Type>
D_NODISCARD
DShadowMap<Type>
make_shadow_map(
    const std::vector<DDrawable<Type> >& _scene,
    const math::linalg::vector<Type, 3>& _toward,
    const DShadowOptions<Type>&          _options = DShadowOptions<Type>()
)
{
    const math::aabb<3, Type> box = bounds_of(_scene);
    DShadowMap<Type>          result;

    result.m_toward = _toward;
    result.m_side   = level_side(_toward);
    result.m_up     = cross_fast(_toward,
                                 result.m_side);
    result.m_blur   = _options.m_blur;

    // nothing that casts a shadow
    if (box.is_empty())
    {
        return result;
    }

    const Type size   = static_cast<Type>(_options.m_size);
    const Type across = norm(box.m_max - box.m_min);

    result.m_center = box.center();
    result.m_size   = _options.m_size;
    result.m_bias   = _options.m_bias;

    // the ball around the scene fills the map; a single point stays one
    if (across > static_cast<Type>(0))
    {
        result.m_scale = size / across;
    }

    // a bias that suits the scene, where none is given
    if (!(result.m_bias > static_cast<Type>(0)))
    {
        result.m_bias = across / static_cast<Type>(560);
    }

    result.m_depth.assign(result.m_size * result.m_size,
                          -std::numeric_limits<float>::infinity());

    for (const DDrawable<Type>& each : _scene)
    {
        // no surface of its own
        if ( (each.m_shell > static_cast<Type>(0)) ||
             (each.m_surface.m_overlay) )
        {
            continue;
        }

        internal::shadow_fill(result,
                              each);
    }

    return result;
}

// 1.2.2
// make_shadow_maps
/**
 * @brief A map for each of the points a rig's key lamp casts its shadows from.
 *
 * @param[in] _scene    the drawables.
 * @param[in] _rig      the rig.
 * @param[in] _options  the maps' size, bias and blur.
 * @return the maps.
 */
template<typename Type>
D_NODISCARD
std::vector<DShadowMap<Type> >
make_shadow_maps(
    const std::vector<DDrawable<Type> >& _scene,
    const DLightRig<Type>&               _rig,
    const DShadowOptions<Type>&          _options = DShadowOptions<Type>()
)
{
    std::vector<DShadowMap<Type> > result;

    result.reserve(_rig.m_points.size());

    for (const auto& each : _rig.m_points)
    {
        result.push_back(make_shadow_map(_scene,
                                         each,
                                         _options));
    }

    return result;
}

// 1.3    Reading them
//------------------------------------------------------------------------------
// 1.3.1
// lamp_open
/**
 * @brief How much of a lamp a point sees past all its maps.
 *
 * @param[in] _maps   the maps.
 * @param[in] _point  the point, lifted off its own surface.
 * @return the mean of what each map answers, from 0 to 1; 1 without a map.
 */
template<typename Type>
D_NODISCARD
Type
lamp_open(
    const std::vector<DShadowMap<Type> >& _maps,
    const math::linalg::vector<Type, 3>&  _point
) noexcept
{
    Type sum = static_cast<Type>(0);

    // no shadows
    if (_maps.empty())
    {
        return static_cast<Type>(1);
    }

    for (const DShadowMap<Type>& each : _maps)
    {
        sum += each.open(_point);
    }

    return sum / static_cast<Type>(_maps.size());
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_SHADOW_HPP
