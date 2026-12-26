/*******************************************************************************
* djinterp [tools]                                             dawk_host_tests.h
*
* The suite for dawk's host face, in DTest's C spec form: what a program that
* runs awk inside itself - awk's djin, or a front end - uses of the
* interpreter. The output sink, which takes what print and printf write, and
* the error sink, which takes what they write to "/dev/stderr"; text input,
* read as a file operand is; a variable given as it stands; the poll, which
* a run asks whether to go on; the awk frame, dframe.h, whose rows give a
* run FS, OFS, RS and ORS; the block-end scanner, dscan.h, which finds
* where an awk block in another language's text ends; and what a program
* computes, where POSIX and the other awks settle it.
*   The frame is static, as a djin's is, so each of its tests leaves it as it
* found it: unbound, a root, in no registry.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
    1.  Sinks and runs
         1.  dj_tests_dawk_sink
         2.  dj_tests_dawk_run
2.  TESTS
    -----
    1.  Output
    2.  Input
    3.  Variables
    4.  The frame
    5.  The block-end scanner
    6.  The error sink
    7.  The poll
    8.  The language
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_TOOLS_DAWK_HOST_TESTS_H
#define DJINTERP_TESTS_TOOLS_DAWK_HOST_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/tools/dawk/dframe.h"   // d_awk_frame
#include "../../../../../inc/djinterp/tools/dawk/dinterp.h"  // d_awk_interp_*
#include "../../../../../inc/djinterp/tools/dawk/dscan.h"    // d_awk_scan_block


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// 1.1    Sinks and runs
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_dawk_sink
//   struct: a sink that keeps what it is given, counts writes and flushes,
// and refuses as a test asks.
struct dj_tests_dawk_sink
{
    char     bytes[2048];
    size_t   length;
    unsigned writes;
    unsigned flushes;
    unsigned refuse_from;  // the first write refused, from 1; 0 for none
    bool     flush_fails;
    bool     overflowed;
};

// the sink's write and flush, its user a struct dj_tests_dawk_sink
/**
 * @brief The sink's write: keeps the bytes, unless this write is one to refuse
 *        or they do not fit.
 *
 * @param[in,out] _user    the sink.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @return true when kept; false when refused, or they do not fit.
 */
bool
d_tests_dawk_sink_write(
    void*       _user,
    const char* _text,
    size_t      _length
);

/**
 * @brief The sink's flush: counted, and failing when a test asks.
 *
 * @param[in,out] _user  the sink.
 * @return true; false when the test asks the flush to fail.
 */
bool
d_tests_dawk_sink_flush(
    void* _user
);

// 1.1.2
// dj_tests_dawk_run
//   struct: a program, its run, and the sink the run writes to.
struct dj_tests_dawk_run
{
    struct dj_awk_program*    program;
    struct dj_awk_interp*     interp;
    struct dj_tests_dawk_sink out;
};

// parses _source and makes its run, writing to the run's own sink
/**
 * @brief Parses a source and makes its run, writing to the run's own sink.
 *
 * @param[out] _run     receives the run.
 * @param[in]  _source  the program's source.
 * @return true when the run is ready; false when the source does not parse or
 *         the run cannot be made.
 */
bool
d_tests_dawk_open(
    struct dj_tests_dawk_run* _run,
    const char*               _source
);

// frees what d_tests_dawk_open made
/**
 * @brief Releases what d_tests_dawk_open made.
 *
 * @param[in,out] _run  the run.
 */
void
d_tests_dawk_close(
    struct dj_tests_dawk_run* _run
);

// whether the sink holds exactly _expected
/**
 * @brief Whether a run's sink holds exactly what is expected.
 *
 * @param[in] _run       the run.
 * @param[in] _expected  what is expected.
 * @return true when it does; false otherwise.
 */
bool
d_tests_dawk_wrote(
    const struct dj_tests_dawk_run* _run,
    const char*                     _expected
);

// whether the run's error names _part
/**
 * @brief Whether a run's error names a part.
 *
 * @param[in] _run   the run.
 * @param[in] _part  the part.
 * @return true when it does; false otherwise.
 */
bool
d_tests_dawk_error_has(
    const struct dj_tests_dawk_run* _run,
    const char*                     _part
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Output
//------------------------------------------------------------------------------
bool
d_tests_dawk_output_print(void);

bool
d_tests_dawk_output_unredirected(void);

bool
d_tests_dawk_output_redirected(void);

bool
d_tests_dawk_output_flush(void);

bool
d_tests_dawk_output_refused(void);

bool
d_tests_dawk_output_flush_fails(void);

bool
d_tests_dawk_output_reset(void);

// 2.2    Input
//------------------------------------------------------------------------------
bool
d_tests_dawk_input_texts(void);

bool
d_tests_dawk_input_rs(void);

bool
d_tests_dawk_input_rs_regex(void);

bool
d_tests_dawk_input_argv(void);

bool
d_tests_dawk_input_operands(void);

bool
d_tests_dawk_input_getline(void);

bool
d_tests_dawk_input_refused(void);

// 2.3    Variables
//------------------------------------------------------------------------------
bool
d_tests_dawk_variable_as_given(void);

bool
d_tests_dawk_variable_numeric(void);

bool
d_tests_dawk_variable_refused(void);

// 2.4    The frame
//------------------------------------------------------------------------------
bool
d_tests_dawk_frame_declared(void);

bool
d_tests_dawk_frame_defaults(void);

bool
d_tests_dawk_frame_bound(void);

bool
d_tests_dawk_frame_as_given(void);

bool
d_tests_dawk_frame_once(void);

bool
d_tests_dawk_frame_child(void);

bool
d_tests_dawk_frame_registry(void);

bool
d_tests_dawk_frame_refused(void);

// 2.5    The block-end scanner
//------------------------------------------------------------------------------
bool
d_tests_dawk_scan_closed(void);

bool
d_tests_dawk_scan_unclosed(void);

bool
d_tests_dawk_scan_lexical(void);

bool
d_tests_dawk_scan_span(void);

bool
d_tests_dawk_scan_parser(void);

bool
d_tests_dawk_scan_refused(void);

// 2.6    The error sink
//------------------------------------------------------------------------------
bool
d_tests_dawk_errors_print(void);

bool
d_tests_dawk_errors_flush(void);

bool
d_tests_dawk_errors_refused(void);

bool
d_tests_dawk_errors_flush_fails(void);

bool
d_tests_dawk_errors_reset(void);

// 2.7    The poll
//------------------------------------------------------------------------------
bool
d_tests_dawk_poll_every(void);

bool
d_tests_dawk_poll_stops(void);

bool
d_tests_dawk_poll_records(void);

bool
d_tests_dawk_poll_none(void);

// 2.8    The language
//------------------------------------------------------------------------------
bool
d_tests_dawk_language_convfmt(void);

bool
d_tests_dawk_language_formats(void);

bool
d_tests_dawk_language_whole(void);

bool
d_tests_dawk_language_specials(void);

bool
d_tests_dawk_language_separators(void);

bool
d_tests_dawk_language_arguments(void);

bool
d_tests_dawk_language_fields(void);

bool
d_tests_dawk_language_printf(void);

bool
d_tests_dawk_language_calls(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_dawk_output_rows
//   constant: the output block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_output_rows[] =
{
    D_TEST_CASE(d_tests_dawk_output_print,
                "print and printf write to the sink, OFS and ORS with them"),
    D_TEST_CASE(d_tests_dawk_output_unredirected,
                "a rule with no action, and a redirection to /dev/stdout, "
                "write to the sink"),
    D_TEST_CASE(d_tests_dawk_output_redirected,
                "a redirection to a file goes to the file, not the sink"),
    D_TEST_CASE(d_tests_dawk_output_flush,
                "fflush() and fflush(\"/dev/stdout\") flush the sink, and "
                "so does the run's end; /dev/stderr's does not"),
    D_TEST_CASE(d_tests_dawk_output_refused,
                "a write the sink refuses stops the run as an error, which "
                "names the sink"),
    D_TEST_CASE(d_tests_dawk_output_flush_fails,
                "a flush that fails is fflush()'s -1, and an error at the "
                "run's end"),
    D_TEST_CASE(d_tests_dawk_output_reset,
                "no sink gives standard output back; a sink with no write "
                "is refused, the sink in place kept")
};

// dj_internal_tests_dawk_input_rows
//   constant: the input block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_input_rows[] =
{
    D_TEST_CASE(d_tests_dawk_input_texts,
                "texts read in turn, each its FILENAME, FNR counting within "
                "it and NR across"),
    D_TEST_CASE(d_tests_dawk_input_rs,
                "a text split by RS as a file is: a character, paragraphs, "
                "a last record with no separator, an empty text"),
    D_TEST_CASE(d_tests_dawk_input_rs_regex,
                "an RS of more than one character is a regular expression, "
                "`^` matching at each text's start"),
    D_TEST_CASE(d_tests_dawk_input_argv,
                "a text is an ARGV entry: deleted in BEGIN, it is not read; "
                "named like an assignment, it is still a text"),
    D_TEST_CASE(d_tests_dawk_input_operands,
                "texts among assignment operands and files, in order"),
    D_TEST_CASE(d_tests_dawk_input_getline,
                "getline and nextfile on the main input read texts"),
    D_TEST_CASE(d_tests_dawk_input_refused,
                "no name, an empty one, or no bytes for a length, is "
                "refused, ARGC as it was")
};

// dj_internal_tests_dawk_variable_rows
//   constant: the variables block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_variable_rows[] =
{
    D_TEST_CASE(d_tests_dawk_variable_as_given,
                "a value given as it stands, escapes and NUL bytes kept, "
                "where an assignment decodes"),
    D_TEST_CASE(d_tests_dawk_variable_numeric,
                "a value shaped like a number compares as one, as input "
                "does"),
    D_TEST_CASE(d_tests_dawk_variable_refused,
                "what is not a name, whole, is refused")
};

// dj_internal_tests_dawk_frame_rows
//   constant: the frame block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_frame_rows[] =
{
    D_TEST_CASE(d_tests_dawk_frame_declared,
                "the frame awk: fs, ofs, rs and ors, text, awk's defaults, "
                "no knob"),
    D_TEST_CASE(d_tests_dawk_frame_defaults,
                "an unbound frame gives a run awk's own separators"),
    D_TEST_CASE(d_tests_dawk_frame_bound,
                "bound rows split, join and end a run's records"),
    D_TEST_CASE(d_tests_dawk_frame_as_given,
                "a row's text reaches the run with no escape decoded"),
    D_TEST_CASE(d_tests_dawk_frame_once,
                "a row changed after the run is given its values, and a "
                "program's FS, change nothing in the other"),
    D_TEST_CASE(d_tests_dawk_frame_child,
                "a frame under awk gives its own bindings, awk's left as "
                "they were"),
    D_TEST_CASE(d_tests_dawk_frame_registry,
                "registered, the rows are set by full name, awk.fs"),
    D_TEST_CASE(d_tests_dawk_frame_refused,
                "no run, a frame not under awk, or a scope it lacks, is "
                "refused")
};

// dj_internal_tests_dawk_scan_rows
//   constant: the scanner block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_scan_rows[] =
{
    D_TEST_CASE(d_tests_dawk_scan_closed,
                "the brace at depth 0 closes; one in a string, a regular "
                "expression or a comment does not"),
    D_TEST_CASE(d_tests_dawk_scan_unclosed,
                "text ending before the block closes is UNCLOSED, flagged "
                "incomplete, inside a token or not"),
    D_TEST_CASE(d_tests_dawk_scan_lexical,
                "a newline ending a string or a regular expression, or a "
                "byte that begins no token, is LEXICAL"),
    D_TEST_CASE(d_tests_dawk_scan_span,
                "the sink's span is the end's position plus where the text "
                "starts"),
    D_TEST_CASE(d_tests_dawk_scan_parser,
                "each error's position is the one dawk's parser reports"),
    D_TEST_CASE(d_tests_dawk_scan_refused,
                "no text with a length is refused; no sink and no end are "
                "allowed")
};

// dj_internal_tests_dawk_errors_rows
//   constant: the error sink block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_errors_rows[] =
{
    D_TEST_CASE(d_tests_dawk_errors_print,
                "print and printf to /dev/stderr write to the error sink, "
                "the rest to the output sink"),
    D_TEST_CASE(d_tests_dawk_errors_flush,
                "fflush(\"/dev/stderr\") flushes the error sink, fflush() "
                "both, and so does the run's end"),
    D_TEST_CASE(d_tests_dawk_errors_refused,
                "a write the error sink refuses stops the run as an error, "
                "which names it"),
    D_TEST_CASE(d_tests_dawk_errors_flush_fails,
                "a flush that fails is fflush()'s -1, and no error at the "
                "run's end"),
    D_TEST_CASE(d_tests_dawk_errors_reset,
                "no error sink gives standard error back; a sink with no "
                "write is refused, the sink in place kept")
};

// dj_internal_tests_dawk_poll_rows
//   constant: the poll block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_poll_rows[] =
{
    D_TEST_CASE(d_tests_dawk_poll_every,
                "a run is asked every D_AWK_POLL_EVERY statements, and a "
                "short one never"),
    D_TEST_CASE(d_tests_dawk_poll_stops,
                "a run told to stop stops there: status 2, its error, no "
                "END, even in an empty loop"),
    D_TEST_CASE(d_tests_dawk_poll_records,
                "a run over its input is asked as it goes, and stops between "
                "records"),
    D_TEST_CASE(d_tests_dawk_poll_none,
                "no poll asks nothing; no interpreter is refused")
};

// dj_internal_tests_dawk_language_rows
//   constant: the language block's rows.
static const struct dj_test_case_spec dj_internal_tests_dawk_language_rows[] =
{
    D_TEST_CASE(d_tests_dawk_language_convfmt,
                "a number used as text is written by CONVFMT, whichever "
                "builtin uses it"),
    D_TEST_CASE(d_tests_dawk_language_formats,
                "a CONVFMT or an OFMT that is not for a number is never "
                "given one"),
    D_TEST_CASE(d_tests_dawk_language_whole,
                "a whole number is printed in full to below 2^64, and past "
                "it by the format"),
    D_TEST_CASE(d_tests_dawk_language_specials,
                "a special variable assigned nothing is nothing, not its "
                "default"),
    D_TEST_CASE(d_tests_dawk_language_separators,
                "a separator that can match nothing separates at each match "
                "of something"),
    D_TEST_CASE(d_tests_dawk_language_arguments,
                "NF given to a function is the number it is; an unset name "
                "can still become an array"),
    D_TEST_CASE(d_tests_dawk_language_fields,
                "a field, and $0, are the string or the number assigned to "
                "them, not what it looks like"),
    D_TEST_CASE(d_tests_dawk_language_printf,
                "printf keeps a text's NULs, and takes a star's negative as "
                "C does"),
    D_TEST_CASE(d_tests_dawk_language_calls,
                "srand() takes the time of day; system() tells a signal from "
                "an exit")
};

// dj_internal_tests_dawk_host_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_dawk_host_blocks[] =
{
    { "output",
      "the sink: what print and printf write",
      dj_internal_tests_dawk_output_rows,
      sizeof(dj_internal_tests_dawk_output_rows) /
          sizeof(dj_internal_tests_dawk_output_rows[0]) },
    { "input",
      "texts, read as file operands are",
      dj_internal_tests_dawk_input_rows,
      sizeof(dj_internal_tests_dawk_input_rows) /
          sizeof(dj_internal_tests_dawk_input_rows[0]) },
    { "variables",
      "d_awk_interp_set_variable",
      dj_internal_tests_dawk_variable_rows,
      sizeof(dj_internal_tests_dawk_variable_rows) /
          sizeof(dj_internal_tests_dawk_variable_rows[0]) },
    { "frame",
      "the awk frame, and d_awk_frame_apply",
      dj_internal_tests_dawk_frame_rows,
      sizeof(dj_internal_tests_dawk_frame_rows) /
          sizeof(dj_internal_tests_dawk_frame_rows[0]) },
    { "scanner",
      "the block-end scanner, d_awk_scan_block",
      dj_internal_tests_dawk_scan_rows,
      sizeof(dj_internal_tests_dawk_scan_rows) /
          sizeof(dj_internal_tests_dawk_scan_rows[0]) },
    { "errors",
      "the error sink: what print and printf write to /dev/stderr",
      dj_internal_tests_dawk_errors_rows,
      sizeof(dj_internal_tests_dawk_errors_rows) /
          sizeof(dj_internal_tests_dawk_errors_rows[0]) },
    { "poll",
      "d_awk_interp_set_poll: a run asks whether to go on",
      dj_internal_tests_dawk_poll_rows,
      sizeof(dj_internal_tests_dawk_poll_rows) /
          sizeof(dj_internal_tests_dawk_poll_rows[0]) },
    { "language",
      "what a program computes, where POSIX and the other awks settle it",
      dj_internal_tests_dawk_language_rows,
      sizeof(dj_internal_tests_dawk_language_rows) /
          sizeof(dj_internal_tests_dawk_language_rows[0]) }
};

// dj_internal_tests_dawk_host_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_dawk_host_module =
{
    "dawk_host",
    "tools/dawk: the face a host runs awk through",
    dj_internal_tests_dawk_host_blocks,
    sizeof(dj_internal_tests_dawk_host_blocks) /
        sizeof(dj_internal_tests_dawk_host_blocks[0])
};

// d_tests_dawk_host_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dawk_host_spec(void)
{
    return &dj_internal_tests_dawk_host_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_TOOLS_DAWK_HOST_TESTS_H
