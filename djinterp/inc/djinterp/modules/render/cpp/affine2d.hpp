/*******************************************************************************
* djinterp [render]                                                 affine2d.hpp
*
* Affine transforms of the plane, as a value with operators: c/affine2d.h's,
* which does the reckoning.
*   A DAffine2D is a dj_affine2d with nothing added, so either is given where
* the other is asked for. A point is a DPoint2D (point2d.hpp), and a box the C
* face's own dj_rect2d.
*
* HOW TO USE
* ----------
*   Make one of parts, the last done written first:
*     DAffine2D place = DAffine2D::translate(40.0, 20.0) *
*                       DAffine2D::scale(2.0, 2.0);
*     DPoint2D corner = place.apply(1.0, 1.0);  // (42, 22)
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
* path:      /inc/djinterp/modules/render/cpp/affine2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMS
    ----------
    1.  The type
         1.  DAffine2D
*/

#ifndef DJINTERP_RENDER_AFFINE2D_HPP
#define DJINTERP_RENDER_AFFINE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_affine2d
#include "./point2d.hpp"              // DPoint2D


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  TRANSFORMS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DAffine2D
//   struct: a transform: the C one, begun as the one that changes nothing.
struct DAffine2D : public ::dj_affine2d
{
    /**
     * @brief Makes the transform that changes nothing.
     */
    DAffine2D() D_NOEXCEPT
        : ::dj_affine2d(::d_affine2d_identity())
    {}

    /**
     * @brief Takes the C face's transform.
     *
     * @param[in] _of  the transform.
     */
    DAffine2D(
        const ::dj_affine2d& _of
    ) D_NOEXCEPT
        : ::dj_affine2d(_of)
    {}

    /**
     * @brief Makes a transform of its six numbers: SVG's matrix(a b c d e f).
     *
     * @param[in] _a  what one step across moves across.
     * @param[in] _b  what it moves down.
     * @param[in] _c  what one step down moves across.
     * @param[in] _d  what it moves down.
     * @param[in] _e  where (0, 0) goes, across.
     * @param[in] _f  where it goes, down.
     */
    DAffine2D(
        double _a,
        double _b,
        double _c,
        double _d,
        double _e,
        double _f
    ) D_NOEXCEPT
    {
        a = _a;
        b = _b;
        c = _c;
        d = _d;
        e = _e;
        f = _f;
    }

    /**
     * @brief A move.
     *
     * @param[in] _x  how far to the right.
     * @param[in] _y  how far down.
     * @return the transform.
     */
    D_NODISCARD
    static DAffine2D translate(
        double _x,
        double _y
    ) D_NOEXCEPT
    {
        return DAffine2D(::d_affine2d_make_translate(_x,
                                                     _y));
    }

    /**
     * @brief A change of size about (0, 0).
     *
     * @param[in] _x  how many times as wide.
     * @param[in] _y  how many times as high.
     * @return the transform.
     */
    D_NODISCARD
    static DAffine2D scale(
        double _x,
        double _y
    ) D_NOEXCEPT
    {
        return DAffine2D(::d_affine2d_make_scale(_x,
                                                 _y));
    }

    /**
     * @brief A turn about (0, 0).
     *
     * @param[in] _angle  how far, clockwise as it is seen, in radians.
     * @return the transform.
     */
    D_NODISCARD
    static DAffine2D rotate(
        double _angle
    ) D_NOEXCEPT
    {
        return DAffine2D(::d_affine2d_make_rotate(_angle));
    }

    /**
     * @brief This transform done after another.
     *
     * @param[in] _first  the one done first.
     * @return the two as one.
     */
    D_NODISCARD
    DAffine2D operator*(
        const ::dj_affine2d& _first
    ) const D_NOEXCEPT
    {
        return DAffine2D(::d_affine2d_after(*this,
                                            _first));
    }

    /**
     * @brief Finds the transform that undoes this one.
     *
     * @param[out] _out  receives it; the identity where there is none.
     * @return `true`, or `false` for one that flattens the plane.
     */
    bool invert(
        DAffine2D& _out
    ) const D_NOEXCEPT
    {
        return ::d_affine2d_invert(*this,
                                   &_out);
    }

    /**
     * @brief Where a point goes.
     *
     * @param[in] _x  the point's x.
     * @param[in] _y  the point's y.
     * @return the place.
     */
    D_NODISCARD
    DPoint2D apply(
        double _x,
        double _y
    ) const D_NOEXCEPT
    {
        return DPoint2D(::d_affine2d_apply(this,
                                           _x,
                                           _y));
    }

    /**
     * @brief Where a point goes.
     *
     * @param[in] _point  the point.
     * @return the place.
     */
    D_NODISCARD
    DPoint2D apply(
        const ::dj_point2d& _point
    ) const D_NOEXCEPT
    {
        return apply(_point.x,
                     _point.y);
    }

    /**
     * @brief The least box that holds a box transformed.
     *
     * @param[in] _box  the box.
     * @return the box.
     */
    D_NODISCARD
    ::dj_rect2d apply(
        ::dj_rect2d _box
    ) const D_NOEXCEPT
    {
        return ::d_affine2d_apply_rect(this,
                                       _box);
    }

    /**
     * @brief How much larger things become, in every direction alike.
     *
     * @return the square root of how much larger an area is.
     */
    D_NODISCARD
    double scale_of() const D_NOEXCEPT
    {
        return ::d_affine2d_scale_of(this);
    }
};

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_AFFINE2D_HPP
