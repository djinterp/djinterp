/*******************************************************************************
* djinterp [cpp][test.output]                           test_report_document.hpp
*
* The report's page design, as a document template.
*   The report's page design written as a document template rather than a
* painter: the piece that let test_render_pdf_table.hpp's own PDF composition
* retire.
*
*   What was left. That header held two things, a table engine and a page
* design. The table half (fills and colours for each cell, ruled cells, the
* header drawn again across page breaks) moved into DPdfCanvas::table and
* DCellFormat, where a table engine belongs. What was left was composition (a
* title block, a dark suite band for each module, a metadata block, a card for
* each test), and composition is a template: a sequence of semantic calls, not
* of rectangles.
*
*   What saying it semantically pays. The painter could only make PDF, as it
* spoke in fills and glyphs placed. The same design written as
* DDocumentRenderer calls renders as PDF (on the canvas: real bands, ruled
* tables), as HTML (bands become styled divs, tables <table>s), as Markdown,
* and as plain monospace, from one description. A band is a `heading` with a
* `background` hint; a card is a heading and a table. Each dialect honours what
* it can and drops the rest, which is the whole of the hints' contract.
*
*   The palette is data (DReportPalette), not constants baked into the drawing,
* so a caller restyles without touching the composition, and a dialect that
* cannot colour never reads it. The default is the slate palette the painter
* used, so the PDF stays plainly the same document.
*
*   What it is not: it decides no page geometry, margins or fonts, which are
* the renderer's a caller hands in (DPdfCanvasDocumentRenderer's page size and
* body style, the markup's profile and the like). The template describes the
* document; the renderer decides the medium. Its floor is DDocumentRenderer's,
* C++11, and it has no PDF dependency, so a text-only build includes it
* freely.
*
* HOW TO USE
* ----------
*     render_report_document(report, renderer);
*
* OPTIONS
* -------
*   DReportDocumentOptions, with its DReportPalette: the page design's choices.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/output/test_report_document.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  DReportPalette
    2.  DReportDocumentOptions
2.  THE COMPOSITION
    ---------------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/document/templates/document_renderer.hpp"  // DDocumentRenderer
#include "../../../../cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "./test_report_content.hpp"     // the emitters, the keys
#include "./test_report.hpp"             // DTestReport


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================


// 1.1    DReportPalette
//------------------------------------------------------------------------------
// DReportPalette
//   struct: the document's colours, as "#RRGGBB" tokens. They are data, so a
// caller restyles without touching the composition, and a dialect that cannot
// colour never reads them. Empty means no ground: a band with an empty fill
// renders as an ordinary heading.
struct DReportPalette
{
    /**
     * @brief Makes the slate palette the PDF painter used, so the composed
     *        document stays plainly the same one.
     *
     * @warning Allocates.
     */
    DReportPalette()
        : suite_band("#2F3A4A"),
          suite_text("#FFFFFF"),
          card_band ("#EEF1F5"),
          card_text ("#1B2430"),
          zebra     ("#F4F5F8")
    {}

    std::string suite_band;  // the ground behind a module's heading
    std::string suite_text;  // the type's colour on it
    std::string card_band;   // the lighter ground behind a unit's heading
    std::string card_text;   // the type's colour on it
    std::string zebra;       // the alternate rows' stripe, for a renderer
                             // that can stripe (the canvas's set_zebra; HTML
                             // by a stylesheet); not read here, but carried so
                             // one palette describes the whole document
};

// 1.2    DReportDocumentOptions
//------------------------------------------------------------------------------
// DReportDocumentOptions
//   struct: which blocks the document carries. Each is on by default; a caller
// building its own frame (a layout term giving the cover and the table of
// contents, say) turns off what it gives already.
struct DReportDocumentOptions
{
    /**
     * @brief Makes options with every block on, the default palette, and no
     *        page break before each module.
     *
     * @warning Allocates.
     */
    DReportDocumentOptions()
        : palette             (),
          title_block         (true),
          run_summary         (true),
          suite_bands         (true),
          card_bands          (true),
          module_summaries    (true),
          page_break_per_module(false)
    {}

    DReportPalette palette;                // the colours
    bool           title_block;            // the title, subtitle and author
    bool           run_summary;            // the whole run's figures
    bool           suite_bands;            // a module's heading on a ground
    bool           card_bands;             // a unit's heading on a ground
    bool           module_summaries;       // each module's figures
    bool           page_break_per_module;  // each module on a fresh page,
                                           // for a dialect with pages
};


//==============================================================================
// 2.  THE COMPOSITION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Gives the hints of a banded heading: a ground and a type colour,
     *        each dropped when the palette leaves it empty.
     *
     * @warning Allocates.
     *
     * @param[in] _fill    the ground.
     * @param[in] _text    the type's colour.
     * @param[in] _banded  whether the heading is banded.
     * @return the hints; none for a heading not banded, or with no ground.
     */
    D_NODISCARD
    inline
    DDocAttributes
    band_attrs_helper(
        const std::string& _fill,
        const std::string& _text,
        bool               _banded
    )
    {
        DDocAttributes attrs{};

        // a heading not banded (or not coloured) has no ground at all
        if ( (!_banded) ||
             (_fill.empty()) )
        {
            return attrs;
        }

        attrs.set(doc_attr_background,
                  _fill);

        // the type's colour, when there is one
        if (!_text.empty())
        {
            attrs.set(doc_attr_color,
                      _text);
        }

        return attrs;
    }

    /**
     * @brief Composes the report's title block: its title, subtitle and
     *        author, and a rule beneath.
     *
     * @warning Allocates.
     *
     * @param[in]     _report    the report.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    render_title_block_helper(
        const DTestReport& _report,
        DDocumentRenderer& _renderer
    )
    {
        _renderer.heading(std::size_t(1),
                          _report.title.empty() ? std::string("Test Report")
                                                : _report.title,
                          DDocAttributes());

        // the subtitle, when there is one
        if (!_report.subtitle.empty())
        {
            _renderer.paragraph(_report.subtitle,
                                DDocAttributes());
        }

        // the author, when there is one
        if (!_report.author.empty())
        {
            _renderer.key_value(std::string("Author"),
                                _report.author,
                                DDocAttributes());
        }

        _renderer.rule(DDocAttributes());

        return;
    }

NS_END  // internal

/**
 * @brief Composes the whole report into `_renderer`: its title block and run
 *        summary, then a banded section for each module holding a card for
 *        each unit, each card carrying its table of assertions.
 *
 * @warning Allocates.
 *
 * @param[in]     _report    the report.
 * @param[in,out] _renderer  the renderer, inside its document's frame.
 * @param[in]     _opts      which blocks, and the palette.
 *
 * It does not care which renderer: given the canvas's PDF renderer the bands
 * are filled strips and the tables ruled grids; given the HTML one the same
 * calls become styled divs and real table elements. The document's frame
 * (begin_document, end_document) is the caller's, so several documents may be
 * composed into one.
 */
inline
void
render_report_document(
    const DTestReport&            _report,
    DDocumentRenderer&            _renderer,
    const DReportDocumentOptions& _opts = DReportDocumentOptions()
)
{
    // the title block
    if (_opts.title_block)
    {
        internal::render_title_block_helper(_report,
                                            _renderer);
    }

    // the run's summary
    if (_opts.run_summary)
    {
        emit_run_summary(_report,
                         _renderer);
    }

    // a banded section for each module
    for (std::size_t m = 0; m < _report.modules.size(); ++m)
    {
        const DReportModule& module = _report.modules[m];

        // a fresh page for each suite, when asked and the dialect has pages;
        // never before the first, which would open on a blank page
        if ( (_opts.page_break_per_module) &&
             (m > std::size_t(0)) )
        {
            _renderer.page_break();
        }

        _renderer.heading(
            std::size_t(2),
            module.name,
            internal::band_attrs_helper(_opts.palette.suite_band,
                                        _opts.palette.suite_text,
                                        _opts.suite_bands));

        // the module's figures
        if (_opts.module_summaries)
        {
            emit_module_summary(module,
                                _renderer);
        }

        // a card for each unit
        for (std::size_t u = 0; u < module.units.size(); ++u)
        {
            _renderer.heading(
                std::size_t(3),
                module.units[u].name,
                internal::band_attrs_helper(_opts.palette.card_band,
                                            _opts.palette.card_text,
                                            _opts.card_bands));

            emit_unit_table(module.units[u],
                            _renderer);
        }
    }

    return;
}


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_HPP
