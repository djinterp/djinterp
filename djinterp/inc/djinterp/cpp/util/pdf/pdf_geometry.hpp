/*******************************************************************************
* djinterp [utility]                                            pdf_geometry.hpp
*
* The PDF module's units and geometry: a measure in points, and the points,
* sizes and rectangles made of it.
*   DPdfUnit is a measure in PostScript points, 1/72 inch; inches() and
* millimetres() convert into it. DPdfPoint is a place in PDF user space, its
* origin at the lower left and y rising; DPdfSize is an extent, and DPdfRect a
* rectangle anchored at its lower-left corner. pdf_primitives.hpp includes this
* file, so its readers see every name here.
*
* HOW TO USE
* ----------
*     DPdfPoint at(inches(1.0), inches(10.0));
*     DPdfRect  box(at.x, at.y, millimetres(50.0), millimetres(20.0));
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_geometry.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS & GEOMETRY
    ----------------
*/

#ifndef DJINTERP_UTIL_PDF_GEOMETRY_HPP
#define DJINTERP_UTIL_PDF_GEOMETRY_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// pdf_primitives.hpp, which includes it, is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  UNITS & GEOMETRY
//==============================================================================

// DPdfUnit
//   type: a linear measure in PostScript points (1/72 inch).  All
// geometry in the PDF subsystem is expressed in this unit.
typedef double DPdfUnit;

// D_PDF_POINTS_PER_INCH
//   constant: points in one inch.
#define D_PDF_POINTS_PER_INCH 72.0

// D_PDF_POINTS_PER_MM
//   constant: points in one millimetre (72 / 25.4).
#define D_PDF_POINTS_PER_MM   2.834645669291339

/**
 * @brief Converts a measure in inches to points.
 *
 * @param[in] _in  the measure, in inches.
 * @return the measure, in points.
 */
D_CONSTEXPR_INLINE
DPdfUnit
inches(
    DPdfUnit _in
) D_NOEXCEPT
{
    return (_in * D_PDF_POINTS_PER_INCH);
}

/**
 * @brief Converts a measure in millimetres to points.
 *
 * @param[in] _mm  the measure, in millimetres.
 * @return the measure, in points.
 */
D_CONSTEXPR_INLINE
DPdfUnit
millimetres(
    DPdfUnit _mm
) D_NOEXCEPT
{
    return (_mm * D_PDF_POINTS_PER_MM);
}

// DPdfPoint
//   struct: a coordinate in PDF user space (origin bottom-left,
// y increasing upward).
struct DPdfPoint
{
    DPdfUnit x;
    DPdfUnit y;

    /**
     * @brief Constructs the point at the origin, (0, 0).
     */
    D_CONSTEXPR
    DPdfPoint() D_NOEXCEPT
        : x(0.0),
          y(0.0)
    {}

    /**
     * @brief Constructs the point (`_x`, `_y`).
     *
     * @param[in] _x  the x coordinate, in points.
     * @param[in] _y  the y coordinate, in points.
     */
    D_CONSTEXPR
    DPdfPoint(
        DPdfUnit _x,
        DPdfUnit _y
    ) D_NOEXCEPT
        : x(_x),
          y(_y)
    {}
};

// DPdfSize
//   struct: a width / height extent in points.
struct DPdfSize
{
    DPdfUnit width;
    DPdfUnit height;

    /**
     * @brief Constructs an empty extent, 0 by 0.
     */
    D_CONSTEXPR
    DPdfSize() D_NOEXCEPT
        : width(0.0),
          height(0.0)
    {}

    /**
     * @brief Constructs an extent `_w` wide and `_h` high.
     *
     * @param[in] _w  the width, in points.
     * @param[in] _h  the height, in points.
     */
    D_CONSTEXPR
    DPdfSize(
        DPdfUnit _w,
        DPdfUnit _h
    ) D_NOEXCEPT
        : width(_w),
          height(_h)
    {}
};

// DPdfRect
//   struct: an axis-aligned rectangle anchored at its lower-left
// corner with a width and height in points.
struct DPdfRect
{
    DPdfUnit x;
    DPdfUnit y;
    DPdfUnit width;
    DPdfUnit height;

    /**
     * @brief Constructs an empty rectangle at the origin.
     */
    D_CONSTEXPR
    DPdfRect() D_NOEXCEPT
        : x(0.0),
          y(0.0),
          width(0.0),
          height(0.0)
    {}

    /**
     * @brief Constructs a rectangle from its lower-left corner and its extent.
     *
     * @param[in] _x  the corner's x coordinate, in points.
     * @param[in] _y  the corner's y coordinate, in points.
     * @param[in] _w  the width, in points.
     * @param[in] _h  the height, in points.
     */
    D_CONSTEXPR
    DPdfRect(
        DPdfUnit _x,
        DPdfUnit _y,
        DPdfUnit _w,
        DPdfUnit _h
    ) D_NOEXCEPT
        : x(_x),
          y(_y),
          width(_w),
          height(_h)
    {}
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_GEOMETRY_HPP
