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
* is skipped, and says so. And texts of this suite's own that the rules
* settle and no example shows, each as the reference implementations render
* it.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_spec.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


// D_TESTS_COMMONMARK_SPEC_EXAMPLES
//   constant: the examples the 0.31.2 specification has. The text on the
// repository's main branch since holds three more, and still says 0.31.2.
#define D_TESTS_COMMONMARK_SPEC_EXAMPLES  652u

// dj_tests_commonmark_rule
//   struct: a text and the HTML the specification's rules make of it.
struct dj_tests_commonmark_rule
{
    const char* text;
    const char* html;
};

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

/*
d_tests_commonmark_spec_rules
  What the rules settle that no example shows.
  Tests the following:
  - a list item begins with one blank line at most, though the lines have the
    item's own indentation in spaces: what follows the second is outside it
  - in a destination, a title, a definition and an info string, an escaped &
    begins no reference, and a backslash a reference gives escapes nothing
  - a blank line after a thematic break that ends an item makes its list
    loose, as one after any other block does
*/
bool
d_tests_commonmark_spec_rules(void)
{
    static const struct dj_tests_commonmark_rule rules[] =
    {
        // an item's first blank line, and its second
        { "-\n  \n  a",
          "<ul>\n<li></li>\n</ul>\n<p>a</p>\n" },
        { "1.\n   \n   a",
          "<ol>\n<li></li>\n</ol>\n<p>a</p>\n" },
        { "-\n  a\n  \n  b",
          "<ul>\n<li>\n<p>a</p>\n<p>b</p>\n</li>\n</ul>\n" },

        // an escape and a reference, each read once
        { "[a](\\&amp;)",
          "<p><a href=\"&amp;amp;\">a</a></p>\n" },
        { "[a](/&bsol;*b)",
          "<p><a href=\"/%5C*b\">a</a></p>\n" },
        { "[a](b \"\\&amp; &bsol;* &amp;amp;\")",
          "<p><a href=\"b\" title=\"&amp;amp; \\* &amp;amp;\">a</a></p>\n" },
        { "[a]\n\n[a]: \\&amp; \"\\&amp;\"",
          "<p><a href=\"&amp;amp;\" title=\"&amp;amp;\">a</a></p>\n" },
        { "```\\&amp; b\nc\n```",
          "<pre><code class=\"language-&amp;amp;\">c\n</code></pre>\n" },
        { "~~~&bsol;*\nc\n~~~",
          "<pre><code class=\"language-\\*\">c\n</code></pre>\n" },

        // a thematic break, the last of its item
        { "* ---\n\n* a",
          "<ul>\n<li>\n<hr />\n</li>\n<li>\n<p>a</p>\n</li>\n</ul>\n" },
        { "* ---\n* a",
          "<ul>\n<li>\n<hr />\n</li>\n<li>a</li>\n</ul>\n" }
    };
    static char html[D_TESTS_COMMONMARK_HTML];
    uint32_t    failed = 0u;

    for (size_t i = 0u; i < (sizeof(rules) / sizeof(rules[0])); ++i)
    {
        // each that renders otherwise, named; all of them run
        if ( (!d_tests_commonmark_html(rules[i].text,
                                       strlen(rules[i].text),
                                       html,
                                       sizeof(html))) ||
             (strcmp(html,
                     rules[i].html) != 0) )
        {
            D_TEST_NOTE("rule %u renders as %s",
                        (unsigned)i,
                        html);
            ++failed;
        }
    }

    D_TEST_REQUIRE(failed == 0u);

    return true;
}
