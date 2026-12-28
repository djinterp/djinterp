/*******************************************************************************
* djinterp [parse.mdoc]                                             mdoc_tests.h
*
* The mdoc reader's suite in DTest's C face (modules/test/c/test_suite.h):
* each rule mdoc(7) and roff(7) state that the reader keeps, by the events a
* page is read as, with their spans, flags and diagnostics; the macros' table
* as mdoc(7)'s MACRO SYNTAX gives it; the limits on nesting and storage; the
* tree built over the events, which gives them back; and whole pages read
* through.
*   Two faces, chosen by DTEST_SPEC_MODE: the section translation units see
* the reader and the fixtures; the runner, which defines DTEST_SPEC_MODE
* first, sees the tests and the spec provider, d_tests_parse_mdoc_spec().
*   THE DATA. The leaf writes each file of data/ into a unit as an array when
* it is configured, and each page of a directory it is given too, so no test
* opens a file; d_tests_mdoc_datum finds each by its name.
*   TRACES. A trace writes a page's events as one line, a space between
* them: "+node:Macro" entering a node, "-node" leaving it, "text'..'" and
* "comment'..'" for the nodes with no children. An argument enters as
* "+argument:Macro-flag". A request's macro is its name, an unknown macro's
* its name too. The flags a trace is asked for follow the event in braces,
* one letter each: L line, N no space, ( opening, ) closing, | middle,
* E end of sentence, Q quoted, D decoded, F font, R replaced, I implied,
* U unclosed, B broken, X literal, T tab.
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
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSE_MDOC_TESTS_H
#define DJINTERP_TESTS_C_PARSE_MDOC_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs
#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <string.h>   // memcmp, memset, strcmp, strlen
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/mdoc/mdoc.h"             // the reader
    #include "../../../../../../inc/djinterp/modules/parse/c/mdoc/mdoc_tree.h"        // the tree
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
// D_TESTS_MDOC_EVENTS
//   constant: the most events a test records.
#define D_TESTS_MDOC_EVENTS   512u
// D_TESTS_MDOC_DIAGS
//   constant: the most diagnostics, notes among them, a test's sink stores.
#define D_TESTS_MDOC_DIAGS    32u
// D_TESTS_MDOC_TRACE
//   constant: the bytes of a test's trace of events.
#define D_TESTS_MDOC_TRACE    8192u
// D_TESTS_MDOC_STORAGE
//   constant: the bytes of storage a reader is given where the build lets
// it take none from the heap.
#define D_TESTS_MDOC_STORAGE  1048576u
// D_TESTS_MDOC_ALL_FLAGS
//   constant: every flag a trace can write.
#define D_TESTS_MDOC_ALL_FLAGS  0x00007FFFu

// 1.2    Records
//------------------------------------------------------------------------------
// dj_tests_mdoc_datum
//   struct: one file of the suite's data, as the leaf wrote it: its name
// under data/, or under given/ for a page of the directory the leaf was
// given, its bytes and their count.
struct dj_tests_mdoc_datum
{
    const char*          name;
    const unsigned char* bytes;
    size_t               size;
};

// dj_tests_mdoc_run
//   struct: one page read: its source, the reader and its sink, and the
// events it gave, which point into the reader until it is closed.
struct dj_tests_mdoc_run
{
    struct dj_source            source;
    struct dj_parse_mdoc_reader reader;
    struct dj_parse_diag_sink   sink;
    struct dj_parse_diagnostic  items[D_TESTS_MDOC_DIAGS];
    char                        text[4096];
    char                        facts[4096];
    struct dj_parse_mdoc_event  events[D_TESTS_MDOC_EVENTS];
    size_t                      count;
    int                         last;
};

// the data, as the leaf writes them
extern const struct dj_tests_mdoc_datum d_tests_mdoc_data[];
extern const size_t                     d_tests_mdoc_data_count;

// 1.3    The fixtures' functions
//------------------------------------------------------------------------------
/**
 * @brief Gives a reader static storage of a slot's where the build lets it
 *        take none from the heap; with the heap, gives it none.
 *
 * @param[in,out] _reader  the reader, yet to give an event.
 * @param[in]     _slot    which storage, 0 to 2, so that readers open at once
 *                         hold their own.
 */
void
d_tests_mdoc_storage(
    struct dj_parse_mdoc_reader* _reader,
    unsigned                     _slot
);

/**
 * @brief A file of the suite's data, by its name under data/.
 *
 * @param[in] _name  the name, as "pages/mdoc_reader.3.txt".
 * @return the file; NULL where the leaf wrote none of that name.
 */
const struct dj_tests_mdoc_datum*
d_tests_mdoc_datum(
    const char* _name
);

/**
 * @brief Readies a run over a text, its reader yet to give an event: its
 *        source, its sink where asked for, and its reader with options.
 *
 * @param[out] _run      the run.
 * @param[in]  _text     the text.
 * @param[in]  _size     its bytes.
 * @param[in]  _sink     whether the run's sink takes the diagnostics.
 * @param[in]  _options  the reader's options, D_PARSE_MDOC_OPT_*.
 */
void
d_tests_mdoc_open(
    struct dj_tests_mdoc_run* _run,
    const char*               _text,
    size_t                    _size,
    bool                      _sink,
    unsigned                  _options
);

/**
 * @brief Readies a run over a text, with a sink and options, and reads every
 *        event but the last, which `last` holds.
 *
 * @param[out] _run      the run, to be closed.
 * @param[in]  _text     the text.
 * @param[in]  _size     its bytes.
 * @param[in]  _options  the reader's options, D_PARSE_MDOC_OPT_*.
 * @return true where the reader gave END; false for ERROR, or more events
 *         than the run holds.
 */
bool
d_tests_mdoc_read(
    struct dj_tests_mdoc_run* _run,
    const char*               _text,
    size_t                    _size,
    unsigned                  _options
);

/**
 * @brief Releases a run's reader.
 *
 * @param[in,out] _run  the run.
 */
void
d_tests_mdoc_close(
    struct dj_tests_mdoc_run* _run
);

/**
 * @brief The first event of a run, from a place on, that enters, or stands
 *        for, a node of a type and a macro.
 *
 * @param[in] _run    the run.
 * @param[in] _from   the first event looked at.
 * @param[in] _node   the node's type, enum dj_parse_mdoc_node.
 * @param[in] _macro  its macro, enum dj_parse_mdoc_macro.
 * @return the event's place; the run's count for none.
 */
size_t
d_tests_mdoc_find(
    const struct dj_tests_mdoc_run* _run,
    size_t                          _from,
    int                             _node,
    int                             _macro
);

/**
 * @brief The first event of a run that stands for a text, by its text.
 *
 * @param[in] _run   the run.
 * @param[in] _text  the text, NUL-terminated.
 * @return the event; NULL for none.
 */
const struct dj_parse_mdoc_event*
d_tests_mdoc_word(
    const struct dj_tests_mdoc_run* _run,
    const char*                     _text
);

/**
 * @brief Writes the events a text is read as as one line, as the header's
 *        TRACES gives them.
 *
 * @param[in]  _text      the text, NUL-terminated.
 * @param[in]  _options   the reader's options, D_PARSE_MDOC_OPT_*.
 * @param[in]  _flags     the flags written, D_PARSE_MDOC_FLAG_*; 0 for none.
 * @param[out] _out       the trace's place.
 * @param[in]  _capacity  its bytes.
 * @return true where the reader gave END and the trace fit.
 */
bool
d_tests_mdoc_trace(
    const char* _text,
    unsigned    _options,
    uint32_t    _flags,
    char*       _out,
    size_t      _capacity
);

/**
 * @brief Writes the diagnostics a text is read with as one line, a space
 *        between them: each as "line:column:code", its code's name as
 *        D_PARSE_MDOC_CODES gives it, a note's too.
 *
 * @param[in]  _text      the text, NUL-terminated.
 * @param[out] _out       the line's place.
 * @param[in]  _capacity  its bytes.
 * @return true where every diagnostic was stored and the line fit.
 */
bool
d_tests_mdoc_diags(
    const char* _text,
    char*       _out,
    size_t      _capacity
);

/**
 * @brief Whether a text traces as wanted, with the flags asked for, and is
 *        read with the diagnostics wanted; where it is not, what it reads
 *        as is noted.
 *
 * @param[in] _text   the text, NUL-terminated.
 * @param[in] _flags  the flags the trace writes, D_PARSE_MDOC_FLAG_*.
 * @param[in] _trace  the trace wanted.
 * @param[in] _diags  the diagnostics wanted, as d_tests_mdoc_diags writes
 *                    them.
 * @return true where it is.
 */
bool
d_tests_mdoc_reads_as(
    const char* _text,
    uint32_t    _flags,
    const char* _trace,
    const char* _diags
);

/**
 * @brief Whether a text's events keep the reader's promises: each ENTER
 *        has its EXIT, of the same node, at the same depth, which counts
 *        the open nodes; each span lies in the text; END comes after the
 *        document's EXIT, and again at every call after.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its bytes.
 * @param[out] _errors    the errors reported; may be NULL.
 * @param[out] _warnings  the warnings reported; may be NULL.
 * @return true where they do and the reader gave END.
 */
bool
d_tests_mdoc_well_formed(
    const char* _text,
    size_t      _size,
    uint32_t*   _errors,
    uint32_t*   _warnings
);

/**
 * @brief Whether a text's tree, walked, gives the events the reader gives
 *        it, node for node.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return true where it does.
 */
bool
d_tests_mdoc_tree_matches(
    const char* _text,
    size_t      _size
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

bool
d_tests_mdoc_events_document(void);

bool
d_tests_mdoc_events_spans(void);

bool
d_tests_mdoc_events_after_end(void);

bool
d_tests_mdoc_macros_table(void);

bool
d_tests_mdoc_macros_names(void);

bool
d_tests_mdoc_macros_words(void);

bool
d_tests_mdoc_macros_calls(void);

bool
d_tests_mdoc_blocks_full_explicit(void);

bool
d_tests_mdoc_blocks_full_implicit(void);

bool
d_tests_mdoc_blocks_partial_explicit(void);

bool
d_tests_mdoc_blocks_partial_implicit(void);

bool
d_tests_mdoc_blocks_lists(void);

bool
d_tests_mdoc_blocks_columns(void);

bool
d_tests_mdoc_blocks_synopsis(void);

bool
d_tests_mdoc_blocks_broken(void);

bool
d_tests_mdoc_delims_kinds(void);

bool
d_tests_mdoc_delims_examples(void);

bool
d_tests_mdoc_delims_spacing(void);

bool
d_tests_mdoc_delims_sentences(void);

bool
d_tests_mdoc_roff_comments(void);

bool
d_tests_mdoc_roff_escapes(void);

bool
d_tests_mdoc_roff_quoting(void);

bool
d_tests_mdoc_roff_strings(void);

bool
d_tests_mdoc_roff_requests(void);

bool
d_tests_mdoc_text_lines(void);

bool
d_tests_mdoc_text_replaced(void);

bool
d_tests_mdoc_limits_depth(void);

bool
d_tests_mdoc_limits_storage(void);

bool
d_tests_mdoc_tree_events(void);

bool
d_tests_mdoc_tree_storage(void);

bool
d_tests_mdoc_pages_written(void);

bool
d_tests_mdoc_pages_given(void);

bool
d_tests_mdoc_pages_mandoc(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parse_mdoc_events_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_events_rows[] =
{
    { "d_tests_mdoc_events_document",
      "the document, its nodes entered and left or given whole, by depth",
      d_tests_mdoc_events_document, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_events_spans",
      "offsets, lengths, lines and columns, across lines and endings",
      d_tests_mdoc_events_spans, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_events_after_end",
      "END given again, ERROR given again",
      d_tests_mdoc_events_after_end, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_macros_rows
//   constant: the macros block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_macros_rows[] =
{
    { "d_tests_mdoc_macros_table",
      "each macro's class, callable and parsed, as MACRO SYNTAX gives them",
      d_tests_mdoc_macros_table, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_macros_names",
      "macros, nodes and arguments found and named, and names unknown",
      d_tests_mdoc_macros_names, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_macros_words",
      "the words each macro takes, the rest of the line read on",
      d_tests_mdoc_macros_words, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_macros_calls",
      "callable macros called from parsed lines, and the rest as words",
      d_tests_mdoc_macros_calls, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_blocks_rows
//   constant: the blocks block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_blocks_rows[] =
{
    { "d_tests_mdoc_blocks_full_explicit",
      "displays, lists, font and keep blocks, to their closing macros",
      d_tests_mdoc_blocks_full_explicit, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_full_implicit",
      "sections, subsections, the description and items, to what ends them",
      d_tests_mdoc_blocks_full_implicit, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_partial_explicit",
      "enclosures to their closing macros, on one line or many",
      d_tests_mdoc_blocks_partial_explicit, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_partial_implicit",
      "enclosures to the end of the line or a trailing delimiter",
      d_tests_mdoc_blocks_partial_implicit, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_lists",
      "each list type's items, heads and bodies",
      d_tests_mdoc_blocks_lists, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_columns",
      "column lists' cells, by Ta and by tab, and items implied",
      d_tests_mdoc_blocks_columns, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_synopsis",
      "Nm and Vt as blocks where they begin a SYNOPSIS line",
      d_tests_mdoc_blocks_synopsis, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_blocks_broken",
      "blocks broken, left open and closed by nothing, each reported",
      d_tests_mdoc_blocks_broken, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_delims_rows
//   constant: the delimiters block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_delims_rows[] =
{
    { "d_tests_mdoc_delims_kinds",
      "opening, closing and middle delimiters, and words that are not",
      d_tests_mdoc_delims_kinds, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_delims_examples",
      "mdoc(7)'s examples of delimiters around and inside enclosures",
      d_tests_mdoc_delims_examples, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_delims_spacing",
      "Ns, Ap, Pf, Sm and \\c taking spaces away",
      d_tests_mdoc_delims_spacing, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_delims_sentences",
      "words and lines that end a sentence, and those that do not",
      d_tests_mdoc_delims_sentences, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_roff_rows
//   constant: the roff block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_roff_rows[] =
{
    { "d_tests_mdoc_roff_comments",
      "comments, kept or not, and lines that hold only a comment",
      d_tests_mdoc_roff_comments, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_roff_escapes",
      "characters, strings, fonts and spacing escapes, and unknown ones",
      d_tests_mdoc_roff_escapes, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_roff_quoting",
      "quoted words, quotes in them, and a quote left open",
      d_tests_mdoc_roff_quoting, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_roff_strings",
      "strings defined, appended to, removed, renamed and undefined",
      d_tests_mdoc_roff_strings, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_roff_requests",
      "requests kept, skipped with their bodies, and not supported",
      d_tests_mdoc_roff_requests, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_text_rows
//   constant: the text block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_text_rows[] =
{
    { "d_tests_mdoc_text_lines",
      "text lines, blank lines, continuations and literal text",
      d_tests_mdoc_text_lines, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_text_replaced",
      "U+0000 and bytes not UTF-8 as U+FFFD, each a warning at its place",
      d_tests_mdoc_text_replaced, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_limits_rows
//   constant: the limits block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_limits_rows[] =
{
    { "d_tests_mdoc_limits_depth",
      "blocks past the nesting limit, and a reader's own",
      d_tests_mdoc_limits_depth, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_limits_storage",
      "the caller's storage alone, and storage too small",
      d_tests_mdoc_limits_storage, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_tree_rows
//   constant: the tree block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_tree_rows[] =
{
    { "d_tests_mdoc_tree_events",
      "the tree, walked, gives back the events it was built from",
      d_tests_mdoc_tree_events, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_tree_storage",
      "caller storage that is full fails the tree, reported once",
      d_tests_mdoc_tree_storage, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_mdoc_pages_rows
//   constant: the pages block's rows.
static const struct dj_test_case_spec d_tests_parse_mdoc_pages_rows[] =
{
    { "d_tests_mdoc_pages_written",
      "the suite's pages read through, each section in place",
      d_tests_mdoc_pages_written, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_pages_given",
      "each page of the directory the leaf was given, read through",
      d_tests_mdoc_pages_given, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_mdoc_pages_mandoc",
      "mandoc's manuals and mdoc test inputs, read through",
      d_tests_mdoc_pages_mandoc, 0, NULL, NULL, __FILE__, __LINE__ }
};

// D_TESTS_MDOC_BLOCK
//   macro: one block of the module's, from its name, its brief and its rows.
#define D_TESTS_MDOC_BLOCK(_name, _brief, _rows)                              \
    { _name, _brief, _rows, sizeof(_rows) / sizeof(_rows[0]),                 \
      NULL, NULL, NULL, NULL, NULL }

// d_tests_parse_mdoc_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parse_mdoc_blocks[] =
{
    D_TESTS_MDOC_BLOCK("events",
                       "the events a page is read as",
                       d_tests_parse_mdoc_events_rows),
    D_TESTS_MDOC_BLOCK("macros",
                       "the macros' table, words and calls",
                       d_tests_parse_mdoc_macros_rows),
    D_TESTS_MDOC_BLOCK("blocks",
                       "each class of block, and blocks badly nested",
                       d_tests_parse_mdoc_blocks_rows),
    D_TESTS_MDOC_BLOCK("delimiters",
                       "delimiters, spacing and sentences",
                       d_tests_parse_mdoc_delims_rows),
    D_TESTS_MDOC_BLOCK("roff",
                       "roff(7): comments, escapes, quotes and requests",
                       d_tests_parse_mdoc_roff_rows),
    D_TESTS_MDOC_BLOCK("text",
                       "text lines, and what cannot be read",
                       d_tests_parse_mdoc_text_rows),
    D_TESTS_MDOC_BLOCK("limits",
                       "nesting and storage",
                       d_tests_parse_mdoc_limits_rows),
    D_TESTS_MDOC_BLOCK("tree",
                       "the tree built over the events",
                       d_tests_parse_mdoc_tree_rows),
    D_TESTS_MDOC_BLOCK("pages",
                       "whole pages read through",
                       d_tests_parse_mdoc_pages_rows)
};

// d_tests_parse_mdoc_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_mdoc_module =
{
    "parse_mdoc",
    "parse/mdoc: the mdoc reader and its tree",
    d_tests_parse_mdoc_blocks,
    sizeof(d_tests_parse_mdoc_blocks) /
        sizeof(d_tests_parse_mdoc_blocks[0]),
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
d_tests_parse_mdoc_spec(void)
{
    return &d_tests_parse_mdoc_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_MDOC_TESTS_H
