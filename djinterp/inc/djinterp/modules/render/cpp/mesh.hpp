/*******************************************************************************
* djinterp [render]                                                     mesh.hpp
*
* A runtime, attribute-carrying render mesh.
*   A flat vertex-position buffer, optional per-vertex normals, and a
* triangle-list index buffer. This is the drawable counterpart to the geometry
* subframework's fixed-size, analytic triangle_mesh; it adds the things a
* renderer needs (smooth normals, the unique wireframe edge set, transform
* application) and grows at runtime.
*   make_mesh() adapts any analytic mesh that exposes m_vertices / m_faces
* (e.g. math::triangle_mesh, including the Platonic solids) into a render mesh.
* It is a template over that structure, so this header does not depend on the
* geometry subframework - only on linalg for positions and transforms.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. make_mesh(solid) gives a mesh
* with smooth normals; or fill a mesh's m_positions and m_indices and call
* compute_normals. transform applies a 4x4 affine matrix, and edges gives the
* wireframe.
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
* path:      /inc/djinterp/modules/render/cpp/mesh.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_RENDER_MESH_HPP
#define DJINTERP_RENDER_MESH_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but
// math/linear_algebra/linalg_common.hpp, which it reaches, needs C++14. The
// owner's ruling: compile at every level first; port down only where something
// needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <array>    // std::array
#include <vector>   // std::vector
#include <set>      // std::set
#include <utility>  // std::pair, std::make_pair
// djinterp
#include "../../../cpp/djinterp.hpp"                    // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"     // vector, cross
#include "../../math/cpp/linear_algebra/matrix.hpp"     // matrix
#include "../../math/cpp/linear_algebra/transform.hpp"  // transform_point,
                                                        // transform_direction
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render3d
{

// mesh
//   struct: a triangle mesh held in runtime buffers. m_indices is a triangle
// list (three indices per face) into m_positions; m_normals is parallel to
// m_positions when present (it may be empty until compute_normals() runs).
template<typename T = double>
struct mesh
{
    // ---- type aliases -------------------------------------------------------

    using value_type  = T;
    using vec3_type   = math::linalg::vector<T, 3>;
    using matrix_type = math::linalg::matrix<T, 4, 4>;
    using index_type  = re_std::uint32_t;
    using edge_type   = std::array<index_type, 2>;

    // ---- construction -------------------------------------------------------

    /**
     * @brief An empty mesh: no positions, normals or faces.
     */
    mesh() noexcept
        : m_positions(),
          m_normals(),
          m_indices()
    {}

    /**
     * @brief A mesh of the given positions and faces, without normals until
     *        compute_normals() runs.
     *
     * @param[in] _positions  the vertices' positions.
     * @param[in] _indices    the faces, three indices into `_positions` each.
     */
    mesh(
        const std::vector<vec3_type>&  _positions,
        const std::vector<index_type>& _indices
    )
        : m_positions(_positions),
          m_normals(),
          m_indices(_indices)
    {}

    // ---- queries ------------------------------------------------------------

    /**
     * @brief The number of vertices.
     *
     * @return m_positions' size.
     */
    D_NODISCARD
    std::size_t vertex_count() const noexcept
    {
        return m_positions.size();
    }

    /**
     * @brief The number of triangles.
     *
     * @return the index count over 3.
     */
    D_NODISCARD
    std::size_t triangle_count() const noexcept
    {
        return m_indices.size() / 3;
    }

    /**
     * @brief Whether a normal is stored for each vertex.
     *
     * @return `true` when m_normals is not empty and as long as m_positions.
     */
    D_NODISCARD
    bool has_normals() const noexcept
    {
        return ( !m_normals.empty() &&
                 (m_normals.size() == m_positions.size()) );
    }

    // ---- mutation -----------------------------------------------------------

    /**
     * @brief Recomputes smooth per-vertex normals.
     *
     * @post m_normals is as long as m_positions.
     *
     * Each face's area-weighted normal is added into its three vertices, and
     * the sums are normalised.
     */
    void compute_normals() noexcept
    {
        m_normals.assign(m_positions.size(),
                         vec3_type());

        const std::size_t tris = triangle_count();

        for (std::size_t f = 0; f < tris; ++f)
        {
            const index_type i0 = m_indices[3 * f + 0];
            const index_type i1 = m_indices[3 * f + 1];
            const index_type i2 = m_indices[3 * f + 2];

            // area-weighted (un-normalised) face normal
            const vec3_type fn = cross(m_positions[i1] - m_positions[i0],
                                       m_positions[i2] - m_positions[i0]);

            m_normals[i0] = m_normals[i0] + fn;
            m_normals[i1] = m_normals[i1] + fn;
            m_normals[i2] = m_normals[i2] + fn;
        }

        for (std::size_t i = 0; i < m_normals.size(); ++i)
        {
            m_normals[i] = normalize(m_normals[i]);
        }

        return;
    }

    /**
     * @brief Applies an affine transform to every position, and its linear
     *        part to every normal.
     *
     * @param[in] _m  the transform.
     *
     * The linear part is right for rigid and uniform-scale transforms; a
     * non-uniform scale would need the inverse-transpose, which is
     * intentionally not done here.
     */
    void transform(
        const matrix_type& _m
    ) noexcept
    {
        for (std::size_t i = 0; i < m_positions.size(); ++i)
        {
            m_positions[i] = transform_point(_m,
                                             m_positions[i]);
        }

        for (std::size_t i = 0; i < m_normals.size(); ++i)
        {
            m_normals[i] = normalize(transform_direction(_m,
                                                         m_normals[i]));
        }

        return;
    }

    /**
     * @brief The mesh's unique undirected edges, for wireframe rendering.
     *
     * @return each edge once, as an index pair, the lesser index first.
     */
    D_NODISCARD
    std::vector<edge_type> edges() const
    {
        std::set<std::pair<index_type, index_type>> seen;
        std::vector<edge_type>                      result;

        const std::size_t tris = triangle_count();

        for (std::size_t f = 0; f < tris; ++f)
        {
            const index_type tri[3] = { m_indices[3 * f + 0],
                                        m_indices[3 * f + 1],
                                        m_indices[3 * f + 2] };

            for (std::size_t e = 0; e < 3; ++e)
            {
                index_type a = tri[e];
                index_type b = tri[(e + 1) % 3];

                // canonical orientation so (a, b) and (b, a) coincide
                if (a > b)
                {
                    const index_type tmp = a;
                    a = b;
                    b = tmp;
                }

                // the first time the edge is seen
                if (seen.insert(std::make_pair(a,
                                               b)).second)
                {
                    result.push_back(edge_type{{ a, b }});
                }
            }
        }

        return result;
    }

    // ---- data ---------------------------------------------------------------

    std::vector<vec3_type>  m_positions;
    std::vector<vec3_type>  m_normals;
    std::vector<index_type> m_indices;
};

// make_mesh
/**
 * @brief Builds a render mesh from an analytic mesh, with smooth normals.
 *
 * @param[in] _tri  the analytic mesh: m_vertices, a container of point_type
 *                  (std::array<value_type, 3>), and m_faces, a container of
 *                  triples of vertex indices.
 * @return the render mesh, its normals computed.
 *
 * A template over that structure, it works on math::triangle_mesh and the
 * Platonic-solid factories without this header depending on the geometry
 * subframework.
 */
template<typename TriMesh>
D_NODISCARD
mesh<typename TriMesh::value_type>
make_mesh(
    const TriMesh& _tri
)
{
    using T = typename TriMesh::value_type;

    mesh<T> out;

    out.m_positions.reserve(_tri.m_vertices.size());

    for (const auto& v : _tri.m_vertices)
    {
        out.m_positions.push_back(math::linalg::vector<T, 3>(v));
    }

    out.m_indices.reserve(_tri.m_faces.size() * 3);

    for (const auto& f : _tri.m_faces)
    {
        out.m_indices.push_back(static_cast<re_std::uint32_t>(f[0]));
        out.m_indices.push_back(static_cast<re_std::uint32_t>(f[1]));
        out.m_indices.push_back(static_cast<re_std::uint32_t>(f[2]));
    }

    out.compute_normals();

    return out;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_MESH_HPP
