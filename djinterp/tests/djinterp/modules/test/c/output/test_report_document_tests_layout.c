/*******************************************************************************
* djinterp [test.output]                     test_report_document_tests_layout.c
*
* The layout tree's block of test_report_document_tests.h: the tree a report
* folds to, the metadata bag, the resolver, the whole pipeline through a
* plain renderer, and the layout's own module.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_document_tests_layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_document_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memset, strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/util/document/report_dialect.h"  // D_REPORT_OP_*


//==============================================================================
// 1.  HELPERS
//==============================================================================

/*
d_internal_tests_report_doc_section
  Whether `_node` is a section of `_title` holding, first, the content
`_key`.
*/
static bool
d_internal_tests_report_doc_section(
    const struct dj_layout_node* _node,
    const char*                  _title,
    const char*                  _key
)
{
    const struct dj_layout_node* first = NULL;

    // a section of that title, with something in it
    if ( (_node == NULL)                           ||
         (_node->is_leaf)                          ||
         (_node->op != D_REPORT_OP_SECTION)        ||
         (d_doc_attributes_find(&_node->bag,
                                "title") == NULL)  ||
         (strcmp(d_doc_attributes_find(&_node->bag,
                                       "title"),
                 _title) != 0)                     ||
         (_node->children.count == 0u) )
    {
        return false;
    }

    first = _node->children.items[0];

    return ( (first->is_leaf)                              &&
             (first->atom.kind == D_LAYOUT_ATOM_BODY_REF)  &&
             (strcmp(first->atom.text,
                     _key) == 0) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_test_report_document_tree
  The sample folds to its frame (a cover of the subtitle and the author, a
page break, a table of contents, a page break, the run's figures), then a
section a module, each led by its figures and holding a section a unit,
each holding its table's key. NULLs are refused.
*/
bool
d_tests_test_report_document_tree(void)
{
    struct dj_test_report        report;
    struct dj_layout_node        tree;
    const struct dj_layout_node* cover = NULL;
    const struct dj_layout_node* alpha = NULL;

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));
    memset(&tree,
           0,
           sizeof(tree));
    D_TEST_REQUIRE(d_test_report_to_layout(&report,
                                           &tree));

    // the root and its frame
    D_TEST_REQUIRE(!tree.is_leaf);
    D_TEST_REQUIRE(tree.op == D_REPORT_OP_BODY);
    D_TEST_REQUIRE(tree.children.count == 7u);

    cover = tree.children.items[0];
    D_TEST_REQUIRE(cover->op == D_REPORT_OP_COVER);
    D_TEST_REQUIRE(d_doc_attributes_count(&cover->bag) == 2u);
    D_TEST_REQUIRE(strcmp(d_doc_attributes_find(&cover->bag,
                                                "subtitle"),
                          "") == 0);
    D_TEST_REQUIRE(strcmp(d_doc_attributes_find(&cover->bag,
                                                "author"),
                          "the build") == 0);
    D_TEST_REQUIRE(tree.children.items[1]->op == D_REPORT_OP_CLEARPAGE);
    D_TEST_REQUIRE(tree.children.items[2]->op == D_REPORT_OP_TOC);
    D_TEST_REQUIRE(tree.children.items[3]->op == D_REPORT_OP_CLEARPAGE);
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(tree.children.items[4],
                                                       "Summary",
                                                       "run.summary"));

    // a section a module, a section a unit
    alpha = tree.children.items[5];
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(alpha,
                                                       "alpha",
                                                       "module.0.summary"));
    D_TEST_REQUIRE(alpha->children.count == 3u);
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(alpha->children.items[1],
                                                       "arith",
                                                       "unit.0.0"));
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(alpha->children.items[2],
                                                       "empty",
                                                       "unit.0.1"));
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(tree.children.items[6],
                                                       "beta",
                                                       "module.1.summary"));
    D_TEST_REQUIRE(d_internal_tests_report_doc_section(
                       tree.children.items[6]->children.items[1],
                       "later",
                       "unit.1.0"));

    d_layout_node_free(&tree);

    // NULLs
    D_TEST_REQUIRE(!d_test_report_to_layout(NULL,
                                            &tree));
    D_TEST_REQUIRE(!d_test_report_to_layout(&report,
                                            NULL));

    d_test_report_free(&report);

    return true;
}

/*
d_tests_test_report_document_metadata
  Only the fields the report fills are bound: the sample has a title and an
author, and no subtitle. NULLs are refused.
*/
bool
d_tests_test_report_document_metadata(void)
{
    struct dj_test_report    report;
    struct dj_doc_attributes bag;

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));
    d_doc_attributes_init(&bag);

    D_TEST_REQUIRE(d_test_report_metadata(&report,
                                          &bag));
    D_TEST_REQUIRE(d_doc_attributes_count(&bag) == 2u);
    D_TEST_REQUIRE(strcmp(d_doc_attributes_find(&bag,
                                                "title"),
                          "Nightly") == 0);
    D_TEST_REQUIRE(strcmp(d_doc_attributes_find(&bag,
                                                "author"),
                          "the build") == 0);
    D_TEST_REQUIRE(d_doc_attributes_find(&bag,
                                         "subtitle") == NULL);

    // NULLs
    D_TEST_REQUIRE(!d_test_report_metadata(NULL,
                                           &bag));
    D_TEST_REQUIRE(!d_test_report_metadata(&report,
                                           NULL));

    d_doc_attributes_free(&bag);
    d_test_report_free(&report);

    return true;
}

/*
d_tests_test_report_document_layout
  The resolver finds what the report binds and not what it does not, and
answers 0 for a NULL; the pipeline numbers the modules' sections and their
units', and binds every key, leaving no hole. NULLs are refused.
*/
bool
d_tests_test_report_document_layout(void)
{
    struct dj_test_report        report;
    struct dj_doc_plain_renderer plain;
    struct dj_doc_renderer       renderer;
    struct dj_layout_atom        ref;
    struct dj_string             text  = { 0u, NULL, 0u };
    char                         key[D_TEST_REPORT_KEY_CAPACITY];
    int32_t                      found = 0;

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));
    D_TEST_REQUIRE(d_doc_plain_renderer_init(&plain,
                                             &renderer) != 0);

    // the resolver
    ref.kind = D_LAYOUT_ATOM_BODY_REF;
    ref.text = d_test_report_key_unit(0u,
                                      1u,
                                      key);
    D_TEST_REQUIRE(d_test_report_layout_resolve(&report,
                                                &ref,
                                                &renderer,
                                                &found) == 1);
    D_TEST_REQUIRE(found == 1);
    ref.text = d_test_report_key_unit(0u,
                                      2u,
                                      key);
    D_TEST_REQUIRE(d_test_report_layout_resolve(&report,
                                                &ref,
                                                &renderer,
                                                &found) == 1);
    D_TEST_REQUIRE(found == 0);
    D_TEST_REQUIRE(d_test_report_layout_resolve(NULL,
                                                &ref,
                                                &renderer,
                                                &found) == 0);
    D_TEST_REQUIRE(d_test_report_layout_resolve(&report,
                                                NULL,
                                                &renderer,
                                                NULL) == 0);
    d_doc_plain_renderer_free(&plain);

    // the pipeline
    D_TEST_REQUIRE(d_tests_report_doc_plain(&d_test_report_render_layout,
                                            &report,
                                            &text));
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "Summary") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "alpha") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "1  Summary") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "2.2  empty") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "3.1  later") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "1 + 1 == 2") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "ready()") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "run.summary") == NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "unit.") == NULL);

    // NULLs
    D_TEST_REQUIRE(!d_test_report_render_layout(NULL,
                                                &renderer));
    D_TEST_REQUIRE(!d_test_report_render_layout(&report,
                                                NULL));

    d_string_free_contents(&text);
    d_test_report_free(&report);

    return true;
}

/*
d_tests_test_report_document_layout_suite
  The three surfaces each build the document and render one text; the worked
example renders; the module, registered on a quiet builder, records two
units whose every check passes.
*/
bool
d_tests_test_report_document_layout_suite(void)
{
    struct dj_test_report_builder b;
    struct dj_layout_node         tree;
    struct dj_string              text = { 0u, NULL, 0u };

    // each surface on its own
    memset(&tree,
           0,
           sizeof(tree));
    D_TEST_REQUIRE(d_test_layout_build_via_builders(&tree));
    d_layout_node_free(&tree);
    D_TEST_REQUIRE(d_test_layout_build_via_cursor(&tree));
    d_layout_node_free(&tree);
    D_TEST_REQUIRE(d_test_layout_build_via_text(&tree));
    d_layout_node_free(&tree);
    D_TEST_REQUIRE(d_test_layout_surfaces_equivalent());

    // the worked example
    D_TEST_REQUIRE(d_test_layout_demo_render(&text));
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "1.1  Motivation") != NULL);
    D_TEST_REQUIRE(strstr(d_test_report_text(&text),
                          "412/412") != NULL);
    d_string_free_contents(&text);

    // the module, on a quiet builder
    d_test_report_builder_init(&b);
    b.console = false;
    d_test_register_layout_tests(&b);
    D_TEST_REQUIRE(b.report.module_count == 1u);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.modules[0].name),
                          "layout") == 0);
    D_TEST_REQUIRE(b.report.modules[0].unit_count == 2u);
    D_TEST_REQUIRE(d_test_report_total_checks(&b.report) == 9u);
    D_TEST_REQUIRE(d_test_report_passed_checks(&b.report) == 9u);
    d_test_report_builder_free(&b);

    // NULLs
    D_TEST_REQUIRE(!d_test_layout_build_via_builders(NULL));
    D_TEST_REQUIRE(!d_test_layout_build_via_cursor(NULL));
    D_TEST_REQUIRE(!d_test_layout_build_via_text(NULL));
    D_TEST_REQUIRE(!d_test_layout_demo_render(NULL));
    d_test_register_layout_tests(NULL);

    return true;
}
