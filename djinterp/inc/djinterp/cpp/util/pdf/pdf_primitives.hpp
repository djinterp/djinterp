/*******************************************************************************
* djinterp [utility]                                          pdf_primitives.hpp
*
* The PDF drawing vocabulary: units and geometry, page sizes, color, fonts, text
* and paint options, and raster images.
*   Color takes any native color model (rgb by default) and a font any native
* DFont, resolved onto the base-14 faces. It is the base layer of the PDF
* module; everything else builds on it.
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
*   The values themselves, at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/pdf/pdf_primitives.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.14
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS & GEOMETRY
    ----------------
2.  PAGE SIZES
    ----------
3.  COLOR
    -----
4.  FONTS
    -----
5.  TEXT & PAINT OPTIONS
    --------------------
6.  RASTER IMAGES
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
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::enable_if, std::is_same, std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"         // framework root
#include "../color/color.hpp"         // native color models + color_cast
#include "../../text/font.hpp"        // native font (resolved onto base-14)
#include "../../text/text_align.hpp"  // native DTextAlignment (alias target)
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


// D_KEYWORD_PDF
//   constant: keyword used to specify the PDF subsystem (document
// generation, layout, and output).  Defined locally because the
// core keyword set does not yet carry a PDF entry; the #ifndef
// guard lets a project-wide definition take precedence if one is
// later added to djinterp.h.
#ifndef D_KEYWORD_PDF
    #define D_KEYWORD_PDF   pdf
#endif  // D_KEYWORD_PDF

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
        : x(0.0), y(0.0)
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
        : x(_x), y(_y)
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
        : width(0.0), height(0.0)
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
        : width(_w), height(_h)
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
        : x(0.0), y(0.0), width(0.0), height(0.0)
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
        : x(_x), y(_y), width(_w), height(_h)
    {}
};


//==============================================================================
// 2.  PAGE SIZES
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
    static
    D_CONSTEXPR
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
    static
    D_CONSTEXPR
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
    static
    D_CONSTEXPR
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
    static
    D_CONSTEXPR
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
    static
    D_CONSTEXPR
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
    static
    D_CONSTEXPR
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
// 3.  COLOR
//==============================================================================

// DPdfColorSpace
//   enum: the PDF device color spaces a DPdfColor may occupy.  The
// scoped enumerators do NOT collide with the rgb / cmyk color *types*.
enum class DPdfColorSpace : re_std::uint8_t
{
    gray = 0,   // DeviceGray  (1 channel,  "g" / "G")
    rgb  = 1,   // DeviceRGB   (3 channels, "rg" / "RG")
    cmyk = 2    // DeviceCMYK  (4 channels, "k" / "K")
};

// DPdfColor
//   struct: a device color for content-stream emission.  It accepts
// ANY native color model (the default is djinterp::DRgb): rgb and cmyk
// keep their own device space, while every other model folds to rgb
// through the conversion hub.  The r/g/b view is ALWAYS populated, so
// rgb-only backends and existing call sites keep working unchanged.
struct DPdfColor
{
    DPdfColorSpace space = DPdfColorSpace::rgb;
    // the rgb view, always valid, and the cmyk channels, when space is cmyk
    double          r = 0.0, g = 0.0, b = 0.0;
    double          c = 0.0, m = 0.0, y = 0.0, k = 0.0;

    D_CONSTEXPR
    DPdfColor() = default;                  // rgb black

    /**
     * @brief Constructs a DeviceRGB colour from three channels; kept for
     *        existing call sites.
     *
     * @param[in] _r  red, 0 to 1.
     * @param[in] _g  green, 0 to 1.
     * @param[in] _b  blue, 0 to 1.
     */
    D_CONSTEXPR
    DPdfColor(
        double _r,
        double _g,
        double _b
    ) D_NOEXCEPT
        : space(DPdfColorSpace::rgb), r(_r), g(_g), b(_b)
    {}

    /**
     * @brief Constructs a DeviceRGB colour from a native DRgb.
     *
     * @param[in] _c  the colour.
     */
    DPdfColor(
        const DRgb& _c
    )
        : space(DPdfColorSpace::rgb), r(_c.r), g(_c.g), b(_c.b)
    {}

    /**
     * @brief Constructs a DeviceCMYK colour from a native DCmyk, with its RGB
     *        view filled in through the conversion hub for consumers that take
     *        only RGB.
     *
     * @param[in] _c  the colour.
     */
    DPdfColor(
        const DCmyk& _c
    )
        : space(DPdfColorSpace::cmyk),
          c(_c.c), m(_c.m), y(_c.y), k(_c.k)
    {
        const DRgb _fallback = color_cast<DRgb>(_c);

        r = _fallback.r;
        g = _fallback.g;
        b = _fallback.b;
    }

    /**
     * @brief Constructs a DeviceRGB colour from any other native colour model,
     *        converted through the hub.
     *
     * @tparam    Model  a native colour model other than DRgb and DCmyk.
     * @param[in] _c     the colour.
     */
    template<typename Model,
             typename = typename std::enable_if<
                 ( (is_color_model<Model>::value)                  &&
                   (!std::is_same<clean_t<Model>, DRgb>::value)    &&
                   (!std::is_same<clean_t<Model>, DCmyk>::value) )>::type>
    DPdfColor(
        const Model& _c
    )
    {
        const DRgb _converted = color_cast<DRgb>(_c);

        space = DPdfColorSpace::rgb;
        r     = _converted.r;
        g     = _converted.g;
        b     = _converted.b;

        return;
    }

    /**
     * @brief Makes a single-channel DeviceGray colour.
     *
     * @param[in] _v  the gray level, 0 (black) to 1 (white).
     * @return the colour; its RGB view holds the level in all three channels.
     */
    static
    DPdfColor device_gray(
        double _v
    )
    {
        DPdfColor out;

        out.space = DPdfColorSpace::gray;
        out.r     = out.g = out.b = _v;

        return out;
    }

    /**
     * @brief Makes a DeviceRGB colour from 8-bit channels.
     *
     * @param[in] _r  red, 0 to 255.
     * @param[in] _g  green, 0 to 255.
     * @param[in] _b  blue, 0 to 255.
     * @return the colour, each channel divided by 255.
     */
    static
    D_CONSTEXPR
    DPdfColor from_rgb255(
        int _r,
        int _g,
        int _b
    ) D_NOEXCEPT
    {
        return DPdfColor(static_cast<double>(_r) / 255.0,
                         static_cast<double>(_g) / 255.0,
                         static_cast<double>(_b) / 255.0);
    }

    /**
     * @brief Gives this colour's RGB view, which every colour space keeps.
     *
     * @return the RGB view, as a native DRgb.
     */
    DRgb as_rgb() const
    {
        return DRgb(static_cast<channel_t>(r),
                    static_cast<channel_t>(g),
                    static_cast<channel_t>(b));
    }

    // named constants (rgb device space)

    /**
     * @brief Black, in DeviceRGB.
     *
     * @return (0, 0, 0).
     */
    static
    D_CONSTEXPR
    DPdfColor black() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.0,
                         0.0);
    }

    /**
     * @brief White, in DeviceRGB.
     *
     * @return (1, 1, 1).
     */
    static
    D_CONSTEXPR
    DPdfColor white() D_NOEXCEPT
    {
        return DPdfColor(1.0,
                         1.0,
                         1.0);
    }

    /**
     * @brief A dark red, in DeviceRGB.
     *
     * @return (0.8, 0, 0).
     */
    static
    D_CONSTEXPR
    DPdfColor red() D_NOEXCEPT
    {
        return DPdfColor(0.8,
                         0.0,
                         0.0);
    }

    /**
     * @brief A dark green, in DeviceRGB.
     *
     * @return (0, 0.6, 0).
     */
    static
    D_CONSTEXPR
    DPdfColor green() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.6,
                         0.0);
    }

    /**
     * @brief A dark blue, in DeviceRGB.
     *
     * @return (0, 0, 0.8).
     */
    static
    D_CONSTEXPR
    DPdfColor blue() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.0,
                         0.8);
    }

    /**
     * @brief A mid gray, in DeviceRGB.
     *
     * @return (0.5, 0.5, 0.5).
     */
    static
    D_CONSTEXPR
    DPdfColor gray() D_NOEXCEPT
    {
        return DPdfColor(0.5,
                         0.5,
                         0.5);
    }
};


//==============================================================================
// 4.  FONTS
//==============================================================================

// DPdfBaseFont
//   enum: the standard-14 PDF fonts.  Every conforming reader
// provides these without embedding, so they are the portable
// common-subset font set.
enum class DPdfBaseFont
{
    courier                  = 0,
    courier_bold             = 1,
    courier_oblique          = 2,
    courier_bold_oblique     = 3,
    helvetica                = 4,
    helvetica_bold           = 5,
    helvetica_oblique        = 6,
    helvetica_bold_oblique   = 7,
    times_roman              = 8,
    times_bold               = 9,
    times_italic             = 10,
    times_bold_italic        = 11,
    symbol                   = 12,
    zapf_dingbats            = 13
};

/**
 * @brief Maps a standard-14 font to its PostScript BaseFont name.
 *
 * @param[in] _font  the font.
 * @return the name, such as "Helvetica-Bold"; a static string.
 */
inline
const char*
base_font_name(
    DPdfBaseFont _font
) D_NOEXCEPT
{
    switch (_font)
    {
        case DPdfBaseFont::courier:                { return "Courier"; }
        case DPdfBaseFont::courier_bold:           { return "Courier-Bold"; }
        case DPdfBaseFont::courier_oblique:        { return "Courier-Oblique"; }
        case DPdfBaseFont::courier_bold_oblique:   { return "Courier-BoldOblique"; }
        case DPdfBaseFont::helvetica:              { return "Helvetica"; }
        case DPdfBaseFont::helvetica_bold:         { return "Helvetica-Bold"; }
        case DPdfBaseFont::helvetica_oblique:      { return "Helvetica-Oblique"; }
        case DPdfBaseFont::helvetica_bold_oblique: { return "Helvetica-BoldOblique"; }
        case DPdfBaseFont::times_roman:            { return "Times-Roman"; }
        case DPdfBaseFont::times_bold:             { return "Times-Bold"; }
        case DPdfBaseFont::times_italic:           { return "Times-Italic"; }
        case DPdfBaseFont::times_bold_italic:      { return "Times-BoldItalic"; }
        case DPdfBaseFont::symbol:                 { return "Symbol"; }
        case DPdfBaseFont::zapf_dingbats:          { return "ZapfDingbats"; }
        default:
        {
            return "Courier";
        }
    }
}

/**
 * @brief Tells whether a standard-14 font is fixed-pitch, which permits exact
 *        column layout.
 *
 * @param[in] _font  the font.
 * @return true for the four Courier faces, false otherwise.
 */
inline
bool
is_monospace_font(
    DPdfBaseFont _font
) D_NOEXCEPT
{
    return ( (_font == DPdfBaseFont::courier)         ||
             (_font == DPdfBaseFont::courier_bold)    ||
             (_font == DPdfBaseFont::courier_oblique) ||
             (_font == DPdfBaseFont::courier_bold_oblique) );
}

/**
 * @brief Gives a representative glyph advance as a fraction of the font size:
 *        exact (0.6) for Courier, an average for the proportional faces, for
 *        layout estimates where no AFM metrics are at hand.
 *
 * @param[in] _font  the font.
 * @return the factor.
 */
inline
double
average_advance_factor(
    DPdfBaseFont _font
) D_NOEXCEPT
{
    if (is_monospace_font(_font))
    {
        return 0.6;
    }

    switch (_font)
    {
        case DPdfBaseFont::times_roman:
        case DPdfBaseFont::times_bold:
        case DPdfBaseFont::times_italic:
        case DPdfBaseFont::times_bold_italic:
        {
            return 0.5;
        }

        case DPdfBaseFont::symbol:
        case DPdfBaseFont::zapf_dingbats:
        {
            return 0.6;
        }

        default:
        {
            // Helvetica family and fallback
            return 0.52;
        }
    }
}

/**
 * @brief Resolves a face, given as a family name and bold and italic flags, to
 *        the nearest standard-14 font, so a native font can drive the built-in
 *        backend without embedding.
 *
 * @note The family name matches without regard to case: "courier" or "mono"
 *       selects Courier, "sans" Helvetica, "times" or "serif" Times; anything
 *       else, the empty name included, falls back to Helvetica.
 *
 * @param[in] _family  the family name.
 * @param[in] _bold    true for a bold face.
 * @param[in] _italic  true for an italic or oblique face.
 * @return the base font.
 */
inline
DPdfBaseFont
pdf_base_font_from(
    const std::string& _family,
    bool               _bold,
    bool               _italic
)
{
    std::string lower;

    lower.reserve(_family.size());

    for (std::size_t i = 0; i < _family.size(); ++i)
    {
        const char ch = _family[i];

        lower.push_back(static_cast<char>(( (ch >= 'A') &&
                                            (ch <=
                                             'Z') ) ? (ch - 'A' + 'a') : ch));
    }

    enum family_group
    {
        group_helvetica, group_times, group_courier
    };

    family_group group = group_helvetica;

    if ( (lower.find("courier") != std::string::npos) ||
         (lower.find("mono")    != std::string::npos) )
    {
        group = group_courier;
    }
    else if (lower.find("sans") != std::string::npos)
    {
        group = group_helvetica;        // "sans-serif" must beat "serif"
    }
    else if ( (lower.find("times") != std::string::npos) ||
              (lower.find("serif") != std::string::npos) )
    {
        group = group_times;
    }

    switch (group)
    {
        case group_courier:
            if ( (_bold) &&
                 (_italic) )
            {
                return DPdfBaseFont::courier_bold_oblique;
            }

            if (_bold)
            {
                return DPdfBaseFont::courier_bold;
            }

            if (_italic)
            {
                return DPdfBaseFont::courier_oblique;
            }

            return DPdfBaseFont::courier;

        case group_times:
            if ( (_bold) &&
                 (_italic) )
            {
                return DPdfBaseFont::times_bold_italic;
            }

            if (_bold)
            {
                return DPdfBaseFont::times_bold;
            }

            if (_italic)
            {
                return DPdfBaseFont::times_italic;
            }

            return DPdfBaseFont::times_roman;

        case group_helvetica:
        default:
            if ( (_bold) &&
                 (_italic) )
            {
                return DPdfBaseFont::helvetica_bold_oblique;
            }

            if (_bold)
            {
                return DPdfBaseFont::helvetica_bold;
            }

            if (_italic)
            {
                return DPdfBaseFont::helvetica_oblique;
            }

            return DPdfBaseFont::helvetica;
    }
}

// DPdfFont
//   struct: a resolved font - a standard-14 base face paired with
// a point size.
struct DPdfFont
{
    DPdfBaseFont family;
    DPdfUnit     size;

    /**
     * @brief Constructs 10-point Courier.
     */
    DPdfFont()
        : family(DPdfBaseFont::courier),
          size(10.0)
    {}

    /**
     * @brief Constructs a standard-14 font at a size.
     *
     * @param[in] _family  the font.
     * @param[in] _size    the size, in points.
     */
    DPdfFont(
        DPdfBaseFont _family,
        DPdfUnit     _size
    ) D_NOEXCEPT
        : family(_family),
          size(_size)
    {}

    /**
     * @brief Constructs a font from a native DFont: its face resolved onto the
     *        nearest standard-14 font, its point size carried across.
     *
     * @tparam    Feat   the native font's feature flags.
     * @tparam    Color  the native font's colour type.
     * @param[in] _f     the native font.
     */
    template<unsigned Feat,
             typename Color>
    DPdfFont(
        const djinterp::DFont<Feat, Color>& _f
    )
        : family(pdf_base_font_from(_f.family,
                                    djinterp::fn_is_bold(_f),
                                    djinterp::fn_is_italic(_f))),
          size(static_cast<DPdfUnit>(_f.size))
    {
        return;
    }

    // convenience factories

    /**
     * @brief Makes Courier at a size.
     *
     * @param[in] _sz  the size, in points.
     * @return the font.
     */
    static
    DPdfFont courier(
        DPdfUnit _sz
    ) D_NOEXCEPT
    {
        return DPdfFont(DPdfBaseFont::courier,
                        _sz);
    }

    /**
     * @brief Makes Helvetica at a size.
     *
     * @param[in] _sz  the size, in points.
     * @return the font.
     */
    static
    DPdfFont helvetica(
        DPdfUnit _sz
    ) D_NOEXCEPT
    {
        return DPdfFont(DPdfBaseFont::helvetica,
                        _sz);
    }

    /**
     * @brief Makes Times-Roman at a size.
     *
     * @param[in] _sz  the size, in points.
     * @return the font.
     */
    static
    DPdfFont times(
        DPdfUnit _sz
    ) D_NOEXCEPT
    {
        return DPdfFont(DPdfBaseFont::times_roman,
                        _sz);
    }

    /**
     * @brief Estimates how wide a run of characters sets at this font's size:
     *        exact for Courier, approximate for the proportional faces.
     *
     * @param[in] _char_count  how many characters.
     * @return the width, in points.
     */
    DPdfUnit estimated_width(
        std::size_t _char_count
    ) const D_NOEXCEPT
    {
        return ( static_cast<DPdfUnit>(_char_count) *
                 size *
                 average_advance_factor(family) );
    }
};


//==============================================================================
// 5.  TEXT & PAINT OPTIONS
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

// DPdfTextAlign
//   alias: horizontal alignment for higher layers (the foundation
// places text at an explicit point; alignment is resolved by
// DPdfTemplate).  This is the framework's native
// djinterp::DTextAlignment - the same {left, center, right,
// justify} enumerators with identical values - so the PDF layer
// shares one alignment vocabulary with the rest of the framework
// and the two names are fully interchangeable.
using DPdfTextAlign = djinterp::DTextAlignment;

// DPdfTextOptions
//   struct: the full set of text-rendering parameters - font,
// color, alignment, and line leading.
struct DPdfTextOptions
{
    DPdfFont      font;
    DPdfColor     color;
    DPdfTextAlign align;
    DPdfUnit      leading;

    /**
     * @brief Constructs the default text options: 10-point Courier, black,
     *        left-aligned, 12-point leading.
     */
    DPdfTextOptions()
        : font(),
          color(DPdfColor::black()),
          align(DPdfTextAlign::left),
          leading(12.0)
    {}

    /**
     * @brief Constructs black, left-aligned text options for a font, with
     *        leading 1.2 times its size.
     *
     * @param[in] _font  the font.
     */
    explicit
    DPdfTextOptions(
        const DPdfFont& _font
    )
        : font(_font),
          color(DPdfColor::black()),
          align(DPdfTextAlign::left),
          leading(_font.size * 1.2)
    {}
};


//==============================================================================
// 6.  RASTER IMAGES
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
        return ( (width > 0)  &&
                 (height > 0) &&
                 (samples.size() >= expected_size()) );
    }
};

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_PDF_PRIMITIVES_HPP
