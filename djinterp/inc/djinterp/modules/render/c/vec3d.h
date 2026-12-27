/*******************************************************************************
* djinterp [render]                                                      vec3d.h
*
* A point of a space, or a way in one: x to the right, y up, z toward the
* reader; and what is worked out of two of them.
*
* HOW TO USE
* ----------
*     const struct dj_vec3d a = d_vec3d_make(0.0, 1.0, 0.0);
*     const struct dj_vec3d b = d_vec3d_scale(a, 2.0);
*     double               d = d_vec3d_dot(a, b);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/vec3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POINTS AND WAYS
    ---------------
    1.  The type
         1.  dj_vec3d
         2.  d_vec3d_make
    2.  Of two
         1.  d_vec3d_add
         2.  d_vec3d_sub
         3.  d_vec3d_dot
         4.  d_vec3d_cross
    3.  Of one
         1.  d_vec3d_scale
         2.  d_vec3d_length
         3.  d_vec3d_unit
*/

#ifndef DJINTERP_C_RENDER_VEC3D_H
#define DJINTERP_C_RENDER_VEC3D_H 1

// std
#include <math.h>  // sqrt
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  POINTS AND WAYS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_vec3d
//   struct: three numbers.
struct dj_vec3d
{
    double x;
    double y;
    double z;
};

// 1.1.2
/**
 * @brief A point of three numbers.
 *
 * @param[in] _x  to the right.
 * @param[in] _y  up.
 * @param[in] _z  toward the reader.
 * @return it.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_make(
    double _x,
    double _y,
    double _z
)
{
    struct dj_vec3d made;  // filled before it is read

    made.x = _x;
    made.y = _y;
    made.z = _z;

    return made;
}

// 1.2    Of two
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief One and another.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return it.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_add(
    struct dj_vec3d _a,
    struct dj_vec3d _b
)
{
    return d_vec3d_make(_a.x + _b.x,
                        _a.y + _b.y,
                        _a.z + _b.z);
}

// 1.2.2
/**
 * @brief The way from one point to another.
 *
 * @param[in] _a  where to.
 * @param[in] _b  where from.
 * @return it.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_sub(
    struct dj_vec3d _a,
    struct dj_vec3d _b
)
{
    return d_vec3d_make(_a.x - _b.x,
                        _a.y - _b.y,
                        _a.z - _b.z);
}

// 1.2.3
/**
 * @brief How far two ways go together.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return 0 for two that are square to each other.
 */
D_STATIC_INLINE
double
d_vec3d_dot(
    struct dj_vec3d _a,
    struct dj_vec3d _b
)
{
    return ((_a.x * _b.x) + (_a.y * _b.y)) + (_a.z * _b.z);
}

// 1.2.4
/**
 * @brief The way that is square to two.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return it, by the right hand: x and y give z.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_cross(
    struct dj_vec3d _a,
    struct dj_vec3d _b
)
{
    return d_vec3d_make((_a.y * _b.z) - (_a.z * _b.y),
                        (_a.z * _b.x) - (_a.x * _b.z),
                        (_a.x * _b.y) - (_a.y * _b.x));
}

// 1.3    Of one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A way so many times as long.
 *
 * @param[in] _a   the way.
 * @param[in] _by  how many times.
 * @return it.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_scale(
    struct dj_vec3d _a,
    double          _by
)
{
    return d_vec3d_make(_a.x * _by,
                        _a.y * _by,
                        _a.z * _by);
}

// 1.3.2
/**
 * @brief How long a way is.
 *
 * @param[in] _a  the way.
 * @return it.
 */
D_STATIC_INLINE
double
d_vec3d_length(
    struct dj_vec3d _a
)
{
    return sqrt(d_vec3d_dot(_a,
                            _a));
}

// 1.3.3
/**
 * @brief The same way, 1 long.
 *
 * @param[in] _a  the way.
 * @return it; one of no length as it is.
 */
D_STATIC_INLINE
struct dj_vec3d
d_vec3d_unit(
    struct dj_vec3d _a
)
{
    const double length = d_vec3d_length(_a);

    return (length > 0.0) ? d_vec3d_make(_a.x / length,
                                         _a.y / length,
                                         _a.z / length) : _a;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_VEC3D_H
