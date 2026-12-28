/*******************************************************************************
* djinterp [test.output]                            test_report_document_tests.h
*
* The suite of DTest's C documents: the content keys and their emitters
* (test_report_content.h), the page design (test_report_document.h), the PDF
* (test_report_pdf.h), the layout tree (test_layout.h), the layout's own
* module (test_layout_suite.h) and the packaging (test_packaging.h).
*   These hold each call to its contract: what a key binds, what an emitter
* calls, what a tree holds, what a bundle names. The bytes each renderer
* makes are held to the C++'s by the parity block of the C++ builder's
* suite, over random reports through every renderer.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_document_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
2.  TESTS
    -----
    1.  The content
    2.  The page design and the PDF
    3.  The layout tree
    4.  The packaging
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_REPORT_DOCUMENT_TESTS_H
#define DJINTERP_TESTS_C_TEST_REPORT_DOCUMENT_TESTS_H 1

// std
#include <string.h>  // strstr
// djinterp
#include "../../../../../../inc/djinterp/c/util/document/document_renderer.h"  // the plain renderer
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout.h"           // the tree
#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout_suite.h"     // the layout's module
#include "../../../../../../inc/djinterp/modules/test/c/output/test_packaging.h"        // the packaging
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_content.h"   // the content
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document.h"  // the design
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_pdf.h"       // the PDF


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================

/*
d_tests_report_doc_sample
  Builds the suite's report: titled, two modules, the first with a unit of
three checks (a pass with values, a failure with no expression, a skip) and
an empty unit, the second with one unit of a pending check; whether it was
built.
*/
bool
d_tests_report_doc_sample(
    struct dj_test_report* _report
);

/*
d_tests_report_doc_plain
  Runs `_emit` against a plain renderer between a document's begin and end,
and copies its text into `_out`; whether the emission and the copy worked.
*/
bool
d_tests_report_doc_plain(
    bool              (*_emit)(const struct dj_test_report*,
                               const struct dj_doc_renderer*),
    const struct dj_test_report* _report,
    struct dj_string*            _out
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The content
//------------------------------------------------------------------------------

bool
d_tests_test_report_document_keys(void);

bool
d_tests_test_report_document_formatting(void);

bool
d_tests_test_report_document_binding(void);

bool
d_tests_test_report_document_emitters(void);

// 2.2    The page design and the PDF
//------------------------------------------------------------------------------

bool
d_tests_test_report_document_options(void);

bool
d_tests_test_report_document_design(void);

bool
d_tests_test_report_document_pdf(void);

// 2.3    The layout tree
//------------------------------------------------------------------------------

bool
d_tests_test_report_document_tree(void);

bool
d_tests_test_report_document_metadata(void);

bool
d_tests_test_report_document_layout(void);

bool
d_tests_test_report_document_layout_suite(void);

// 2.4    The packaging
//------------------------------------------------------------------------------

bool
d_tests_test_report_document_packaging_defaults(void);

bool
d_tests_test_report_document_bundle(void);

bool
d_tests_test_report_document_emit(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------

#ifdef DTEST_SPEC_MODE

// dj_internal_tests_report_document_content_rows
//   constant: the content block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_document_content_rows[] =
{
    D_TEST_CASE(d_tests_test_report_document_keys,
                "the three keys, to the widest places; NULL buffers"),
    D_TEST_CASE(d_tests_test_report_document_formatting,
                "every status's token and style; the tally to its extremes"),
    D_TEST_CASE(d_tests_test_report_document_binding,
                "every key the report binds, and none it does not: places "
                "out of range, leading zeros, signs, overflow, tails"),
    D_TEST_CASE(d_tests_test_report_document_emitters,
                "a unit's table, a module's and the run's figures, through a "
                "plain renderer")
};

// dj_internal_tests_report_document_design_rows
//   constant: the page design's block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_document_design_rows[] =
{
    D_TEST_CASE(d_tests_test_report_document_options,
                "the defaults: every block, the slate palette, no breaks"),
    D_TEST_CASE(d_tests_test_report_document_design,
                "each block on and off; a break before every module but the "
                "first"),
    D_TEST_CASE(d_tests_test_report_document_pdf,
                "the palette's five styles and its stripe; a PDF of the run "
                "and one with a page a module")
};

// dj_internal_tests_report_document_layout_rows
//   constant: the layout tree's block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_document_layout_rows[] =
{
    D_TEST_CASE(d_tests_test_report_document_tree,
                "the frame, a section a module and one a unit, each with its "
                "key"),
    D_TEST_CASE(d_tests_test_report_document_metadata,
                "only the fields the report fills"),
    D_TEST_CASE(d_tests_test_report_document_layout,
                "the resolver's answers; the pipeline numbers each section "
                "and binds every key"),
    D_TEST_CASE(d_tests_test_report_document_layout_suite,
                "the layout's own module: three surfaces, one text; its "
                "checks all pass")
};

// dj_internal_tests_report_document_packaging_rows
//   constant: the packaging block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_document_packaging_rows[] =
{
    D_TEST_CASE(d_tests_test_report_document_packaging_defaults,
                "DTest's knobs over the library's; the container's name"),
    D_TEST_CASE(d_tests_test_report_document_bundle,
                "each document under its name and its format's extension"),
    D_TEST_CASE(d_tests_test_report_document_emit,
                "loose, compressed and in a container, to a buffer and to "
                "disk")
};

// dj_internal_tests_test_report_document_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec
dj_internal_tests_test_report_document_blocks[] =
{
    { "content",
      "the content keys, their formatting and their emitters",
      dj_internal_tests_report_document_content_rows,
      sizeof(dj_internal_tests_report_document_content_rows) /
          sizeof(dj_internal_tests_report_document_content_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "design",
      "the page design and the PDF",
      dj_internal_tests_report_document_design_rows,
      sizeof(dj_internal_tests_report_document_design_rows) /
          sizeof(dj_internal_tests_report_document_design_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "layout",
      "the report as a layout tree, through the interpreter",
      dj_internal_tests_report_document_layout_rows,
      sizeof(dj_internal_tests_report_document_layout_rows) /
          sizeof(dj_internal_tests_report_document_layout_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "packaging",
      "the packaging's defaults, the bundle and the emitters",
      dj_internal_tests_report_document_packaging_rows,
      sizeof(dj_internal_tests_report_document_packaging_rows) /
          sizeof(dj_internal_tests_report_document_packaging_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// dj_internal_tests_test_report_document_module
//   constant: the suite.
static const struct dj_test_module_spec
dj_internal_tests_test_report_document_module =
{
    "test_report_document",
    "test.output: DTest's C documents",
    dj_internal_tests_test_report_document_blocks,
    sizeof(dj_internal_tests_test_report_document_blocks) /
        sizeof(dj_internal_tests_test_report_document_blocks[0]),
    NULL,
    NULL,
    NULL
};

// d_tests_test_report_document_spec
//   function: the suite's module spec, for the runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_report_document_spec(void)
{
    return &dj_internal_tests_test_report_document_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_REPORT_DOCUMENT_TESTS_H
