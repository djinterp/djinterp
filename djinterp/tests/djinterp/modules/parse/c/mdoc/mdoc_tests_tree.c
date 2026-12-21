/*******************************************************************************
* djinterp [parse.mdoc]                                        mdoc_tests_tree.c
*
* The mdoc suite's tree block: the tree built over a page's events, walked,
* gives them back, node for node; and a tree on caller storage that fills
* fails once, said once.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_tree_events
  Trees walked beside their events.
  Tests the following:
  - an empty page, a text line, and pages of every class of block, of
    arguments, cells, comments and decoded text: each tree gives its events
    back, node for node, flags, spans and texts too
  - the suite's own pages
*/
bool
d_tests_mdoc_tree_events(void)
{
    static const char* const pages[] =
    {
        "",
        "text\n",
        ".Dd today\n.Dt T 1\n.Os\n.Sh NAME\n.Nm t\n.Nd a test\n",
        (".Sh SYNOPSIS\n.Nm cmd\n.Op Fl a Ar file\n.Sh DESCRIPTION\n"
         ".Bl -tag -width Ds\n.It Fl x\ntext \\(em more\n.El\n"),
        ".Bl -column a b\n.It x Ta y\n.It p\tq\n.El\n",
        ".\\\" a comment\n.Eo [ a Ec ]\n.Fo f\n.Fa int\n.Fc\n",
        ".Bd -literal\n  lit\n.Ed\n.Aq ( [ word ] ) .\n"
    };

    // each page
    for (size_t i = 0u; i < sizeof(pages) / sizeof(pages[0]); ++i)
    {
        D_TEST_REQUIRE(d_tests_mdoc_tree_matches(pages[i],
                                                 strlen(pages[i])));
    }

    // each of the suite's pages
    for (size_t i = 0u; i < d_tests_mdoc_data_count; ++i)
    {
        D_TEST_REQUIRE(d_tests_mdoc_tree_matches(
            (const char*)d_tests_mdoc_data[i].bytes,
            d_tests_mdoc_data[i].size));
    }

    return true;
}

/*
d_tests_mdoc_tree_storage
  Caller storage that fills.
  Tests the following:
  - too few nodes: the tree fails, a fatal storage diagnostic once
  - too little text: the same
  - every later event refused, nothing added
  - reset, then read again on storage enough
*/
bool
d_tests_mdoc_tree_storage(void)
{
    static const char               page[]    = ".Sh A\ntext \\(em x\n";
    static struct dj_tests_mdoc_run run;
    struct dj_parse_mdoc_tree       tree      = {0};
    struct dj_parse_mdoc_tree_node  nodes[64] = {0};
    char                            bytes[64] = {0};

    // three nodes: the document, the section, its head; then full
    d_tests_mdoc_open(&run,
                      page,
                      strlen(page),
                      true,
                      D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&run.reader,
                         0u);
    d_parse_mdoc_tree_init(&tree,
                           nodes,
                           3u,
                           bytes,
                           (uint32_t)sizeof(bytes));
    D_TEST_REQUIRE(!d_parse_mdoc_tree_read(&tree,
                                           &run.reader));

    const struct dj_parse_diagnostic* d = d_parse_diag_at(&run.sink,
                                                          0u);

    D_TEST_REQUIRE( ((tree.flags & D_PARSE_MDOC_TREE_FAILED) != 0u)  &&
                    (tree.count == 3u)                               &&
                    (run.sink.count == 1u)                           &&
                    (d != NULL)                                      &&
                    (d->code == (uint16_t)D_PARSE_MDOC_DIAG_STORAGE) );

    // nothing more is added, nor reported
    const uint32_t count = tree.count;

    D_TEST_REQUIRE( (!d_parse_mdoc_tree_read(&tree,
                                             &run.reader))  &&
                    (tree.count == count)                   &&
                    (run.sink.count == 1u) );
    d_tests_mdoc_close(&run);

    // text too small: two bytes
    d_tests_mdoc_open(&run,
                      page,
                      strlen(page),
                      true,
                      D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&run.reader,
                         0u);
    d_parse_mdoc_tree_init(&tree,
                           nodes,
                           64u,
                           bytes,
                           2u);
    D_TEST_REQUIRE( (!d_parse_mdoc_tree_read(&tree,
                                             &run.reader)) &&
                    (run.sink.count == 1u) );
    d_tests_mdoc_close(&run);

    // reset, on storage enough: read whole
    d_tests_mdoc_open(&run,
                      page,
                      strlen(page),
                      false,
                      D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&run.reader,
                         0u);
    d_parse_mdoc_tree_init(&tree,
                           nodes,
                           64u,
                           bytes,
                           (uint32_t)sizeof(bytes));
    D_TEST_REQUIRE( (d_parse_mdoc_tree_read(&tree,
                                            &run.reader))  &&
                    (tree.count == 6u)                     &&
                    (d_parse_mdoc_tree_root(&tree) == 0u) );
    d_parse_mdoc_tree_reset(&tree);
    D_TEST_REQUIRE( (tree.count == 0u) &&
                    (tree.flags == 0u) );
    d_tests_mdoc_close(&run);
    d_parse_mdoc_tree_release(&tree);

    return true;
}
