/*******************************************************************************
* djinterp [cpp][utility]                                       pdf_template.hpp
*
*   A PDF-specialised DDocumentTemplate.  Everything a template IS - an element
* sequence, `{token}` interpolation, named styles, `repeat` over a bound
* sequence, a document frame - lives in DDocumentTemplate and is inherited
* unchanged.  This header adds ONLY what is genuinely PDF-specific and cannot
* live in the renderer-agnostic base:
*
*     1. PAGE GEOMETRY + MARGINS.  A DPdfPageSize the output is laid onto, and
*        the four-margin box the flowing cursor writes within.  Margins are a
*        DPdfCanvas property in the layout model (the canvas owns the cursor);
*        the template holds the caller's choice and installs it on the canvas at
*        render time.  This is the surface pdf_options re-targets.
*     2. STYLE REALISATION.  DDocumentTemplate names styles ("heading", "footer");
*        it does not know what they look like.  A PDF build binds each name to a
*        canvas_style - the one place that holds both the abstract name and its
*        concrete PDF form, because canvas_style is a PDF type the base may not
*        mention.
*     3. DOCUMENT METADATA.  Title / author / subject / creator, recorded on the
*        canvas (which mirrors DPdfDocument::metadata) at render time.
*     4. RENDER ENTRY POINTS.  render_pdf() / save_pdf() / render_into(), which
*        drive the surviving PDF renderer (DPdfCanvasDocumentRenderer, which
*        measures with real font metrics and owns pagination) over the inherited
*        element list.
*
*   WHAT MOVED, AND WHERE IT WENT.  The former pdf_template was a flow-layout
* engine: cursor, line advancement, pagination, a style REGISTRY, an element
* list, and %key% substitution.  Layout, the cursor and the margin box are
* DPdfCanvas's; the element list, style NAMING and token substitution are
* DDocumentTemplate's; what is left here is the thin PDF face over both.  There
* is now one layout engine in the PDF layer, not two.
*
*   BUILDING ONE.  Use the inherited DDocumentTemplate surface - tmpl_heading,
* tmpl_paragraph, tmpl_repeat, add(), frame() - then bind styles and render:
*
*       pdf_template t;
*       t.add(tmpl_heading("{report.title}", 1, "h1"))
*        .add(tmpl_repeat("cases", "case",
*                { tmpl_key_value("{case.name}", "{case.status}", "kv") }));
*       t.style("h1", canvas_style::heading(18))
*        .style("kv", canvas_style::body(11));
*
*       DTemplateContext ctx;                 // values / sequences / slots
*       ctx.values    = ...; ctx.sequences = ...;
*       const std::string bytes = t.render_pdf(ctx);
*
*   PORTABILITY:
*   C++11 baseline - the floors of DDocumentTemplate and DPdfCanvas.  No
* third-party dependency in this header; the PDF backend is chosen inside
* DPdfCanvas as before.
*
*
* path:      /inc/djinterp/cpp/util/pdf/pdf_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.02
*******************************************************************************/

#ifndef DJINTERP_UTIL_PDF_PDF_TEMPLATE_HPP
#define DJINTERP_UTIL_PDF_PDF_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <map>
#include <string>
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../document/document_template.hpp"         // DDocumentTemplate, DTemplateContext,
                                                     // DTemplateElement, render_template
#include "./pdf_canvas.hpp"                          // DPdfPageSize, DPdfUnit, canvas_style,
                                                     // DPdfCanvas
#include "./pdf_canvas_document_renderer.hpp"        // DPdfCanvasDocumentRenderer


NS_DJINTERP


///////////////////////////////////////////////////////////////////////////////
///                     pdf_template                                        ///
///////////////////////////////////////////////////////////////////////////////

// pdf_template
//   class: a DDocumentTemplate whose output is a PDF.  Adds page geometry and
// margins, the name -> canvas_style bindings, document metadata, and the
// render-to-PDF entry points; inherits the whole templating surface (elements,
// tokens, repeat, frame) from the base.
class pdf_template
    : public DDocumentTemplate
{
public:

    using style_map = std::map<std::string, canvas_style>;
    using meta_map  = std::map<std::string, std::string>;

    // ------------------------------------------------------------------
    //  construction
    // ------------------------------------------------------------------

    pdf_template()
        : DDocumentTemplate(),
          m_page(DPdfPageSize::letter()),
          m_margin_left(54.0),
          m_margin_right(54.0),
          m_margin_top(54.0),
          m_margin_bottom(54.0),
          m_have_margins(false),
          m_body(),
          m_have_body(false),
          m_styles(),
          m_meta(),
          m_compression(DPdfCompression::by_default),
          m_compression_level(0)
    {}

    explicit pdf_template(
        const DPdfPageSize& _page
    )
        : DDocumentTemplate(),
          m_page(_page),
          m_margin_left(54.0),
          m_margin_right(54.0),
          m_margin_top(54.0),
          m_margin_bottom(54.0),
          m_have_margins(false),
          m_body(),
          m_have_body(false),
          m_styles(),
          m_meta(),
          m_compression(DPdfCompression::by_default),
          m_compression_level(0)
    {}

    // ------------------------------------------------------------------
    //  PDF-specific configuration
    // ------------------------------------------------------------------

    // page
    //   the page geometry the document is laid onto.  This, with margins(), is
    // what a pdf_options / pdf_config re-targets.  Chainable, to match the
    // DDocumentTemplate builders.
    pdf_template& page(
        const DPdfPageSize& _page
    )
    {
        m_page = _page;

        return (*this);
    }

    D_NODISCARD const DPdfPageSize& page() const D_NOEXCEPT
    {
        return m_page;
    }

    // margins
    //   the writable box the flowing cursor stays within, in points.  Installed
    // on the canvas at render time (see DPdfCanvas::set_margins).  Left unset,
    // the canvas keeps its own default - so a caller that does not care pays
    // nothing and inherits sensible margins.
    pdf_template& margins(
        DPdfUnit _left,
        DPdfUnit _right,
        DPdfUnit _top,
        DPdfUnit _bottom
    )
    {
        m_margin_left   = _left;
        m_margin_right  = _right;
        m_margin_top    = _top;
        m_margin_bottom = _bottom;
        m_have_margins  = true;

        return (*this);
    }

    // style
    //   bind a style NAME (as emitted by the inherited elements' `style` hint)
    // to its concrete canvas_style.  A name left unbound falls back to the body
    // style in the renderer, so a producer may emit names a given build does
    // not define - the same tolerance DDocumentTemplate assumes.
    pdf_template& style(
        const std::string&  _name,
        const canvas_style& _style
    )
    {
        m_styles[_name] = _style;

        return (*this);
    }

    // body_style
    //   the style every block starts from before its own hints refine it.
    // Optional: unset leaves the renderer's own default in place.
    pdf_template& body_style(
        const canvas_style& _style
    )
    {
        m_body      = _style;
        m_have_body = true;

        return (*this);
    }

    // metadata
    //   a document-info entry (e.g. "Title", "Author", "Subject", "Creator"),
    // recorded on the canvas at render time (DPdfCanvas::metadata mirrors
    // DPdfDocument::metadata).  Additive; last write per key wins.
    pdf_template& metadata(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_meta[_key] = _value;

        return (*this);
    }

    // compression
    //   how the rendered document's streams are written (DPdfCompression).
    // Left at by_default, the template changes nothing, and the document
    // follows its own setting or the build's knob; anything else is set on
    // the canvas's document at render time, the caller's canvas included.
    pdf_template& compression(
        DPdfCompression _compression
    )
    {
        m_compression = _compression;

        return (*this);
    }

    // compression_level
    //   Flate's level for the rendered document's streams, 1 (fastest) to 9
    // (smallest). Left at 0, the template changes nothing, and the document
    // follows its own level or the build's knob (D_CFG_PDF_COMPRESS_LEVEL).
    pdf_template& compression_level(
        int _level
    )
    {
        m_compression_level = _level;

        return (*this);
    }

    D_NODISCARD const style_map& styles() const D_NOEXCEPT
    {
        return m_styles;
    }

    D_NODISCARD DPdfCompression compression() const D_NOEXCEPT
    {
        return m_compression;
    }

    D_NODISCARD int compression_level() const D_NOEXCEPT
    {
        return m_compression_level;
    }

    // ------------------------------------------------------------------
    //  render entry points
    // ------------------------------------------------------------------

    // render_pdf
    //   render the inherited skeleton against _context and return the
    // serialized PDF bytes.  Drives a freshly-owned canvas on this template's
    // page and margins; the base's render_template does begin_document(frame())
    // -> elements -> end_document.
    D_NODISCARD std::string render_pdf(
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(m_page);
        configure_(_renderer, /*owned_canvas=*/true);
        render_template(*this, _context, _renderer);

        return _renderer.to_bytes();
    }

    // save_pdf
    //   render as render_pdf, but write the bytes to _path.  Returns the
    // renderer's own success result.
    D_NODISCARD bool save_pdf(
        const std::string&      _path,
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(m_page);
        configure_(_renderer, /*owned_canvas=*/true);
        render_template(*this, _context, _renderer);

        return _renderer.save(_path.c_str());
    }

    // render_into
    //   render into a caller-owned canvas, so a caller may lay out its own
    // preamble, hand the canvas over for the document body, and take it back.
    // The page geometry and margins are the canvas's, not this template's, so
    // they are left untouched; styles and metadata are still applied.
    void render_into(
        DPdfCanvas&             _canvas,
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(_canvas);
        configure_(_renderer, /*owned_canvas=*/false);
        render_template(*this, _context, _renderer);

        return;
    }

private:

    // configure_
    //   install this template's PDF-specific bindings onto a renderer before a
    // render: margins and metadata onto the driven canvas (margins only when
    // the renderer owns its canvas - a borrowed canvas keeps the caller's box),
    // then the body style and every named style.
    void configure_(
        DPdfCanvasDocumentRenderer& _renderer,
        bool                        _owned_canvas
    ) const
    {
        if (_owned_canvas && m_have_margins)
        {
            _renderer.canvas().set_margins(
                m_margin_left,
                m_margin_right,
                m_margin_top,
                m_margin_bottom);
        }

        for (meta_map::const_iterator _it = m_meta.begin();
             _it != m_meta.end();
             ++_it)
        {
            _renderer.canvas().metadata(_it->first, _it->second);
        }

        if (m_compression != DPdfCompression::by_default)
        {
            _renderer.canvas().document().set_compression(m_compression);
        }

        if (m_compression_level != 0)
        {
            (void)_renderer.canvas().document().set_compression_level(
                      m_compression_level);
        }

        if (m_have_body)
        {
            _renderer.set_body_style(m_body);
        }

        for (style_map::const_iterator _it = m_styles.begin();
             _it != m_styles.end();
             ++_it)
        {
            _renderer.register_style(_it->first, _it->second);
        }

        return;
    }

    DPdfPageSize m_page;
    DPdfUnit      m_margin_left;
    DPdfUnit      m_margin_right;
    DPdfUnit      m_margin_top;
    DPdfUnit      m_margin_bottom;
    bool          m_have_margins;
    canvas_style  m_body;
    bool          m_have_body;
    style_map     m_styles;
    meta_map      m_meta;
    DPdfCompression m_compression;
    int           m_compression_level;
};


NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_PDF_PDF_TEMPLATE_HPP
