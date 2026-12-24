/*******************************************************************************
* djinterp [test.output]                                     test_layout_suite.c
*
* The layout subframework's own test module, for C: test_layout_suite.h's
* three surfaces, its worked example and its module, each the C++'s
* test_layout_suite.hpp where C has the piece.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_layout_suite.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout_suite.h"  // corresponding header
// std
#include <string.h>  // memset, strcmp, strlen, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../../../inc/djinterp/c/util/document/document_renderer.h"  // the plain renderer
#include "../../../../../../inc/djinterp/c/util/document/layout/layout_build.h"  // dj_layout_cursor
#include "../../../../../../inc/djinterp/c/util/document/layout/layout_interpret.h"  // d_layout_render_document
#include "../../../../../../inc/djinterp/c/util/document/layout/layout_parse.h"  // d_layout_parse_z
#include "../../../../../../inc/djinterp/c/util/document/report_dialect.h"  // d_report_add_*
#include "../../../../../../inc/djinterp/c/util/document/report_surfaces.h"  // d_report_cursor_*
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/c/util/document/layout/layout.h"  // dj_layout_atom
#include "../../../../../../inc/djinterp/modules/test/c/test_common.h"  // dj_test_uint
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_runner.h"  // dj_test_report_builder
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

// dj_internal_test_layout_text
//   struct: what a resolver writes for one key: a paragraph.
struct dj_internal_test_layout_text
{
    const char* key;   // the key
    const char* text;  // its paragraph
};

/**
 * @brief Emits the paragraph a table of keys gives a reference, or nothing.
 *
 * @param[in]  _texts     the table, ended by a NULL key.
 * @param[in]  _ref       the reference.
 * @param[in]  _renderer  the renderer.
 * @param[out] _found     1 when the key is in the table, else 0.
 * @return 1, or 0 when the paragraph failed.
 */
static
int32_t
d_internal_test_layout_paragraph(
    const struct dj_internal_test_layout_text* _texts,
    const struct dj_layout_atom*               _ref,
    const struct dj_doc_renderer*              _renderer,
    int32_t*                                   _found
)
{
    size_t i = 0;

    *_found = 0;

    // the key, when the table has it
    for (i = 0; _texts[i].key != NULL; ++i)
    {
        // not this one
        if (strcmp(_texts[i].key,
                   _ref->text) != 0)
        {
            continue;
        }

        *_found = 1;

        return d_doc_render_paragraph(_renderer,
                                      _texts[i].text,
                                      strlen(_texts[i].text),
                                      NULL);
    }

    return 1;
}

/**
 * @brief The resolver the three surfaces share, so only their building
 *        differs: a paragraph for each of the three keys.
 *
 * @param[in]  _context   unused.
 * @param[in]  _ref       the reference.
 * @param[in]  _renderer  the renderer.
 * @param[out] _found     whether the key is bound.
 * @return 1, or 0 when the paragraph failed.
 */
static
int32_t
d_internal_test_layout_shared_resolve(
    void*                         _context,
    const struct dj_layout_atom*  _ref,
    const struct dj_doc_renderer* _renderer,
    int32_t*                      _found
)
{
    static const struct dj_internal_test_layout_text texts[] =
    {
        { "intro.body",       "intro prose"      },
        { "intro.motivation", "motivation prose" },
        { "results.table",    "<table>"          },
        { NULL,               NULL               }
    };

    (void)_context;

    return d_internal_test_layout_paragraph(texts,
                                            _ref,
                                            _renderer,
                                            _found);
}

/**
 * @brief The worked example's resolver: two paragraphs, and a table of one
 *        row for the results.
 *
 * @param[in]  _context   unused.
 * @param[in]  _ref       the reference.
 * @param[in]  _renderer  the renderer.
 * @param[out] _found     whether the key is bound.
 * @return 1, or 0 when a call failed.
 */
static
int32_t
d_internal_test_layout_demo_resolve(
    void*                         _context,
    const struct dj_layout_atom*  _ref,
    const struct dj_doc_renderer* _renderer,
    int32_t*                      _found
)
{
    static const struct dj_internal_test_layout_text texts[] =
    {
        { "intro.body",
          "djinterp expresses document structure as data." },
        { "intro.motivation",
          "One term, many surfaces, many render targets." },
        { NULL, NULL }
    };
    int32_t ok = 1;

    (void)_context;

    // the results' table
    if (strcmp(_ref->text,
               "results.table") == 0)
    {
        *_found = 1;

        ok = d_doc_render_begin_table(_renderer,
                                      NULL);
        ok = (ok)  &&
             d_doc_render_table_column(_renderer,
                                       "Metric",
                                       6u,
                                       NULL);
        ok = (ok)  &&
             d_doc_render_table_column(_renderer,
                                       "Value",
                                       5u,
                                       NULL);
        ok = (ok)  &&
             d_doc_render_begin_row(_renderer,
                                    NULL);
        ok = (ok)  &&
             d_doc_render_cell(_renderer,
                               "Assertions",
                               10u,
                               NULL);
        ok = (ok)  &&
             d_doc_render_cell(_renderer,
                               "412/412",
                               7u,
                               NULL);
        ok = (ok)  &&
             d_doc_render_end_row(_renderer);
        ok = (ok)  &&
             d_doc_render_end_table(_renderer);

        return (ok != 0) ? 1 : 0;
    }

    return d_internal_test_layout_paragraph(texts,
                                            _ref,
                                            _renderer,
                                            _found);
}

/**
 * @brief Renders a tree through the report's signature to plain text, with
 *        the title "djinterp" as its metadata.
 *
 * @warning Allocates.
 *
 * @param[in]  _tree     the tree.
 * @param[in]  _resolve  the content resolver.
 * @param[out] _out      the text, replacing what it held.
 * @return `false` when memory could not be had or a call failed.
 */
static
bool
d_internal_test_layout_render(
    const struct dj_layout_node* _tree,
    dj_layout_resolve_fn         _resolve,
    struct dj_string*            _out
)
{
    struct dj_doc_attributes     meta     = D_DOC_ATTRIBUTES_INIT;
    struct dj_doc_plain_renderer plain    = {0};
    struct dj_doc_renderer       renderer = {0};
    const char*                  text     = NULL;
    size_t                       length   = 0;
    bool                         ok       = true;

    ok = (d_doc_attributes_set(&meta,
                               "title",
                               "djinterp") != 0);
    ok = (ok)  &&
         (d_doc_plain_renderer_init(&plain,
                                    &renderer) != 0);
    ok = (ok)  &&
         (d_layout_render_document(_tree,
                                   d_report_signature(),
                                   _resolve,
                                   NULL,
                                   &meta,
                                   &renderer) != 0);

    // the text, when the renderer was made
    if (ok)
    {
        text = d_doc_plain_renderer_text(&plain,
                                         &length);
        ok   = d_string_assign_buffer(_out,
                                      text,
                                      length);
    }

    d_doc_plain_renderer_free(&plain);
    d_doc_attributes_free(&meta);

    return ok;
}

/**
 * @brief Renders the document one surface builds, for comparing.
 *
 * @warning Allocates.
 *
 * @param[in]  _build  the surface.
 * @param[out] _out    the text.
 * @return `false` when the surface or the render failed.
 */
static
bool
d_internal_test_layout_surface(
    bool              (*_build)(struct dj_layout_node*),
    struct dj_string*   _out
)
{
    struct dj_layout_node tree = {0};
    bool                  ok   = false;

    // built, then rendered
    if (!_build(&tree))
    {
        return false;
    }

    ok = d_internal_test_layout_render(&tree,
                                       &d_internal_test_layout_shared_resolve,
                                       _out);

    d_layout_node_free(&tree);

    return ok;
}

/**
 * @brief How many times `_c` is in `_text`.
 *
 * @param[in] _text  the text.
 * @param[in] _c     the character.
 * @return the count.
 */
static
size_t
d_internal_test_layout_count(
    const struct dj_string* _text,
    char                    _c
)
{
    size_t count = 0;
    size_t i     = 0;

    for (i = 0; i < _text->size; ++i)
    {
        count += (_text->text[i] == _c) ? 1u : 0u;
    }

    return count;
}

/**
 * @brief Records whether the demo's text holds `_needle`.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _text     the demo's text.
 * @param[in]     _needle   what it should hold.
 * @param[in]     _expr     the check's expression.
 */
static
void
d_internal_test_layout_holds(
    struct dj_test_report_builder* _builder,
    const struct dj_string*        _text,
    const char*                    _needle,
    const char*                    _expr
)
{
    d_test_report_builder_check_bool(
        _builder,
        _expr,
        true,
        ( (_text->text != NULL) &&
          (strstr(_text->text,
                  _needle) != NULL) ));

    return;
}


//==============================================================================
// 2.  ONE DOCUMENT, THREE WAYS
//==============================================================================

/*
d_test_layout_dsl_source
  Gives the document as the layout language spells it.
*/
const char*
d_test_layout_dsl_source(
    void
)
{
    return "cover subtitle=\"nightly build\" author=\"teer\"\n"
           "clearpage\n"
           "toc\n"
           "clearpage\n"
           "section \"Introduction\" {\n"
           "    content \"intro.body\"\n"
           "    section \"Motivation\" { content \"intro.motivation\" }\n"
           "}\n"
           "section \"Results\" { table \"results.table\" }\n";
}

/*
d_test_layout_build_via_builders
  Builds the document with the dialect's builders.
*/
bool
d_test_layout_build_via_builders(
    struct dj_layout_node* _out
)
{
    struct dj_doc_attributes fields  = D_DOC_ATTRIBUTES_INIT;
    struct dj_layout_node*   intro   = NULL;
    struct dj_layout_node*   motive  = NULL;
    struct dj_layout_node*   results = NULL;
    bool                     ok      = true;

    // parameter validation
    if ( (_out == NULL) ||
         (d_report_body_init(_out) == 0) )
    {
        return false;
    }

    // the cover, the contents, each on a page of its own
    ok = (d_doc_attributes_set(&fields,
                               "subtitle",
                               "nightly build") != 0);
    ok = (ok)                    &&
         (d_doc_attributes_set(&fields,
                               "author",
                               "teer") != 0);
    ok = (ok)                    &&
         (d_report_add_cover(_out,
                             &fields) != NULL);
    ok = (ok)                    &&
         (d_report_add_clearpage(_out) != NULL);
    ok = (ok)                    &&
         (d_report_add_toc(_out) != NULL);
    ok = (ok)                    &&
         (d_report_add_clearpage(_out) != NULL);

    // the introduction, holding the motivation
    intro  = (ok) ? d_report_add_section(_out,
                                         "Introduction")
                  : NULL;
    ok     = (ok)                &&
             (intro != NULL)     &&
       (d_report_add_content(intro,
                             "intro.body") != NULL);
    motive = (ok) ? d_report_add_section(intro,
                                         "Motivation")
                  : NULL;
    ok     = (ok)                &&
             (motive != NULL)    &&
       (d_report_add_content(motive,
                             "intro.motivation") != NULL);

    // the results
    results = (ok) ? d_report_add_section(_out,
                                          "Results")
                   : NULL;
    ok      = (ok)               &&
              (results != NULL)  &&
        (d_report_add_table(results,
                            "results.table") != NULL);

    d_doc_attributes_free(&fields);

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

/*
d_test_layout_build_via_cursor
  Builds the document in document order, with the cursor.
*/
bool
d_test_layout_build_via_cursor(
    struct dj_layout_node* _out
)
{
    struct dj_layout_cursor  cursor = {0};
    struct dj_doc_attributes fields = D_DOC_ATTRIBUTES_INIT;
    int32_t                  ok     = 1;

    // parameter validation
    if (_out == NULL)
    {
        return false;
    }

    ok = d_report_cursor_init(&cursor);
    ok = (ok)  &&
         d_doc_attributes_set(&fields,
                              "subtitle",
                              "nightly build");
    ok = (ok)  &&
         d_doc_attributes_set(&fields,
                              "author",
                              "teer");
    ok = (ok)  &&
         d_report_cursor_cover(&cursor,
                               &fields);
    ok = (ok)  &&
         d_report_cursor_clearpage(&cursor);
    ok = (ok)  &&
         d_report_cursor_toc(&cursor);
    ok = (ok)  &&
         d_report_cursor_clearpage(&cursor);

    // the introduction, holding the motivation
    ok = (ok)  &&
         d_report_cursor_open_section(&cursor,
                                      "Introduction");
    ok = (ok)  &&
         d_report_cursor_content(&cursor,
                                 "intro.body");
    ok = (ok)  &&
         d_report_cursor_open_section(&cursor,
                                      "Motivation");
    ok = (ok)  &&
         d_report_cursor_content(&cursor,
                                 "intro.motivation");
    ok = (ok)  &&
         d_report_cursor_close_section(&cursor);
    ok = (ok)  &&
         d_report_cursor_close_section(&cursor);

    // the results
    ok = (ok)  &&
         d_report_cursor_open_section(&cursor,
                                      "Results");
    ok = (ok)  &&
         d_report_cursor_table(&cursor,
                               "results.table");
    ok = (ok)  &&
         d_report_cursor_close_section(&cursor);
    ok = (ok)  &&
         d_layout_cursor_build(&cursor,
                               _out);

    d_layout_cursor_free(&cursor);
    d_doc_attributes_free(&fields);

    return (ok != 0);
}

/*
d_test_layout_build_via_text
  Builds the document by reading its text.
*/
bool
d_test_layout_build_via_text(
    struct dj_layout_node* _out
)
{
    struct dj_layout_parse_error error = {0};
    int32_t                      ok    = 0;

    // parameter validation
    if (_out == NULL)
    {
        return false;
    }

    d_layout_parse_error_init(&error);

    ok = d_layout_parse_z(d_test_layout_dsl_source(),
                          d_report_grammar(),
                          _out,
                          &error);

    d_layout_parse_error_free(&error);

    return (ok != 0);
}

/*
d_test_layout_surfaces_equivalent
  Builds the document three ways, and says whether all three agree.
*/
bool
d_test_layout_surfaces_equivalent(
    void
)
{
    struct dj_string a  = { 0u, NULL, 0u };
    struct dj_string b  = { 0u, NULL, 0u };
    struct dj_string c  = { 0u, NULL, 0u };
    bool             ok = true;

    ok = d_internal_test_layout_surface(&d_test_layout_build_via_builders,
                                        &a);
    ok = (ok)                   &&
         d_internal_test_layout_surface(&d_test_layout_build_via_cursor,
                                        &b);
    ok = (ok)                   &&
         d_internal_test_layout_surface(&d_test_layout_build_via_text,
                                        &c);

    // one text, three times
    ok = ok                     &&
         (a.size != 0u)         &&
         (a.size == b.size)     &&
         (a.size == c.size)     &&
         (memcmp(a.text,
                 b.text,
                 a.size) == 0)  &&
         (memcmp(a.text,
                 c.text,
                 a.size) == 0);

    d_string_free_contents(&c);
    d_string_free_contents(&b);
    d_string_free_contents(&a);

    return ok;
}


//==============================================================================
// 3.  THE WORKED EXAMPLE
//==============================================================================

/*
d_test_layout_demo_render
  The whole pipeline, rendered to plain text.
*/
bool
d_test_layout_demo_render(
    struct dj_string* _out
)
{
    struct dj_layout_node tree = {0};
    bool                  ok   = false;

    // parameter validation
    if (_out == NULL)
    {
        return false;
    }

    // the structure, nested by hand on the dialect's builders
    if (!d_test_layout_build_via_builders(&tree))
    {
        return false;
    }

    ok = d_internal_test_layout_render(&tree,
                                       &d_internal_test_layout_demo_resolve,
                                       _out);

    d_layout_node_free(&tree);

    return ok;
}


//==============================================================================
// 4.  THE MODULE
//==============================================================================

/*
d_test_register_layout_tests
  Records the layout subframework's checks on `_builder`.
*/
void
d_test_register_layout_tests(
    struct dj_test_report_builder* _builder
)
{
    struct dj_string rendered = { 0u, NULL, 0u };
    bool             made     = false;

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    (void)d_test_report_builder_module(_builder,
                                       "layout",
                                       NULL);

    // the central claim
    d_test_report_builder_open_unit(_builder,
                                    "surfaces",
                                    "the three declaration front ends build "
                                    "one term");
    d_test_report_builder_check_bool(_builder,
                                     "d_test_layout_surfaces_equivalent()",
                                     true,
                                     d_test_layout_surfaces_equivalent());
    d_test_report_builder_close_unit(_builder);

    // the interpreter's four passes
    d_test_report_builder_open_unit(_builder,
                                    "interpreter",
                                    "number -> outline -> emit -> run, end "
                                    "to end");

    made = d_test_layout_demo_render(&rendered);

    d_test_report_builder_check_bool(_builder,
                                     "d_test_layout_demo_render(&rendered)",
                                     true,
                                     made);

    // the generated contents, and the depth a flat layout could not say
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "Contents",
                                 "holds(rendered, \"Contents\")");
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "1  Introduction",
                                 "holds(rendered, \"1  Introduction\")");
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "1.1  Motivation",
                                 "holds(rendered, \"1.1  Motivation\")");
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "2  Results",
                                 "holds(rendered, \"2  Results\")");

    // the cover's fields and a rendered table reached the output
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "nightly build",
                                 "holds(rendered, \"nightly build\")");
    d_internal_test_layout_holds(_builder,
                                 &rendered,
                                 "Assertions",
                                 "holds(rendered, \"Assertions\")");

    // a page break between the cover, the contents and the body
    d_test_report_builder_check_uint(_builder,
                                     "count(rendered, '\\f')",
                                     2u,
                                     (dj_test_uint)
                                     d_internal_test_layout_count(&rendered,
                                                                  '\f'));
    d_test_report_builder_close_unit(_builder);

    d_string_free_contents(&rendered);

    return;
}
