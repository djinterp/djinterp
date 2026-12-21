/*******************************************************************************
* djinterp [test.output]                                           test_layout.h
*
* A finished report as a layout tree, rendered by the interpreter, for C.
*   The C face of test_layout.hpp: the structural half of the report's
* layout-driven render. It folds a finished struct dj_test_report into a
* tree of the report dialect (report_dialect.h) and hands it to the layout
* interpreter (layout_interpret.h), which numbers it, gathers its outline
* and emits it through a struct dj_doc_renderer. A parity block of the C++
* suite holds it to the C++, byte for byte through each renderer.
*
*   DTest defines no new constructs. The mapping:
*
*     the report  -> body { cover, clearpage, toc, clearpage, sections... }
*     a module    -> section(module name) { content(summary), units }
*     a unit      -> section(unit name)   { content(assertion table) }
*     a check     -> a row of that table  (test_report_content.h)
*
* Modules number 1, 2, 3 and their units 1.1, 1.2, from the interpreter's
* passes. Content is resolved late, by name: the tree carries keys, and
* d_test_report_layout_resolve binds them against the report as it renders.
* The report is borrowed by that resolver, so it must outlive the render.
*
* HOW TO USE
* ----------
*     d_test_report_render_layout(&report, &renderer);
*
*   Or build the tree with d_test_report_to_layout and render one of the
* caller's own through d_layout_render_document, with
* d_test_report_layout_resolve and the report as its resolver.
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
* path:      /inc/djinterp/modules/test/c/output/test_layout.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TREE
    --------
2.  THE METADATA
    ------------
3.  THE RESOLVER
    ------------
4.  RENDERING
    ---------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_H
#define DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_H 1

// djinterp
#include "../../../../c/djinterp.h"                            // framework root
#include "../../../../c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../c/util/document/document_renderer.h"    // dj_doc_renderer
#include "../../../../c/util/document/layout/layout.h"        // dj_layout_node
#include "./test_report.h"                                    // dj_test_report
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TREE
//==============================================================================

/**
 * @brief Folds the report into the document's tree: structure only; every
 *        piece of text that is content rather than structure leaves as a
 *        named body reference, resolved later.
 *
 * @warning Allocates.
 *
 * @param[in]  _report  the report.
 * @param[out] _out     the tree; the caller frees it with
 *                      d_layout_node_free.
 * @return `false` when a pointer is `NULL` or memory could not be had, in
 *         which case `_out` holds nothing.
 */
bool
d_test_report_to_layout(
    const struct dj_test_report* _report,
    struct dj_layout_node*       _out
);


//==============================================================================
// 2.  THE METADATA
//==============================================================================

/**
 * @brief Fills the flat bag metadata references resolve against, and the
 *        cover reads its title, subtitle and author from. A field of the
 *        report with nothing in it is not bound.
 *
 * @warning Allocates.
 *
 * @param[in]     _report  the report.
 * @param[in,out] _bag     the bag, added to.
 * @return `false` when a pointer is `NULL` or memory could not be had.
 */
bool
d_test_report_metadata(
    const struct dj_test_report* _report,
    struct dj_doc_attributes*    _bag
);


//==============================================================================
// 3.  THE RESOLVER
//==============================================================================

/**
 * @brief A dj_layout_resolve_fn over a report: renders the content a body
 *        reference names, through test_report_content.h.
 *
 * @warning Allocates.
 *
 * @param[in]  _report    the report, a `const struct dj_test_report*`.
 * @param[in]  _ref       the body reference.
 * @param[in]  _renderer  the renderer.
 * @param[out] _found     1 when the report binds the name, else 0.
 * @return 1, or 0 when a pointer is `NULL` or the emission failed.
 */
int32_t
d_test_report_layout_resolve(
    void*                         _report,
    const struct dj_layout_atom*  _ref,
    const struct dj_doc_renderer* _renderer,
    int32_t*                      _found
);


//==============================================================================
// 4.  RENDERING
//==============================================================================

/**
 * @brief The whole pipeline for one report: fold it to a tree, bind its
 *        content, and drive `_renderer` through the interpreter (number,
 *        outline, emit), between the document's begin and end.
 *
 * @warning Allocates.
 *
 * @param[in] _report    the report.
 * @param[in] _renderer  the renderer.
 * @return `false` when a pointer is `NULL`, memory could not be had, or a
 *         call failed.
 */
bool
d_test_report_render_layout(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_LAYOUT_H
