/*******************************************************************************
* djinterp [utility]                                            pdf_template.hpp
*
* A PDF-specialised DDocumentTemplate.
*   Everything a template is - an element sequence, `{token}` interpolation,
* named styles, `repeat` over a bound sequence, a document frame - lives in
* DDocumentTemplate and is inherited unchanged. This header adds only what is
* genuinely PDF-specific and cannot live in the renderer-agnostic base:
*
*   1. Page geometry + margins.  A DPdfPageSize the output is laid onto, and
*      the four-margin box the flowing cursor writes within.  Margins are a
*      DPdfCanvas property in the layout model (the canvas owns the cursor);
*      the template holds the caller's choice and installs it on the canvas at
*      render time.  This is the surface DPdfOptions re-targets.
*   2. Style realisation.  DDocumentTemplate names styles ("heading", "footer");
*      it does not know what they look like.  A PDF build binds each name to a
*      DCanvasStyle - the one place that holds both the abstract name and its
*      concrete PDF form, because DCanvasStyle is a PDF type the base may not
*      mention.
*   3. Document metadata.  Title / author / subject / creator, recorded on the
*      canvas (which mirrors DPdfDocument::metadata) at render time.
*   4. Render entry points.  render_pdf() / save_pdf() / render_into(), which
*      drive the surviving PDF renderer (DPdfCanvasDocumentRenderer, which
*      measures with real font metrics and owns pagination) over the inherited
*      element list.
*
*   What moved, and where it went. The former DPdfTemplate was a flow-layout
* engine: cursor, line advancement, pagination, a style registry, an element
* list, and %key% substitution. Layout, the cursor and the margin box are
* DPdfCanvas's; the element list, style naming and token substitution are
* DDocumentTemplate's; what is left here is the thin PDF face over both. There
* is now one layout engine in the PDF layer, not two.
*
*   Building one. Use the inherited DDocumentTemplate surface - tmpl_heading,
* tmpl_paragraph, tmpl_repeat, add(), frame() - then bind styles and render:
*
*     DPdfTemplate t;
*     t.add(tmpl_heading(1, "{report.title}", "h1"))
*      .add(tmpl_repeat("cases",
*               { tmpl_key_value("{case.name}", "{case.status}", "kv") },
*               "case"));
*     t.style("h1", DCanvasStyle(DPdfFont(DPdfBaseFont::helvetica_bold, 18)))
*      .style("kv", DCanvasStyle(DPdfFont(DPdfBaseFont::helvetica, 11)));
*
*     DTemplateContext ctx;                 // values / sequences / slots
*     ctx.values    = map_bindings({ { "report.title", "Nightly" } });
*     ctx.sequences = cases;
*     const std::string bytes = t.render_pdf(ctx);
*
*   Portability. C++11 baseline - the floors of DDocumentTemplate and
* DPdfCanvas. No third-party dependency in this header; the PDF backend is
* chosen inside DPdfCanvas as before.
*
* HOW TO USE
* ----------
*   Build it as the description shows, then render it to bytes (render_pdf), to
* a file (save_pdf), or into a canvas (render_into).
*
* OPTIONS
* -------
*   The page size, margins, styles, metadata and compression, set at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TEMPLATE (DPdfTemplate)
    ---------------------------
*/

#ifndef DJINTERP_UTIL_PDF_TEMPLATE_HPP
#define DJINTERP_UTIL_PDF_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <map>     // std::map
#include <string>  // std::string
// djinterp
#include "../../djinterp.hpp"                  // framework root
#include "../document/document_template.hpp"   // DDocumentTemplate,
                                               // DTemplateContext,
                                               // DTemplateElement,
                                               // render_template
#include "./pdf_canvas.hpp"                    // DPdfPageSize, DPdfUnit,
                                               // DCanvasStyle, DPdfCanvas
#include "./pdf_canvas_document_renderer.hpp"  // DPdfCanvasDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  THE TEMPLATE (DPdfTemplate)
//==============================================================================

// DPdfTemplate
//   class: a DDocumentTemplate whose output is a PDF.  Adds page geometry and
// margins, the name -> DCanvasStyle bindings, document metadata, and the
// render-to-PDF entry points; inherits the whole templating surface (elements,
// tokens, repeat, frame) from the base.
class DPdfTemplate : public DDocumentTemplate
{
public:

    using style_map = std::map<std::string, DCanvasStyle>;
    using meta_map  = std::map<std::string, std::string>;

    // construction

    /**
     * @brief Constructs a template on US Letter, with the canvas's own margins
     *        and body style, and compression left to the document.
     */
    DPdfTemplate()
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

    /**
     * @brief Constructs a template on a page size, with the canvas's own
     *        margins and body style, and compression left to the document.
     *
     * @param[in] _page  the page size.
     */
    explicit
    DPdfTemplate(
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

    // PDF-specific configuration

    /**
     * @brief Sets the page the document is laid onto; with margins(), what
     *        DPdfOptions re-targets.
     *
     * @param[in] _page  the page size.
     * @return this template, for chaining, as the DDocumentTemplate builders
     *         do.
     */
    DPdfTemplate& page(
        const DPdfPageSize& _page
    )
    {
        m_page = _page;

        return (*this);
    }

    /**
     * @brief Gives the page the document is laid onto.
     *
     * @return the page size.
     */
    D_NODISCARD
    const DPdfPageSize& page() const D_NOEXCEPT
    {
        return m_page;
    }

    /**
     * @brief Sets the box the flowing cursor stays within, installed on the
     *        canvas when the template renders.
     *
     * @note Left unset, the canvas keeps its own default margins.
     *
     * @param[in] _left    the left margin, in points.
     * @param[in] _right   the right margin, in points.
     * @param[in] _top     the top margin, in points.
     * @param[in] _bottom  the bottom margin, in points.
     * @return this template, for chaining.
     */
    DPdfTemplate& margins(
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

    /**
     * @brief Binds a style name, as the elements' `style` hint gives it, to a
     *        canvas style.
     *
     * @note A name left unbound falls back to the body style in the renderer,
     *       so a producer may emit names a build does not define, as
     *       DDocumentTemplate assumes.
     *
     * @param[in] _name   the name.
     * @param[in] _style  the style.
     * @return this template, for chaining.
     */
    DPdfTemplate& style(
        const std::string&  _name,
        const DCanvasStyle& _style
    )
    {
        m_styles[_name] = _style;

        return (*this);
    }

    /**
     * @brief Sets the style every block starts from, before its hints refine
     *        it; unset, the renderer's default stands.
     *
     * @param[in] _style  the style.
     * @return this template, for chaining.
     */
    DPdfTemplate& body_style(
        const DCanvasStyle& _style
    )
    {
        m_body      = _style;
        m_have_body = true;

        return (*this);
    }

    /**
     * @brief Records a document information entry, such as "Title", "Author",
     *        "Subject" or "Creator", set on the canvas when the template
     *        renders.
     *
     * @note The last value set for a key wins.
     *
     * @param[in] _key    the entry's key.
     * @param[in] _value  its value.
     * @return this template, for chaining.
     */
    DPdfTemplate& metadata(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_meta[_key] = _value;

        return (*this);
    }

    /**
     * @brief Sets how the rendered document's streams are written.
     *
     * @note Left at by_default, the template changes nothing, and the document
     *       follows its own setting or the build's knob; anything else is set
     *       on the canvas's document when the template renders, a caller's
     *       canvas included.
     *
     * @param[in] _compression  the setting.
     * @return this template, for chaining.
     */
    DPdfTemplate& compression(
        DPdfCompression _compression
    )
    {
        m_compression = _compression;

        return (*this);
    }

    /**
     * @brief Sets Flate's level for the rendered document's streams.
     *
     * @param[in] _level  1 (fastest) to 9 (smallest); 0, the default, changes
     *                    nothing, and the document follows its own level or
     *                    D_CFG_PDF_COMPRESS_LEVEL.
     * @return this template, for chaining.
     */
    DPdfTemplate& compression_level(
        int _level
    )
    {
        m_compression_level = _level;

        return (*this);
    }

    /**
     * @brief Gives the named styles bound so far.
     *
     * @return the styles, by name.
     */
    D_NODISCARD
    const style_map& styles() const D_NOEXCEPT
    {
        return m_styles;
    }

    /**
     * @brief Gives the compression the template sets.
     *
     * @return the setting; by_default where it sets none.
     */
    D_NODISCARD
    DPdfCompression compression() const D_NOEXCEPT
    {
        return m_compression;
    }

    /**
     * @brief Gives the Flate level the template sets.
     *
     * @return the level; 0 where it sets none.
     */
    D_NODISCARD
    int compression_level() const D_NOEXCEPT
    {
        return m_compression_level;
    }

    // render entry points

    /**
     * @brief Renders the template against a context on a canvas of its own, on
     *        its page and margins.
     *
     * @param[in] _context  the context the elements bind against.
     * @return the PDF's bytes.
     */
    D_NODISCARD
    std::string render_pdf(
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(m_page);
        m_configure(_renderer,
                    /*owned_canvas=*/true);
        render_template(*this,
                        _context,
                        _renderer);

        return _renderer.to_bytes();
    }

    /**
     * @brief Renders as render_pdf does and writes the PDF to a file.
     *
     * @param[in] _path     the file's path.
     * @param[in] _context  the context the elements bind against.
     * @return true if the file was written.
     */
    D_NODISCARD
    bool save_pdf(
        const std::string&      _path,
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(m_page);
        m_configure(_renderer,
                    /*owned_canvas=*/true);
        render_template(*this,
                        _context,
                        _renderer);

        return _renderer.save(_path.c_str());
    }

    /**
     * @brief Renders into a caller's canvas, so a caller may lay out its own
     *        preamble, hand the canvas over for the document's body, and take
     *        it back.
     *
     * @note The page size and margins are the canvas's, so they stay as they
     *       are; the styles and metadata still apply.
     *
     * @param[in,out] _canvas   the canvas.
     * @param[in]     _context  the context the elements bind against.
     */
    void render_into(
        DPdfCanvas&             _canvas,
        const DTemplateContext& _context
    ) const
    {
        DPdfCanvasDocumentRenderer _renderer(_canvas);
        m_configure(_renderer,
                    /*owned_canvas=*/false);
        render_template(*this,
                        _context,
                        _renderer);

        return;
    }

private:

    /**
     * @brief Installs the template's PDF bindings on a renderer before it
     *        renders: the margins and metadata on its canvas, then the body
     *        style and every named style.
     *
     * @note Margins are installed only on a canvas the renderer owns; a
     *       borrowed canvas keeps the caller's box.
     *
     * @param[in,out] _renderer      the renderer.
     * @param[in]     _owned_canvas  true if the renderer owns its canvas.
     */
    void m_configure(
        DPdfCanvasDocumentRenderer& _renderer,
        bool                        _owned_canvas
    ) const
    {
        if ( (_owned_canvas) &&
             (m_have_margins) )
        {
            _renderer.canvas().set_margins(m_margin_left,
                                           m_margin_right,
                                           m_margin_top,
                                           m_margin_bottom);
        }

        for (meta_map::const_iterator _it = m_meta.begin();
             _it != m_meta.end();
             ++_it)
        {
            _renderer.canvas().metadata(_it->first,
                                        _it->second);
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
            _renderer.register_style(_it->first,
                                     _it->second);
        }

        return;
    }

    DPdfPageSize m_page;
    DPdfUnit      m_margin_left;
    DPdfUnit      m_margin_right;
    DPdfUnit      m_margin_top;
    DPdfUnit      m_margin_bottom;
    bool          m_have_margins;
    DCanvasStyle  m_body;
    bool          m_have_body;
    style_map     m_styles;
    meta_map      m_meta;
    DPdfCompression m_compression;
    int           m_compression_level;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_TEMPLATE_HPP
