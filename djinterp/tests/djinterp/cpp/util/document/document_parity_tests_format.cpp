/*******************************************************************************
* djinterp [utility]                            document_parity_tests_format.cpp
*
*   The document formats in C, document_format.h, against the C++ they port,
* document_format.hpp. Every value in the catalogue gives one name, one
* extension and one class from both tiers, and every token - the names, the
* aliases, the same in other cases, near misses, the empty token, a token
* with a byte after its name - reads as one format in both, under every
* fallback. Values outside the catalogue are the C's alone to answer: the
* C++'s scoped enum cannot hold one without a cast it does not expect.
*   Below C++11, the document module's floor, the group is skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_format.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strcmp
#include <string>   // std::string
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_dialect.h"  // the C dialects
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // the C formats
#include "../../../../../inc/djinterp/c/util/document/document_table.h"  // d_doc_table_render_template
#include "../../../../../inc/djinterp/cpp/util/document/document_format.hpp"  // the C++ formats
#include "../../../../../inc/djinterp/cpp/util/document/templates/document_dialect.hpp"  // the C++ dialects


// g_format_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_format_block.
static dj_test_suite* g_format_suite = NULL;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// D_TESTS_DOC_F_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_F_CHECK(expr)                                              \
    (void)d_test_suite_check(g_format_suite, ((expr) ? true : false), #expr,  \
                             __FILE__, __LINE__)

// the tokens both tiers read
static const char* const d_tests_doc_f_tokens[] =
{
    "html", "markdown", "pdf", "tex", "text", "wiki", "xml",
    "txt", "md", "htm", "latex",
    "HTML", "Markdown", "PDF", "Tex", "TEXT", "Wiki", "XmL",
    "TXT", "MD", "Htm", "LaTeX",
    "", " ", "h", "ht", "htmlx", "html ", " html", "text\n", "mdx", "x",
    "markdow", "pdfs", "late", "latexx", "wik", "xm", "doc", "rtf"
};

// how many tokens there are
static const std::size_t d_tests_doc_f_token_count =
    sizeof(d_tests_doc_f_tokens) / sizeof(d_tests_doc_f_tokens[0]);

/*
d_tests_doc_f_catalogue_group
  Tests the following:
  - the two tiers' values agree, in order
  - each format's name, extension and classes agree
  - each name reads back as its format in both
  - outside the catalogue, C names and extends as text, and classes as
    neither markup nor binary
*/
static void
d_tests_doc_f_catalogue_group(void)
{
    int same = 0;

    for (int f = 0; f < static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
    {
        const djinterp::DDocumentFormat format =
            static_cast<djinterp::DDocumentFormat>(f);
        const char* const name = djinterp::format_name(format);

        same += ( (d_doc_format_is_valid(f) == 1)                 &&
                  (std::strcmp(name, d_doc_format_name(f)) == 0)  &&
                  (std::strcmp(djinterp::format_extension(format),
                               d_doc_format_extension(f)) == 0)   &&
                  (djinterp::format_is_markup(format) ==
                   (d_doc_format_is_markup(f) != 0))              &&
                  (djinterp::format_is_binary(format) ==
                   (d_doc_format_is_binary(f) != 0))              &&
                  (djinterp::format_from_name(name) == format)    &&
                  (d_doc_format_from_name_z(name, -1) == f) )
                    ? 1
                    : 0;
    }

    D_TESTS_DOC_F_CHECK(same == static_cast<int>(D_DOC_FORMAT_COUNT));
    D_TESTS_DOC_F_CHECK(static_cast<int>(djinterp::DDocumentFormat::xml) ==
                        static_cast<int>(D_DOC_FORMAT_XML));
    D_TESTS_DOC_F_CHECK(static_cast<int>(djinterp::DDocumentFormat::html) ==
                        static_cast<int>(D_DOC_FORMAT_HTML));

    for (int f : { -2, -1, 7, 8, 1000 })
    {
        D_TESTS_DOC_F_CHECK(d_doc_format_is_valid(f) == 0);
        D_TESTS_DOC_F_CHECK(std::strcmp(d_doc_format_name(f), "text") == 0);
        D_TESTS_DOC_F_CHECK(std::strcmp(d_doc_format_extension(f),
                                        ".txt") == 0);
        D_TESTS_DOC_F_CHECK(d_doc_format_is_markup(f) == 0);
        D_TESTS_DOC_F_CHECK(d_doc_format_is_binary(f) == 0);
    }

    return;
}

/*
d_tests_doc_f_tokens_group
  Tests the following:
  - every token reads as one format in both tiers, under every fallback
  - a token's length bounds it: a name followed by a byte not counted reads
    as the name, and counted, as no format
  - a NULL token reads as the fallback
*/
static void
d_tests_doc_f_tokens_group(void)
{
    int same = 0;
    int read = 0;

    for (std::size_t t = 0; t < d_tests_doc_f_token_count; ++t)
    {
        const char* const token = d_tests_doc_f_tokens[t];

        for (int fallback = 0;
             fallback < static_cast<int>(D_DOC_FORMAT_COUNT);
             ++fallback)
        {
            const djinterp::DDocumentFormat cpp = djinterp::format_from_name(
                token,
                static_cast<djinterp::DDocumentFormat>(fallback));

            same += (static_cast<int>(cpp) ==
                     d_doc_format_from_name_z(token, fallback))
                        ? 1
                        : 0;
            ++read;
        }
    }

    D_TESTS_DOC_F_CHECK(same == read);
    D_TESTS_DOC_F_CHECK(d_doc_format_from_name("mdx", 2u, -1) ==
                        static_cast<int>(D_DOC_FORMAT_MARKDOWN));
    D_TESTS_DOC_F_CHECK(d_doc_format_from_name("mdx", 3u, -1) == -1);
    D_TESTS_DOC_F_CHECK(d_doc_format_from_name(NULL, 4u, 5) == 5);
    D_TESTS_DOC_F_CHECK(d_doc_format_from_name_z(NULL, 6) == 6);

    return;
}

/*
d_tests_doc_f_dialects_group
  Tests the following:
  - each format's dialect is served, or not, and realises the same format,
    in both tiers
  - outside the catalogue, C serves text
  - a dialect not served gives no renderer and no text, and clears, fails
    and frees as nothing
  - a dialect cleared renders as a new one, and the same text as the C++'s
  - a template renders to nothing in a format not served, and NULL refuses
*/
static void
d_tests_doc_f_dialects_group(void)
{
    struct dj_doc_dialect d;
    std::size_t           length = 0u;
    const char*           text   = NULL;
    int                   same   = 0;

    for (int f = 0; f < static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
    {
        const djinterp::DDocumentDialect cpp = djinterp::make_document_dialect(
            static_cast<djinterp::DDocumentFormat>(f));
        const int served = d_doc_dialect_init(&d, f);

        same += ( (cpp.valid() == (served != 0))                   &&
                  (cpp.valid() == (d_doc_dialect_valid(&d) != 0))  &&
                  (static_cast<int>(cpp.format()) ==
                   d_doc_dialect_format(&d)) )
                    ? 1
                    : 0;
        d_doc_dialect_free(&d);
    }

    D_TESTS_DOC_F_CHECK(same == static_cast<int>(D_DOC_FORMAT_COUNT));

    D_TESTS_DOC_F_CHECK(d_doc_dialect_init(&d, 99) == 1);
    D_TESTS_DOC_F_CHECK(d_doc_dialect_format(&d) ==
                        static_cast<int>(D_DOC_FORMAT_TEXT));
    d_doc_dialect_free(&d);

    D_TESTS_DOC_F_CHECK(d_doc_dialect_init(&d, D_DOC_FORMAT_PDF) == 0);
    D_TESTS_DOC_F_CHECK(d_doc_dialect_renderer(&d) == NULL);
    text = d_doc_dialect_text(&d, &length);
    D_TESTS_DOC_F_CHECK((text[0] == '\0') && (length == 0u));
    D_TESTS_DOC_F_CHECK(d_doc_dialect_failed(&d) == 0);
    d_doc_dialect_clear(&d);
    d_doc_dialect_free(&d);
    D_TESTS_DOC_F_CHECK(d_doc_dialect_init(NULL, D_DOC_FORMAT_TEXT) == 0);

    {
        djinterp::DDocumentDialect cpp =
            djinterp::make_document_dialect(djinterp::DDocumentFormat::html);

        (void)d_doc_dialect_init(&d, D_DOC_FORMAT_HTML);
        (void)d_doc_render_paragraph(d_doc_dialect_renderer(&d), "x", 1u,
                                     NULL);
        d_doc_dialect_clear(&d);
        (void)d_doc_render_heading(d_doc_dialect_renderer(&d), 2u, "a<b", 3u,
                                   NULL);
        cpp.renderer().heading(2u, "a<b", djinterp::DDocAttributes());
        text = d_doc_dialect_text(&d, &length);
        D_TESTS_DOC_F_CHECK(std::string(text, length) == cpp.str());
        D_TESTS_DOC_F_CHECK(cpp.str() == "<h2>a&lt;b</h2>\n");
        d_doc_dialect_free(&d);
    }

    {
        struct dj_string out = { 0u, NULL, 0u };

        D_TESTS_DOC_F_CHECK(d_doc_render_to_string(
            D_DOC_FORMAT_WIKI, d_doc_table_render_template, NULL, NULL,
            &out) == 1);
        D_TESTS_DOC_F_CHECK(out.size == 0u);
        D_TESTS_DOC_F_CHECK(d_doc_render_to_string(
            D_DOC_FORMAT_TEXT, NULL, NULL, NULL, &out) == 0);
        D_TESTS_DOC_F_CHECK(d_doc_render_to_string(
            D_DOC_FORMAT_TEXT, d_doc_table_render_template, NULL, NULL,
            NULL) == 0);
        d_string_free_contents(&out);
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_doc_f_run
  Opens a test, then runs its group, or skips it below C++11.
*/
static void
d_tests_doc_f_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void           (*_group)(void)
)
{
    (void)d_test_suite_test(_suite, _name);
    (void)d_test_suite_describe(_suite, _description);

    if (_group == NULL)
    {
        (void)d_test_suite_skip(_suite,
                                "below C++11, the document module's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_F_GROUP
//   macro: a group, or NULL below C++11.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_TESTS_DOC_F_GROUP(group) (group)
#else
    #define D_TESTS_DOC_F_GROUP(group) NULL
#endif

/*
d_tests_document_parity_format_block
  The block for the formats, C's against C++'s.
*/
void
d_tests_document_parity_format_block(
    dj_test_suite* _suite
)
{
    g_format_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "document_format.h and document_dialect.h");

    d_tests_doc_f_run(_suite, "catalogue",
        "each format has one name, extension and class in both tiers",
        D_TESTS_DOC_F_GROUP(d_tests_doc_f_catalogue_group));
    d_tests_doc_f_run(_suite, "tokens",
        "every token reads as one format in both tiers, under every fallback",
        D_TESTS_DOC_F_GROUP(d_tests_doc_f_tokens_group));
    d_tests_doc_f_run(_suite, "dialects",
        "each format's dialect is served or not alike, and renders alike",
        D_TESTS_DOC_F_GROUP(d_tests_doc_f_dialects_group));

    g_format_suite = NULL;

    return;
}
