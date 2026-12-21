/*******************************************************************************
* djinterp [parse.commonmark]                            commonmark_tests_spec.c
*
* The CommonMark suite's specification block: each of the 0.31.2
* specification's examples, read and rendered as HTML from the events, the
* HTML byte for byte the specification's. The specification is spec.txt at
* the tag 0.31.2 of github.com/commonmark/commonmark-spec, whose 652
* examples are the release's; the leaf writes it into the suite where it
* finds it (data/spec.txt, or the file the cache variable
* DJINTERP_PARSE_COMMONMARK_SPEC names), and where it finds none the test
* is skipped, and says so.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_spec.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


// D_TESTS_COMMONMARK_SPEC_EXAMPLES
//   constant: the examples the 0.31.2 specification has. The text on the
// repository's main branch since holds three more, and still says 0.31.2.
#define D_TESTS_COMMONMARK_SPEC_EXAMPLES  652u

/*
d_tests_commonmark_spec_examples
  The specification's examples.
  Tests the following:
  - each, read to its end and rendered, as the specification renders it
  - all 652 of them: a specification of another version is not this one
*/
bool
d_tests_commonmark_spec_examples(void)
{
    static struct dj_tests_commonmark_example example;
    static char                               html[D_TESTS_COMMONMARK_HTML];
    uint32_t                                  failed = 0u;

    const struct dj_tests_commonmark_datum* spec =
        d_tests_commonmark_datum("spec.txt");

    // no specification: skipped, and said so
    if (spec == NULL)
    {
        D_TEST_SKIP("the leaf found no specification: data/spec.txt, or "
                    "DJINTERP_PARSE_COMMONMARK_SPEC");
    }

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
        // each that renders otherwise, named; all of them run
        if ( (!d_tests_commonmark_html(example.text,
                                       example.text_size,
                                       html,
                                       sizeof(html))) ||
             (strcmp(html,
                     example.html) != 0) )
        {
            D_TEST_NOTE("example %u (line %u) renders otherwise",
                        (unsigned)example.number,
                        (unsigned)example.line);
            ++failed;
        }
    }

    D_TEST_REQUIRE(example.number == D_TESTS_COMMONMARK_SPEC_EXAMPLES);
    D_TEST_REQUIRE(failed == 0u);

    return true;
}
