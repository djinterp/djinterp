/*******************************************************************************
* djinterp [render]                                                     pose.hpp
*
* Poses: a mesh with its shape keys weighed in and its joints turned.
*   A skeleton is a list of joints, each moved, turned and scaled against its
* parent, and a skin says which joints carry each vertex and how much. Both are
* glTF's, four joints a vertex, and so are shape keys, offsets that are added in
* proportion to a weight. posed works them into a drawable, which draw,
* make_shadow_map and a file then take as any other.
*   A joint's matrix takes a point from the pose the mesh was bound in to the
* pose asked for: skin_matrices makes them from the joints and the matrices that
* undo the binding.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Turn the DJoints, make their
* matrices with skin_matrices, and give posed the mesh at rest, the shape keys
* with their weights, the skin and the matrices. Without a skeleton the skin and
* the matrices are left empty.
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
* path:      /inc/djinterp/modules/render/cpp/pose.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  JOINTS
    ------
    1.  The type
         1.  DJoint
    2.  Matrices
         1.  joint_matrices
         2.  skin_matrices
2.  MESHES
    ------
    1.  The types
         1.  DShapeKey
         2.  DSkin
    2.  Posing
         1.  posed
*/

#ifndef DJINTERP_RENDER_POSE_HPP
#define DJINTERP_RENDER_POSE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <array>    // std::array
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/matrix.hpp"  // matrix
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector
#include "./drawable.hpp"                            // DDrawable, vertex_of
#include "./light.hpp"                               // unit_fast
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  JOINTS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DJoint
//   struct: a joint against its parent: m_parent, its parent's place in the
// list, or -1 for none; m_rotation, a unit quaternion as x, y, z and w;
// m_translation; and m_scale. It is scaled first, then turned, then moved.
template<typename Type = double>
struct DJoint
{
    // ---- type aliases -------------------------------------------------------

    using value_type  = Type;
    using vec3_type   = math::linalg::vector<Type, 3>;
    using matrix_type = math::linalg::matrix<Type, 4, 4>;

    // ---- construction -------------------------------------------------------

    /**
     * @brief A joint that stands where its parent does; without one, at the
     *        origin.
     */
    DJoint() noexcept
        : m_parent(-1),
          m_rotation(),
          m_translation(),
          m_scale(static_cast<Type>(1),
                  static_cast<Type>(1),
                  static_cast<Type>(1))
    {
        m_rotation[3] = static_cast<Type>(1);
    }

    // ---- transforms ---------------------------------------------------------

    /**
     * @brief The joint's matrix against its parent.
     *
     * @return the matrix that maps the joint's space to its parent's.
     */
    D_NODISCARD
    matrix_type local() const noexcept
    {
        const Type  one = static_cast<Type>(1);
        const Type  two = static_cast<Type>(2);
        const Type  x   = m_rotation[0];
        const Type  y   = m_rotation[1];
        const Type  z   = m_rotation[2];
        const Type  w   = m_rotation[3];
        matrix_type r   = matrix_type::identity();

        r(0,
          0) = (one - two * (y * y + z * z)) * m_scale[0];
        r(1,
          0) = two * (x * y + z * w) * m_scale[0];
        r(2,
          0) = two * (x * z - y * w) * m_scale[0];
        r(0,
          1) = two * (x * y - z * w) * m_scale[1];
        r(1,
          1) = (one - two * (x * x + z * z)) * m_scale[1];
        r(2,
          1) = two * (y * z + x * w) * m_scale[1];
        r(0,
          2) = two * (x * z + y * w) * m_scale[2];
        r(1,
          2) = two * (y * z - x * w) * m_scale[2];
        r(2,
          2) = (one - two * (x * x + y * y)) * m_scale[2];
        r(0,
          3) = m_translation[0];
        r(1,
          3) = m_translation[1];
        r(2,
          3) = m_translation[2];

        return r;
    }

    // ---- data ---------------------------------------------------------------

    int                 m_parent;
    std::array<Type, 4> m_rotation;
    vec3_type           m_translation;
    vec3_type           m_scale;
};

// 1.2    Matrices
//------------------------------------------------------------------------------
// 1.2.1
// joint_matrices
/**
 * @brief The joints' matrices in the skeleton's space.
 *
 * @param[in] _joints  the joints, in any order.
 * @return for each joint, the matrix that maps its space to the skeleton's. A
 *         joint whose parent is not in the list stands in the skeleton's own
 *         space, and so does the first of a ring of joints.
 */
template<typename Type>
D_NODISCARD
std::vector<math::linalg::matrix<Type, 4, 4> >
joint_matrices(
    const std::vector<DJoint<Type> >& _joints
)
{
    const std::size_t count = _joints.size();
    std::vector<math::linalg::matrix<Type, 4, 4> > result(count);
    std::vector<bool>        done(count,
                                  false);
    std::vector<std::size_t> waiting;

    for (std::size_t i = 0; i < count; ++i)
    {
        std::size_t at = i;

        // up to a joint whose parent is known, or has none
        while ( (!done[at]) &&
                (waiting.size() < count) )
        {
            waiting.push_back(at);

            const int parent = _joints[at].m_parent;

            // the top of its chain
            if ( (parent < 0) ||
                 (static_cast<std::size_t>(parent) >= count) )
            {
                break;
            }

            at = static_cast<std::size_t>(parent);
        }

        // and down again
        for (; !waiting.empty(); waiting.pop_back())
        {
            at = waiting.back();

            // met twice in a ring
            if (done[at])
            {
                continue;
            }

            // none is count, or more
            const std::size_t parent =
                (_joints[at].m_parent < 0)
                    ? count
                    : static_cast<std::size_t>(_joints[at].m_parent);

            result[at] = _joints[at].local();

            // against its parent's; a joint is no parent of its own
            if ( (parent < count) &&
                 (done[parent]) )
            {
                result[at] = result[parent].times_fast(result[at]);
            }

            done[at] = true;
        }
    }

    return result;
}

// 1.2.2
// skin_matrices
/**
 * @brief The joints' matrices from the pose a mesh was bound in to the joints'
 *        own.
 *
 * @param[in] _joints   the joints.
 * @param[in] _unbinds  for each joint, the matrix that maps the mesh's space to
 *                      the joint's in the pose it was bound in: glTF's inverse
 *                      bind matrices.
 * @return for each joint, the matrix that carries a point of the mesh.
 */
template<typename Type>
D_NODISCARD
std::vector<math::linalg::matrix<Type, 4, 4> >
skin_matrices(
    const std::vector<DJoint<Type> >&                     _joints,
    const std::vector<math::linalg::matrix<Type, 4, 4> >& _unbinds
)
{
    auto              result = joint_matrices(_joints);
    const std::size_t count  = (result.size() < _unbinds.size())
                                   ? result.size()
                                   : _unbinds.size();

    for (std::size_t i = 0; i < count; ++i)
    {
        result[i] = result[i].times_fast(_unbinds[i]);
    }

    return result;
}


//==============================================================================
// 2.  MESHES
//==============================================================================

// 2.1    The types
//------------------------------------------------------------------------------
// 2.1.1
// DShapeKey
//   struct: a shape a mesh can take: how far each vertex moves, three floats a
// vertex, and how much of the way it goes.
struct DShapeKey
{
    std::vector<float> m_offsets;
    float              m_weight = 0.0f;
};

// 2.1.2
// DSkin
//   struct: which joints carry each vertex: four joints a vertex, by their
// places in the skeleton, and four weights, which add up to 1.
struct DSkin
{
    std::vector<re_std::uint16_t> m_joints;
    std::vector<float>            m_weights;
};

// 2.2    Posing
//------------------------------------------------------------------------------
NS_INTERNAL

    // pose_vertex
    //   function: carries a point and a normal by the four joints of a vertex.
    // A weight whose joint has no matrix carries nothing.
    template<typename Type>
    void
    pose_vertex(
        const re_std::uint16_t*                               _joints,
        const float*                                          _weights,
        const std::vector<math::linalg::matrix<Type, 4, 4> >& _matrices,
        math::linalg::vector<Type, 3>&                        _point,
        math::linalg::vector<Type, 3>&                        _normal
    ) noexcept
    {
        math::linalg::vector<Type, 3> point;
        math::linalg::vector<Type, 3> normal;

        for (std::size_t k = 0; k < 4; ++k)
        {
            const Type weight = static_cast<Type>(_weights[k]);

            // carries nothing
            if ( (!(weight > static_cast<Type>(0))) ||
                 (_joints[k] >= _matrices.size()) )
            {
                continue;
            }

            const auto& m = _matrices[_joints[k]];

            for (std::size_t i = 0; i < 3; ++i)
            {
                const auto row = m.row(i);

                normal[i] += (row[0] * _normal[0] +
                              row[1] * _normal[1] +
                              row[2] * _normal[2]) * weight;
                point[i]  += (row[0] * _point[0] +
                              row[1] * _point[1] +
                              row[2] * _point[2] +
                              row[3]) * weight;
            }
        }

        _point  = point;
        _normal = normal;

        return;
    }

NS_END  // internal

// 2.2.1
// posed
/**
 * @brief A drawable with its shape keys weighed in and its joints turned.
 *
 * @param[in] _rest      the drawable at rest.
 * @param[in] _keys      its shape keys; one of weight 0 changes nothing.
 * @param[in] _skin      which joints carry its vertices; empty for none.
 * @param[in] _matrices  the joints' matrices (skin_matrices); empty for none.
 * @return the drawable, its positions and normals changed and the rest as it
 *         was. A shape key moves vertices and leaves the normals to the joints.
 *
 * The joints' linear parts carry the normals, which is right for joints that
 * are turned, moved and scaled evenly.
 */
template<typename Type>
D_NODISCARD
DDrawable<Type>
posed(
    const DDrawable<Type>&                                _rest,
    const std::vector<DShapeKey>&                         _keys,
    const DSkin&                                          _skin,
    const std::vector<math::linalg::matrix<Type, 4, 4> >& _matrices
)
{
    using vec3_type = math::linalg::vector<Type, 3>;

    const std::size_t count   = _rest.vertex_count();
    const bool        carried = ( (!_matrices.empty())                   &&
                                  (_skin.m_joints.size() >= count * 4u)  &&
                                  (_skin.m_weights.size() >= count * 4u) );
    DDrawable<Type>   result  = _rest;

    for (std::size_t i = 0; i < count; ++i)
    {
        float* const at = &result.m_positions[i * 3u];
        float* const up = &result.m_normals[i * 3u];
        vec3_type    point  = vertex_of<Type>(_rest.m_positions,
                                              i);
        vec3_type    normal = vertex_of<Type>(_rest.m_normals,
                                              i);

        for (const DShapeKey& each : _keys)
        {
            // left out, or not of this mesh
            if ( (!(each.m_weight != 0.0f)) ||
                 (each.m_offsets.size() < (i + 1u) * 3u) )
            {
                continue;
            }

            const Type weight = static_cast<Type>(each.m_weight);

            for (std::size_t j = 0; j < 3; ++j)
            {
                const float offset = each.m_offsets[i * 3u + j];

                point[j] += static_cast<Type>(offset) * weight;
            }
        }

        // by its joints, and the normal made a unit again
        if (carried)
        {
            internal::pose_vertex(&_skin.m_joints[i * 4u],
                                  &_skin.m_weights[i * 4u],
                                  _matrices,
                                  point,
                                  normal);

            normal = unit_fast(normal);
        }

        for (std::size_t j = 0; j < 3; ++j)
        {
            at[j] = static_cast<float>(point[j]);
            up[j] = static_cast<float>(normal[j]);
        }
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_POSE_HPP
