/*******************************************************************************
* djinterp [render]                                                 drawable.hpp
*
* What a picture is made of: meshes as a file or a graphics card has them, each
* with the surface it is made of.
*   A DDrawable is a mesh in flat buffers - three floats a position, three a
* normal, two a texture coordinate, four bytes a colour - as glTF and a vertex
* buffer hold them, so that one is read or handed on without a conversion.
* mesh.hpp's mesh, whose vertices are vectors, becomes one with make_drawable.
*   Beside its shape a drawable can carry, for each vertex, a colour that tints
* its surface and what the vertex sees of the light (light.hpp's DSeen, as
* bytes), which bake.hpp works out. What it has none of is left empty.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Fill a DDrawable's buffers, or
* make one from a mesh; set its m_surface; and hand a vector of them to draw
* (draw.hpp) and make_shadow_map (shadow.hpp).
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
* path:      /inc/djinterp/modules/render/cpp/drawable.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SURFACES
    --------
    1.  The type
         1.  DSurface
2.  DRAWABLES
    ---------
    1.  The type
         1.  DDrawable
         2.  vertex_of
    2.  Making one
         1.  make_drawable
    3.  Size
         1.  bounds_of
*/

#ifndef DJINTERP_RENDER_DRAWABLE_HPP
#define DJINTERP_RENDER_DRAWABLE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                    // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"     // vector
#include "../../math/cpp/geometry/geometry_common.hpp"  // math::aabb
#include "./image.hpp"                                  // DImage
#include "./mesh.hpp"                                   // mesh
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  SURFACES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DSurface
//   struct: what a mesh is made of. m_color is its linear colour, which m_map,
// a texture that must outlive it, multiplies where there is one; m_lit the
// share of the colour the light changes, 0 for one that shows as it is.
// m_roughness, m_specular and m_metal are surface_gloss's; no specular is no
// gloss. An overlay is drawn over the rest, once a pixel, m_opacity strong,
// where nothing nearer hides it: a line on a skin, a shadow on a floor.
template<typename Type = double>
struct DSurface
{
    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;

    vec3_type     m_color     = vec3_type(static_cast<Type>(1),
                                          static_cast<Type>(1),
                                          static_cast<Type>(1));
    const DImage* m_map       = nullptr;
    Type          m_lit       = static_cast<Type>(1);
    Type          m_roughness = static_cast<Type>(1);
    Type          m_specular  = static_cast<Type>(0);
    Type          m_metal     = static_cast<Type>(0);
    Type          m_opacity   = static_cast<Type>(1);
    bool          m_overlay   = false;
};


//==============================================================================
// 2.  DRAWABLES
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// DDrawable
//   struct: a mesh in flat buffers, and its surface. m_indices holds three
// vertices a triangle, counterclockwise from outside. m_uvs, m_tints and m_seen
// may be empty: a texture coordinate, v from the top; a linear colour that
// multiplies the surface's, with a share that multiplies its m_lit; and a
// DSeen's four shares. m_shell above 0 makes it an outline that far outside the
// mesh, of which only the far side is drawn (ink.hpp).
template<typename Type = double>
struct DDrawable
{
    using value_type = Type;

    /**
     * @brief The number of vertices.
     *
     * @return a third of m_positions' size.
     */
    D_NODISCARD
    std::size_t vertex_count() const noexcept
    {
        return m_positions.size() / 3u;
    }

    /**
     * @brief The number of triangles.
     *
     * @return a third of m_indices' size.
     */
    D_NODISCARD
    std::size_t triangle_count() const noexcept
    {
        return m_indices.size() / 3u;
    }

    std::vector<float>            m_positions;
    std::vector<float>            m_normals;
    std::vector<float>            m_uvs;
    std::vector<re_std::uint8_t>  m_tints;
    std::vector<re_std::uint8_t>  m_seen;
    std::vector<re_std::uint32_t> m_indices;
    DSurface<Type>                m_surface;
    Type                          m_shell = static_cast<Type>(0);
};

// 2.1.2
// vertex_of
/**
 * @brief A vertex's position or normal out of a flat buffer.
 *
 * @param[in] _values  the buffer, three floats a vertex.
 * @param[in] _vertex  the vertex.
 * @return the three as a vector.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
vertex_of(
    const std::vector<float>& _values,
    std::size_t               _vertex
) noexcept
{
    const float* const at = &_values[_vertex * 3u];

    return math::linalg::vector<Type, 3>(at[0],
                                         at[1],
                                         at[2]);
}

// 2.2    Making one
//------------------------------------------------------------------------------
// 2.2.1
// make_drawable
/**
 * @brief A mesh's drawable: its positions, normals and faces in flat buffers.
 *
 * @param[in] _mesh     the mesh; one without normals gets smooth ones.
 * @param[in] _surface  what it is made of.
 * @return the drawable.
 */
template<typename Type>
D_NODISCARD
DDrawable<Type>
make_drawable(
    const mesh<Type>&     _mesh,
    const DSurface<Type>& _surface = DSurface<Type>()
)
{
    mesh<Type>      source = _mesh;
    DDrawable<Type> result;

    // smooth ones, where the mesh has none
    if (!source.has_normals())
    {
        source.compute_normals();
    }

    result.m_indices = source.m_indices;
    result.m_surface = _surface;
    result.m_positions.reserve(source.vertex_count() * 3u);
    result.m_normals.reserve(source.vertex_count() * 3u);

    for (std::size_t i = 0; i < source.vertex_count(); ++i)
    {
        const auto& place  = source.m_positions[i];
        const auto& normal = source.m_normals[i];

        for (std::size_t j = 0; j < 3; ++j)
        {
            result.m_positions.push_back(static_cast<float>(place[j]));
            result.m_normals.push_back(static_cast<float>(normal[j]));
        }
    }

    return result;
}

// 2.3    Size
//------------------------------------------------------------------------------
// 2.3.1
// bounds_of
/**
 * @brief The box around a scene's vertices.
 *
 * @param[in] _scene  the drawables; outlines count no further than the meshes
 *                    they follow.
 * @return the box, empty for a scene without a vertex.
 */
template<typename Type>
D_NODISCARD
math::aabb<3, Type>
bounds_of(
    const std::vector<DDrawable<Type> >& _scene
)
{
    math::aabb<3, Type> result = math::aabb<3, Type>::empty();

    for (const DDrawable<Type>& each : _scene)
    {
        // an outline lies around a mesh that is counted already
        if (each.m_shell > static_cast<Type>(0))
        {
            continue;
        }

        for (std::size_t i = 0; i < each.vertex_count(); ++i)
        {
            result.include(vertex_of<Type>(each.m_positions,
                                           i));
        }
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_DRAWABLE_HPP
