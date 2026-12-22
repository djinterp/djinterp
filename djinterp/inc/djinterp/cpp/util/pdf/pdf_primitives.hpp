/*******************************************************************************
* djinterp [utility]                                          pdf_primitives.hpp
*
* The PDF drawing vocabulary: page sizes, paint and paths and raster images
* here, and units and geometry, colour, fonts and text options in the four files
* it includes.
*   Color takes any native color model (rgb by default) and a font any native
* DFont, resolved onto the base-14 faces. It is the base layer of the PDF
* module; everything else builds on it. pdf_geometry.hpp, pdf_color.hpp and
* pdf_font.hpp hold the measures, colours and fonts the rest are made of, and
* pdf_primitives_options.hpp the text options; a reader of this file sees them
* all.
*
* HOW TO USE
* ----------
*   Name points, sizes and pages in points (inches() and millimetres() convert),
* colors with DPdfColor, fonts with DPdfFont, and pass them to DPdfDocument or
* DPdfCanvas:
*
*     DPdfPageSize page = DPdfPageSize::a4();
*     DPdfFont     body(DPdfBaseFont::helvetica, 11.0);
*     DPdfPoint    at(inches(1.0), inches(10.0));
*
* OPTIONS
* -------
*   DPdfTextOptions, in pdf_primitives_options.hpp, at each call that sets text;
* DPdfPaint at each that strokes or fills.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_primitives.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAGE SIZES
    ----------
2.  PAINT & PATHS
    -------------
3.  RASTER IMAGES
    -------------
*/

#ifndef DJINTERP_UTIL_PDF_PRIMITIVES_HPP
#define DJINTERP_UTIL_PDF_PRIMITIVES_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"            // framework root
#include "./pdf_geometry.hpp"            // DPdfUnit, DPdfPoint, DPdfSize,
                                         // DPdfRect
#include "./pdf_color.hpp"               // DPdfColorSpace, DPdfColor
#include "./pdf_font.hpp"                // DPdfBaseFont, DPdfFont
#include "./pdf_primitives_options.hpp"  // DPdfTextAlign, DPdfTextOptions


// D_INTERNAL_PDF_OS_WINDOWS
//   macro: 1 when targeting Windows, 0 otherwise.  Prefers env.h OS
// detection and falls back to raw compiler predefines.
#if ( defined(D_ENV_IS_OS_WINDOWS) &&  \
      defined(D_ENV_OS_ID) )
    #define D_INTERNAL_PDF_OS_WINDOWS  D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
#elif ( defined(_WIN32) ||  \
        defined(_MSC_VER) )
    #define D_INTERNAL_PDF_OS_WINDOWS  1
#else
    #define D_INTERNAL_PDF_OS_WINDOWS  0
#endif

NS_DJINTERP


//==============================================================================
// 1.  PAGE SIZES
//==============================================================================

// DPdfPageSize
//   struct: a named page extent.  Thin wrapper over DPdfSize so
// callers can pass either a preset (DPdfPageSize::a4()) or an
// arbitrary custom size.
struct DPdfPageSize
{
    DPdfSize size;

    /**
     * @brief Constructs US Letter, 612 by 792 points.
     */
    D_CONSTEXPR
    DPdfPageSize() D_NOEXCEPT
        : size(612.0, 792.0)
    {}

    /**
     * @brief Constructs a page `_w` wide and `_h` high.
     *
     * @param[in] _w  the width, in points.
     * @param[in] _h  the height, in points.
     */
    D_CONSTEXPR
    DPdfPageSize(
        DPdfUnit _w,
        DPdfUnit _h
    ) D_NOEXCEPT
        : size(_w, _h)
    {}

    // presets (portrait orientation, points)

    /**
     * @brief US Letter, portrait.
     *
     * @return 612 by 792 points.
     */
    static D_CONSTEXPR
    DPdfPageSize letter() D_NOEXCEPT
    {
        return DPdfPageSize(612.0,
                            792.0);
    }

    /**
     * @brief US Legal, portrait.
     *
     * @return 612 by 1008 points.
     */
    static D_CONSTEXPR
    DPdfPageSize legal() D_NOEXCEPT
    {
        return DPdfPageSize(612.0,
                            1008.0);
    }

    /**
     * @brief US Tabloid, portrait.
     *
     * @return 792 by 1224 points.
     */
    static D_CONSTEXPR
    DPdfPageSize tabloid() D_NOEXCEPT
    {
        return DPdfPageSize(792.0,
                            1224.0);
    }

    /**
     * @brief ISO A3, portrait.
     *
     * @return 841.89 by 1190.55 points.
     */
    static D_CONSTEXPR
    DPdfPageSize a3() D_NOEXCEPT
    {
        return DPdfPageSize(841.89,
                            1190.55);
    }

    /**
     * @brief ISO A4, portrait.
     *
     * @return 595.28 by 841.89 points.
     */
    static D_CONSTEXPR
    DPdfPageSize a4() D_NOEXCEPT
    {
        return DPdfPageSize(595.28,
                            841.89);
    }

    /**
     * @brief ISO A5, portrait.
     *
     * @return 419.53 by 595.28 points.
     */
    static D_CONSTEXPR
    DPdfPageSize a5() D_NOEXCEPT
    {
        return DPdfPageSize(419.53,
                            595.28);
    }

    /**
     * @brief Turns this size on its side.
     *
     * @return this size with its width and height swapped.
     */
    D_CONSTEXPR
    DPdfPageSize landscape() const D_NOEXCEPT
    {
        return DPdfPageSize(size.height,
                            size.width);
    }
};


//==============================================================================
// 2.  PAINT & PATHS
//==============================================================================

// DPdfPaint
//   struct: stroke / fill parameters for vector graphics.
struct DPdfPaint
{
    DPdfColor stroke;
    DPdfColor fill;
    DPdfUnit  line_width;
    bool      do_stroke;
    bool      do_fill;

    /**
     * @brief Constructs the default paint: a 1-point black stroke, no fill.
     */
    DPdfPaint()
        : stroke(DPdfColor::black()),
          fill(DPdfColor::black()),
          line_width(1.0),
          do_stroke(true),
          do_fill(false)
    {}

    /**
     * @brief Makes a stroke-only paint.
     *
     * @param[in] _color  the stroke colour.
     * @param[in] _width  the line width, in points.
     * @return the paint.
     */
    static
    DPdfPaint stroked(
        const DPdfColor& _color,
        DPdfUnit         _width = 1.0
    )
    {
        DPdfPaint p;

        p.stroke     = _color;
        p.line_width = _width;
        p.do_stroke  = true;
        p.do_fill    = false;

        return p;
    }

    /**
     * @brief Makes a fill-only paint.
     *
     * @param[in] _color  the fill colour.
     * @return the paint.
     */
    static
    DPdfPaint filled(
        const DPdfColor& _color
    )
    {
        DPdfPaint p;

        p.fill      = _color;
        p.do_stroke = false;
        p.do_fill   = true;

        return p;
    }
};

// DPdfPathVerb
//   enum: the operation a path segment performs.  A path is a
// sequence of (verb, points) records replayed by the backend.
enum class DPdfPathVerb
{
    move_to  = 0,  // start a new subpath at p0
    line_to  = 1,  // straight segment to p0
    curve_to = 2,  // cubic Bezier with controls p0, p1 to endpoint p2
    close    = 3   // close the current subpath
};

// DPdfPathSegment
//   struct: one path operation and its (up to three) control points.
// Unused points are left default-constructed.
struct DPdfPathSegment
{
    DPdfPathVerb verb;
    DPdfPoint    p0;
    DPdfPoint    p1;
    DPdfPoint    p2;

    /**
     * @brief Constructs a move to the origin.
     */
    DPdfPathSegment()
        : verb(DPdfPathVerb::move_to),
          p0(),
          p1(),
          p2()
    {}
};

// DPdfPath
//   class: a library-agnostic vector path.  Built from move / line /
// curve / close operations and replayed by a backend's draw_path in
// a single call, so any engine (built-in, libHaru, ...) can render
// it natively.  Factory helpers construct common shapes from cubic
// Bezier approximations.
class DPdfPath
{
public:
    using size_type = std::size_t;

    /**
     * @brief Constructs an empty path.
     */
    DPdfPath()
        : m_segments()
    {}

    /**
     * @brief Begins a new subpath at a point.
     *
     * @param[in] _p  the point.
     * @return this path, for chaining.
     */
    DPdfPath& move_to(
        const DPdfPoint& _p
    )
    {
        DPdfPathSegment s;
        s.verb = DPdfPathVerb::move_to;
        s.p0   = _p;

        m_segments.push_back(static_cast<DPdfPathSegment&&>(s));

        return *this;
    }

    /**
     * @brief Adds a straight segment to a point.
     *
     * @param[in] _p  the point.
     * @return this path, for chaining.
     */
    DPdfPath& line_to(
        const DPdfPoint& _p
    )
    {
        DPdfPathSegment s;
        s.verb = DPdfPathVerb::line_to;
        s.p0   = _p;

        m_segments.push_back(static_cast<DPdfPathSegment&&>(s));

        return *this;
    }

    /**
     * @brief Adds a cubic Bezier segment.
     *
     * @param[in] _c1   the first control point.
     * @param[in] _c2   the second control point.
     * @param[in] _end  where the curve ends.
     * @return this path, for chaining.
     */
    DPdfPath& curve_to(
        const DPdfPoint& _c1,
        const DPdfPoint& _c2,
        const DPdfPoint& _end
    )
    {
        DPdfPathSegment s;
        s.verb = DPdfPathVerb::curve_to;
        s.p0   = _c1;
        s.p1   = _c2;
        s.p2   = _end;

        m_segments.push_back(static_cast<DPdfPathSegment&&>(s));

        return *this;
    }

    /**
     * @brief Closes the current subpath back to its start.
     *
     * @return this path, for chaining.
     */
    DPdfPath& close()
    {
        DPdfPathSegment s;
        s.verb = DPdfPathVerb::close;

        m_segments.push_back(static_cast<DPdfPathSegment&&>(s));

        return *this;
    }

    /**
     * @brief Gives the path's segments, in order.
     *
     * @return the segments.
     */
    const std::vector<DPdfPathSegment>& segments() const D_NOEXCEPT
    {
        return m_segments;
    }

    /**
     * @brief Tells whether the path has no segment.
     *
     * @return true if it has none.
     */
    bool empty() const D_NOEXCEPT
    {
        return m_segments.empty();
    }

    /**
     * @brief Removes every segment.
     */
    void clear()
    {
        m_segments.clear();

        return;
    }

    // shape factories

    /**
     * @brief Makes a closed rectangular path.
     *
     * @param[in] _r  the rectangle.
     * @return the path.
     */
    static
    DPdfPath rectangle(
        const DPdfRect& _r
    )
    {
        DPdfPath p;

        p.move_to(DPdfPoint(_r.x,
                            _r.y));
        p.line_to(DPdfPoint(_r.x + _r.width,
                            _r.y));
        p.line_to(DPdfPoint(_r.x + _r.width,
                            _r.y + _r.height));
        p.line_to(DPdfPoint(_r.x,
                            _r.y + _r.height));
        p.close();

        return p;
    }

    /**
     * @brief Makes an open path through points, in order.
     *
     * @param[in] _pts  the points.
     * @return the path; empty if there are no points.
     */
    static
    DPdfPath polyline(
        const std::vector<DPdfPoint>& _pts
    )
    {
        DPdfPath p;

        for (size_type i = 0; i < _pts.size(); ++i)
        {
            if (i == 0)
            {
                p.move_to(_pts[i]);
            }
            else
            {
                p.line_to(_pts[i]);
            }
        }

        return p;
    }

    /**
     * @brief Makes a closed path through points, in order.
     *
     * @param[in] _pts  the points.
     * @return the path; empty if there are no points.
     */
    static
    DPdfPath polygon(
        const std::vector<DPdfPoint>& _pts
    )
    {
        DPdfPath p = polyline(_pts);

        if (!p.empty())
        {
            p.close();
        }

        return p;
    }

    /**
     * @brief Makes a closed ellipse from four cubic Bezier arcs, with the
     *        standard circle constant, 4/3 * (sqrt(2) - 1), as the control
     *        offset.
     *
     * @param[in] _center  the centre.
     * @param[in] _rx      the horizontal radius, in points.
     * @param[in] _ry      the vertical radius, in points.
     * @return the path.
     */
    static
    DPdfPath ellipse(
        const DPdfPoint& _center,
        DPdfUnit         _rx,
        DPdfUnit         _ry
    )
    {
        const DPdfUnit k = 0.5522847498307936;
        DPdfUnit       cx = _center.x;
        DPdfUnit       cy = _center.y;
        DPdfUnit       ox = _rx * k;
        DPdfUnit       oy = _ry * k;

        DPdfPath p;

        p.move_to(DPdfPoint(cx + _rx,
                            cy));
        p.curve_to(DPdfPoint(cx + _rx,
                             cy + oy),
                   DPdfPoint(cx + ox,
                             cy + _ry),
                   DPdfPoint(cx,
                             cy + _ry));
        p.curve_to(DPdfPoint(cx - ox,
                             cy + _ry),
                   DPdfPoint(cx - _rx,
                             cy + oy),
                   DPdfPoint(cx - _rx,
                             cy));
        p.curve_to(DPdfPoint(cx - _rx,
                             cy - oy),
                   DPdfPoint(cx - ox,
                             cy - _ry),
                   DPdfPoint(cx,
                             cy - _ry));
        p.curve_to(DPdfPoint(cx + ox,
                             cy - _ry),
                   DPdfPoint(cx + _rx,
                             cy - oy),
                   DPdfPoint(cx + _rx,
                             cy));
        p.close();

        return p;
    }

    /**
     * @brief Makes a closed circle: an ellipse with equal radii.
     *
     * @param[in] _center  the centre.
     * @param[in] _radius  the radius, in points.
     * @return the path.
     */
    static
    DPdfPath circle(
        const DPdfPoint& _center,
        DPdfUnit         _radius
    )
    {
        return ellipse(_center,
                       _radius,
                       _radius);
    }

    /**
     * @brief Makes a rectangle with quarter-Bezier rounded corners.
     *
     * @param[in] _r       the rectangle.
     * @param[in] _radius  the corners' radius, in points; clamped to half the
     *                     shorter side.
     * @return the path.
     */
    static
    DPdfPath rounded_rect(
        const DPdfRect& _r,
        DPdfUnit        _radius
    )
    {
        DPdfUnit rr = _radius;

        // clamp the corner radius to fit the rectangle
        if (rr > (_r.width  * 0.5))
        {
            rr = _r.width  * 0.5;
        }

        if (rr > (_r.height * 0.5))
        {
            rr = _r.height * 0.5;
        }

        const DPdfUnit k  = 0.5522847498307936;
        DPdfUnit       o  = rr * k;
        DPdfUnit       x0 = _r.x;
        DPdfUnit       y0 = _r.y;
        DPdfUnit       x1 = _r.x + _r.width;
        DPdfUnit       y1 = _r.y + _r.height;

        DPdfPath p;

        p.move_to(DPdfPoint(x0 + rr,
                            y0));
        p.line_to(DPdfPoint(x1 - rr,
                            y0));
        p.curve_to(DPdfPoint(x1 - rr + o,
                             y0),
                   DPdfPoint(x1,
                             y0 + rr - o),
                   DPdfPoint(x1,
                             y0 + rr));
        p.line_to(DPdfPoint(x1,
                            y1 - rr));
        p.curve_to(DPdfPoint(x1,
                             y1 - rr + o),
                   DPdfPoint(x1 - rr + o,
                             y1),
                   DPdfPoint(x1 - rr,
                             y1));
        p.line_to(DPdfPoint(x0 + rr,
                            y1));
        p.curve_to(DPdfPoint(x0 + rr - o,
                             y1),
                   DPdfPoint(x0,
                             y1 - rr + o),
                   DPdfPoint(x0,
                             y1 - rr));
        p.line_to(DPdfPoint(x0,
                            y0 + rr));
        p.curve_to(DPdfPoint(x0,
                             y0 + rr - o),
                   DPdfPoint(x0 + rr - o,
                             y0),
                   DPdfPoint(x0 + rr,
                             y0));
        p.close();

        return p;
    }

private:
    std::vector<DPdfPathSegment> m_segments;
};


//==============================================================================
// 3.  RASTER IMAGES
//==============================================================================

// DPdfImageFormat
//   enum: the pixel layout of a raw image buffer.  Encoded formats
// (PNG / JPEG) are intentionally excluded from the common subset:
// the built-in backend embeds only raw samples, while a richer
// backend may accept encoded data through a backend-specific path.
enum class DPdfImageFormat
{
    gray = 0,  // 1 component  per pixel (8-bit)
    rgb  = 1,  // 3 components per pixel (8-bit, R G B)
    rgba = 2   // 4 components per pixel (8-bit, R G B A)
};

/**
 * @brief Gives how many 8-bit samples a pixel of a format takes.
 *
 * @param[in] _fmt  the format.
 * @return 1 for gray, 3 for RGB, 4 for RGBA.
 */
inline
int
image_component_count(
    DPdfImageFormat _fmt
) D_NOEXCEPT
{
    switch (_fmt)
    {
        case DPdfImageFormat::gray: { return 1; }
        case DPdfImageFormat::rgb:  { return 3; }
        case DPdfImageFormat::rgba: { return 4; }
        default:
        {
            return 3;
        }
    }
}

// DPdfImage
//   struct: a raw raster image - pixel dimensions, format, and an
// owned buffer of 8-bit samples in row-major top-to-bottom order
// (the natural order for most decoders; the backend flips to PDF's
// bottom-up image space).  The buffer length must be at least
// width * height * component_count(format).
struct DPdfImage
{
    std::size_t               width;
    std::size_t               height;
    DPdfImageFormat           format;
    std::vector<unsigned char> samples;

    /**
     * @brief Constructs an empty RGB image, 0 by 0, with no samples.
     */
    DPdfImage()
        : width(0),
          height(0),
          format(DPdfImageFormat::rgb),
          samples()
    {}

    /**
     * @brief Constructs an image of a size and format, its samples zeroed.
     *
     * @param[in] _w    the width, in pixels.
     * @param[in] _h    the height, in pixels.
     * @param[in] _fmt  the sample format.
     */
    DPdfImage(
        std::size_t     _w,
        std::size_t     _h,
        DPdfImageFormat _fmt
    )
        : width(_w),
          height(_h),
          format(_fmt),
          samples()
    {
        samples.resize(expected_size());
    }

    /**
     * @brief Gives how long the sample buffer must be for this image.
     *
     * @return width * height * the format's samples per pixel.
     */
    std::size_t expected_size() const D_NOEXCEPT
    {
        return ( width * height *
                 static_cast<std::size_t>(
                     image_component_count(format)) );
    }

    /**
     * @brief Tells whether the image can be drawn.
     *
     * @return true if both dimensions are non-zero and the buffer holds at
     *         least expected_size() samples.
     */
    bool valid() const D_NOEXCEPT
    {
        return ( (width > 0)   &&
                 (height > 0)  &&
                 (samples.size() >= expected_size()) );
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_PRIMITIVES_HPP
