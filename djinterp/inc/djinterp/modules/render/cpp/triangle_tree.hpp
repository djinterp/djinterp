/*******************************************************************************
* djinterp [render]                                            triangle_tree.hpp
*
* A tree of boxes over triangles, for rays: what a ray meets first, and whether
* it meets anything.
*   ray.hpp's intersect_triangle answers for one triangle; a mesh has tens of
* thousands, and a bake sends a hundred rays from each of its vertices. The tree
* halves the triangles again and again where that leaves the smallest boxes (the
* surface area heuristic, in twelve bins), and a ray opens only the boxes it
* goes through.
*   A triangle is met from either side; DRayHit says from which. No ray slips
* between two triangles that share an edge. A ray that starts on a surface is
* kept from meeting it by the least distance that counts.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Make a DTriangleTree of a mesh's
* positions and indices, or of a whole scene with make_triangle_tree; ask it
* nearest for the first triangle along a ray, or blocked for a ray that only
* asks whether the way is free.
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
* path:      /inc/djinterp/modules/render/cpp/triangle_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRIANGLE TREE
    -------------
    1.  The types
         1.  DRayHit
         2.  DTriangleTree
    2.  Making one
         1.  make_triangle_tree
*/

#ifndef DJINTERP_RENDER_TRIANGLE_TREE_HPP
#define DJINTERP_RENDER_TRIANGLE_TREE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::partition
#include <array>      // std::array
#include <cmath>      // std::fabs
#include <cstddef>    // std::size_t
#include <limits>     // std::numeric_limits
#include <vector>     // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector
#include "./drawable.hpp"                            // DDrawable
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  TRIANGLE TREE
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DRayHit
//   struct: where a ray meets a triangle: how far along it, in lengths of its
// direction, infinity for nowhere; which triangle; and whether from behind.
template<typename Type = double>
struct DRayHit
{
    Type        m_distance = std::numeric_limits<Type>::infinity();
    std::size_t m_triangle = 0;
    bool        m_behind   = false;
};

NS_INTERNAL

    // DTreeBox
    //   struct: a box that grows, in floats as the vertices are.
    struct DTreeBox
    {
        std::array<float, 3> m_low;
        std::array<float, 3> m_high;

        DTreeBox() noexcept
        {
            m_low.fill(std::numeric_limits<float>::infinity());
            m_high.fill(-std::numeric_limits<float>::infinity());
        }

        // reach
        //   takes a place along an axis in.
        void reach(
            std::size_t _axis,
            float       _place
        ) noexcept
        {
            m_low[_axis]  = (_place < m_low[_axis]) ? _place : m_low[_axis];
            m_high[_axis] = (_place > m_high[_axis]) ? _place : m_high[_axis];

            return;
        }

        // grow
        //   takes another box in.
        void grow(
            const DTreeBox& _other
        ) noexcept
        {
            for (std::size_t i = 0; i < 3; ++i)
            {
                reach(i,
                      _other.m_low[i]);
                reach(i,
                      _other.m_high[i]);
            }

            return;
        }

        // length
        //   its length along an axis.
        D_NODISCARD
        double length(
            std::size_t _axis
        ) const noexcept
        {
            return static_cast<double>(m_high[_axis]) -
                   static_cast<double>(m_low[_axis]);
        }

        // doubled
        //   twice its middle along an axis.
        D_NODISCARD
        double doubled(
            std::size_t _axis
        ) const noexcept
        {
            return static_cast<double>(m_low[_axis]) +
                   static_cast<double>(m_high[_axis]);
        }

        // area
        //   half its surface; 0 for a box that has taken nothing in.
        D_NODISCARD
        double area() const noexcept
        {
            const double x = length(0);
            const double y = length(1);
            const double z = length(2);

            return (x >= 0.0) ? (x * y + y * z + z * x) : 0.0;
        }
    };

NS_END  // internal

// 1.1.2
// DTriangleTree
//   class: a tree of boxes over the triangles of a mesh. It keeps what it needs
// of them, so the mesh may change or go.
template<typename Type = double>
class DTriangleTree
{
private:
    using box_type = internal::DTreeBox;

    // DNode
    //   struct: a node: its box; the first of its triangles in m_corners, or
    // its first child, the second beside it; how many triangles it holds, 0 for
    // one with children; and the axis these lie apart on.
    struct DNode
    {
        box_type         m_box;
        re_std::uint32_t m_first = 0;
        re_std::uint32_t m_count = 0;
        re_std::uint32_t m_axis  = 0;
    };

    // DCorner
    //   struct: a triangle as a ray meets it: its three corners, and its place
    // in the mesh.
    struct DCorner
    {
        std::array<float, 9> m_values;
        std::size_t          m_triangle;
    };

    // DAim
    //   struct: a ray as the tests take it: 1 over each part of its direction,
    // the axis it goes along most and the two others, in an order that keeps a
    // triangle's front its front, and how much it leans from the first toward
    // each of the others.
    struct DAim
    {
        math::linalg::vector<Type, 3> m_from;
        math::linalg::vector<Type, 3> m_along;
        math::linalg::vector<Type, 3> m_inverse;
        std::size_t                   m_z = 0;
        std::size_t                   m_x = 1;
        std::size_t                   m_y = 2;
        Type                          m_lean_x = static_cast<Type>(0);
        Type                          m_lean_y = static_cast<Type>(0);
    };

public:
    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;
    using hit_type   = DRayHit<Type>;

    // ---- construction -------------------------------------------------------

    /**
     * @brief A tree over no triangles: nothing is met.
     */
    DTriangleTree() = default;

    /**
     * @brief A tree over a mesh's triangles.
     *
     * @param[in] _positions  the vertices, three floats each.
     * @param[in] _indices    the triangles, three vertices each.
     */
    DTriangleTree(
        const std::vector<float>&            _positions,
        const std::vector<re_std::uint32_t>& _indices
    )
    {
        const std::size_t count = _indices.size() / 3u;
        std::vector<box_type> boxes(count);

        m_corners.resize(count);

        for (std::size_t i = 0; i < count; ++i)
        {
            m_corners[i].m_triangle = i;

            for (std::size_t j = 0; j < 9; ++j)
            {
                const std::size_t axis   = j % 3u;
                const std::size_t vertex = _indices[i * 3u + j / 3u];
                const float       place  = _positions[vertex * 3u + axis];

                m_corners[i].m_values[j] = place;
                boxes[i].reach(axis,
                               place);
            }
        }

        // no triangles, no nodes
        if (count > 0u)
        {
            build(boxes);
        }
    }

    // ---- queries ------------------------------------------------------------

    /**
     * @brief The length of the longest way through all the triangles' box.
     *
     * @return its diagonal; 0 without a triangle.
     */
    D_NODISCARD
    Type size() const noexcept
    {
        vec3_type across;

        for (std::size_t i = 0; (i < 3) && (!m_nodes.empty()); ++i)
        {
            across[i] = static_cast<Type>(m_nodes[0].m_box.m_high[i]) -
                        static_cast<Type>(m_nodes[0].m_box.m_low[i]);
        }

        return norm(across);
    }

    /**
     * @brief The first triangle along a ray.
     *
     * @param[in] _from   where it starts.
     * @param[in] _along  its direction, of any length but 0.
     * @param[in] _least  what lies no further than this does not count.
     * @return where it meets the triangle; an infinite distance for none.
     */
    D_NODISCARD
    hit_type nearest(
        const vec3_type& _from,
        const vec3_type& _along,
        Type             _least = static_cast<Type>(0)
    ) const noexcept
    {
        return trace(_from,
                     _along,
                     _least,
                     false);
    }

    /**
     * @brief Whether a ray meets any triangle.
     *
     * @param[in] _from   where it starts.
     * @param[in] _along  its direction, of any length but 0.
     * @param[in] _least  what lies no further than this does not count.
     * @return true at the first it finds.
     */
    D_NODISCARD
    bool blocked(
        const vec3_type& _from,
        const vec3_type& _along,
        Type             _least = static_cast<Type>(0)
    ) const noexcept
    {
        const hit_type hit = trace(_from,
                                   _along,
                                   _least,
                                   true);

        return (hit.m_distance < std::numeric_limits<Type>::infinity());
    }

private:
    // ---- building -----------------------------------------------------------

    // LEAF, BINS, DEPTH
    //   constants: how many triangles a node may keep, into how many equal
    // parts its box is cut to find where to halve it, and how many levels lie
    // over the deepest node.
    static constexpr std::size_t LEAF  = 4;
    static constexpr std::size_t BINS  = 12;
    static constexpr std::size_t DEPTH = 96;

    // DCut
    //   struct: where a node's triangles part: along m_axis, those whose middle
    // lies before bin m_bin, bins m_scale long from m_from.
    struct DCut
    {
        std::size_t m_axis  = 0;
        std::size_t m_bin   = 0;
        double      m_from  = 0.0;
        double      m_scale = 0.0;

        // bin
        //   the bin a triangle's middle lies in.
        D_NODISCARD
        std::size_t bin(
            const box_type& _box
        ) const noexcept
        {
            return static_cast<std::size_t>((_box.doubled(m_axis) - m_from) *
                                            m_scale);
        }
    };

    /**
     * @brief Makes the nodes, and puts the triangles in their order.
     *
     * @param[in] _boxes  each triangle's box, by its place in the mesh.
     */
    void build(
        const std::vector<box_type>& _boxes
    )
    {
        // DPart
        //   struct: a node whose triangles are not parted yet.
        struct DPart
        {
            std::size_t m_node;
            std::size_t m_start;
            std::size_t m_end;
            std::size_t m_depth;
        };

        std::vector<DPart> waiting = { { 0u, 0u, m_corners.size(), 0u } };

        m_nodes.reserve(m_corners.size() * 2u);
        m_nodes.resize(1);

        while (!waiting.empty())
        {
            const DPart part = waiting.back();
            DNode       node;

            waiting.pop_back();

            const std::size_t count = part.m_end - part.m_start;

            for (std::size_t i = 0; i < count; ++i)
            {
                node.m_box.grow(
                    _boxes[m_corners[part.m_start + i].m_triangle]);
            }

            const std::size_t middle = halve(_boxes,
                                             part.m_start,
                                             part.m_end,
                                             node.m_axis);

            // few enough, nowhere to part them, or as deep as a ray can go
            if ( (middle <= part.m_start)  ||
                 (middle >= part.m_end)    ||
                 (part.m_depth >= DEPTH) )
            {
                node.m_first = static_cast<re_std::uint32_t>(part.m_start);
                node.m_count = static_cast<re_std::uint32_t>(count);

                m_nodes[part.m_node] = node;

                continue;
            }

            const std::size_t next  = m_nodes.size();
            const std::size_t depth = part.m_depth + 1u;

            node.m_first = static_cast<re_std::uint32_t>(next);

            m_nodes[part.m_node] = node;
            waiting.push_back({ next, part.m_start, middle, depth });
            waiting.push_back({ next + 1u, middle, part.m_end, depth });
            m_nodes.resize(next + 2u);
        }

        return;
    }

    /**
     * @brief Parts some triangles in two where that leaves the least to test.
     *
     * @param[in]  _boxes  each triangle's box, by its place in the mesh.
     * @param[in]  _start  the first of them.
     * @param[in]  _end    the one past the last.
     * @param[out] _axis   the axis the two parts lie apart on.
     * @return the first of the second part; _start where they stay together.
     */
    std::size_t halve(
        const std::vector<box_type>& _boxes,
        std::size_t                  _start,
        std::size_t                  _end,
        re_std::uint32_t&            _axis
    )
    {
        DCut                  cut;
        double                length = -1.0;
        std::array<double, 3> low;
        std::array<double, 3> high;

        low.fill(std::numeric_limits<double>::infinity());
        high.fill(-std::numeric_limits<double>::infinity());

        // the axis along which the triangles' middles lie furthest apart
        for (std::size_t j = 0; j < 3; ++j)
        {
            for (std::size_t i = _start; i < _end; ++i)
            {
                const double at = _boxes[m_corners[i].m_triangle].doubled(j);

                low[j]  = (at < low[j]) ? at : low[j];
                high[j] = (at > high[j]) ? at : high[j];
            }

            // further than along the axes before
            if (high[j] - low[j] > length)
            {
                length     = high[j] - low[j];
                cut.m_axis = j;
            }
        }

        // few enough, or all in one place
        if ( (_end - _start <= LEAF) ||
             (!(length > 0.0)) )
        {
            return _start;
        }

        cut.m_from  = low[cut.m_axis];
        cut.m_scale = (static_cast<double>(BINS) * 0.9999) / length;
        cut.m_bin   = best_bin(_boxes,
                               _start,
                               _end,
                               cut);
        _axis       = static_cast<re_std::uint32_t>(cut.m_axis);

        DCorner* const first  = m_corners.data() + _start;
        DCorner* const last   = m_corners.data() + _end;
        const auto     before = [&](const DCorner& _corner)
        {
            return (cut.bin(_boxes[_corner.m_triangle]) < cut.m_bin);
        };

        return _start + static_cast<std::size_t>(std::partition(
            first,
            last,
            before) - first);
    }

    /**
     * @brief The bin before which to part some triangles.
     *
     * @param[in] _boxes  each triangle's box, by its place in the mesh.
     * @param[in] _start  the first of them.
     * @param[in] _end    the one past the last.
     * @param[in] _cut    the axis and its bins.
     * @return the first bin of the second part.
     */
    D_NODISCARD
    std::size_t best_bin(
        const std::vector<box_type>& _boxes,
        std::size_t                  _start,
        std::size_t                  _end,
        const DCut&                  _cut
    ) const
    {
        std::array<box_type, BINS>    boxes;
        std::array<std::size_t, BINS> sizes{};
        std::array<double, BINS>      after{};
        box_type                      around;
        std::size_t                   total  = 0;
        std::size_t                   result = 1;
        double                        least  = -1.0;

        for (std::size_t i = _start; i < _end; ++i)
        {
            const box_type&   box = _boxes[m_corners[i].m_triangle];
            const std::size_t at  = _cut.bin(box);

            boxes[at].grow(box);
            ++sizes[at];
        }

        // what each cut leaves behind it, from the end
        for (std::size_t i = BINS - 1u; i > 0u; --i)
        {
            around.grow(boxes[i]);
            total    += sizes[i];
            after[i]  = around.area() * static_cast<double>(total);
        }

        around = box_type();
        total  = 0;

        // and before it, from the start
        for (std::size_t i = 1; i < BINS; ++i)
        {
            around.grow(boxes[i - 1u]);
            total += sizes[i - 1u];

            const double cost = around.area() * static_cast<double>(total) +
                                after[i];
            const bool   both = ( (total > 0u) &&
                                  (total < _end - _start) );

            // the least so far, with something on both sides
            if ( (both) &&
                 ( (least < 0.0) ||
                   (cost < least) ) )
            {
                least  = cost;
                result = i;
            }
        }

        return result;
    }

    // ---- tracing ------------------------------------------------------------

    /**
     * @brief Makes a ray ready for the tests.
     *
     * @param[in] _from   where it starts.
     * @param[in] _along  its direction.
     * @return the ray as the tests take it.
     */
    D_NODISCARD
    static DAim aimed(
        const vec3_type& _from,
        const vec3_type& _along
    ) noexcept
    {
        DAim result;
        Type most = static_cast<Type>(-1);

        result.m_from  = _from;
        result.m_along = _along;

        for (std::size_t i = 0; i < 3; ++i)
        {
            const Type size = std::fabs(_along[i]);

            // adding 0 makes one zero of both, so that its inverse is infinity
            result.m_inverse[i] = static_cast<Type>(1) /
                                  (_along[i] + static_cast<Type>(0));

            // the axis it goes along most
            if (size > most)
            {
                most       = size;
                result.m_z = i;
            }
        }

        // the other two change places for a ray that goes down the axis
        const bool back = (_along[result.m_z] < static_cast<Type>(0));

        result.m_x      = (result.m_z + (back ? 2u : 1u)) % 3u;
        result.m_y      = (result.m_z + (back ? 1u : 2u)) % 3u;
        result.m_lean_x = _along[result.m_x] / _along[result.m_z];
        result.m_lean_y = _along[result.m_y] / _along[result.m_z];

        return result;
    }

    /**
     * @brief Whether a ray goes through a box before a distance.
     *
     * @param[in] _box   the box.
     * @param[in] _aim   the ray.
     * @param[in] _most  the distance.
     * @return whether it does, or runs along a side of it.
     */
    D_NODISCARD
    static bool enters(
        const box_type& _box,
        const DAim&     _aim,
        Type            _most
    ) noexcept
    {
        // what rounding may have taken off
        const Type wider = static_cast<Type>(1) +
                           std::numeric_limits<Type>::epsilon() *
                           static_cast<Type>(4);
        Type       enter = static_cast<Type>(0);
        Type       leave = _most;

        for (std::size_t i = 0; i < 3; ++i)
        {
            const Type  inverse = _aim.m_inverse[i];
            const bool  back    = (inverse < static_cast<Type>(0));
            const float close   = back ? _box.m_high[i] : _box.m_low[i];
            const float away    = back ? _box.m_low[i] : _box.m_high[i];
            const Type  first   = (static_cast<Type>(close) - _aim.m_from[i]) *
                                  inverse;
            const Type  last    = (static_cast<Type>(away) - _aim.m_from[i]) *
                                  inverse * wider;

            // along a side, 0 times infinity is no number and changes nothing
            enter = (first > enter) ? first : enter;
            leave = (last < leave) ? last : leave;
        }

        return (enter <= leave);
    }

    /**
     * @brief Where a ray meets a triangle.
     *
     * @param[in]     _corner  the triangle.
     * @param[in]     _aim     the ray.
     * @param[in]     _least   what lies no further does not count.
     * @param[in,out] _hit     the nearest so far; this one, where it is nearer.
     *
     * Woop, Benthin and Wald's test: the corners are seen along the ray, and
     * the ray goes through where it lies on the same side of all three edges.
     * Two triangles that share an edge reckon with the same numbers there, so
     * that no ray slips between them.
     */
    static void meet(
        const DCorner& _corner,
        const DAim&    _aim,
        Type           _least,
        hit_type&      _hit
    ) noexcept
    {
        const Type none = static_cast<Type>(0);
        Type       x[3] = { none, none, none };
        Type       y[3] = { none, none, none };
        Type       z[3] = { none, none, none };

        for (std::size_t i = 0; i < 3; ++i)
        {
            const float* const at = &_corner.m_values[i * 3u];

            z[i] = static_cast<Type>(at[_aim.m_z]) - _aim.m_from[_aim.m_z];
            x[i] = (static_cast<Type>(at[_aim.m_x]) - _aim.m_from[_aim.m_x]) -
                   _aim.m_lean_x * z[i];
            y[i] = (static_cast<Type>(at[_aim.m_y]) - _aim.m_from[_aim.m_y]) -
                   _aim.m_lean_y * z[i];
        }

        const Type a   = x[2] * y[1] - y[2] * x[1];
        const Type b   = x[0] * y[2] - y[0] * x[2];
        const Type c   = x[1] * y[0] - y[1] * x[0];
        const Type sum = a + b + c;

        // past it: to the left of one edge and to the right of another
        if ( ( (a < none) || (b < none) || (c < none) ) &&
             ( (a > none) || (b > none) || (c > none) ) )
        {
            return;
        }

        // seen from its edge
        if (sum == none)
        {
            return;
        }

        const Type away = (a * z[0] + b * z[1] + c * z[2]) / sum *
                          _aim.m_inverse[_aim.m_z];

        // nearer than what was met
        if ( (away > _least) &&
             (away < _hit.m_distance) )
        {
            _hit.m_distance = away;
            _hit.m_triangle = _corner.m_triangle;
            _hit.m_behind   = (sum < none);
        }

        return;
    }

    /**
     * @brief Follows a ray through the tree.
     *
     * @param[in] _from   where it starts.
     * @param[in] _along  its direction.
     * @param[in] _least  what lies no further does not count.
     * @param[in] _any    whether the first triangle found will do.
     * @return the triangle it meets.
     */
    D_NODISCARD
    hit_type trace(
        const vec3_type& _from,
        const vec3_type& _along,
        Type             _least,
        bool             _any
    ) const noexcept
    {
        const DAim aim = aimed(_from,
                               _along);
        hit_type   result;

        // a level keeps one node waiting, the last one two; filled as it goes
        std::array<re_std::uint32_t, DEPTH + 2u> waiting;
        std::size_t                              top = 0;

        // the root, where there is one
        if (!m_nodes.empty())
        {
            waiting[top++] = 0;
        }

        while (top > 0u)
        {
            const DNode& node = m_nodes[waiting[--top]];

            // past it, or behind what was met
            if (!enters(node.m_box,
                        aim,
                        result.m_distance))
            {
                continue;
            }

            // its children, the one the ray comes to first on top
            if (node.m_count == 0u)
            {
                const bool             back = (_along[node.m_axis] <
                                               static_cast<Type>(0));
                const re_std::uint32_t turn = back ? 1u : 0u;

                waiting[top++] = node.m_first + 1u - turn;
                waiting[top++] = node.m_first + turn;

                continue;
            }

            for (re_std::uint32_t i = 0; i < node.m_count; ++i)
            {
                meet(m_corners[node.m_first + i],
                     aim,
                     _least,
                     result);
            }

            // any will do
            if ( (_any) &&
                 (result.m_distance < std::numeric_limits<Type>::infinity()) )
            {
                break;
            }
        }

        return result;
    }

    // ---- data ---------------------------------------------------------------

    std::vector<DNode>   m_nodes;
    std::vector<DCorner> m_corners;
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
// make_triangle_tree
/**
 * @brief A tree over all the triangles of a scene.
 *
 * @param[in] _scene  the drawables; outlines and overlays are left out.
 * @return the tree. A hit's m_triangle counts through the drawables that are
 *         in, one after another.
 */
template<typename Type>
D_NODISCARD
DTriangleTree<Type>
make_triangle_tree(
    const std::vector<DDrawable<Type> >& _scene
)
{
    std::vector<float>            positions;
    std::vector<re_std::uint32_t> indices;

    for (const DDrawable<Type>& each : _scene)
    {
        // no surface of its own
        if ( (each.m_shell > static_cast<Type>(0)) ||
             (each.m_surface.m_overlay) )
        {
            continue;
        }

        const auto base =
            static_cast<re_std::uint32_t>(positions.size() / 3u);

        positions.insert(positions.end(),
                         each.m_positions.begin(),
                         each.m_positions.end());

        for (const re_std::uint32_t index : each.m_indices)
        {
            indices.push_back(base + index);
        }
    }

    return DTriangleTree<Type>(positions,
                               indices);
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_TRIANGLE_TREE_HPP
