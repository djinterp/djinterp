/*******************************************************************************
* djinterp [test.output]                                     test_layout_suite.h
*
* The layout subframework's own test module, for C.
*   The C face of test_layout_suite.hpp: the C layout's tests, as a module a
* C runner registers on its report builder, so a C-only build reports on the
* layout as a C++ build does.
*   What it covers. Three surfaces, one term: the dialect's builders
* (report_dialect.h), the cursor (report_surfaces.h) and the text
* (layout_parse.h, under d_report_grammar) each build the same document, and
* all three render alike. The C++ has a fourth, its aggregate spec, which has
* no C form: in C the spec and the term are one tree. And the interpreter's
* four passes end to end: d_test_layout_demo_render numbers, outlines, emits
* and runs a document whose output must hold the generated contents, a
* section of depth two numbered 1.1, the cover's fields and a rendered table.
*
* HOW TO USE
* ----------
*   A runner registers the module on its builder:
*
*     d_test_register_layout_tests(&rb);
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_layout_suite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ONE DOCUMENT, THREE WAYS
    ------------------------
    1.  d_test_layout_dsl_source
    2.  d_test_layout_build_via_builders
    3.  d_test_layout_build_via_cursor
    4.  d_test_layout_build_via_text
    5.  d_test_layout_surfaces_equivalent
2.  THE WORKED EXAMPLE
    ------------------
3.  THE MODULE
    ----------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_SUITE_H
#define DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_SUITE_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../../../../c/dstring.h"   // dj_string
#include "../../../../c/util/document/layout/layout.h"  // dj_layout_node
#include "./test_report_runner.h"    // dj_test_report_builder


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ONE DOCUMENT, THREE WAYS
//==============================================================================

// 1.1    d_test_layout_dsl_source
//------------------------------------------------------------------------------
/**
 * @brief Gives the document as the layout language spells it, for the text
 *        surface: the C++'s report_dsl_source, character for character.
 *
 * @return the text, which lasts the program.
 */
const char*
d_test_layout_dsl_source(
    void
);

// 1.2    d_test_layout_build_via_builders
//------------------------------------------------------------------------------
/**
 * @brief Builds the document with the dialect's builders, nesting by hand.
 *
 * @warning Allocates.
 *
 * @param[out] _out  the tree; the caller frees it with d_layout_node_free.
 * @return `false`, with nothing in `_out`, when `_out` is `NULL` or memory
 *         could not be had.
 */
bool
d_test_layout_build_via_builders(
    struct dj_layout_node* _out
);

// 1.3    d_test_layout_build_via_cursor
//------------------------------------------------------------------------------
/**
 * @brief Builds the document in document order, with the cursor.
 *
 * @warning Allocates.
 *
 * @param[out] _out  the tree; the caller frees it with d_layout_node_free.
 * @return as d_test_layout_build_via_builders.
 */
bool
d_test_layout_build_via_cursor(
    struct dj_layout_node* _out
);

// 1.4    d_test_layout_build_via_text
//------------------------------------------------------------------------------
/**
 * @brief Builds the document by reading d_test_layout_dsl_source under the
 *        report's grammar.
 *
 * @warning Allocates.
 *
 * @param[out] _out  the tree; the caller frees it with d_layout_node_free.
 * @return as d_test_layout_build_via_builders; `false` too when the text did
 *         not parse.
 */
bool
d_test_layout_build_via_text(
    struct dj_layout_node* _out
);

// 1.5    d_test_layout_surfaces_equivalent
//------------------------------------------------------------------------------
/**
 * @brief Builds the document three ways, renders each through the same
 *        pipeline, and says whether all three agree: the proof that the
 *        surfaces are front ends over one term.
 *
 * @warning Allocates.
 *
 * @return `true` when each was built and rendered, and they agree.
 */
bool
d_test_layout_surfaces_equivalent(
    void
);


//==============================================================================
// 2.  THE WORKED EXAMPLE
//==============================================================================

/**
 * @brief Builds the document with the dialect's builders, resolves its
 *        content by name, and renders it to plain text: the whole pipeline
 *        (build, number, outline, emit, run) in one example that stands
 *        alone.
 *
 * @warning Allocates.
 *
 * @param[out] _out  the text, replacing what it held.
 * @return `false` when `_out` is `NULL`, memory could not be had, or a step
 *         failed.
 */
bool
d_test_layout_demo_render(
    struct dj_string* _out
);


//==============================================================================
// 3.  THE MODULE
//==============================================================================

/**
 * @brief Records the layout subframework's checks on `_builder`, as a
 *        module of their own beside a runner's others: "surfaces", that the
 *        three front ends build one term, and "interpreter", the four passes
 *        end to end.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 */
void
d_test_register_layout_tests(
    struct dj_test_report_builder* _builder
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_SUITE_H
