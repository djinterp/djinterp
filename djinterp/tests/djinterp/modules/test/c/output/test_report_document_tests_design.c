/*******************************************************************************
* djinterp [test.output]                     test_report_document_tests_design.c
*
* The page design's block of test_report_document_tests.h: the options'
* defaults, each block on and off through a plain renderer, the PDF's palette,
* and the PDF entry points.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_document_tests_design.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_document_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcmp, strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // d_pdf_page_size


//==============================================================================
// 1.  HELPERS
//==============================================================================

// dj_internal_tests_report_doc_options_now
//   the options the next design emitter composes with.
static struct dj_test_report_document_options
dj_internal_tests_report_doc_options_now;

/*
d_internal_tests_report_doc_design
  Composes the whole report with the options set above.
*/
static bool
d_internal_tests_report_doc_design(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    return d_test_report_render_document(
               _report,
               _renderer,
               &dj_internal_tests_report_doc_options_now);
}

/*
d_internal_tests_report_doc_count
  How many times `_needle` is in `_text`.
*/
static size_t
d_internal_tests_report_doc_count(
    const char* _text,
    const char* _needle
)
{
    size_t      count = 0;
    const char* at    = _text;

    while ( (at = strstr(at,
                         _needle)) != NULL )
    {
        ++count;
        at += strlen(_needle);
    }

    return count;
}

/*
d_internal_tests_report_doc_is_pdf
  Whether `_bytes` look like a whole PDF: its header and its end.
*/
static bool
d_internal_tests_report_doc_is_pdf(
    const struct dj_string* _bytes
)
{
    return ( (_bytes->size > 16u)  &&
             (memcmp(_bytes->text,
                     "%PDF-",
                     5u) == 0)     &&
             (strstr(_bytes->text + _bytes->size - 8u,
                     "%%EOF") != NULL) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_test_report_document_options
  The defaults: every block on, no break before each module, and the slate
palette the C++ has. NULL is ignored.
*/
bool
d_tests_test_report_document_options(void)
{
    struct dj_test_report_document_options o;

    d_test_report_document_options_init(&o);

    D_TEST_REQUIRE(o.title_block);
    D_TEST_REQUIRE(o.run_summary);
    D_TEST_REQUIRE(o.suite_bands);
    D_TEST_REQUIRE(o.card_bands);
    D_TEST_REQUIRE(o.module_summaries);
    D_TEST_REQUIRE(!o.page_break_per_module);
    D_TEST_REQUIRE(strcmp(o.palette.suite_band,
                          "#2F3A4A") == 0);
    D_TEST_REQUIRE(strcmp(o.palette.suite_text,
                          "#FFFFFF") == 0);
    D_TEST_REQUIRE(strcmp(o.palette.card_band,
                          "#EEF1F5") == 0);
    D_TEST_REQUIRE(strcmp(o.palette.card_text,
                          "#1B2430") == 0);
    D_TEST_REQUIRE(strcmp(o.palette.zebra,
                          "#F4F5F8") == 0);

    d_test_report_document_options_init(NULL);

    return true;
}

/*
d_tests_test_report_document_design
  The defaults hold the title, the author, the run's figures, each module
and each unit; with every block off, only the modules' and units' headings
and tables are left; a page break goes before every module but the first;
NULL options are the defaults; NULL arguments are refused.
*/
bool
d_tests_test_report_document_design(void)
{
    struct dj_test_report report;
    struct dj_string      full = { 0u, NULL, 0u };
    struct dj_string      bare = { 0u, NULL, 0u };
    struct dj_string      text = { 0u, NULL, 0u };

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));

    // every block
    d_test_report_document_options_init(
        &dj_internal_tests_report_doc_options_now);
    D_TEST_REQUIRE(d_tests_report_doc_plain(&d_internal_tests_report_doc_design,
                                            &report,
                                            &full));
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "Nightly") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "the build") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "Verdict") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "the first module") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "later") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&full),
                          "ready()") != NULL);
    D_TEST_REQUIRE(strchr(d_test_report_text(&full),
                          '\f') == NULL);

    // none of the blocks
    dj_internal_tests_report_doc_options_now.title_block      = false;
    dj_internal_tests_report_doc_options_now.run_summary      = false;
    dj_internal_tests_report_doc_options_now.suite_bands      = false;
    dj_internal_tests_report_doc_options_now.card_bands       = false;
    dj_internal_tests_report_doc_options_now.module_summaries = false;
    D_TEST_REQUIRE(d_tests_report_doc_plain(&d_internal_tests_report_doc_design,
                                            &report,
                                            &bare));
    D_TEST_REQUIRE(strstr(d_test_report_text(&bare),
                          "Nightly") == NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&bare),
                          "Verdict") == NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&bare),
                          "the first module") == NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&bare),
                          "alpha") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&bare),
                          "1 + 1 == 2") != NULL);
    D_TEST_REQUIRE(bare.size < full.size);

    // a break before the second module, and none before the first
    d_test_report_document_options_init(
        &dj_internal_tests_report_doc_options_now);
    dj_internal_tests_report_doc_options_now.page_break_per_module = true;
    D_TEST_REQUIRE(d_tests_report_doc_plain(&d_internal_tests_report_doc_design,
                                            &report,
                                            &text));
    D_TEST_REQUIRE(d_internal_tests_report_doc_count(d_test_report_text(&text),
                                                     "\f") == 1u);
    D_TEST_REQUIRE(strchr(d_test_report_text(&text),
                          '\f') < strstr(d_test_report_text(&text),
                                         "beta"));
    D_TEST_REQUIRE(strchr(d_test_report_text(&text),
                          '\f') > strstr(d_test_report_text(&text),
                                         "alpha"));

    // NULL arguments
    D_TEST_REQUIRE(!d_test_report_render_document(NULL,
                                                  NULL,
                                                  NULL));

    d_string_free_contents(&text);
    d_string_free_contents(&bare);
    d_string_free_contents(&full);
    d_test_report_free(&report);

    return true;
}

/*
d_tests_test_report_document_pdf
  The palette registers the five verdicts' styles and turns the stripe on;
the sample's whole run is a PDF of one page, and with a page a module, of
two; each is appended to what the string held. NULLs are refused.
*/
bool
d_tests_test_report_document_pdf(void)
{
    struct dj_test_report                  report;
    struct dj_pdf_canvas_document_renderer pdf;
    struct dj_doc_renderer                 renderer;
    struct dj_string                       whole  = { 0u, NULL, 0u };
    struct dj_string                       paged  = { 0u, NULL, 0u };
    struct dj_string                       joined = { 0u, NULL, 0u };

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));

    // the palette
    D_TEST_REQUIRE(d_pdf_canvas_document_renderer_init(
                       &pdf,
                       &renderer,
                       d_pdf_page_size((int32_t)D_PDF_PAGE_LETTER),
                       NULL) != 0);
    D_TEST_REQUIRE(d_test_report_apply_pdf_palette(&pdf));
    D_TEST_REQUIRE(pdf.style_count == 5u);
    D_TEST_REQUIRE(pdf.zebra != 0);
    D_TEST_REQUIRE(!d_test_report_apply_pdf_palette(NULL));
    d_pdf_canvas_document_renderer_free(&pdf);

    // the whole run, and a page a module
    D_TEST_REQUIRE(d_test_report_render_pdf_table(&report,
                                                  NULL,
                                                  &whole));
    D_TEST_REQUIRE(d_internal_tests_report_doc_is_pdf(&whole));
    D_TEST_REQUIRE(d_test_report_render_pdf(&report,
                                            &paged));
    D_TEST_REQUIRE(d_internal_tests_report_doc_is_pdf(&paged));
    D_TEST_REQUIRE(strstr(whole.text,
                          "/Count 1 >>") != NULL);
    D_TEST_REQUIRE(strstr(paged.text,
                          "/Count 2 >>") != NULL);

    // appended, not replaced
    D_TEST_REQUIRE(d_string_assign_cstr(&joined,
                                        "lead"));
    D_TEST_REQUIRE(d_test_report_render_pdf_table(&report,
                                                  NULL,
                                                  &joined));
    D_TEST_REQUIRE(memcmp(joined.text,
                          "lead%PDF-",
                          9u) == 0);

    // NULLs
    D_TEST_REQUIRE(!d_test_report_render_pdf_table(NULL,
                                                   NULL,
                                                   &whole));
    D_TEST_REQUIRE(!d_test_report_render_pdf_table(&report,
                                                   NULL,
                                                   NULL));
    D_TEST_REQUIRE(!d_test_report_render_pdf(&report,
                                             NULL));

    d_string_free_contents(&joined);
    d_string_free_contents(&paged);
    d_string_free_contents(&whole);
    d_test_report_free(&report);

    return true;
}
