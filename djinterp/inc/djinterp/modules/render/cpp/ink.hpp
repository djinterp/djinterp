/*******************************************************************************
* djinterp [render]                                                      ink.hpp
*
* Drawn lines: an outline around a mesh, and lines that show from one side only.
*   An outline is the mesh itself, drawn once more in the ink's colour, pushed a
* little way out and seen from inside: what sticks out behind the mesh is a line
* as wide as the push. Only the part of it that lies near the mesh's edge is
* ink; the rest stays out, or it would shine through where a renderer skips a
* very thin triangle.
*   A line that belongs to one side of a face - the line of a nose, say - fades
* as the view turns to the other: facing_opacity gives how strong it is.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Put a make_outline of a drawable
* into the scene beside it, after it is posed. Before each picture, set an
* overlay's m_opacity to facing_opacity's answer for the way the view has
* turned.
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
* path:      /inc/djinterp/modules/render/cpp/ink.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OUTLINES
    --------
    1.  The part that shows
         1.  outline_from
         2.  outline_to
         3.  is_outline
    2.  Making one
         1.  make_outline
2.  LINES
    -----
    1.  One side only
         1.  facing_opacity
*/

#ifndef DJINTERP_RENDER_INK_HPP
#define DJINTERP_RENDER_INK_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cmath>  // std::pow
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector
#include "./drawable.hpp"                            // DDrawable


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  OUTLINES
//==============================================================================

// 1.1    The part that shows
//------------------------------------------------------------------------------
// 1.1.1
// outline_from
//   constant: the least cosine of the angle from its normal to the viewer at
// which an outline shows: a little past the mesh's edge.
D_CONSTEXPR_INLINE_VAR double outline_from = -0.6;

// 1.1.2
// outline_to
//   constant: the largest: a little before the edge.
D_CONSTEXPR_INLINE_VAR double outline_to = 0.35;

// 1.1.3
// is_outline
/**
 * @brief Whether a place on an outline shows.
 *
 * @param[in] _facing  the cosine of the angle between the normal there and the
 *                     way to the viewer.
 * @return true near the mesh's edge.
 */
template<typename Type>
D_NODISCARD
bool
is_outline(
    Type _facing
) noexcept
{
    return ( (_facing >= static_cast<Type>(outline_from)) &&
             (_facing <= static_cast<Type>(outline_to)) );
}

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
// make_outline
/**
 * @brief The outline of a drawable.
 *
 * @param[in] _mesh   the drawable, posed as it is drawn.
 * @param[in] _width  how wide the line is, in the scene's units; above 0.
 * @param[in] _color  its linear colour; black unless given.
 * @return a drawable of the same shape that draw pushes out and draws from
 *         inside.
 */
template<typename Type>
D_NODISCARD
DDrawable<Type>
make_outline(
    const DDrawable<Type>&               _mesh,
    Type                                 _width,
    const math::linalg::vector<Type, 3>& _color = {}
)
{
    DDrawable<Type> result;

    result.m_positions       = _mesh.m_positions;
    result.m_normals         = _mesh.m_normals;
    result.m_indices         = _mesh.m_indices;
    result.m_shell           = _width;
    result.m_surface.m_color = _color;
    result.m_surface.m_lit   = static_cast<Type>(0);

    return result;
}


//==============================================================================
// 2.  LINES
//==============================================================================

// 2.1    One side only
//------------------------------------------------------------------------------
// 2.1.1
// facing_opacity
/**
 * @brief How strong a line is that shows from one side only.
 *
 * @param[in] _turn   how far the view has turned to the line's side: the part
 *                    of the direction to the viewer along the way to that side.
 * @param[in] _from   up to where it does not show.
 * @param[in] _to     from where it shows in full; not _from itself.
 * @param[in] _layer  how much of the ink one drawn line stands for: 1 for all,
 *                    less for one of a pair that lie on each other.
 * @return the opacity, from 0 to 1, rising smoothly between the two.
 */
template<typename Type>
D_NODISCARD
Type
facing_opacity(
    Type _turn,
    Type _from,
    Type _to,
    Type _layer = static_cast<Type>(1)
) noexcept
{
    const Type one  = static_cast<Type>(1);
    const Type none = static_cast<Type>(0);
    const Type way  = (_turn - _from) / (_to - _from);
    const Type t    = (way > none) ? ((way < one) ? way : one) : none;
    const Type rise = t * t * (static_cast<Type>(3) - static_cast<Type>(2) * t);

    return one - std::pow(one - rise,
                          _layer);
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_INK_HPP
