/*******************************************************************************
* djinterp [utility]                                                pdf_font.hpp
*
* The PDF module's fonts: the standard 14 faces every reader has, and a font,
* one of them at a size.
*   DPdfBaseFont names the 14 faces, with each one's PDF name, whether it is
* monospace, and its average advance; pdf_base_font_from() picks the face for a
* family, bold and italic. DPdfFont pairs a face with a size in points, and one
* built from the framework's DFont takes the face its family resolves to.
* pdf_primitives.hpp includes this file, so its readers see every name here.
*
* HOW TO USE
* ----------
*     DPdfFont body(DPdfBaseFont::helvetica, 11.0);
*     DPdfFont code = DPdfFont::courier(9.0);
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
* path:      /inc/djinterp/cpp/util/pdf/pdf_font.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FONTS
    -----
*/

#ifndef DJINTERP_UTIL_PDF_FONT_HPP
#define DJINTERP_UTIL_PDF_FONT_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// pdf_primitives.hpp, which includes it, is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"   // framework root
#include "../../text/font.hpp"  // native font (resolved onto base-14)
#include "./pdf_geometry.hpp"   // DPdfUnit


NS_DJINTERP


//==============================================================================
// 1.  FONTS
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
        case DPdfBaseFont::courier:
        {
            return "Courier";
        }
        case DPdfBaseFont::courier_bold:
        {
            return "Courier-Bold";
        }
        case DPdfBaseFont::courier_oblique:
        {
            return "Courier-Oblique";
        }
        case DPdfBaseFont::courier_bold_oblique:
        {
            return "Courier-BoldOblique";
        }
        case DPdfBaseFont::helvetica:
        {
            return "Helvetica";
        }
        case DPdfBaseFont::helvetica_bold:
        {
            return "Helvetica-Bold";
        }
        case DPdfBaseFont::helvetica_oblique:
        {
            return "Helvetica-Oblique";
        }
        case DPdfBaseFont::helvetica_bold_oblique:
        {
            return "Helvetica-BoldOblique";
        }
        case DPdfBaseFont::times_roman:
        {
            return "Times-Roman";
        }
        case DPdfBaseFont::times_bold:
        {
            return "Times-Bold";
        }
        case DPdfBaseFont::times_italic:
        {
            return "Times-Italic";
        }
        case DPdfBaseFont::times_bold_italic:
        {
            return "Times-BoldItalic";
        }
        case DPdfBaseFont::symbol:
        {
            return "Symbol";
        }
        case DPdfBaseFont::zapf_dingbats:
        {
            return "ZapfDingbats";
        }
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
    return ( (_font == DPdfBaseFont::courier)          ||
             (_font == DPdfBaseFont::courier_bold)     ||
             (_font == DPdfBaseFont::courier_oblique)  ||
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

NS_INTERNAL

    /**
     * @brief Finds a family's row in pdf_base_font_from's table by its name,
     *        without regard to case.
     *
     * @param[in] _family  the family name.
     * @return 0 for Courier, 1 for Times, 2 for Helvetica.
     */
    inline
    std::size_t
    pdf_family_row_helper(
        const std::string& _family
    )
    {
        std::string lower = _family;

        for (std::size_t i = 0; i < lower.size(); ++i)
        {
            // an ASCII capital
            if ( (lower[i] >= 'A') &&
                 (lower[i] <= 'Z') )
            {
                lower[i] = static_cast<char>(lower[i] - 'A' + 'a');
            }
        }

        if ( (lower.find("courier") != std::string::npos) ||
             (lower.find("mono") != std::string::npos) )
        {
            return 0;
        }

        // "sans-serif" must beat "serif"
        if ( (lower.find("sans") == std::string::npos)     &&
             ( (lower.find("times") != std::string::npos) ||
               (lower.find("serif") != std::string::npos) ) )
        {
            return 1;
        }

        return 2;
    }

NS_END  // internal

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
    // a row a family, a column a face: upright, bold, italic, both
    static const DPdfBaseFont FACES[3][4] =
    {
        { DPdfBaseFont::courier,
          DPdfBaseFont::courier_bold,
          DPdfBaseFont::courier_oblique,
          DPdfBaseFont::courier_bold_oblique },
        { DPdfBaseFont::times_roman,
          DPdfBaseFont::times_bold,
          DPdfBaseFont::times_italic,
          DPdfBaseFont::times_bold_italic },
        { DPdfBaseFont::helvetica,
          DPdfBaseFont::helvetica_bold,
          DPdfBaseFont::helvetica_oblique,
          DPdfBaseFont::helvetica_bold_oblique }
    };

    return FACES[internal::pdf_family_row_helper(_family)]
                [((_bold) ? 1 : 0) + ((_italic) ? 2 : 0)];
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

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_FONT_HPP
