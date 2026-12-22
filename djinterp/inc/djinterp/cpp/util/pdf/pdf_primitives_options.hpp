/*******************************************************************************
* djinterp [utility]                                  pdf_primitives_options.hpp
*
* The PDF foundation's text options: the font, colour, alignment and leading a
* run of text is set in (pdf_primitives.hpp).
*   A default-constructed DPdfTextOptions is 10-point Courier, black,
* left-aligned, with 12-point leading; one built from a font is black and
* left-aligned, with leading 1.2 times its size. DPdfTextAlign is the
* framework's DTextAlignment, so the PDF layer and the rest share one alignment.
* The C twin is dj_pdf_text_options (c/util/pdf/pdf_options.h).
* pdf_primitives.hpp includes this file, as the guides' rule on options files
* asks.
*
* HOW TO USE
* ----------
*     DPdfTextOptions text(DPdfFont(DPdfBaseFont::times_roman, 12.0));
*     text.align = DPdfTextAlign::center;
*
* OPTIONS
* -------
*   DPdfTextOptions, at each call that sets text.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_primitives_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEXT OPTIONS
    ------------
*/

#ifndef DJINTERP_UTIL_PDF_PRIMITIVES_OPTIONS_HPP
#define DJINTERP_UTIL_PDF_PRIMITIVES_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// pdf_primitives.hpp, which includes it, is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"         // framework root
#include "../../text/text_align.hpp"  // DTextAlignment (DPdfTextAlign's target)
#include "./pdf_color.hpp"            // DPdfColor
#include "./pdf_font.hpp"             // DPdfFont
#include "./pdf_geometry.hpp"         // DPdfUnit


NS_DJINTERP


//==============================================================================
// 1.  TEXT OPTIONS
//==============================================================================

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

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_PRIMITIVES_OPTIONS_HPP
