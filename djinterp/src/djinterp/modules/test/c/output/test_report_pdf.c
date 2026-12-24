/*******************************************************************************
* djinterp [test.output]                                       test_report_pdf.c
*
* A finished report, as a PDF, for C: test_report_pdf.h's palette and entry
* points, call for call the C++'s test_report_pdf.hpp.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report_pdf.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_pdf.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/text/text_align.h"       // D_TEXT_ALIGN_CENTER
#include "../../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // d_pdf_color_rgb
#include "../../../../../../inc/djinterp/c/util/document/document_renderer.h"  // dj_doc_renderer
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/c/util/pdf/pdf_canvas_document_renderer.h"  // dj_pdf_canvas_document_renderer
#include "../../../../../../inc/djinterp/c/util/pdf/pdf_canvas_options.h"  // dj_pdf_canvas_style
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // dj_test_report
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document.h"  // d_test_report_render_document
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document_options.h"  // dj_test_report_document_options
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Registers one verdict's style: the canvas's default, in a colour,
 *        centred in its cell as a chip.
 *
 * @param[in,out] _pdf    the renderer.
 * @param[in]     _name   the style's name.
 * @param[in]     _red    red, 0 to 1.
 * @param[in]     _green  green, 0 to 1.
 * @param[in]     _blue   blue, 0 to 1.
 * @return `false` when memory could not be had.
 */
static
bool
d_internal_test_report_pdf_verdict(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _name,
    double                                  _red,
    double                                  _green,
    double                                  _blue
)
{
    struct dj_pdf_canvas_style style = d_pdf_canvas_style_init();

    style.color = d_pdf_color_rgb(_red,
                                  _green,
                                  _blue);
    style.align = (int32_t)D_TEXT_ALIGN_CENTER;

    return (d_pdf_canvas_document_renderer_register_style(_pdf,
                                                          _name,
                                                          &style) != 0);
}


//==============================================================================
// 2.  THE PALETTE
//==============================================================================

/*
d_test_report_apply_pdf_palette
  Registers the verdicts' styles and the rows' stripe.
*/
bool
d_test_report_apply_pdf_palette(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    bool ok = true;

    // parameter validation
    if (_pdf == NULL)
    {
        return false;
    }

    ok = d_internal_test_report_pdf_verdict(_pdf,
                                            "verdict.pass",
                                            0.00,
                                            0.50,
                                            0.15);
    ok = (ok)  &&
         d_internal_test_report_pdf_verdict(_pdf,
                                            "verdict.fail",
                                            0.80,
                                            0.05,
                                            0.05);
    ok = (ok)  &&
         d_internal_test_report_pdf_verdict(_pdf,
                                            "verdict.skip",
                                            0.45,
                                            0.45,
                                            0.45);
    ok = (ok)  &&
         d_internal_test_report_pdf_verdict(_pdf,
                                            "verdict.pend",
                                            0.35,
                                            0.35,
                                            0.55);
    ok = (ok)  &&
         d_internal_test_report_pdf_verdict(_pdf,
                                            "verdict.error",
                                            0.60,
                                            0.30,
                                            0.00);

    // the stripe, 244, 245 and 248 of 255, as the C++'s from_rgb255 makes it
    d_pdf_canvas_document_renderer_set_zebra(
        _pdf,
        d_pdf_color_rgb((double)244 / 255.0,
                        (double)245 / 255.0,
                        (double)248 / 255.0));

    return ok;
}


//==============================================================================
// 3.  THE ENTRY POINTS
//==============================================================================

/*
d_test_report_render_pdf_table
  Appends `_report` as a PDF.
*/
bool
d_test_report_render_pdf_table(
    const struct dj_test_report*                  _report,
    const struct dj_test_report_document_options* _options,
    struct dj_string*                             _out
)
{
    struct dj_pdf_canvas_document_renderer pdf      = {0};
    struct dj_doc_renderer                 renderer = {0};
    bool                                   ok       = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_out == NULL) )
    {
        return false;
    }

    // the C++'s default renderer: Letter, the writer's knobs
    if (d_pdf_canvas_document_renderer_init(
            &pdf,
            &renderer,
            d_pdf_page_size((int32_t)D_PDF_PAGE_LETTER),
            NULL) == 0)
    {
        return false;
    }

    ok = d_test_report_apply_pdf_palette(&pdf);
    ok = (ok)  &&
         (d_doc_render_begin_document(&renderer,
                                      NULL) != 0);
    ok = (ok)  &&
         d_test_report_render_document(_report,
                                       &renderer,
                                       _options);
    ok = (ok)  &&
         (d_doc_render_end_document(&renderer) != 0);
    ok = (ok)  &&
         (d_pdf_canvas_document_renderer_to_bytes(&pdf,
                                                  _out) != 0);

    d_pdf_canvas_document_renderer_free(&pdf);

    return ok;
}

/*
d_test_report_render_pdf
  Appends `_report` as a PDF with a page for each suite.
*/
bool
d_test_report_render_pdf(
    const struct dj_test_report* _report,
    struct dj_string*            _out
)
{
    struct dj_test_report_document_options options = {0};

    d_test_report_document_options_init(&options);

    options.page_break_per_module = true;

    return d_test_report_render_pdf_table(_report,
                                          &options,
                                          _out);
}
