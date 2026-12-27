/*******************************************************************************
* djinterp [render]                                                   raster.hpp
*
* Triangles into pixels: which pixels a triangle covers, and where in it each
* lies.
*   raster_triangle visits the pixels whose middles a triangle covers and hands
* each its three weights, from which a caller mixes a depth, a colour or
* anything else its corners carry. It writes nothing itself, so a shadow map, a
* picture and a test of what is under the pointer are drawn with the same few
* lines.
*   DCoverage keeps what is in front in each pixel - which triangle, and where
* in it - so that a picture's colours are worked out once a pixel, after all of
* it is known, however much was drawn on top of each other.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Give raster_triangle three corners
* in pixels, x to the right and y down, and a function of a pixel's index and
* the corners' weights. For a picture, make a DCoverage and offer it every
* triangle with its corners' depth keys, then read what it kept.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/raster.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRIANGLES
    ---------
    1.  Visiting
         1.  raster_triangle
2.  COVERAGE
    --------
    1.  The type
         1.  DCoverage
*/

#ifndef DJINTERP_RENDER_RASTER_HPP
#define DJINTERP_RENDER_RASTER_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::ceil, std::fabs, std::floor
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  TRIANGLES
//==============================================================================

// 1.1    Visiting
//------------------------------------------------------------------------------
NS_INTERNAL

    // raster_least
    //   function: the least of 0 and two numbers.
    template<typename Type>
    D_NODISCARD
    Type
    raster_least(
        Type _a,
        Type _b
    ) noexcept
    {
        const Type least = (_a < _b) ? _a : _b;

        return (least < static_cast<Type>(0)) ? least : static_cast<Type>(0);
    }

    // raster_most
    //   function: the greatest of 0 and two numbers.
    template<typename Type>
    D_NODISCARD
    Type
    raster_most(
        Type _a,
        Type _b
    ) noexcept
    {
        const Type most = (_a > _b) ? _a : _b;

        return (most > static_cast<Type>(0)) ? most : static_cast<Type>(0);
    }

NS_END  // internal

// 1.1.1
// raster_triangle
/**
 * @brief Visits the pixels whose middles a triangle covers, its edges included.
 *
 * @param[in]     _a       the first corner: x and y in pixels, the origin at
 *                         the top-left corner of the first pixel.
 * @param[in]     _b       the second corner.
 * @param[in]     _c       the third.
 * @param[in]     _width   the picture's width in pixels.
 * @param[in]     _height  its height.
 * @param[in,out] _visit   called for each pixel, row by row from the top, with
 *                         its index, y * _width + x, and the weights of the
 *                         three corners, which add up to 1.
 *
 * Two triangles that share an edge both take a pixel whose middle lies on it: a
 * caller that must take it once keeps the nearer or the first. A triangle seen
 * edge on covers nothing.
 */
template<typename Type,
         typename Visit>
void
raster_triangle(
    const Type* _a,
    const Type* _b,
    const Type* _c,
    std::size_t _width,
    std::size_t _height,
    Visit&&     _visit
)
{
    const Type half = static_cast<Type>(0.5);
    const Type none = static_cast<Type>(0);
    const Type dx   = _b[0] - _a[0];
    const Type dy   = _b[1] - _a[1];
    const Type ex   = _c[0] - _a[0];
    const Type ey   = _c[1] - _a[1];
    const Type area = dx * ey - dy * ex;

    // edge on, or not a number
    if (!(std::fabs(area) >= static_cast<Type>(1e-7)))
    {
        return;
    }

    const Type wide   = static_cast<Type>(_width) - static_cast<Type>(1);
    const Type high   = static_cast<Type>(_height) - static_cast<Type>(1);
    const Type start  = _a[0] - half;
    const Type above  = _a[1] - half;
    const Type left   = std::ceil(start + internal::raster_least(dx,
                                                                 ex));
    const Type right  = std::floor(start + internal::raster_most(dx,
                                                                 ex));
    const Type top    = std::ceil(above + internal::raster_least(dy,
                                                                 ey));
    const Type bottom = std::floor(above + internal::raster_most(dy,
                                                                 ey));
    const Type x0     = (left > none) ? left : none;
    const Type x1     = (right < wide) ? right : wide;
    const Type y0     = (top > none) ? top : none;
    const Type y1     = (bottom < high) ? bottom : high;
    const Type scale  = static_cast<Type>(1) / area;

    for (Type y = y0; y <= y1; y += static_cast<Type>(1))
    {
        const Type        py  = y - above;
        const std::size_t row = static_cast<std::size_t>(y) * _width;

        for (Type x = x0; x <= x1; x += static_cast<Type>(1))
        {
            const Type px = x - start;
            const Type t  = (px * ey - py * ex) * scale;
            const Type u  = (py * dx - px * dy) * scale;
            const Type s  = static_cast<Type>(1) - t - u;

            // the pixel's middle is inside
            if ( (s >= none)  &&
                 (t >= none)  &&
                 (u >= none) )
            {
                _visit(row + static_cast<std::size_t>(x),
                       s,
                       t,
                       u);
            }
        }
    }

    return;
}


//==============================================================================
// 2.  COVERAGE
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// DCoverage
//   struct: which triangle is in front in each pixel of a picture. m_owner is
// the number a triangle was offered under plus 1, 0 for none; m_depth its key
// there, minus infinity for none; m_weights its second and third corner's
// weights, two a pixel.
struct DCoverage
{
    // ---- construction -------------------------------------------------------

    /**
     * @brief A picture nothing covers yet.
     *
     * @param[in] _width   its width in pixels.
     * @param[in] _height  its height.
     */
    DCoverage(
        std::size_t _width,
        std::size_t _height
    )
        : m_width(_width),
          m_height(_height),
          m_owner(_width * _height,
                  static_cast<re_std::uint32_t>(0)),
          m_depth(_width * _height,
                  -std::numeric_limits<float>::infinity()),
          m_weights(_width * _height * 2u,
                    0.0f)
    {}

    // ---- mutation -----------------------------------------------------------

    /**
     * @brief Puts a triangle into the pixels where it is nearer than what is
     *        there.
     *
     * @param[in] _number  the number it goes by, below 2^32 - 1.
     * @param[in] _a       its first corner: x and y in pixels, then a key that
     *                     is larger the nearer it is and that changes evenly
     *                     over the picture: minus the depth for a camera
     *                     without perspective, 1 over the depth for one with.
     * @param[in] _b       its second corner.
     * @param[in] _c       its third.
     */
    template<typename Type>
    void offer(
        re_std::uint32_t _number,
        const Type*      _a,
        const Type*      _b,
        const Type*      _c
    )
    {
        const auto keep = [&](
            std::size_t _at,
            Type        _s,
            Type        _t,
            Type        _u
        )
        {
            const Type depth = _s * _a[2] + _t * _b[2] + _u * _c[2];

            // behind what is there, or level with it
            if (!(depth > static_cast<Type>(m_depth[_at])))
            {
                return;
            }

            m_owner[_at]             = _number + 1u;
            m_depth[_at]             = static_cast<float>(depth);
            m_weights[_at * 2u]      = static_cast<float>(_t);
            m_weights[_at * 2u + 1u] = static_cast<float>(_u);

            return;
        };

        raster_triangle(_a,
                        _b,
                        _c,
                        m_width,
                        m_height,
                        keep);

        return;
    }

    // ---- data ---------------------------------------------------------------

    std::size_t                   m_width;
    std::size_t                   m_height;
    std::vector<re_std::uint32_t> m_owner;
    std::vector<float>            m_depth;
    std::vector<float>            m_weights;
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_RASTER_HPP
