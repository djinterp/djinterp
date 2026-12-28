/*******************************************************************************
* djinterp [parse.commonmark]                                 commonmark_tests.h
*
* The CommonMark reader's suite in DTest's C face (modules/test/c/
* test_suite.h): the events a text is read as, with their spans and flags;
* text decoded and what cannot be read replaced; the limits on nesting and
* storage; the tree built over the events, which gives them back; the
* specification's examples, each rendered as the specification gives it, and
* what its rules settle that none of them shows; and the pages a renderer
* reads, with what it refuses at its line and column.
*   Two faces, chosen by DTEST_SPEC_MODE: the section translation units see
* the reader and the fixtures; the runner, which defines DTEST_SPEC_MODE
* first, sees the tests and the spec provider,
* d_tests_parse_commonmark_spec().
*   THE DATA. The leaf writes each file of data/ into a unit as an array when
* it is configured, and the specification's text too where it finds one, so
* no test opens a file; d_tests_commonmark_datum finds each by its name.
*
* TABLE OF CONTENTS
* =================
* 1.  FIXTURES
*     --------
*     1.  Constants
*     2.  Records
*     3.  The fixtures' functions
* 2.  TESTS
*     -----
* 3.  SPEC
*     ----
*     1.  The provider
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSE_COMMONMARK_TESTS_H
#define DJINTERP_TESTS_C_PARSE_COMMONMARK_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs
#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <string.h>   // memcmp, memset, strlen
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark.h"       // the reader
    #include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark_tree.h"  // the tree
    #include "../../../../../../inc/djinterp/modules/parse/c/source/source_reader.h"        // d_source_init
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
// D_TESTS_COMMONMARK_EVENTS
//   constant: the most events a test records.
#define D_TESTS_COMMONMARK_EVENTS  256u
// D_TESTS_COMMONMARK_DIAGS
//   constant: the most diagnostics a test's sink stores.
#define D_TESTS_COMMONMARK_DIAGS   16u
// D_TESTS_COMMONMARK_HTML
//   constant: the bytes of HTML a test renders into.
#define D_TESTS_COMMONMARK_HTML    16384u
// D_TESTS_COMMONMARK_TRACE
//   constant: the bytes of a test's trace of events.
#define D_TESTS_COMMONMARK_TRACE   4096u
// D_TESTS_COMMONMARK_STORAGE
//   constant: the bytes of storage a reader is given where the build lets
// it take none from the heap.
#define D_TESTS_COMMONMARK_STORAGE 1048576u
// D_TESTS_COMMONMARK_EXAMPLE
//   constant: the most bytes of an example's text, and of its HTML; the
// specification's longest are under 200.
#define D_TESTS_COMMONMARK_EXAMPLE 2048u

// 1.2    Records
//------------------------------------------------------------------------------
// dj_tests_commonmark_datum
//   struct: one file of the suite's data, as the leaf wrote it: its name
// under data/, its bytes and their count.
struct dj_tests_commonmark_datum
{
    const char*          name;
    const unsigned char* bytes;
    size_t               size;
};

// dj_tests_commonmark_run
//   struct: one text read: its source, the reader and its sink, and the
// events it gave, which point into the reader until it is closed.
struct dj_tests_commonmark_run
{
    struct dj_source                  source;
    struct dj_parse_commonmark_reader reader;
    struct dj_parse_diag_sink         sink;
    struct dj_parse_diagnostic        items[D_TESTS_COMMONMARK_DIAGS];
    char                              text[2048];
    char                              facts[2048];
    struct dj_parse_commonmark_event  events[D_TESTS_COMMONMARK_EVENTS];
    size_t                            count;
    int                               last;
};

// dj_tests_commonmark_example
//   struct: one of the specification's examples: its number, the line of
// the specification it starts on, its text and the HTML it renders as, each
// with its tabs, which the specification writes as U+2192, put back; and
// the lines read so far, from which the next example's line is counted.
struct dj_tests_commonmark_example
{
    uint32_t number;
    uint32_t line;
    uint32_t lines;
    size_t   text_size;
    size_t   html_size;
    char     text[D_TESTS_COMMONMARK_EXAMPLE];
    char     html[D_TESTS_COMMONMARK_EXAMPLE];
};

// the data, as the leaf writes them
extern const struct dj_tests_commonmark_datum d_tests_commonmark_data[];
extern const size_t                          d_tests_commonmark_data_count;

// 1.3    The fixtures' functions
//------------------------------------------------------------------------------
/**
 * @brief Gives a reader static storage of a slot's where the build lets it
 *        take nothing from the heap; does nothing where it may.
 *
 * @param[in,out] _reader  the reader, before its first event.
 * @param[in]     _slot    0 to 2: one for each reader alive at once.
 */
void
d_tests_commonmark_storage(
    struct dj_parse_commonmark_reader* _reader,
    unsigned                           _slot
);

/**
 * @brief A file of the suite's data, by its name under data/.
 *
 * @param[in] _name  the name, as "refused/01_thematic_break.txt".
 * @return the file; NULL where the leaf wrote none of that name.
 */
const struct dj_tests_commonmark_datum*
d_tests_commonmark_datum(
    const char* _name
);

/**
 * @brief The specification's next example: the text between its opening
 *        fence and its ".", the HTML between that and its closing fence;
 *        a CR before a line's end dropped, as a checkout may add one.
 *
 * @param[in,out] _at       where the search starts; left after the
 *                          example.
 * @param[in]     _end      the specification's end.
 * @param[in,out] _example  the example, zeroed before the first; its
 *                          number one more, its line counted on.
 * @return true for an example; false at the end, or for one too long.
 */
bool
d_tests_commonmark_example_next(
    const char**                        _at,
    const char*                         _end,
    struct dj_tests_commonmark_example* _example
);

/**
 * @brief Readies a run over a text, its reader yet to give an event: its
 *        source, a sink where asked for, and its reader, with no storage
 *        given.
 *
 * @param[out] _run   the run.
 * @param[in]  _text  the text, borrowed until the run is closed.
 * @param[in]  _size  its bytes.
 * @param[in]  _sink  whether the reader reports to the run's sink.
 */
void
d_tests_commonmark_open(
    struct dj_tests_commonmark_run* _run,
    const char*                     _text,
    size_t                          _size,
    bool                            _sink
);

/**
 * @brief Readies a run over a text, with a sink, and reads every event.
 *
 * @param[out] _run   the run.
 * @param[in]  _text  the text, borrowed until the run is closed.
 * @param[in]  _size  its bytes.
 * @return true where the reader gave END; false for ERROR, or more events
 *         than the run records.
 */
bool
d_tests_commonmark_read(
    struct dj_tests_commonmark_run* _run,
    const char*                     _text,
    size_t                          _size
);

/**
 * @brief Releases a run's reader.
 *
 * @param[in,out] _run  the run.
 */
void
d_tests_commonmark_close(
    struct dj_tests_commonmark_run* _run
);

/**
 * @brief Whether a run's event at a place is of a kind and a node, at a line
 *        and a column, of a length.
 *
 * @param[in] _run     the run.
 * @param[in] _at      the event's place.
 * @param[in] _kind    its kind.
 * @param[in] _node    its node.
 * @param[in] _line    its line.
 * @param[in] _column  its column.
 * @param[in] _length  its span's bytes.
 * @return true where it is.
 */
bool
d_tests_commonmark_event_is(
    const struct dj_tests_commonmark_run* _run,
    size_t                                _at,
    int                                   _kind,
    int                                   _node,
    uint32_t                              _line,
    uint32_t                              _column,
    uint32_t                              _length
);

/**
 * @brief The first event of a run that enters, or stands for, a node.
 *
 * @param[in] _run   the run.
 * @param[in] _node  the node.
 * @return the event; NULL for none.
 */
const struct dj_parse_commonmark_event*
d_tests_commonmark_find(
    const struct dj_tests_commonmark_run* _run,
    int                                   _node
);

/**
 * @brief Writes the events a text is read as as one line: "+node" entering,
 *        "-node" leaving, "node" for a leaf, a text in quotes after it.
 *
 * @param[in]  _text      the text.
 * @param[out] _out       the trace, NUL-terminated.
 * @param[in]  _capacity  its bytes.
 * @return true where the reader gave END and the trace fit.
 */
bool
d_tests_commonmark_trace(
    const char* _text,
    char*       _out,
    size_t      _capacity
);

/**
 * @brief Renders a text as HTML, as the specification's examples give it,
 *        from the reader's events.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its bytes.
 * @param[out] _out       the HTML, NUL-terminated.
 * @param[in]  _capacity  its bytes.
 * @return true where the reader gave END and the HTML fit.
 */
bool
d_tests_commonmark_html(
    const char* _text,
    size_t      _size,
    char*       _out,
    size_t      _capacity
);

/**
 * @brief Whether a text's tree, walked, gives the events the reader gives
 *        for it, field for field.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return true where it does.
 */
bool
d_tests_commonmark_tree_matches(
    const char* _text,
    size_t      _size
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

bool
d_tests_commonmark_events_blocks(void);

bool
d_tests_commonmark_events_inlines(void);

bool
d_tests_commonmark_events_spans(void);

bool
d_tests_commonmark_events_flags(void);

bool
d_tests_commonmark_events_after_end(void);

bool
d_tests_commonmark_text_decoded(void);

bool
d_tests_commonmark_text_replaced(void);

bool
d_tests_commonmark_limits_depth(void);

bool
d_tests_commonmark_limits_storage(void);

bool
d_tests_commonmark_limits_pathological(void);

bool
d_tests_commonmark_tree_events(void);

bool
d_tests_commonmark_tree_storage(void);

bool
d_tests_commonmark_spec_examples(void);

bool
d_tests_commonmark_spec_rules(void);

bool
d_tests_commonmark_samples_prose(void);

bool
d_tests_commonmark_samples_refused(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parse_commonmark_events_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_events_rows[] =
{
    { "d_tests_commonmark_events_blocks",
      "every block, entered and left or given whole, with its depth",
      d_tests_commonmark_events_blocks, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_events_inlines",
      "every inline, with its text",
      d_tests_commonmark_events_inlines, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_events_spans",
      "offsets, lengths, lines and columns, across lines and endings",
      d_tests_commonmark_events_spans, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_events_flags",
      "each flag, a heading's level, a list's marker and start",
      d_tests_commonmark_events_flags, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_events_after_end",
      "END given again, ERROR given again",
      d_tests_commonmark_events_after_end, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_commonmark_text_rows
//   constant: the text block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_text_rows[] =
{
    { "d_tests_commonmark_text_decoded",
      "escapes resolved and references decoded, flagged",
      d_tests_commonmark_text_decoded, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_text_replaced",
      "U+0000 and bytes not UTF-8 as U+FFFD, each a warning at its place",
      d_tests_commonmark_text_replaced, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_commonmark_limits_rows
//   constant: the limits block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_limits_rows[] =
{
    { "d_tests_commonmark_limits_depth",
      "blocks and inlines past the nesting limit, and a reader's own",
      d_tests_commonmark_limits_depth, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_limits_storage",
      "the caller's storage alone, and storage too small",
      d_tests_commonmark_limits_storage, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_limits_pathological",
      "inputs that make a careless reader quadratic, read whole",
      d_tests_commonmark_limits_pathological, 0, NULL, NULL,
      __FILE__, __LINE__ }
};

// d_tests_parse_commonmark_tree_rows
//   constant: the tree block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_tree_rows[] =
{
    { "d_tests_commonmark_tree_events",
      "the tree, walked, gives back the events it was built from",
      d_tests_commonmark_tree_events, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_tree_storage",
      "caller storage that is full fails the tree, reported once",
      d_tests_commonmark_tree_storage, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_commonmark_spec_rows
//   constant: the specification block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_spec_rows[] =
{
    { "d_tests_commonmark_spec_examples",
      "each of the specification's examples, rendered as it gives it",
      d_tests_commonmark_spec_examples, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_spec_rules",
      "what the specification's rules settle and no example shows",
      d_tests_commonmark_spec_rules, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_commonmark_samples_rows
//   constant: the samples block's rows.
static const struct dj_test_case_spec d_tests_parse_commonmark_samples_rows[] =
{
    { "d_tests_commonmark_samples_prose",
      "a page of prose with every construct a man page renders",
      d_tests_commonmark_samples_prose, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_commonmark_samples_refused",
      "each construct a man page refuses, at its line and column",
      d_tests_commonmark_samples_refused, 0, NULL, NULL, __FILE__, __LINE__ }
};

// D_TESTS_COMMONMARK_BLOCK
//   macro: one block of the module's, from its name, its brief and its rows.
#define D_TESTS_COMMONMARK_BLOCK(_name, _brief, _rows)                        \
    { _name, _brief, _rows, sizeof(_rows) / sizeof(_rows[0]),                 \
      NULL, NULL, NULL, NULL, NULL }

// d_tests_parse_commonmark_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parse_commonmark_blocks[] =
{
    D_TESTS_COMMONMARK_BLOCK("events",
                             "the events a text is read as",
                             d_tests_parse_commonmark_events_rows),
    D_TESTS_COMMONMARK_BLOCK("text",
                             "text decoded, and what cannot be read",
                             d_tests_parse_commonmark_text_rows),
    D_TESTS_COMMONMARK_BLOCK("limits",
                             "nesting, storage and pathological inputs",
                             d_tests_parse_commonmark_limits_rows),
    D_TESTS_COMMONMARK_BLOCK("tree",
                             "the tree built over the events",
                             d_tests_parse_commonmark_tree_rows),
    D_TESTS_COMMONMARK_BLOCK("spec",
                             "the specification's examples",
                             d_tests_parse_commonmark_spec_rows),
    D_TESTS_COMMONMARK_BLOCK("samples",
                             "pages a man page renderer reads",
                             d_tests_parse_commonmark_samples_rows)
};

// d_tests_parse_commonmark_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_commonmark_module =
{
    "parse_commonmark",
    "parse/commonmark: the CommonMark reader and its tree",
    d_tests_parse_commonmark_blocks,
    sizeof(d_tests_parse_commonmark_blocks) /
        sizeof(d_tests_parse_commonmark_blocks[0]),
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
d_tests_parse_commonmark_spec(void)
{
    return &d_tests_parse_commonmark_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_COMMONMARK_TESTS_H
