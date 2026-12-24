/*******************************************************************************
* djinterp [test.output]                                           test_layout.c
*
* A finished report as a layout tree, for C: test_layout.h's fold, metadata,
* resolver and pipeline, each the C++'s test_layout.hpp call for call.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout.h"  // corresponding header
// std
#include <string.h>  // memset
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/document/layout/layout_interpret.h"  // d_layout_render_document
#include "../../../../../../inc/djinterp/c/util/document/report_dialect.h"  // the report's constructs
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_content.h"  // the keys
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../../../inc/djinterp/c/util/document/document_renderer.h"  // dj_doc_renderer
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/c/util/document/layout/layout.h"  // dj_layout_atom
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // dj_test_report
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Adds one module's section: its figures, then a section for each
 *        unit holding its table.
 *
 * @param[in,out] _root    the tree's root.
 * @param[in]     _module  the module.
 * @param[in]     _m       its place.
 * @return `false` when memory could not be had.
 */
static
bool
d_internal_test_layout_module(
    struct dj_layout_node*              _root,
    const struct dj_test_report_module* _module,
    size_t                              _m
)
{
    struct dj_layout_node* section                         = NULL;
    struct dj_layout_node* unit                            = NULL;
    char                   key[D_TEST_REPORT_KEY_CAPACITY] = {0};
    size_t                 u                               = 0;

    section = d_report_add_section(_root,
                                   d_test_report_text(&_module->name));

    // the module's own figures lead its section
    if ( (section == NULL) ||
         (d_report_add_content(
              section,
              d_test_report_key_module_summary(_m,
                                               key)) == NULL) )
    {
        return false;
    }

    // each unit: its table of assertions is its whole body
    for (u = 0; u < _module->unit_count; ++u)
    {
        unit =
            d_report_add_section(section,
                                 d_test_report_text(&_module->units[u].name));

        // its section, holding its table
        if ( (unit == NULL) ||
             (d_report_add_content(unit,
                                   d_test_report_key_unit(_m,
                                                          u,
                                                          key)) == NULL) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Adds the tree's frame: the cover, of the subtitle and the author,
 *        then a table of contents, each on a page of its own, then the
 *        run's figures as a numbered section of their own.
 *
 * @param[in,out] _root    the tree's root.
 * @param[in]     _report  the report.
 * @return `false` when memory could not be had.
 */
static
bool
d_internal_test_layout_frame(
    struct dj_layout_node*       _root,
    const struct dj_test_report* _report
)
{
    struct dj_doc_attributes fields  = D_DOC_ATTRIBUTES_INIT;
    struct dj_layout_node*   summary = NULL;
    bool                     ok      = true;

    // the cover's fields, each given even when empty, as the C++'s are
    ok = (d_doc_attributes_set(&fields,
                               "subtitle",
                               d_test_report_text(&_report->subtitle)) != 0);
    ok = (ok)  &&
         (d_doc_attributes_set(&fields,
                               "author",
                               d_test_report_text(&_report->author)) !=
          0);
    ok = (ok)  &&
         (d_report_add_cover(_root,
                             &fields) != NULL);
    ok = (ok)  &&
         (d_report_add_clearpage(_root) != NULL);
    ok = (ok)  &&
         (d_report_add_toc(_root) != NULL);
    ok = (ok)  &&
         (d_report_add_clearpage(_root) != NULL);

    d_doc_attributes_free(&fields);

    // the run's figures
    if (ok)
    {
        summary = d_report_add_section(_root,
                                       "Summary");
        ok      = (summary != NULL) &&
                  (d_report_add_content(summary,
                                        d_test_report_key_run_summary()) !=
                   NULL);
    }

    return ok;
}


//==============================================================================
// 2.  THE TREE
//==============================================================================

/*
d_test_report_to_layout
  Folds the report into the document's tree.
*/
bool
d_test_report_to_layout(
    const struct dj_test_report* _report,
    struct dj_layout_node*       _out
)
{
    size_t m  = 0;
    bool   ok = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_out == NULL) )
    {
        return false;
    }

    // the root
    if (d_report_body_init(_out) == 0)
    {
        return false;
    }

    ok = d_internal_test_layout_frame(_out,
                                      _report);

    // a section for each module, holding a section for each unit
    for (m = 0;
         ( (ok) &&
           (m < _report->module_count) );
         ++m)
    {
        ok = d_internal_test_layout_module(_out,
                                           &_report->modules[m],
                                           m);
    }

    // a tree half made holds nothing
    if (!ok)
    {
        d_layout_node_free(_out);
        memset(_out,
               0,
               sizeof(*_out));
    }

    return ok;
}


//==============================================================================
// 3.  THE METADATA
//==============================================================================

/*
d_test_report_metadata
  Fills the flat bag metadata references resolve against.
*/
bool
d_test_report_metadata(
    const struct dj_test_report* _report,
    struct dj_doc_attributes*    _bag
)
{
    bool ok = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_bag == NULL) )
    {
        return false;
    }

    // the title, when there is one
    if (_report->title.size != 0u)
    {
        ok = (d_doc_attributes_set(_bag,
                                   "title",
                                   d_test_report_text(&_report->title)) != 0);
    }

    // the subtitle, when there is one
    if ( (ok) &&
         (_report->subtitle.size != 0u) )
    {
        ok = (d_doc_attributes_set(_bag,
                                   "subtitle",
                                   d_test_report_text(&_report->subtitle)) !=
              0);
    }

    // the author, when there is one
    if ( (ok) &&
         (_report->author.size != 0u) )
    {
        ok = (d_doc_attributes_set(_bag,
                                   "author",
                                   d_test_report_text(&_report->author)) != 0);
    }

    return ok;
}


//==============================================================================
// 4.  THE RESOLVER
//==============================================================================

/*
d_test_report_layout_resolve
  A dj_layout_resolve_fn over a report.
*/
int32_t
d_test_report_layout_resolve(
    void*                         _report,
    const struct dj_layout_atom*  _ref,
    const struct dj_doc_renderer* _renderer,
    int32_t*                      _found
)
{
    bool found = false;
    bool ok    = false;

    // nothing found, until it is
    if (_found != NULL)
    {
        *_found = 0;
    }

    // parameter validation
    if ( (_report == NULL)  ||
         (_ref == NULL)     ||
         (_ref->text == NULL) )
    {
        return 0;
    }

    ok = d_test_report_resolve_content((const struct dj_test_report*)_report,
                                       _ref->text,
                                       _renderer,
                                       &found);

    // the interpreter makes a name not bound a graceful hole
    if ( (_found != NULL) &&
         (found) )
    {
        *_found = 1;
    }

    return ok ? 1 : 0;
}


//==============================================================================
// 5.  RENDERING
//==============================================================================

/*
d_test_report_render_layout
  The whole pipeline for one report.
*/
bool
d_test_report_render_layout(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    struct dj_layout_node    tree     = {0};
    struct dj_doc_attributes metadata = D_DOC_ATTRIBUTES_INIT;
    bool                     ok       = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_renderer == NULL) )
    {
        return false;
    }

    ok = d_test_report_to_layout(_report,
                                 &tree);
    ok = (ok)  &&
         d_test_report_metadata(_report,
                                &metadata);
    ok = (ok)  &&
         (d_layout_render_document(&tree,
                                   d_report_signature(),
                                   &d_test_report_layout_resolve,
                                   (void*)_report,
                                   &metadata,
                                   _renderer) != 0);

    d_doc_attributes_free(&metadata);
    d_layout_node_free(&tree);

    return ok;
}
