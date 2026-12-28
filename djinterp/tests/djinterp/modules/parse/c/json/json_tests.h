/*******************************************************************************
* djinterp [parse.json]                                             json_tests.h
*
* The JSON reader's suite in DTest's C face (modules/test/c/test_suite.h):
* the events a text is read as, with their spans; strings and their escapes;
* numbers, their grammar and their exact integers; every error at its line
* and column; the tree built over the events; RFC 8259's grammar, case by
* case; and the two descriptions a program wrote, read whole.
*   Two faces, chosen by DTEST_SPEC_MODE: the section translation units see
* the reader and the fixtures; the runner, which defines DTEST_SPEC_MODE
* first, sees the tests and the spec provider, d_tests_parse_json_spec().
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
* path:      /tests/djinterp/modules/parse/c/json/json_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSE_JSON_TESTS_H
#define DJINTERP_TESTS_C_PARSE_JSON_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs
#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <string.h>   // memcmp, memset, strlen
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"            // the reader
    #include "../../../../../../inc/djinterp/modules/parse/c/json/json_tree.h"       // the tree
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
// sizes
//   constant: the most events a text here is read as, and the most
// diagnostics a run's sink keeps.
// D_TESTS_JSON_EVENTS
//   constant: the most events a test records.
#define D_TESTS_JSON_EVENTS  160u
// D_TESTS_JSON_DIAGS
//   constant: the most diagnostics a test's sink stores.
#define D_TESTS_JSON_DIAGS   16u

// D_TESTS_JSON_SCRATCH
//   constant: the bytes of a run's scratch for decoded strings.
#define D_TESTS_JSON_SCRATCH  256u

// 1.2    Records
//------------------------------------------------------------------------------
// dj_tests_json_run
//   struct: one text's reading: its source, its reader, a sink on its own
// storage, and the events read, the last of them END or ERROR.
struct dj_tests_json_run
{
    struct dj_source            source;
    struct dj_parse_json_reader reader;
    struct dj_parse_diag_sink   sink;
    struct dj_parse_diagnostic  items[D_TESTS_JSON_DIAGS];
    char                        text[4096];
    char                        facts[4096];
    char                        scratch[D_TESTS_JSON_SCRATCH];
    struct dj_parse_json_event  events[D_TESTS_JSON_EVENTS];
    size_t                      count;
};

// 1.3    The fixtures' functions
//------------------------------------------------------------------------------
void
d_tests_json_open(
    struct dj_tests_json_run* _run,
    const char*               _text,
    size_t                    _size,
    unsigned                  _options,
    bool                      _scratch
);

size_t
d_tests_json_read_all(
    struct dj_tests_json_run* _run
);

bool
d_tests_json_read(
    struct dj_tests_json_run* _run,
    const char*               _text,
    unsigned                  _options
);

/**
 * @brief The kind of the last event a run read.
 *
 * @param[in] _run  the run.
 * @return the kind, or D_PARSE_JSON_EVENT_NONE where none was read.
 */
int
d_tests_json_last(
    const struct dj_tests_json_run* _run
);

bool
d_tests_json_diag_is(
    const struct dj_tests_json_run* _run,
    uint32_t                        _index,
    uint16_t                        _code,
    int                             _severity,
    uint32_t                        _line,
    uint32_t                        _column
);

bool
d_tests_json_message_is(
    const struct dj_tests_json_run* _run,
    uint32_t                        _index,
    const char*                     _message
);

bool
d_tests_json_event_is(
    const struct dj_tests_json_run* _run,
    size_t                          _index,
    int                             _kind,
    uint32_t                        _depth,
    const char*                     _text
);

bool
d_tests_json_span_is(
    const struct dj_parse_span* _span,
    uint32_t                    _offset,
    uint32_t                    _length,
    uint32_t                    _line,
    uint32_t                    _column
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================
// one test per concern, each in its block's unit.
bool
d_tests_json_events_scalars(void);

bool
d_tests_json_events_containers(void);

bool
d_tests_json_events_spans(void);

bool
d_tests_json_events_after_end(void);

bool
d_tests_json_strings_escapes(void);

bool
d_tests_json_strings_scratch(void);

bool
d_tests_json_strings_utf8(void);

bool
d_tests_json_strings_surrogates(void);

bool
d_tests_json_numbers_grammar(void);

bool
d_tests_json_numbers_refused(void);

bool
d_tests_json_numbers_integers(void);

bool
d_tests_json_numbers_limits(void);

bool
d_tests_json_errors_structure(void);

bool
d_tests_json_errors_slips(void);

bool
d_tests_json_errors_strings(void);

bool
d_tests_json_errors_depth(void);

bool
d_tests_json_errors_incomplete(void);

bool
d_tests_json_tree_shape(void);

bool
d_tests_json_tree_lookup(void);

bool
d_tests_json_tree_spans(void);

bool
d_tests_json_tree_duplicates(void);

bool
d_tests_json_tree_storage(void);

bool
d_tests_json_rfc_accepted(void);

bool
d_tests_json_rfc_refused(void);

bool
d_tests_json_samples_help(void);

bool
d_tests_json_samples_set(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parse_json_events_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec d_tests_parse_json_events_rows[] =
{
    { "d_tests_json_events_scalars",
      "each scalar as a text of its own",
      d_tests_json_events_scalars, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_events_containers",
      "objects and arrays, nested and empty, with their depths",
      d_tests_json_events_containers, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_events_spans",
      "every event's offset, length, line and column",
      d_tests_json_events_spans, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_events_after_end",
      "END and ERROR given again, and nothing reported again",
      d_tests_json_events_after_end, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_strings_rows
//   constant: the strings block's rows.
static const struct dj_test_case_spec d_tests_parse_json_strings_rows[] =
{
    { "d_tests_json_strings_escapes",
      "every escape RFC 8259 has, decoded",
      d_tests_json_strings_escapes, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_strings_scratch",
      "decoded in the scratch, or left with its size for the caller",
      d_tests_json_strings_scratch, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_strings_utf8",
      "UTF-8 kept as it stands, columns counted in code points",
      d_tests_json_strings_utf8, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_strings_surrogates",
      "pairs decoded; half a pair a warning, or I-JSON's error",
      d_tests_json_strings_surrogates, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_numbers_rows
//   constant: the numbers block's rows.
static const struct dj_test_case_spec d_tests_parse_json_numbers_rows[] =
{
    { "d_tests_json_numbers_grammar",
      "every part of the grammar, with its flags",
      d_tests_json_numbers_grammar, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_numbers_refused",
      "what the grammar refuses, each with its reason",
      d_tests_json_numbers_refused, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_numbers_integers",
      "the exact integer, however it is spelled",
      d_tests_json_numbers_integers, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_numbers_limits",
      "64 bits' ends, int32_t's ends, and exponents of any length",
      d_tests_json_numbers_limits, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_errors_rows
//   constant: the errors block's rows.
static const struct dj_test_case_spec d_tests_parse_json_errors_rows[] =
{
    { "d_tests_json_errors_structure",
      "empty, cut short, out of place, and more after the value",
      d_tests_json_errors_structure, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_errors_slips",
      "comments, single quotes, trailing commas and other words",
      d_tests_json_errors_slips, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_errors_strings",
      "bad escapes, control characters, and bytes that are not UTF-8",
      d_tests_json_errors_strings, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_errors_depth",
      "the nesting limit, the knob's and a reader's",
      d_tests_json_errors_depth, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_errors_incomplete",
      "errors the text's end alone causes, flagged so; no others",
      d_tests_json_errors_incomplete, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_tree_rows
//   constant: the tree block's rows.
static const struct dj_test_case_spec d_tests_parse_json_tree_rows[] =
{
    { "d_tests_json_tree_shape",
      "parents, children in order, counts and kinds",
      d_tests_json_tree_shape, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_tree_lookup",
      "members by name, elements by place, null apart from missing",
      d_tests_json_tree_lookup, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_tree_spans",
      "a container's span whole, a member's name's span",
      d_tests_json_tree_spans, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_tree_duplicates",
      "a name given twice: reported, noted, both kept, the first found",
      d_tests_json_tree_duplicates, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_tree_storage",
      "caller storage that fills, and the heap's that grows",
      d_tests_json_tree_storage, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_rfc_rows
//   constant: the rfc block's rows.
static const struct dj_test_case_spec d_tests_parse_json_rfc_rows[] =
{
    { "d_tests_json_rfc_accepted",
      "texts RFC 8259's grammar accepts",
      d_tests_json_rfc_accepted, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_rfc_refused",
      "texts it refuses, each with the code it is refused with",
      d_tests_json_rfc_refused, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_samples_rows
//   constant: the samples block's rows.
static const struct dj_test_case_spec d_tests_parse_json_samples_rows[] =
{
    { "d_tests_json_samples_help",
      "a program's whole description, read into a tree",
      d_tests_json_samples_help, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_json_samples_set",
      "a command's description, read into a tree",
      d_tests_json_samples_set, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_json_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parse_json_blocks[] =
{
    { "events",
      "the events a text is read as",
      d_tests_parse_json_events_rows,
      sizeof(d_tests_parse_json_events_rows) /
          sizeof(d_tests_parse_json_events_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "strings",
      "strings, their escapes and their UTF-8",
      d_tests_parse_json_strings_rows,
      sizeof(d_tests_parse_json_strings_rows) /
          sizeof(d_tests_parse_json_strings_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "numbers",
      "numbers, their grammar and their integers",
      d_tests_parse_json_numbers_rows,
      sizeof(d_tests_parse_json_numbers_rows) /
          sizeof(d_tests_parse_json_numbers_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "errors",
      "every error, at its line and column",
      d_tests_parse_json_errors_rows,
      sizeof(d_tests_parse_json_errors_rows) /
          sizeof(d_tests_parse_json_errors_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "tree",
      "the tree built over the events",
      d_tests_parse_json_tree_rows,
      sizeof(d_tests_parse_json_tree_rows) /
          sizeof(d_tests_parse_json_tree_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "rfc",
      "RFC 8259's grammar, case by case",
      d_tests_parse_json_rfc_rows,
      sizeof(d_tests_parse_json_rfc_rows) /
          sizeof(d_tests_parse_json_rfc_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "samples",
      "descriptions a program wrote, read whole",
      d_tests_parse_json_samples_rows,
      sizeof(d_tests_parse_json_samples_rows) /
          sizeof(d_tests_parse_json_samples_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// d_tests_parse_json_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_json_module =
{
    "parse_json",
    "parse/json: the JSON reader and its tree",
    d_tests_parse_json_blocks,
    sizeof(d_tests_parse_json_blocks) /
        sizeof(d_tests_parse_json_blocks[0]),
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
d_tests_parse_json_spec(void)
{
    return &d_tests_parse_json_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_JSON_TESTS_H
