/*******************************************************************************
* djinterp [render]                                                    vec3d.hpp
*
* A point of a space, or a way in one, with operators: c/vec3d.h's.
*   A DVec3D is a dj_vec3d with nothing added. It is what the C face of a space
* is made with, meshes and stages; the renderer beside it (render3d.hpp) reckons
* in math's vectors.
*
* HOW TO USE
* ----------
*     const DVec3D up(0.0, 1.0, 0.0);
*     const DVec3D aside = (up * 2.0 + DVec3D(1.0, 0.0, 0.0)).unit();
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/vec3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VECTORS
    -------
    1.  The type
         1.  DVec3D
    2.  Sums
         1.  operator+
         2.  operator-
         3.  operator*
*/

#ifndef DJINTERP_RENDER_VEC3D_HPP
#define DJINTERP_RENDER_VEC3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/vec3d.h"               // dj_vec3d


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  VECTORS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DVec3D
//   struct: three numbers: x to the right, y up, z toward the reader.
struct DVec3D : public ::dj_vec3d
{
    /**
     * @brief Makes the origin.
     */
    DVec3D() D_NOEXCEPT
        : ::dj_vec3d(::d_vec3d_make(0.0,
                                    0.0,
                                    0.0))
    {}

    /**
     * @brief Makes a point.
     *
     * @param[in] _x  to the right.
     * @param[in] _y  up.
     * @param[in] _z  toward the reader.
     */
    DVec3D(
        double _x,
        double _y,
        double _z
    ) D_NOEXCEPT
        : ::dj_vec3d(::d_vec3d_make(_x,
                                    _y,
                                    _z))
    {}

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DVec3D(
        const ::dj_vec3d& _of
    ) D_NOEXCEPT
        : ::dj_vec3d(_of)
    {}

    /**
     * @brief How far two ways go together.
     *
     * @param[in] _other  the other.
     * @return 0 for two that are square to each other.
     */
    D_NODISCARD
    double dot(
        const ::dj_vec3d& _other
    ) const D_NOEXCEPT
    {
        return ::d_vec3d_dot(*this,
                             _other);
    }

    /**
     * @brief The way that is square to two.
     *
     * @param[in] _other  the other.
     * @return it, by the right hand: x and y give z.
     */
    D_NODISCARD
    DVec3D cross(
        const ::dj_vec3d& _other
    ) const D_NOEXCEPT
    {
        return DVec3D(::d_vec3d_cross(*this,
                                      _other));
    }

    /**
     * @brief How long it is.
     *
     * @return it.
     */
    D_NODISCARD
    double length() const D_NOEXCEPT
    {
        return ::d_vec3d_length(*this);
    }

    /**
     * @brief The same way, 1 long.
     *
     * @return it; one of no length as it is.
     */
    D_NODISCARD
    DVec3D unit() const D_NOEXCEPT
    {
        return DVec3D(::d_vec3d_unit(*this));
    }
};

static_assert(sizeof(DVec3D) == sizeof( ::dj_vec3d),
              "a DVec3D is the C struct and adds nothing to it");

// 1.2    Sums
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief One and another.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return their sum.
 */
D_NODISCARD inline
DVec3D
operator+(
    const DVec3D& _a,
    const DVec3D& _b
) D_NOEXCEPT
{
    return DVec3D(::d_vec3d_add(_a,
                                _b));
}

// 1.2.2
/**
 * @brief The way from one point to another.
 *
 * @param[in] _a  where to.
 * @param[in] _b  where from.
 * @return it.
 */
D_NODISCARD inline
DVec3D
operator-(
    const DVec3D& _a,
    const DVec3D& _b
) D_NOEXCEPT
{
    return DVec3D(::d_vec3d_sub(_a,
                                _b));
}

// 1.2.3
/**
 * @brief A way so many times as long.
 *
 * @param[in] _a   the way.
 * @param[in] _by  how many times.
 * @return it.
 */
D_NODISCARD inline
DVec3D
operator*(
    const DVec3D& _a,
    double        _by
) D_NOEXCEPT
{
    return DVec3D(::d_vec3d_scale(_a,
                                  _by));
}

/**
 * @brief A way so many times as long.
 *
 * @param[in] _by  how many times.
 * @param[in] _a   the way.
 * @return it.
 */
D_NODISCARD inline
DVec3D
operator*(
    double        _by,
    const DVec3D& _a
) D_NOEXCEPT
{
    return DVec3D(::d_vec3d_scale(_a,
                                  _by));
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_VEC3D_HPP
