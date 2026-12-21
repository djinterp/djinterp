/*******************************************************************************
* djinterp [parse.commonmark]                            commonmark_tests_tree.c
*
* The CommonMark suite's tree block: the tree built over a reader's events,
* walked depth first, gives back those events field for field; and storage
* the caller gives that fills fails the tree, reported once.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


/*
d_tests_commonmark_tree_events
  The tree gives back the events it was built from.
  Tests the following:
  - texts with every node, nested, with texts and infos
  - each page of the samples
  - each of the specification's examples, where the leaf found it
*/
bool
d_tests_commonmark_tree_events(void)
{
    static const char* const texts[] =
    {
        "",
        ("# a *b*\n\n> - c\n>   ```x y\n>   d\n>   ```\n\ne  \nf <g> [h](/i "
         "\"j\") ![k *l*](/m)\n"),
        "1. a\n\n   b\n2. <c@d.e>\n\n***\n\n    f\n\n<div>\n</div>\n",
        "x\n===\n\n[r]\n\n[r]: /u 't'\n"
    };
    static struct dj_tests_commonmark_example example;

    // each text
    for (size_t i = 0u; i < (sizeof(texts) / sizeof(texts[0])); ++i)
    {
        D_TEST_REQUIRE(d_tests_commonmark_tree_matches(texts[i],
                                                       strlen(texts[i])));
    }

    // each file of the data
    for (size_t i = 0u; i < d_tests_commonmark_data_count; ++i)
    {
        // the specification's examples are read one at a time, below
        if (strcmp(d_tests_commonmark_data[i].name,
                   "spec.txt") != 0)
        {
            D_TEST_REQUIRE(d_tests_commonmark_tree_matches(
                               (const char*)d_tests_commonmark_data[i].bytes,
                               d_tests_commonmark_data[i].size));
        }
    }

    const struct dj_tests_commonmark_datum* spec =
        d_tests_commonmark_datum("spec.txt");

    // the specification's examples, where the leaf found it
    if (spec != NULL)
    {
        const char* at  = (const char*)spec->bytes;
        const char* end = at + spec->size;

        memset(&example,
               0,
               sizeof(example));

        // each example
        while (d_tests_commonmark_example_next(&at,
                                               end,
                                               &example))
        {
            const bool matches =
                d_tests_commonmark_tree_matches(example.text,
                                                example.text_size);

            // a tree that does not give its events back, named
            if (!matches)
            {
                D_TEST_NOTE("example %u (line %u)",
                            (unsigned)example.number,
                            (unsigned)example.line);
            }

            D_TEST_REQUIRE(matches);
        }
    }

    return true;
}

/*
d_tests_commonmark_tree_storage
  Caller storage that fills.
  Tests the following:
  - too few nodes: the tree fails, a fatal storage diagnostic once
  - too little text: the same
  - every later event refused, nothing added
  - reset, then read again on storage enough
*/
bool
d_tests_commonmark_tree_storage(void)
{
    static const char                     text[]    = "# a\n\n- b *c* d\n- e\n";
    static struct dj_tests_commonmark_run run;
    struct dj_parse_commonmark_tree       tree      = {0};
    struct dj_parse_commonmark_tree_node  nodes[64] = {0};
    char                                  bytes[64] = {0};

    // three nodes: the document, the heading, its text; then full
    d_tests_commonmark_open(&run,
                            text,
                            strlen(text),
                            true);
    d_tests_commonmark_storage(&run.reader,
                               0u);
    d_parse_commonmark_tree_init(&tree,
                                 nodes,
                                 3u,
                                 bytes,
                                 (uint32_t)sizeof(bytes));
    D_TEST_REQUIRE(!d_parse_commonmark_tree_read(&tree,
                                                 &run.reader));

    const struct dj_parse_diagnostic* d = d_parse_diag_at(&run.sink,
                                                          0u);

    D_TEST_REQUIRE( ((tree.flags & D_PARSE_COMMONMARK_TREE_FAILED) != 0u)  &&
                    (tree.count == 3u)                                     &&
                    (run.sink.count == 1u)                                 &&
                    (d != NULL)                                            &&
                    (d->code == (uint16_t)D_PARSE_COMMONMARK_DIAG_STORAGE) );

    // nothing more is added, nor reported
    const uint32_t count = tree.count;

    D_TEST_REQUIRE( (!d_parse_commonmark_tree_read(&tree,
                                                   &run.reader))  &&
                    (tree.count == count)                         &&
                    (run.sink.count == 1u) );
    d_tests_commonmark_close(&run);

    // text too small: two bytes, its first the empty text's NUL
    d_tests_commonmark_open(&run,
                            text,
                            strlen(text),
                            true);
    d_tests_commonmark_storage(&run.reader,
                               0u);
    d_parse_commonmark_tree_init(&tree,
                                 nodes,
                                 64u,
                                 bytes,
                                 2u);
    D_TEST_REQUIRE( (!d_parse_commonmark_tree_read(&tree,
                                                   &run.reader)) &&
                    (run.sink.count == 1u) );
    d_tests_commonmark_close(&run);

    // reset, on storage enough: read whole
    d_tests_commonmark_open(&run,
                            text,
                            strlen(text),
                            false);
    d_tests_commonmark_storage(&run.reader,
                               0u);
    d_parse_commonmark_tree_init(&tree,
                                 nodes,
                                 64u,
                                 bytes,
                                 (uint32_t)sizeof(bytes));
    D_TEST_REQUIRE( (d_parse_commonmark_tree_read(&tree,
                                                  &run.reader))  &&
                    (tree.count == 13u)                          &&
                    (d_parse_commonmark_tree_root(&tree) == 0u) );
    d_parse_commonmark_tree_reset(&tree);
    D_TEST_REQUIRE( (tree.count == 0u) &&
                    (tree.flags == 0u) );
    d_tests_commonmark_close(&run);
    d_parse_commonmark_tree_release(&tree);

    return true;
}
