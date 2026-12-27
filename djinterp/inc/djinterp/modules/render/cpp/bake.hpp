/*******************************************************************************
* djinterp [render]                                                     bake.hpp
*
* What each vertex of a mesh sees of the light, worked out ahead.
*   Soft light - a room's, a wide lamp's - reaches a place from everywhere, and
* how much of it gets there takes many rays to find out: too many for a picture,
* but the answer changes only with the scene. bake_seen sends them from every
* vertex and keeps four numbers for each, a DSeen: how dark a crease makes it,
* and the shares of the fill lamp, of the rim lamp and of the room that it sees.
* The key lamp is left to shadow maps, whose edges are seen.
*   The rays go the same ways from each vertex, so the result is smooth without
* noise. What a ray meets gives light back too, where a glow is handed in for
* each triangle. Vertices that lie under another surface would darken the
* triangles that come out of it; they take over what their neighbours in the
* open see.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Make a tree of all that stands in
* the light's way (make_triangle_tree), call bake_seen for a drawable, and put
* seen_bytes of the result into its m_seen.
*
* OPTIONS
* -------
*   bake_options.hpp's: the rays' numbers, creases, the least distances that
* count and the smoothing.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/bake.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BAKING
    ------
    1.  A mesh's neighbours
         1.  DMeshLinks
         2.  make_mesh_links
    2.  Rays
         1.  bake_seen
    3.  Storing
         1.  seen_bytes
*/

#ifndef DJINTERP_RENDER_BAKE_HPP
#define DJINTERP_RENDER_BAKE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::sort, std::unique
#include <array>      // std::array
#include <cmath>      // std::cos, std::floor, std::sin, std::sqrt
#include <cstddef>    // std::size_t
#include <limits>     // std::numeric_limits
#include <map>        // std::map
#include <utility>    // std::pair
#include <vector>     // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, dot_fast
#include "./bake_options.hpp"                        // DBakeOptions
#include "./drawable.hpp"                            // DDrawable, vertex_of
#include "./light.hpp"                               // DLightRig, room_glow
#include "./triangle_tree.hpp"                       // DTriangleTree
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  BAKING
//==============================================================================

// 1.1    A mesh's neighbours
//------------------------------------------------------------------------------
// 1.1.1
// DMeshLinks
//   struct: which vertices of a mesh are one place, and which places lie side
// by side. A seam of a texture parts a place into several vertices; m_same is
// the first of them for each vertex. m_edges are the pairs of places a triangle
// joins, each once, in order; m_fine, for each vertex, the mean length of its
// place's edges, 0 without one.
template<typename Type = double>
struct DMeshLinks
{
    std::vector<std::size_t>                          m_same;
    std::vector<std::pair<std::size_t, std::size_t> > m_edges;
    std::vector<Type>                                 m_fine;
};

// 1.1.2
// make_mesh_links
/**
 * @brief Finds a mesh's places and their neighbours.
 *
 * @param[in] _mesh  the mesh. Vertices are one place where their positions are
 *                   the same and their normals to a hundredth.
 * @return the links.
 */
template<typename Type>
D_NODISCARD
DMeshLinks<Type>
make_mesh_links(
    const DDrawable<Type>& _mesh
)
{
    const std::size_t count = _mesh.vertex_count();
    std::map<std::array<double, 6>, std::size_t> known;
    std::vector<Type>        total(count,
                                   static_cast<Type>(0));
    std::vector<std::size_t> degree(count,
                                    0u);
    DMeshLinks<Type>         result;

    for (std::size_t i = 0; i < count; ++i)
    {
        std::array<double, 6> key;

        for (std::size_t j = 0; j < 3; ++j)
        {
            const double place = _mesh.m_positions[i * 3u + j];
            const double turn  = _mesh.m_normals[i * 3u + j];

            // adding 0 makes one zero of both
            key[j]      = place + 0.0;
            key[j + 3u] = std::floor(turn * 100.0 + 0.5) + 0.0;
        }

        result.m_same.push_back(known.insert(std::make_pair(key,
                                                            i)).first->second);
    }

    for (std::size_t i = 0; i < _mesh.m_indices.size(); ++i)
    {
        const std::size_t next = i - i % 3u + (i + 1u) % 3u;
        const std::size_t a    = result.m_same[_mesh.m_indices[i]];
        const std::size_t b    = result.m_same[_mesh.m_indices[next]];

        // an edge between two places
        if (a != b)
        {
            result.m_edges.push_back((a < b) ? std::make_pair(a,
                                                              b)
                                             : std::make_pair(b,
                                                              a));
        }
    }

    std::sort(result.m_edges.begin(),
              result.m_edges.end());
    result.m_edges.erase(
        std::unique(result.m_edges.begin(),
                    result.m_edges.end()),
        result.m_edges.end());

    for (const auto& each : result.m_edges)
    {
        const auto a      = vertex_of<Type>(_mesh.m_positions,
                                            each.first);
        const auto b      = vertex_of<Type>(_mesh.m_positions,
                                            each.second);
        const auto way    = a - b;
        const Type length = std::sqrt(dot_fast(way,
                                               way));

        total[each.first]  += length;
        total[each.second] += length;
        ++degree[each.first];
        ++degree[each.second];
    }

    for (const std::size_t same : result.m_same)
    {
        // a place without an edge counts as one of length 0
        const std::size_t edges = (degree[same] > 0u) ? degree[same] : 1u;

        result.m_fine.push_back(total[same] / static_cast<Type>(edges));
    }

    return result;
}

// 1.2    Rays
//------------------------------------------------------------------------------
NS_INTERNAL

    // DBakePlan
    //   struct: the ways the rays go: into the room, each with the light that
    // comes from there, and to the fill and the rim lamp.
    template<typename Type>
    struct DBakePlan
    {
        using vec3_type = math::linalg::vector<Type, 3>;

        std::vector<vec3_type> m_room;
        std::vector<Type>      m_glow;
        std::vector<vec3_type> m_lamps[2];
    };

    // make_bake_plan
    //   function: the plan for a rig. A lamp that is out gets no rays.
    template<typename Type>
    D_NODISCARD
    DBakePlan<Type>
    make_bake_plan(
        const DLightRig<Type>&    _rig,
        const DBakeOptions<Type>& _options
    )
    {
        const Type         one     = static_cast<Type>(1);
        const Type         count   = static_cast<Type>(_options.m_room_rays);
        const DLamp<Type>* lamps[] = { &_rig.m_fill, &_rig.m_rim };
        DBakePlan<Type>    result;

        for (std::size_t i = 0; i < _options.m_room_rays; ++i)
        {
            const Type step = static_cast<Type>(i);
            const Type y    = one - (step * static_cast<Type>(2) + one) / count;
            const Type r    = std::sqrt(one - y * y);
            const Type turn = step * static_cast<Type>(2.399963);
            const math::linalg::vector<Type, 3> way(std::cos(turn) * r,
                                                    y,
                                                    std::sin(turn) * r);

            result.m_room.push_back(way);
            // never quite dark, so that a dark side still tells open from shut
            result.m_glow.push_back(_options.m_dark + room_glow(_rig.m_room,
                                                                way)[1]);
        }

        for (std::size_t i = 0; i < 2; ++i)
        {
            // it shines
            if (lamps[i]->m_color[1] > static_cast<Type>(0))
            {
                result.m_lamps[i] = lamp_directions(*lamps[i],
                                                    _options.m_lamp_rays);
            }
        }

        return result;
    }

    // DBaker
    //   struct: a bake at work: what the rays go through, where to, and what
    // counts.
    template<typename Type>
    struct DBaker
    {
        using vec3_type = math::linalg::vector<Type, 3>;

        const DTriangleTree<Type>& m_tree;
        const std::vector<float>&  m_glow;
        const DBakePlan<Type>&     m_plan;
        const DBakeOptions<Type>&  m_options;

        // given
        //   the light that comes along a ray: the room's where it meets
        // nothing, else what the triangle it meets gives back.
        D_NODISCARD
        Type given(
            const DRayHit<Type>& _hit,
            Type                 _room
        ) const noexcept
        {
            // the way is free
            if (!(_hit.m_distance < std::numeric_limits<Type>::infinity()))
            {
                return _room;
            }

            // it gives nothing back
            if (_hit.m_triangle >= m_glow.size())
            {
                return static_cast<Type>(0);
            }

            return static_cast<Type>(m_glow[_hit.m_triangle]);
        }

        // room
        //   what a place sees of the room, and how dark a crease makes it, into
        // _out's fourth and first place. Gives whether it lies under another
        // surface: near half of what it sees is a back.
        D_NODISCARD
        bool room(
            const vec3_type& _from,
            const vec3_type& _normal,
            Type             _least,
            Type*            _out
        ) const
        {
            const Type none   = static_cast<Type>(0);
            Type       total  = none;
            Type       light  = none;
            Type       open   = none;
            Type       tight  = none;
            Type       behind = none;

            for (std::size_t i = 0; i < m_plan.m_room.size(); ++i)
            {
                const Type cosine = dot_fast(m_plan.m_room[i],
                                             _normal);

                // below the horizon
                if (!(cosine > none))
                {
                    continue;
                }

                const auto hit   = m_tree.nearest(_from,
                                                  m_plan.m_room[i],
                                                  _least);
                const bool close = (hit.m_distance < m_options.m_crease_reach);

                total  += cosine * m_plan.m_glow[i];
                light  += cosine * given(hit,
                                         m_plan.m_glow[i]);
                open   += cosine;
                behind += hit.m_behind ? cosine : none;
                tight  += close ? cosine : none;
            }

            // no rays at all
            if (!(total > none))
            {
                return false;
            }

            _out[0] = static_cast<Type>(1) - m_options.m_crease * tight / open;
            _out[3] = (light < total) ? (light / total) : static_cast<Type>(1);

            return (behind > static_cast<Type>(0.45) * open);
        }

        // lamp
        //   the share of a lamp that a place sees; all of one behind it.
        D_NODISCARD
        Type lamp(
            const std::vector<vec3_type>& _ways,
            const vec3_type&              _from,
            const vec3_type&              _normal,
            Type                          _least
        ) const
        {
            Type total = static_cast<Type>(0);
            Type seen  = static_cast<Type>(0);

            for (const vec3_type& each : _ways)
            {
                const Type cosine = dot_fast(each,
                                             _normal);

                // below the horizon, or on it
                if (!(cosine > static_cast<Type>(0.01)))
                {
                    continue;
                }

                total += cosine;
                seen  += m_tree.blocked(_from,
                                        each,
                                        _least) ? static_cast<Type>(0) : cosine;
            }

            // nothing of it above the horizon
            if (!(total > static_cast<Type>(0)))
            {
                return static_cast<Type>(1);
            }

            return seen / total;
        }
    };

    // seen_around
    //   function: for each place, the sum of what its neighbours see and their
    // number; _from says whose word counts.
    template<typename Type>
    void
    seen_around(
        const DMeshLinks<Type>&    _links,
        const std::vector<Type>&   _seen,
        const std::vector<bool>&   _from,
        std::vector<Type>&         _sum,
        std::vector<std::size_t>&  _count
    )
    {
        _sum.assign(_seen.size(),
                    static_cast<Type>(0));
        _count.assign(_from.size(),
                      0u);

        for (const auto& each : _links.m_edges)
        {
            const std::size_t ends[2] = { each.first, each.second };

            for (std::size_t i = 0; i < 2; ++i)
            {
                // it has no word to give
                if (!_from[ends[1u - i]])
                {
                    continue;
                }

                for (std::size_t j = 0; j < 4; ++j)
                {
                    _sum[ends[i] * 4u + j] += _seen[ends[1u - i] * 4u + j];
                }

                ++_count[ends[i]];
            }
        }

        return;
    }

    // seen_shared
    //   function: gives all vertices of a place what its first one sees.
    template<typename Type>
    void
    seen_shared(
        const DMeshLinks<Type>& _links,
        std::vector<Type>&      _seen
    )
    {
        for (std::size_t i = 0; i < _links.m_same.size(); ++i)
        {
            for (std::size_t j = 0; j < 4; ++j)
            {
                _seen[i * 4u + j] = _seen[_links.m_same[i] * 4u + j];
            }
        }

        return;
    }

    // seen_unburied
    //   function: vertices under another surface take over what their
    // neighbours in the open see, from the edge of the open inwards.
    template<typename Type>
    void
    seen_unburied(
        const DMeshLinks<Type>& _links,
        std::vector<bool>&      _open,
        std::vector<Type>&      _seen
    )
    {
        std::vector<Type>        sum;
        std::vector<std::size_t> count;
        bool                     more = true;

        while (more)
        {
            seen_around(_links,
                        _seen,
                        _open,
                        sum,
                        count);
            more = false;

            for (std::size_t i = 0; i < _open.size(); ++i)
            {
                const std::size_t place = _links.m_same[i];

                // in the open, or not reached yet
                if ( (_open[i]) ||
                     (count[place] == 0u) )
                {
                    continue;
                }

                const Type size = static_cast<Type>(count[place]);

                for (std::size_t j = 0; j < 4; ++j)
                {
                    _seen[i * 4u + j] = sum[place * 4u + j] / size;
                }

                _open[i] = true;
                more     = true;
            }
        }

        return;
    }

    // seen_smoothed
    //   function: moves each place halfway to the mean of its neighbours.
    template<typename Type>
    void
    seen_smoothed(
        const DMeshLinks<Type>& _links,
        std::vector<Type>&      _seen
    )
    {
        const Type               half = static_cast<Type>(0.5);
        const std::vector<bool>  all(_links.m_same.size(),
                                     true);
        std::vector<Type>        sum;
        std::vector<std::size_t> count;

        seen_around(_links,
                    _seen,
                    all,
                    sum,
                    count);

        for (std::size_t i = 0; i < count.size(); ++i)
        {
            for (std::size_t j = 0; (j < 4) && (count[i] > 0u); ++j)
            {
                const Type mean = sum[i * 4u + j] / static_cast<Type>(count[i]);

                _seen[i * 4u + j] = half * _seen[i * 4u + j] + half * mean;
            }
        }

        seen_shared(_links,
                    _seen);

        return;
    }

NS_END  // internal

// 1.2.1
// bake_seen
/**
 * @brief What each vertex of a mesh sees of a rig's light.
 *
 * @param[in] _mesh     the mesh.
 * @param[in] _tree     all that stands in the light's way, the mesh with it.
 * @param[in] _glow     for each triangle of the tree, the light it gives back
 *                      where a ray meets it; empty for none.
 * @param[in] _rig      the rig.
 * @param[in] _options  the rays, creases, distances and smoothing.
 * @return four numbers a vertex, a DSeen's m_all, m_fill, m_rim and m_room.
 */
template<typename Type>
D_NODISCARD
std::vector<Type>
bake_seen(
    const DDrawable<Type>&     _mesh,
    const DTriangleTree<Type>& _tree,
    const std::vector<float>&  _glow,
    const DLightRig<Type>&     _rig,
    const DBakeOptions<Type>&  _options = DBakeOptions<Type>()
)
{
    const Type size   = _tree.size();
    const auto links  = make_mesh_links(_mesh);
    const auto plan   = internal::make_bake_plan(_rig,
                                                 _options);
    const Type lift   = (_options.m_lift > static_cast<Type>(0))
                            ? _options.m_lift
                            : (size / static_cast<Type>(3500));
    const Type detail = (_options.m_detail > static_cast<Type>(0))
                            ? _options.m_detail
                            : (size / static_cast<Type>(175));

    const internal::DBaker<Type> baker = { _tree, _glow, plan, _options };
    std::vector<Type> result(_mesh.vertex_count() * 4u,
                             static_cast<Type>(1));
    std::vector<bool> open(_mesh.vertex_count(),
                           true);

    for (std::size_t i = 0; i < _mesh.vertex_count(); ++i)
    {
        const auto normal = vertex_of<Type>(_mesh.m_normals,
                                            i);
        const auto from   = vertex_of<Type>(_mesh.m_positions,
                                            i) +
                            normal * lift;
        // what is finer than the mesh can show does not count
        const Type fine  = links.m_fine[i] * static_cast<Type>(0.6);
        const Type least = (fine < detail) ? fine : detail;

        open[i]             = !baker.room(from,
                                          normal,
                                          least,
                                          &result[i * 4u]);
        result[i * 4u + 1u] = baker.lamp(plan.m_lamps[0],
                                         from,
                                         normal,
                                         least);
        result[i * 4u + 2u] = baker.lamp(plan.m_lamps[1],
                                         from,
                                         normal,
                                         least);
    }

    internal::seen_unburied(links,
                            open,
                            result);

    for (std::size_t i = 0; i < _options.m_smooth; ++i)
    {
        internal::seen_smoothed(links,
                                result);
    }

    return result;
}

// 1.3    Storing
//------------------------------------------------------------------------------
// 1.3.1
// seen_bytes
/**
 * @brief Shares from 0 to 1 as bytes, as a DDrawable's m_seen holds them.
 *
 * @param[in] _seen  the shares.
 * @return the bytes, each to the nearest.
 */
template<typename Type>
D_NODISCARD
std::vector<re_std::uint8_t>
seen_bytes(
    const std::vector<Type>& _seen
)
{
    std::vector<re_std::uint8_t> result;

    result.reserve(_seen.size());

    for (const Type each : _seen)
    {
        const Type byte = each * static_cast<Type>(255) +
                          static_cast<Type>(0.5);

        // below 0, or no number
        if (!(byte > static_cast<Type>(0)))
        {
            result.push_back(static_cast<re_std::uint8_t>(0));

            continue;
        }

        result.push_back((byte < static_cast<Type>(255))
                             ? static_cast<re_std::uint8_t>(byte)
                             : static_cast<re_std::uint8_t>(255));
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_BAKE_HPP
