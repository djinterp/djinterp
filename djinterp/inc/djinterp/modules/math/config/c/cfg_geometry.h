/*******************************************************************************
* djinterp [math]                                                 cfg_geometry.h
*
*   Build-time configuration of the C core's polygon and ray functions
* (geometry/plane.h and geometry/isect.h): which of its two forms each one's
* plain name calls. The _exact form tells on which side of a line or an edge a
* point or a ray lies by the exact sign, and rounds an area, a centroid and a
* ray's parameter once from the exact value; the _fast form is the plain
* formula in the family's own arithmetic. Both are there by name, whatever the
* knob says.
*   The knob is enumerated: it names one of the values below, and is refused
* otherwise. It is #ifndef-guarded, so a definition made before the first of
* the core's headers is included - with -D, in cfg_custom.h, or in the
* including file - wins over the default here.
*
*   targets:  c/math/geometry/plane.h, c/math/geometry/isect.h and the C++
*             faces that call them -> D_CFG_MATH_GEOMETRY
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL)
*
* HOW TO USE
* ----------
*   Not included by a caller: plane.h and isect.h include it. Set the knob
* before the first of the core's headers, with -D, in cfg_custom.h or in the
* including file: -DD_CFG_MATH_GEOMETRY=D_CFG_MATH_GEOMETRY_FAST makes
* d_isect_ray_triangle_dbl d_isect_ray_triangle_fast_dbl, and geometry/ray.hpp's
* rays with it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A caller that wants
* both calls the _exact and the _fast form by name.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_GEOMETRY: D_CFG_MATH_GEOMETRY_EXACT, the default, or
* D_CFG_MATH_GEOMETRY_FAST. The fast forms take a third of the time where a ray
* meets a triangle and the same where it does not, a fifth for a box, a third
* for a point in a polygon and a fifteenth for an area; and a ray may pass
* between two triangles that share an edge, a point near a polygon's edge may be
* taken for one on its other side, and a polygon far from the origin loses its
* area's digits.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/config/c/cfg_geometry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  D_CFG_MATH_GEOMETRY_EXACT
    2.  D_CFG_MATH_GEOMETRY_FAST
2.  KNOBS
    -----
    1.  D_CFG_MATH_GEOMETRY
*/

#ifndef DJINTERP_CONFIG_C_MATH_CFG_GEOMETRY_H
#define DJINTERP_CONFIG_C_MATH_CFG_GEOMETRY_H 1

// djinterp
#include "../../../../config/cfg_common.h" // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  VALUES
//==============================================================================

// None is 0, which a misspelled or empty value reads as.

// 1.1
// D_CFG_MATH_GEOMETRY_EXACT
//   constant: a plain name calls its function's _exact form.
#define D_CFG_MATH_GEOMETRY_EXACT 1

// 1.2
// D_CFG_MATH_GEOMETRY_FAST
//   constant: a plain name calls its function's _fast form.
#define D_CFG_MATH_GEOMETRY_FAST  2


//==============================================================================
// 2.  KNOBS
//==============================================================================

// 2.1
// D_CFG_MATH_GEOMETRY
//   knob: which form the plain names of plane.h's and isect.h's functions call;
// D_CFG_MATH_GEOMETRY_EXACT by default.
#ifndef D_CFG_MATH_GEOMETRY
    #define D_CFG_MATH_GEOMETRY D_CFG_MATH_GEOMETRY_EXACT
#endif  // D_CFG_MATH_GEOMETRY

#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_GEOMETRY)) ||                         \
      ( (D_CFG_MATH_GEOMETRY != D_CFG_MATH_GEOMETRY_EXACT) &&                 \
        (D_CFG_MATH_GEOMETRY != D_CFG_MATH_GEOMETRY_FAST) ) )
    #error "cfg_geometry.h: D_CFG_MATH_GEOMETRY must name one of its values"
#endif


#endif  // DJINTERP_CONFIG_C_MATH_CFG_GEOMETRY_H
