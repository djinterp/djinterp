/*******************************************************************************
* djinterp [parse.man]                                               man_tests.h
*
* The man-page renderer's suite in DTest's C face (modules/test/c/test_suite.h):
* a description read and its format and shape checked; the prose's code
* spans read by each mode, and the errors and caveats a span can give; what
* mdoc cannot hold refused at its place; the page made from a description,
* its sections and its synopsis; each writer's output, held to a page
* written once and checked by hand and by mandoc's lint, and its escapes;
* and a hand-written mdoc page read, and djinterp's own page read back from
* its mdoc to the model it was written from.
*   Two faces, chosen by DTEST_SPEC_MODE: the section translation units see
* the renderer and the fixtures; the runner, which defines DTEST_SPEC_MODE
* first, sees the tests and the spec provider, d_tests_parse_man_spec().
*   THE DATA. The leaf writes each file of data/ into a unit as an array when
* it is configured, so no test opens a file; d_tests_man_datum finds each by
* its name. golden/ holds djinterp's page, dated December 20, 2026, in each
* form; pages/ the hand-written page; refused/ a page for each construct mdoc
* cannot hold.
*   DIAGNOSTICS are written as one line, a space between them: each as
* "line:column:code", its code's name as D_PARSE_MAN_CODES gives it.
*   A MODEL'S DUMP writes a page as one line, so two models can be held to
* each other: each node as its type's letter, its kind and its flags, its
* text and its children in brackets; a line's break is a space, texts side by
* side are one, runs of spaces are one, and what mdoc cannot hold is left
* out: a literal's language, and which of two kinds one macro writes a code
* span is (plain and literal, a setting and a djin, a command and a value).
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
    1.  Constants
    2.  Records
    3.  The fixtures' functions
2.  TESTS
    -----
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_PARSE_MAN_TESTS_H
#define DJINTERP_TESTS_C_PARSE_MAN_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs

#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <string.h>   // memcmp, strcmp, strlen, strstr
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // the renderer
    #include "../../../../../../inc/djinterp/modules/parse/c/source/source_reader.h"  // d_source_init
    // re_std
    #include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
#endif  // DTEST_SPEC_MODE


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// the fixtures are the section units' alone: the runner sees only the tests
// and the spec.
#ifndef DTEST_SPEC_MODE

// 1.1    Constants
//------------------------------------------------------------------------------
// D_TESTS_MAN_DIAGS
//   constant: the most diagnostics a test's sink stores.
#define D_TESTS_MAN_DIAGS   64u

// D_TESTS_MAN_TEXT
//   constant: the bytes of a sink's messages, and of its facts.
#define D_TESTS_MAN_TEXT    16384u

// D_TESTS_MAN_OUT
//   constant: the bytes a page's form is written into.
#define D_TESTS_MAN_OUT     65536u

// D_TESTS_MAN_DUMP
//   constant: the bytes of a model's dump.
#define D_TESTS_MAN_DUMP    65536u

// D_TESTS_MAN_DATE
//   constant: the date every page of the suite is given.
#define D_TESTS_MAN_DATE    "December 20, 2026"

// D_TESTS_MAN_SAME
//   macro: D_TEST_REQUIRE_TEXT over two NUL-terminated texts.
#define D_TESTS_MAN_SAME(_actual, _expected)                                  \
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(_actual),                            \
                        d_test_text_cstr(_expected))

// 1.2    Records
//------------------------------------------------------------------------------
// dj_tests_man_datum
//   struct: one file of the suite's data, as the leaf wrote it: its name
// under data/, its bytes and their count.
struct dj_tests_man_datum
{
    const char*          name;
    const unsigned char* bytes;
    size_t               size;
};

// dj_tests_man_run
//   struct: one page made: its sources, the description read, the page, and
// the sink its diagnostics went to.
struct dj_tests_man_run
{
    struct dj_source           description;
    struct dj_source           prose;
    struct dj_parse_man_help   help;
    struct dj_parse_man_page   page;
    struct dj_parse_diag_sink  sink;
    struct dj_parse_diagnostic items[D_TESTS_MAN_DIAGS];
    char                       text[D_TESTS_MAN_TEXT];
    char                       facts[D_TESTS_MAN_TEXT];
    bool                       read;
    bool                       built;
};

// dj_tests_man_out
//   struct: a form written into a buffer: its bytes, their count, and
// whether it ran out of room.
struct dj_tests_man_out
{
    char   bytes[D_TESTS_MAN_OUT];
    size_t used;
    bool   full;
};

// the data, as the leaf writes them
extern const struct dj_tests_man_datum dj_tests_man_data[];
extern const size_t                    dj_tests_man_data_count;

// 1.3    The fixtures' functions
//------------------------------------------------------------------------------
/**
 * @brief A file of the suite's data, by its name under data/.
 *
 * @param[in] _name  the name, as "golden/djinterp.1.expected".
 * @return the file; NULL where the leaf wrote none of that name.
 */
const struct dj_tests_man_datum*
d_tests_man_datum(
    const char* _name
);

/**
 * @brief Makes a page from a description and its prose, each a text, with
 *        the suite's date and the spans asked for; the run's sink takes
 *        every diagnostic.
 *
 * @param[out] _run          the run; d_tests_man_close frees it.
 * @param[in]  _description  the description, NUL-terminated.
 * @param[in]  _prose        the prose, NUL-terminated; NULL for none.
 * @param[in]  _spans        D_PARSE_MAN_SPANS_* bits.
 */
void
d_tests_man_make(
    struct dj_tests_man_run* _run,
    const char*              _description,
    const char*              _prose,
    unsigned                 _spans
);

/**
 * @brief Makes a page from djinterp's description, the suite's, and a
 *        prose, as d_tests_man_make does.
 *
 * @param[out] _run    the run.
 * @param[in]  _prose  the prose, NUL-terminated; NULL for none.
 * @param[in]  _spans  D_PARSE_MAN_SPANS_* bits.
 */
void
d_tests_man_djinterp(
    struct dj_tests_man_run* _run,
    const char*              _prose,
    unsigned                 _spans
);

/**
 * @brief Reads a page from an mdoc text, with the suite's date where it
 *        gives none.
 *
 * @param[out] _run   the run; d_tests_man_close frees it.
 * @param[in]  _text  the page, NUL-terminated.
 */
void
d_tests_man_mdoc(
    struct dj_tests_man_run* _run,
    const char*              _text
);

/**
 * @brief Frees what a run holds.
 *
 * @param[in,out] _run  the run.
 */
void
d_tests_man_close(
    struct dj_tests_man_run* _run
);

/**
 * @brief Writes a run's diagnostics as one line, as the header's
 *        DIAGNOSTICS gives them.
 *
 * @param[in]  _run       the run.
 * @param[out] _out       the line's place.
 * @param[in]  _capacity  its bytes.
 */
void
d_tests_man_diags(
    const struct dj_tests_man_run* _run,
    char*                          _out,
    size_t                         _capacity
);

/**
 * @brief Whether a run's diagnostics are those wanted; where they are not,
 *        what they are is noted.
 *
 * @param[in] _run    the run.
 * @param[in] _diags  the diagnostics wanted, as d_tests_man_diags writes
 *                    them.
 * @return true where they are.
 */
bool
d_tests_man_diags_are(
    const struct dj_tests_man_run* _run,
    const char*                    _diags
);

/**
 * @brief Writes a page in a form into a buffer, NUL-terminated.
 *
 * @param[in]  _page    the page.
 * @param[in]  _format  enum dj_parse_man_format.
 * @param[out] _out     the buffer.
 * @return what d_parse_man_write returned, false where the buffer filled.
 */
bool
d_tests_man_write(
    const struct dj_parse_man_page* _page,
    enum dj_parse_man_format        _format,
    struct dj_tests_man_out*        _out
);

/**
 * @brief Writes a page's model as one line, as the header's A MODEL'S DUMP
 *        gives it.
 *
 * @param[in]  _page      the page.
 * @param[out] _out       the line's place.
 * @param[in]  _capacity  its bytes.
 * @return true where it fit.
 */
bool
d_tests_man_dump(
    const struct dj_parse_man_page* _page,
    char*                           _out,
    size_t                          _capacity
);

/**
 * @brief The first node of a page, from the root down, of a type, and of a
 *        text where one is asked for.
 *
 * @param[in] _page  the page.
 * @param[in] _type  enum dj_parse_man_node.
 * @param[in] _text  the text, NUL-terminated; NULL for any.
 * @return the node's index; D_PARSE_MAN_NO_NODE for none.
 */
uint32_t
d_tests_man_find(
    const struct dj_parse_man_page* _page,
    int                             _type,
    const char*                     _text
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

bool
d_tests_man_help_reads(void);

bool
d_tests_man_help_format(void);

bool
d_tests_man_help_shape(void);

bool
d_tests_man_spans_forms(void);

bool
d_tests_man_spans_marks(void);

bool
d_tests_man_spans_modes(void);

bool
d_tests_man_spans_errors(void);

bool
d_tests_man_prose_sample(void);

bool
d_tests_man_prose_refused(void);

bool
d_tests_man_prose_sections(void);

bool
d_tests_man_page_sections(void);

bool
d_tests_man_page_synopsis(void);

bool
d_tests_man_page_head(void);

bool
d_tests_man_write_golden(void);

bool
d_tests_man_write_escapes(void);

bool
d_tests_man_write_brackets(void);

bool
d_tests_man_write_lines(void);

bool
d_tests_man_write_refused(void);

bool
d_tests_man_mdoc_hand(void);

bool
d_tests_man_mdoc_synopsis(void);

bool
d_tests_man_mdoc_round_trip(void);

bool
d_tests_man_mdoc_unread(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_man_help_rows
//   constant: the description block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_help_rows[] =
{
    { "d_tests_man_help_reads",
      "djinterp's descriptions read, their version 1.0",
      d_tests_man_help_reads, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_help_format",
      "no format, another, a major and a minor newer, each refused",
      d_tests_man_help_format, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_help_shape",
      "a member of the wrong type, or one that must be there and is not",
      d_tests_man_help_shape, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_man_spans_rows
//   constant: the code spans block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_spans_rows[] =
{
    { "d_tests_man_spans_forms",
      "each kind told by its form, and plain where it has none",
      d_tests_man_spans_forms, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_spans_marks",
      "each kind told by its mark, and a mark of no kind refused",
      d_tests_man_spans_marks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_spans_modes",
      "off, and options alone, against forms and markup",
      d_tests_man_spans_modes, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_spans_errors",
      "a name unknown, a value not taken, and a name near a known one",
      d_tests_man_spans_errors, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_man_prose_rows
//   constant: the prose block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_prose_rows[] =
{
    { "d_tests_man_prose_sample",
      "djinterp's prose read with nothing said, each kind in place",
      d_tests_man_prose_sample, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_prose_refused",
      "each construct mdoc cannot hold, refused at its place",
      d_tests_man_prose_refused, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_prose_sections",
      "text before the first heading, and a section the page makes",
      d_tests_man_prose_sections, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_man_page_rows
//   constant: the page block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_page_rows[] =
{
    { "d_tests_man_page_sections",
      "the sections made and the prose's, in mdoc(7)'s order",
      d_tests_man_page_sections, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_page_synopsis",
      "a line for the command and for each below it, their parts",
      d_tests_man_page_synopsis, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_page_head",
      "the page's name, line, section, date and system line",
      d_tests_man_page_head, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_man_write_rows
//   constant: the writers block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_write_rows[] =
{
    { "d_tests_man_write_golden",
      "djinterp's page in each form, as written once and checked",
      d_tests_man_write_golden, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_write_escapes",
      "roff's and CommonMark's escapes, each where it is needed",
      d_tests_man_write_escapes, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_write_brackets",
      "a bracket that is an option's own, and one before its value",
      d_tests_man_write_brackets, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_write_lines",
      "no line past 80 columns where its words let it, none ending blank",
      d_tests_man_write_lines, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_write_refused",
      "an output that refuses, and a form there is not",
      d_tests_man_write_refused, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_man_mdoc_rows
//   constant: the mdoc reader block's rows.
static const struct dj_test_case_spec dj_internal_tests_man_mdoc_rows[] =
{
    { "d_tests_man_mdoc_hand",
      "a hand-written page read, its mdoc kept as written",
      d_tests_man_mdoc_hand, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_mdoc_synopsis",
      "its synopsis lines: options, values, brackets and repeats",
      d_tests_man_mdoc_synopsis, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_mdoc_round_trip",
      "djinterp's page read back from its mdoc to the model it was",
      d_tests_man_mdoc_round_trip, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_man_mdoc_unread",
      "a page the mdoc reader stops at, said and not built",
      d_tests_man_mdoc_unread, 0, NULL, NULL, __FILE__, __LINE__ }
};

// D_TESTS_MAN_BLOCK
//   macro: one block of the module's, from its name, its brief and its rows.
#define D_TESTS_MAN_BLOCK(_name, _brief, _rows)                               \
    { _name, _brief, _rows, sizeof(_rows) / sizeof(_rows[0]),                 \
      NULL, NULL, NULL, NULL, NULL }

// dj_internal_tests_man_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_man_blocks[] =
{
    D_TESTS_MAN_BLOCK("description",
                      "the help description read and checked",
                      dj_internal_tests_man_help_rows),
    D_TESTS_MAN_BLOCK("spans",
                      "the prose's code spans, by each mode",
                      dj_internal_tests_man_spans_rows),
    D_TESTS_MAN_BLOCK("prose",
                      "the prose, and what mdoc cannot hold",
                      dj_internal_tests_man_prose_rows),
    D_TESTS_MAN_BLOCK("page",
                      "the page made from a description",
                      dj_internal_tests_man_page_rows),
    D_TESTS_MAN_BLOCK("writers",
                      "mdoc, man(7) and the wiki written",
                      dj_internal_tests_man_write_rows),
    D_TESTS_MAN_BLOCK("mdoc",
                      "a page read from mdoc",
                      dj_internal_tests_man_mdoc_rows)
};

// dj_internal_tests_man_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_man_module =
{
    "parse_man",
    "parse/man: the man-page renderer",
    dj_internal_tests_man_blocks,
    sizeof(dj_internal_tests_man_blocks) /
        sizeof(dj_internal_tests_man_blocks[0]),
    NULL,
    NULL,
    NULL
};

/**
 * @brief The suite's provider.
 *
 * @return the suite's spec, statically allocated.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parse_man_spec(void)
{
    return &dj_internal_tests_man_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_MAN_TESTS_H
