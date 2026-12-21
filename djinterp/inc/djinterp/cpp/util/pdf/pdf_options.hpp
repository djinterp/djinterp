/*******************************************************************************
* djinterp [utility]                                             pdf_options.hpp
*
* The configuration vocabulary for the PDF subsystem: one description of "how a
* PDF should look" - page geometry, default text presentation, and document
* metadata - that configures either authoring surface (a DPdfTemplate's flow
* layout or a DPdfDocument's drawing defaults) at either binding time.
*
*   A single runtime face: a concrete `DPdfOptions` aggregate of plain fields;
* build it, set what you
*
*   What it configures:
*     DPdfTemplate   layout (page size + four margins) and the body text style
*                    (font, color, alignment, leading, cell indent) - the full
*                    presentation of the flow engine.
*     DPdfDocument   document metadata (title / author / subject / creator).
*                    A DPdfDocument draws at explicit points with per-call page
*                    sizes and text options rather than storing layout, so the
*                    page size and a ready-made DPdfTextOptions are exposed
*                    (page(), to_text_options()) for the caller's add_page /
*                    text calls, while apply_to(DPdfDocument&) sets the one
*                    thing the façade does store - the Info metadata.
*
*   Presets vs values. Page size and text color are open value types (any custom
* extent / device color) at runtime, but the schema selects them from small
* preset enums (pdf_page_preset / pdf_color_preset) so they are clean non-type
* template arguments - exactly as a value enum stands in for a richer runtime
* type in test_options. The presets lower through page_of_preset /
* color_of_preset, which the runtime face also exposes as convenience setters.
*
*   Portability. The runtime core (part A) and the application glue follow the
* PDF module's floor. The schema and its lowering (parts B/C) ride the same
* C++20 / class-type-NTTP gate as the test_options vocabulary; below it the
* runtime `DPdfOptions` remains the portable path.
*
* HOW TO USE
* ----------
*   Build an options set, then apply it to a target or make a template from it:
*
*     DPdfOptions o;
*
*     o.set_page(pdf_page_preset::a4);
*     o.set_margins(54);
*     DPdfTemplate t = make_template(o);
*
* OPTIONS
* -------
*   Every field of DPdfOptions, at run time: page, margins, font, color,
* compression and metadata.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRESETS
    -------
2.  THE OPTIONS (DPdfOptions)
    -------------------------
*/

#ifndef DJINTERP_UTIL_PDF_OPTIONS_HPP
#define DJINTERP_UTIL_PDF_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./pdf.hpp"           // pdf_primitives + DPdfDocument façade
#include "./pdf_template.hpp"  // DPdfTemplate


NS_DJINTERP


//==============================================================================
// 1.  PRESETS
//==============================================================================

// pdf_page_preset
//   enum: a named page extent for the schema and the convenience setters.  The
// runtime field is an open DPdfPageSize (any custom extent); this names the
// standard presets so a page choice can be a non-type template argument.
enum class pdf_page_preset
{
    letter,
    legal,
    tabloid,
    a3,
    a4,
    a5
};

// pdf_color_preset
//   enum: a named device color, the schema/​setter counterpart of the open
// DPdfColor runtime field.
enum class pdf_color_preset
{
    black,
    white,
    red,
    green,
    blue,
    gray
};

/**
 * @brief Gives the page size a preset names.
 *
 * @param[in] _preset  the preset.
 * @return the page size, portrait.
 */
D_INLINE
DPdfPageSize
page_of_preset(
    pdf_page_preset _preset
)
{
    switch (_preset)
    {
        case pdf_page_preset::letter:  return DPdfPageSize::letter();
        case pdf_page_preset::legal:   return DPdfPageSize::legal();
        case pdf_page_preset::tabloid: return DPdfPageSize::tabloid();
        case pdf_page_preset::a3:      return DPdfPageSize::a3();
        case pdf_page_preset::a4:      return DPdfPageSize::a4();
        case pdf_page_preset::a5:      return DPdfPageSize::a5();
    }

    return DPdfPageSize::letter();
}

/**
 * @brief Gives the colour a preset names.
 *
 * @param[in] _preset  the preset.
 * @return the colour, in DeviceRGB.
 */
D_INLINE
DPdfColor
color_of_preset(
    pdf_color_preset _preset
)
{
    switch (_preset)
    {
        case pdf_color_preset::black: return DPdfColor::black();
        case pdf_color_preset::white: return DPdfColor::white();
        case pdf_color_preset::red:   return DPdfColor::red();
        case pdf_color_preset::green: return DPdfColor::green();
        case pdf_color_preset::blue:  return DPdfColor::blue();
        case pdf_color_preset::gray:  return DPdfColor::gray();
    }

    return DPdfColor::black();
}


//==============================================================================
// 2.  THE OPTIONS (DPdfOptions)
//==============================================================================

// DPdfOptions
//   struct: the whole PDF configuration as plain values - page geometry, the
// default text presentation (the template body style / the document text
// default), and document metadata.  Defaults match the DPdfTemplate defaults
// exactly, so a default-constructed DPdfOptions applied to a fresh template is
// a no-op.  Fields are public (set them directly); the fluent setters and the
// `to_*` views are conveniences.  Strings left empty are "unset".
struct DPdfOptions
{
    // page geometry
    DPdfPageSize  page;            // page extent (default letter)
    DPdfUnit      margin_left;     // points (default 54; the canvas margin)
    DPdfUnit      margin_right;    // points
    DPdfUnit      margin_top;      // points
    DPdfUnit      margin_bottom;   // points

    // default text presentation
    DPdfBaseFont  font_family;     // base-14 face (default courier)
    DPdfUnit      font_size;       // points (default 11; the canvas body size)
    DPdfColor     text_color;      // device color (default black)
    DPdfTextAlign align;           // horizontal alignment (default left)
    DPdfUnit      leading;         // line leading, points (default LEADING)
    std::size_t   indent_cells;    // left indent in cells (default 0)

    // document metadata (info dictionary; empty = unset)
    std::string    title;
    std::string    author;
    std::string    subject;
    std::string    creator;

    // output
    DPdfCompression compression;   // streams: by_default (the build's knob,
                                   // D_CFG_PDF_COMPRESS), flate, or none
    int             compression_level;  // Flate's, 1 to 9; 0 the knob's
                                        // (D_CFG_PDF_COMPRESS_LEVEL)

    /**
     * @brief Constructs the defaults: US Letter, 54-point margins, 11-point
     *        Courier, black, left-aligned, 14-point leading, no cell indent,
     *        and compression left to the build.
     */
    DPdfOptions()
        : page(DPdfPageSize::letter()),
          margin_left(54.0),
          margin_right(54.0),
          margin_top(54.0),
          margin_bottom(54.0),
          font_family(DPdfBaseFont::courier),
          font_size(11.0),
          text_color(DPdfColor::black()),
          align(DPdfTextAlign::left),
          leading(14.0),
          indent_cells(0),
          compression(DPdfCompression::by_default),
          compression_level(0)
    {}

    // fluent setters (return *this so calls chain)

    // set_page
    //   choose the page extent from a preset.

    /**
     * @brief Sets the page size from a preset.
     *
     * @param[in] _preset  the preset.
     * @return these options, for chaining.
     */
    DPdfOptions& set_page(
        pdf_page_preset _preset
    )
    {
        page = page_of_preset(_preset);

        return *this;
    }

    /**
     * @brief Sets all four margins to one value.
     *
     * @param[in] _all  the margin, in points.
     * @return these options, for chaining.
     */
    DPdfOptions& set_margins(
        DPdfUnit _all
    )
    {
        margin_left   = _all;
        margin_right  = _all;
        margin_top    = _all;
        margin_bottom = _all;

        return *this;
    }

    /**
     * @brief Sets the four margins one by one.
     *
     * @param[in] _left    the left margin, in points.
     * @param[in] _right   the right margin, in points.
     * @param[in] _top     the top margin, in points.
     * @param[in] _bottom  the bottom margin, in points.
     * @return these options, for chaining.
     */
    DPdfOptions& set_margins(
        DPdfUnit _left,
        DPdfUnit _right,
        DPdfUnit _top,
        DPdfUnit _bottom
    )
    {
        margin_left   = _left;
        margin_right  = _right;
        margin_top    = _top;
        margin_bottom = _bottom;

        return *this;
    }

    /**
     * @brief Sets the default face and size.
     *
     * @param[in] _family  the face.
     * @param[in] _size    the size, in points.
     * @return these options, for chaining.
     */
    DPdfOptions& set_font(
        DPdfBaseFont _family,
        DPdfUnit     _size
    )
    {
        font_family = _family;
        font_size   = _size;

        return *this;
    }

    /**
     * @brief Sets the default text colour from a preset.
     *
     * @param[in] _preset  the preset.
     * @return these options, for chaining.
     */
    DPdfOptions& set_color(
        pdf_color_preset _preset
    )
    {
        text_color = color_of_preset(_preset);

        return *this;
    }

    /**
     * @brief Sets how the streams are written: by_default (the build's knob),
     *        flate, or none (raw, as for a diff).
     *
     * @param[in] _compression  the setting.
     * @return these options, for chaining.
     */
    DPdfOptions& set_compression(
        DPdfCompression _compression
    )
    {
        compression = _compression;

        return *this;
    }

    /**
     * @brief Sets Flate's level for the streams.
     *
     * @note A level the backend does not take is ignored, as
     *       DPdfDocument::set_compression_level ignores it.
     *
     * @param[in] _level  1 (fastest) to 9 (smallest), or 0 for the build's
     *                    knob.
     * @return these options, for chaining.
     */
    DPdfOptions& set_compression_level(
        int _level
    )
    {
        compression_level = _level;

        return *this;
    }

    // projections (the views the targets consume)

    /**
     * @brief Gives the default text's font.
     *
     * @return the face and size, as a DPdfFont.
     */
    D_NODISCARD
    DPdfFont font() const D_NOEXCEPT
    {
        return DPdfFont(font_family,
                        font_size);
    }

    /**
     * @brief Gives the default presentation as a canvas style: the body style
     *        the PDF renderer starts each block from.
     *
     * @note indent_cells is left out: a cell's indent is the canvas's, not the
     *       body style's.
     *
     * @return the font, colour, alignment and leading, as a DCanvasStyle.
     */
    D_NODISCARD
    DCanvasStyle to_canvas_style() const
    {
        DCanvasStyle _style(font());

        _style.color   = text_color;
        _style.align   = align;
        _style.leading = leading;

        return _style;
    }

    /**
     * @brief Gives the default presentation as the per-call text options for a
     *        DPdfDocument.
     *
     * @note indent_cells is left out, as DCanvasStyle::to_text_options leaves
     *       it.
     *
     * @return the font, colour, alignment and leading, as DPdfTextOptions.
     */
    D_NODISCARD
    DPdfTextOptions to_text_options() const
    {
        DPdfTextOptions _opts(font());

        _opts.color   = text_color;
        _opts.align   = align;
        _opts.leading = leading;

        return _opts;
    }

    // application

    /**
     * @brief Configures a template: its page, four margins, body style and
     *        metadata, and its compression where these options set one.
     *
     * @note Element styling and bindings stay the caller's.
     *
     * @param[in,out] _tpl  the template.
     */
    void apply_to(
        DPdfTemplate& _tpl
    ) const
    {
        _tpl.page(page);
        _tpl.margins(margin_left,
                     margin_right,
                     margin_top,
                     margin_bottom);
        _tpl.body_style(to_canvas_style());

        if (!title.empty())
        {
            _tpl.metadata("Title",
                          title);
        }

        if (!author.empty())
        {
            _tpl.metadata("Author",
                          author);
        }

        if (!subject.empty())
        {
            _tpl.metadata("Subject",
                          subject);
        }

        if (!creator.empty())
        {
            _tpl.metadata("Creator",
                          creator);
        }

        if (compression != DPdfCompression::by_default)
        {
            _tpl.compression(compression);
        }

        if (compression_level != 0)
        {
            _tpl.compression_level(compression_level);
        }

        return;
    }

    /**
     * @brief Configures a document: the metadata fields set, and the
     *        compression where these options set one.
     *
     * @note A DPdfDocument keeps no layout, so the page and text options go
     *       with each call: see page and to_text_options(). Setting metadata
     *       opens the document, as DPdfDocument::metadata does.
     *
     * @param[in,out] _doc  the document.
     */
    void apply_to(
        DPdfDocument& _doc
    ) const
    {
        if (!title.empty())
        {
            _doc.metadata("Title",
                          title);
        }

        if (!author.empty())
        {
            _doc.metadata("Author",
                          author);
        }

        if (!subject.empty())
        {
            _doc.metadata("Subject",
                          subject);
        }

        if (!creator.empty())
        {
            _doc.metadata("Creator",
                          creator);
        }

        if (compression != DPdfCompression::by_default)
        {
            _doc.set_compression(compression);
        }

        if (compression_level != 0)
        {
            (void)_doc.set_compression_level(compression_level);
        }

        return;
    }
};

/**
 * @brief Makes a template configured from options, through apply_to.
 *
 * @param[in] _opts  the options.
 * @return the template.
 */
D_NODISCARD D_INLINE
DPdfTemplate
make_template(
    const DPdfOptions& _opts
)
{
    DPdfTemplate _tpl;

    _opts.apply_to(_tpl);

    return _tpl;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_OPTIONS_HPP
