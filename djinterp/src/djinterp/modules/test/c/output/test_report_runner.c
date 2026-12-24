/*******************************************************************************
* djinterp [test.output]                                    test_report_runner.c
*
* The runner's front end for a DTest report, for C: the builder of
* test_report_runner.h, which records into test_report.h's model and prints
* the console report as test_report_runner.hpp's DReportBuilder does.
*   The console is written a piece at a time, straight to where it goes, so
* printing never allocates; only the pass rates go through a dj_string, to
* share the model's formatting.
*   The documents are rendered in memory, then written loose, compressed or
* in one container, as test_report_runner.hpp's are.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_runner.h"  // corresponding header
// std
#include <errno.h>   // errno
#include <stdio.h>   // FILE, fopen, fwrite, fflush, fclose, fprintf, snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memset, strcmp, strerror(_s), strlen
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/util/document/document_bundle.h"  // dj_doc_bundle
#include "../../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_PDF
#include "../../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_COMPILER_*
#include "../../../../../../inc/djinterp/modules/test/c/output/test_packaging.h"  // d_test_report_packaging_init
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_pdf.h"  // d_test_report_render_pdf_table
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/c/util/output/output_packaging.h"  // dj_output_config
#include "../../../../../../inc/djinterp/modules/test/c/test_common.h"  // dj_test_int
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // dj_test_report
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // d_test_suite_color_on
#include "../../../../../../inc/djinterp/modules/test/c/test_suite_options.h"  // dj_test_suite_options
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

// 1.1    Where the console goes
//------------------------------------------------------------------------------

/**
 * @brief Opens a file with the C library, as every platform allows it, in
 *        binary mode, so each line ends "\n" on Windows too, byte for byte
 *        as the C++ builder writes it.
 *
 * @param[in] _path  the file.
 * @return the stream, or `NULL` with errno set.
 *
 * Microsoft's runtime is given fopen_s, which returns the errno fopen would
 * have set: it deprecates fopen (C4996), which /sdl makes an error.
 */
static
FILE*
d_internal_test_report_builder_fopen(
    const char* _path
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    FILE*         file   = NULL;
    const errno_t opened = fopen_s(&file,
                                   _path,
                                   "wb");

    // fopen_s answers with the reason, which errno is given
    if (opened != 0)
    {
        errno = opened;

        return NULL;
    }

    return file;
#else
    return fopen(_path,
                 "wb");
#endif  // D_ENV_COMPILER_MSVC_FAMILY
}

/**
 * @brief The system's text for an errno value.
 *
 * @param[in]  _error   the value.
 * @param[out] _reason  receives the text, cut to its room.
 * @param[in]  _size    the room, at least 1.
 * @return _reason.
 *
 * Microsoft's runtime is given strerror_s, which writes the same text: it
 * deprecates strerror (C4996), which /sdl makes an error.
 */
static
const char*
d_internal_test_report_builder_reason(
    int    _error,
    char*  _reason,
    size_t _size
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    (void)strerror_s(_reason,
                     _size,
                     _error);
#else
    const char* const text = strerror(_error);

    snprintf(_reason,
             _size,
             "%s",
             (text) ? text : "");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

    return _reason;
}

/**
 * @brief Finds where the console goes: the first set of the named output,
 *        the ostream, the builder's file, the options' stream and the
 *        console stream.
 *
 * @param[in]  _builder  the builder.
 * @param[out] _file     the C stream; `NULL` when an ostream wins or the
 *                       console goes nowhere.
 * @param[out] _ostream  the ostream; `NULL` unless it wins.
 *
 * A named output is the file the builder opened, `NULL` until it is open,
 * or nowhere for D_TEST_SUITE_OUTPUT_NONE.
 */
static
void
d_internal_test_report_builder_where(
    const struct dj_test_report_builder* _builder,
    FILE**                               _file,
    struct dj_ostream**                  _ostream
)
{
    *_file    = NULL;
    *_ostream = NULL;

    // an output by name: the file opened for it, or nowhere
    if (_builder->options.output != NULL)
    {
        *_file = _builder->opened;

        return;
    }

    // the ostream wins over every stream
    if (_builder->options.ostream != NULL)
    {
        *_ostream = _builder->options.ostream;

        return;
    }

    // the builder's file, the options' stream, the console stream
    if (_builder->file != NULL)
    {
        *_file = _builder->file;
    }
    else if (_builder->options.stream != NULL)
    {
        *_file = _builder->options.stream;
    }
    else
    {
        *_file = d_test_suite_console();
    }

    return;
}

/**
 * @brief Opens the named output when it is not yet open, and settles whether
 *        the console has colour, by the options and where it goes.
 *
 * @param[in,out] _builder  the builder.
 *
 * A named output that will not open is said on stderr, once; the console
 * then goes nowhere, and finish fails the run.
 */
static
void
d_internal_test_report_builder_refresh(
    struct dj_test_report_builder* _builder
)
{
    FILE*              file    = NULL;
    struct dj_ostream* ostream = NULL;

    // a named output, not yet open, not yet failed
    if ( (_builder->options.output != NULL)       &&
         (strcmp(_builder->options.output,
                 D_TEST_SUITE_OUTPUT_NONE) != 0)  &&
         (_builder->opened == NULL)               &&
         (!_builder->unopened) )
    {
        _builder->opened =
            d_internal_test_report_builder_fopen(_builder->options.output);

        // the report is lost, which the run must hear of
        if (_builder->opened == NULL)
        {
            char reason[128] = {0};

            _builder->unopened = true;

            fprintf(stderr,
                    "error: could not open the report's output '%s': %s\n",
                    _builder->options.output,
                    d_internal_test_report_builder_reason(errno,
                                                          reason,
                                                          sizeof(reason)));
        }
    }

    d_internal_test_report_builder_where(_builder,
                                         &file,
                                         &ostream);

    _builder->color = ( ( (file != NULL) ||
                          (ostream != NULL) ) &&
                        (d_test_suite_color_on(_builder->options.color,
                                               file,
                                               ostream)) );

    return;
}

// 1.2    Writing to the console
//------------------------------------------------------------------------------

/**
 * @brief Writes bytes to the console when it is on.
 *
 * @param[in] _builder  the builder.
 * @param[in] _text     the bytes; may hold a NUL.
 * @param[in] _length   how many.
 */
static
void
d_internal_test_report_builder_write(
    const struct dj_test_report_builder* _builder,
    const char*                          _text,
    size_t                               _length
)
{
    FILE*              file    = NULL;
    struct dj_ostream* ostream = NULL;

    // the console is off, or nothing to write
    if ( (!_builder->console)  ||
         (_text == NULL)       ||
         (_length == 0) )
    {
        return;
    }

    d_internal_test_report_builder_where(_builder,
                                         &file,
                                         &ostream);

    // the ostream, or the C stream
    if (ostream != NULL)
    {
        (void)d_ostream_write(ostream,
                              _text,
                              _length);
    }
    else if (file != NULL)
    {
        (void)fwrite(_text,
                     1,
                     _length,
                     file);
    }

    return;
}

/**
 * @brief Writes a C string to the console.
 *
 * @param[in] _builder  the builder.
 * @param[in] _cstr     the text; `NULL` writes nothing.
 */
static
void
d_internal_test_report_builder_put(
    const struct dj_test_report_builder* _builder,
    const char*                          _cstr
)
{
    // nothing to write
    if (_cstr == NULL)
    {
        return;
    }

    d_internal_test_report_builder_write(_builder,
                                         _cstr,
                                         strlen(_cstr));

    return;
}

/**
 * @brief Writes one of the report's texts to the console, NULs and all.
 *
 * @param[in] _builder  the builder.
 * @param[in] _text     the text.
 */
static
void
d_internal_test_report_builder_put_text(
    const struct dj_test_report_builder* _builder,
    const struct dj_string*              _text
)
{
    d_internal_test_report_builder_write(_builder,
                                         _text->text,
                                         _text->size);

    return;
}

/**
 * @brief Writes a size in decimal to the console.
 *
 * @param[in] _builder  the builder.
 * @param[in] _value    the size.
 */
static
void
d_internal_test_report_builder_put_size(
    const struct dj_test_report_builder* _builder,
    size_t                               _value
)
{
    char text[32] = {0};

    (void)snprintf(text,
                   sizeof(text),
                   "%zu",
                   _value);

    d_internal_test_report_builder_put(_builder,
                                       text);

    return;
}

/**
 * @brief Writes a rule and its line's end: D_TEST_REPORT_RULE_COLS copies of
 *        `_c`.
 *
 * @param[in] _builder  the builder.
 * @param[in] _c        the character.
 */
static
void
d_internal_test_report_builder_put_rule(
    const struct dj_test_report_builder* _builder,
    char                                 _c
)
{
    char   chunk[64] = {0};
    size_t left = (size_t)D_TEST_REPORT_RULE_COLS;

    memset(chunk,
           _c,
           sizeof(chunk));

    // a chunk at a time, for any width
    while (left != 0)
    {
        const size_t n = (left < sizeof(chunk)) ? left : sizeof(chunk);

        d_internal_test_report_builder_write(_builder,
                                             chunk,
                                             n);

        left -= n;
    }

    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return;
}

/**
 * @brief Writes a tag in its colour when the console has colour: green for
 *        a pass, yellow for a skip or a row not run, red for the rest.
 *
 * @param[in] _builder  the builder.
 * @param[in] _tag      the tag.
 * @param[in] _pass     whether it is a pass.
 * @param[in] _skip     whether it is a skip, or not run.
 */
static
void
d_internal_test_report_builder_put_paint(
    const struct dj_test_report_builder* _builder,
    const char*                          _tag,
    bool                                 _pass,
    bool                                 _skip
)
{
    // the console has colour
    if (_builder->color)
    {
        d_internal_test_report_builder_put(_builder,
                                           (_pass) ? D_TEST_SUITE_SGR_PASS
                                           : (_skip) ? D_TEST_SUITE_SGR_SKIP
                                                     : D_TEST_SUITE_SGR_FAIL);
    }

    d_internal_test_report_builder_put(_builder,
                                       _tag);

    // the colour ends with the tag
    if (_builder->color)
    {
        d_internal_test_report_builder_put(_builder,
                                           D_TEST_SUITE_SGR_RESET);
    }

    return;
}

/**
 * @brief Writes [PASS] or [FAIL], in its colour.
 *
 * @param[in] _builder  the builder.
 * @param[in] _ok       whether it passed.
 */
static
void
d_internal_test_report_builder_put_symbol(
    const struct dj_test_report_builder* _builder,
    bool                                 _ok
)
{
    d_internal_test_report_builder_put_paint(_builder,
                                             (_ok) ? "[PASS]" : "[FAIL]",
                                             _ok,
                                             false);

    return;
}

/**
 * @brief Writes a row's tag for its status, in its colour.
 *
 * @param[in] _builder  the builder.
 * @param[in] _status   the status.
 * @param[in] _not_run  whether the run stopped before the row.
 *
 * [PASS], [FAIL] (failed or errored), [SKIP], [NOT RUN] for a row the run
 * stopped before, or [....] while pending.
 */
static
void
d_internal_test_report_builder_put_status(
    const struct dj_test_report_builder* _builder,
    dj_test_status                       _status,
    bool                                 _not_run
)
{
    // the run stopped before it
    if (_not_run)
    {
        d_internal_test_report_builder_put_paint(_builder,
                                                 "[NOT RUN]",
                                                 false,
                                                 true);

        return;
    }

    switch (_status)
    {
        case D_TEST_STATUS_PASSED:
        {
            d_internal_test_report_builder_put_paint(_builder,
                                                     "[PASS]",
                                                     true,
                                                     false);

            break;
        }

        case D_TEST_STATUS_SKIPPED:
        {
            d_internal_test_report_builder_put_paint(_builder,
                                                     "[SKIP]",
                                                     false,
                                                     true);

            break;
        }

        case D_TEST_STATUS_PENDING:
        {
            d_internal_test_report_builder_put(_builder,
                                               "[....]");

            break;
        }

        default:
        {
            d_internal_test_report_builder_put_paint(_builder,
                                                     "[FAIL]",
                                                     false,
                                                     false);

            break;
        }
    }

    return;
}

/**
 * @brief Writes a time as both faces print it, in the options' unit.
 *
 * @param[in] _builder  the builder.
 * @param[in] _ns       the time, in nanoseconds.
 */
static
void
d_internal_test_report_builder_put_time(
    const struct dj_test_report_builder* _builder,
    double                               _ns
)
{
    char text[48] = {0};

    (void)d_test_suite_format_time(_ns,
                                   _builder->options.time_unit,
                                   text,
                                   sizeof(text));

    d_internal_test_report_builder_put(_builder,
                                       text);

    return;
}

/**
 * @brief Writes "passed/total" or a pass rate, as the model formats them.
 *
 * @param[in] _builder  the builder.
 * @param[in] _passed   how many passed.
 * @param[in] _total    how many there were.
 * @param[in] _rate     `true` for the rate, `false` for the ratio.
 *
 * A figure memory could not be had for is left out.
 */
static
void
d_internal_test_report_builder_put_figure(
    const struct dj_test_report_builder* _builder,
    size_t                               _passed,
    size_t                               _total,
    bool                                 _rate
)
{
    struct dj_string text = {0};
    const bool       made = (_rate) ? d_test_report_pass_rate(_passed,
                                                              _total,
                                                              &text)
                                    : d_test_report_ratio(_passed,
                                                          _total,
                                                          &text);

    // the figure was made
    if (made)
    {
        d_internal_test_report_builder_put_text(_builder,
                                                &text);
    }

    d_string_free_contents(&text);

    return;
}

/**
 * @brief Adds up, across a module's rows, the rows a stop left, whether any
 *        row was timed, and the rows' time.
 *
 * @param[in]     _module   the module.
 * @param[in,out] _not_run  the rows not run, added to.
 * @param[in,out] _timed    whether any was timed, or'd into.
 * @param[in,out] _elapsed  the rows' time in nanoseconds, added to.
 */
static
void
d_internal_test_report_builder_figures(
    const struct dj_test_report_module* _module,
    size_t*                             _not_run,
    bool*                               _timed,
    double*                             _elapsed
)
{
    size_t u = 0;

    // each of its units
    for (u = 0; u < _module->unit_count; ++u)
    {
        const struct dj_test_report_unit* const unit = &_module->units[u];
        size_t                                  r    = 0;

        // each of its rows
        for (r = 0; r < unit->check_count; ++r)
        {
            *_not_run += (unit->checks[r].not_run) ? 1u : 0u;
            *_timed    = ( (*_timed) ||
                           (unit->checks[r].timed) );
            *_elapsed += unit->checks[r].elapsed_ns;
        }
    }

    return;
}

// 1.3    Where results go
//------------------------------------------------------------------------------

/**
 * @brief Gives the module results go in, opening the default one, "tests",
 *        when none is open.
 *
 * @param[in,out] _builder  the builder.
 * @return the module; `NULL` when the module last asked for could not be
 *         had.
 */
static
struct dj_test_report_module*
d_internal_test_report_builder_ensure(
    struct dj_test_report_builder* _builder
)
{
    // no module is open, and none failed
    if ( (!_builder->have_module) &&
         (!_builder->module_dropped) )
    {
        (void)d_test_report_builder_module(_builder,
                                           "tests",
                                           NULL);
    }

    // the module last asked for could not be had
    if ( (_builder->module_dropped) ||
         (!_builder->have_module) )
    {
        return NULL;
    }

    return &_builder->report.modules[_builder->module_index];
}

// dj_internal_test_report_builder_target
//   enum: where a check goes: nowhere, as no unit is open; lost, as the unit
// or module last asked for could not be had; or into the open unit.
enum dj_internal_test_report_builder_target
{
    D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT = 0,
    D_INTERNAL_TEST_REPORT_BUILDER_LOST    = 1,
    D_INTERNAL_TEST_REPORT_BUILDER_UNIT    = 2
};

/**
 * @brief Finds where a check goes.
 *
 * @param[in]  _builder  the builder.
 * @param[out] _unit     the open unit, when there is one; else `NULL`.
 * @return a D_INTERNAL_TEST_REPORT_BUILDER_* value.
 */
static
int
d_internal_test_report_builder_target(
    const struct dj_test_report_builder* _builder,
    struct dj_test_report_unit**         _unit
)
{
    const struct dj_test_report_module* module = NULL;

    *_unit = NULL;

    // the module or unit last asked for could not be had
    if ( (_builder->module_dropped) ||
         (_builder->unit_dropped) )
    {
        return D_INTERNAL_TEST_REPORT_BUILDER_LOST;
    }

    // no module is open
    if (!_builder->have_module)
    {
        return D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT;
    }

    module = &_builder->report.modules[_builder->module_index];

    // no unit is open
    if (module->unit_count == 0)
    {
        return D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT;
    }

    *_unit = &module->units[module->unit_count - 1];

    return D_INTERNAL_TEST_REPORT_BUILDER_UNIT;
}

/**
 * @brief Writes a unit test's live line of result.
 *
 * @param[in] _builder  the builder.
 * @param[in] _name     the unit's name.
 * @param[in] _ok       whether it passed.
 */
static
void
d_internal_test_report_builder_unit_line(
    const struct dj_test_report_builder* _builder,
    const char*                          _name,
    bool                                 _ok
)
{
    d_internal_test_report_builder_put(_builder,
                                       "  ");
    d_internal_test_report_builder_put_symbol(_builder,
                                              _ok);
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put(_builder,
                                       _name);
    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return;
}

/**
 * @brief Writes a counted row's lines: its tag, its name, its descriptor,
 *        its count and time when it ran, then what it said, a line each.
 *
 * @param[in] _builder  the builder.
 * @param[in] _row      the row.
 */
static
void
d_internal_test_report_builder_row_lines(
    const struct dj_test_report_builder* _builder,
    const struct dj_test_report_check*   _row
)
{
    size_t i = 0;

    d_internal_test_report_builder_put(_builder,
                                       "    ");
    d_internal_test_report_builder_put_status(_builder,
                                              _row->status,
                                              _row->not_run);
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put_text(_builder,
                                            &_row->expression);

    // its descriptor, when it has one
    if (_row->description.size != 0)
    {
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_text(_builder,
                                                &_row->description);
    }

    // a row not run has no checks and no time to give
    if ( (_row->counted) &&
         (!_row->not_run) )
    {
        d_internal_test_report_builder_put(_builder,
                                           "  (");
        d_internal_test_report_builder_put_size(_builder,
                                                _row->count);
        d_internal_test_report_builder_put(_builder,
                                           (_row->count == 1) ? " check"
                                                              : " checks");

        // some failed
        if (_row->count_failed != 0)
        {
            d_internal_test_report_builder_put(_builder,
                                               ", ");
            d_internal_test_report_builder_put_size(_builder,
                                                    _row->count_failed);
            d_internal_test_report_builder_put(_builder,
                                               " failed");
        }

        // its time, when it was timed
        if (_row->timed)
        {
            d_internal_test_report_builder_put(_builder,
                                               ", ");
            d_internal_test_report_builder_put_time(_builder,
                                                    _row->elapsed_ns);
        }

        d_internal_test_report_builder_put(_builder,
                                           ")");
    }

    d_internal_test_report_builder_put(_builder,
                                       "\n");

    // what it said, a line each
    for (i = 0; i < _row->said_count; ++i)
    {
        d_internal_test_report_builder_put(_builder,
                                           "          ");
        d_internal_test_report_builder_put_text(_builder,
                                                &_row->said[i]);
        d_internal_test_report_builder_put(_builder,
                                           "\n");
    }

    return;
}

// 1.4    The finishing console
//------------------------------------------------------------------------------

/**
 * @brief Writes a module's box of results: its checks, its unit tests, its
 *        time and its status.
 *
 * @param[in] _builder  the builder.
 * @param[in] _module   the module.
 */
static
void
d_internal_test_report_builder_module_results(
    const struct dj_test_report_builder* _builder,
    const struct dj_test_report_module*  _module
)
{
    const bool ok      = d_test_report_module_passed(_module);
    size_t     not_run = 0;
    bool       timed   = false;
    double     elapsed = 0.0;

    d_internal_test_report_builder_figures(_module,
                                           &not_run,
                                           &timed,
                                           &elapsed);

    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '-');
    d_internal_test_report_builder_put(_builder,
                                       "MODULE RESULTS: ");
    d_internal_test_report_builder_put_text(_builder,
                                            &_module->name);
    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '-');

    d_internal_test_report_builder_put(_builder,
                                       "Assertions: ");
    d_internal_test_report_builder_put_figure(
        _builder,
        d_test_report_module_passed_checks(_module),
        d_test_report_module_total_checks(_module),
        false);
    d_internal_test_report_builder_put(_builder,
                                       " passed (");
    d_internal_test_report_builder_put_figure(
        _builder,
        d_test_report_module_passed_checks(_module),
        d_test_report_module_total_checks(_module),
        true);
    d_internal_test_report_builder_put(_builder,
                                       ")\n");

    d_internal_test_report_builder_put(_builder,
                                       "Unit Tests: ");
    d_internal_test_report_builder_put_figure(
        _builder,
        d_test_report_module_passed_units(_module),
        d_test_report_module_total_units(_module),
        false);
    d_internal_test_report_builder_put(_builder,
                                       " passed (");
    d_internal_test_report_builder_put_figure(
        _builder,
        d_test_report_module_passed_units(_module),
        d_test_report_module_total_units(_module),
        true);
    d_internal_test_report_builder_put(_builder,
                                       ")\n");

    // its time, when it was timed
    if (timed)
    {
        d_internal_test_report_builder_put(_builder,
                                           "Time: ");
        d_internal_test_report_builder_put_time(_builder,
                                                elapsed);
        d_internal_test_report_builder_put(_builder,
                                           "\n");
    }

    d_internal_test_report_builder_put(_builder,
                                       "Status: ");
    d_internal_test_report_builder_put_symbol(_builder,
                                              ok);
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put_text(_builder,
                                            &_module->name);
    d_internal_test_report_builder_put(_builder,
                                       (ok) ? " MODULE PASSED\n"
                                            : " MODULE FAILED\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '-');

    return;
}

/**
 * @brief Writes a line of the summary: its label, a figure, its line's end.
 *
 * @param[in] _builder  the builder.
 * @param[in] _label    the label.
 * @param[in] _value    the figure.
 */
static
void
d_internal_test_report_builder_summary_line(
    const struct dj_test_report_builder* _builder,
    const char*                          _label,
    size_t                               _value
)
{
    d_internal_test_report_builder_put(_builder,
                                       _label);
    d_internal_test_report_builder_put_size(_builder,
                                            _value);
    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return;
}

/**
 * @brief Writes a line of the summary that gives a pass rate.
 *
 * @param[in] _builder  the builder.
 * @param[in] _label    the label.
 * @param[in] _passed   how many passed.
 * @param[in] _total    how many there were.
 * @param[in] _end      the line's end: "\n", or "\n\n" before a section.
 */
static
void
d_internal_test_report_builder_rate_line(
    const struct dj_test_report_builder* _builder,
    const char*                          _label,
    size_t                               _passed,
    size_t                               _total,
    const char*                          _end
)
{
    d_internal_test_report_builder_put(_builder,
                                       _label);
    d_internal_test_report_builder_put_figure(_builder,
                                              _passed,
                                              _total,
                                              true);
    d_internal_test_report_builder_put(_builder,
                                       _end);

    return;
}

/**
 * @brief Writes the summary across modules: of modules, of checks and of
 *        unit tests.
 *
 * @param[in] _builder  the builder.
 */
static
void
d_internal_test_report_builder_comprehensive(
    const struct dj_test_report_builder* _builder
)
{
    const struct dj_test_report* const report = &_builder->report;

    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');
    d_internal_test_report_builder_put(_builder,
                                       "COMPREHENSIVE TEST RESULTS\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');

    d_internal_test_report_builder_put(_builder,
                                       "MODULE SUMMARY:\n");
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Modules Tested: ",
        d_test_report_total_modules(report));
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Modules Passed: ",
        d_test_report_passed_modules(report));
    d_internal_test_report_builder_rate_line(
        _builder,
        "  Module Success Rate: ",
        d_test_report_passed_modules(report),
        d_test_report_total_modules(report),
        "\n\n");

    d_internal_test_report_builder_put(_builder,
                                       "ASSERTION SUMMARY:\n");
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Total Assertions: ",
        d_test_report_total_checks(report));
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Assertions Passed: ",
        d_test_report_passed_checks(report));
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Assertions Failed: ",
        d_test_report_failed_checks(report));
    d_internal_test_report_builder_rate_line(
        _builder,
        "  Assertion Success Rate: ",
        d_test_report_passed_checks(report),
        d_test_report_total_checks(report),
        "\n\n");

    d_internal_test_report_builder_put(_builder,
                                       "UNIT TEST SUMMARY:\n");
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Total Unit Tests: ",
        d_test_report_total_units(report));
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Unit Tests Passed: ",
        d_test_report_passed_units(report));
    d_internal_test_report_builder_summary_line(
        _builder,
        "  Unit Tests Failed: ",
        d_test_report_failed_units(report));
    d_internal_test_report_builder_rate_line(
        _builder,
        "  Unit Test Success Rate: ",
        d_test_report_passed_units(report),
        d_test_report_total_units(report),
        "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');

    return;
}

/**
 * @brief Writes the overall conclusion: pass or fail, the tests a stop left,
 *        and results memory could not hold.
 *
 * @param[in] _builder  the builder.
 * @param[in] _not_run  how many rows a stop left.
 */
static
void
d_internal_test_report_builder_assessment(
    const struct dj_test_report_builder* _builder,
    size_t                               _not_run
)
{
    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');
    d_internal_test_report_builder_put(_builder,
                                       "OVERALL ASSESSMENT:\n");

    // the run passed
    if (d_test_report_passed(&_builder->report))
    {
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_symbol(_builder,
                                                  true);
        d_internal_test_report_builder_put(_builder,
                                           " ALL TESTS PASSED\n");
    }
    else
    {
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_symbol(_builder,
                                                  false);
        d_internal_test_report_builder_put(
            _builder,
            " SOME TESTS FAILED - ATTENTION REQUIRED\n");
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_symbol(_builder,
                                                  false);
        d_internal_test_report_builder_put(
            _builder,
            " Review failed tests before proceeding\n");
    }

    // a stop left tests not run
    if (_not_run != 0)
    {
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_symbol(_builder,
                                                  false);
        d_internal_test_report_builder_put(_builder,
                                           " Stopped early: ");
        d_internal_test_report_builder_put_size(_builder,
                                                _not_run);
        d_internal_test_report_builder_put(_builder,
                                           (_not_run == 1) ? " test"
                                                           : " tests");
        d_internal_test_report_builder_put(_builder,
                                           " not run\n");
    }

    // results memory could not hold
    if (_builder->lost)
    {
        d_internal_test_report_builder_put(_builder,
                                           "  ");
        d_internal_test_report_builder_put_symbol(_builder,
                                                  false);
        d_internal_test_report_builder_put(
            _builder,
            " Results not recorded: memory ran out\n");
    }

    d_internal_test_report_builder_put_rule(_builder,
                                            '=');

    return;
}

// 1.5    Values as text
//------------------------------------------------------------------------------

/**
 * @brief Writes an unsigned value in decimal.
 *
 * @param[in]  _value     the value.
 * @param[in]  _negative  whether a minus sign leads it.
 * @param[out] _text      receives it; at least 22 bytes, as the widest
 *                        integer has at most 20 digits.
 * @return _text.
 */
static
const char*
d_internal_test_report_builder_decimal(
    dj_test_uint _value,
    bool         _negative,
    char*        _text
)
{
    char   digits[21] = {0};
    size_t n = 0;
    size_t i = 0;

    // the digits, last first
    do
    {
        digits[n++] = (char)('0' + (int)(_value % 10u));
        _value     /= 10u;
    }
    while (_value != 0);

    // its sign
    if (_negative)
    {
        _text[i++] = '-';
    }

    // the digits, first first
    while (n != 0)
    {
        _text[i++] = digits[--n];
    }

    _text[i] = '\0';

    return _text;
}

/**
 * @brief Writes a signed value in decimal, the most negative included.
 *
 * @param[in]  _value  the value.
 * @param[out] _text   receives it; at least 22 bytes.
 * @return _text.
 */
static
const char*
d_internal_test_report_builder_signed(
    dj_test_int _value,
    char*       _text
)
{
    // its magnitude, which wraps rightly even for the most negative
    const dj_test_uint magnitude =
        (_value < 0) ? ((dj_test_uint)0 - (dj_test_uint)_value)
                     : (dj_test_uint)_value;

    return d_internal_test_report_builder_decimal(magnitude,
                                                  (_value < 0),
                                                  _text);
}

// 1.6    The documents
//------------------------------------------------------------------------------

// dj_internal_test_report_doc
//   struct: one rendered document waiting to be written: the name it takes
// as a loose file or, packed, as an entry, and its bytes.
struct dj_internal_test_report_doc
{
    struct dj_string name;   // its file's or entry's name
    struct dj_string bytes;  // its bytes
};

// dj_internal_test_report_container
//   struct: what an archive's path function is given: the path the options
// chose, or NULL, and the path the container was written to.
struct dj_internal_test_report_container
{
    const char*      chosen;  // output_file, or NULL
    struct dj_string path;    // the container's path, once named
    bool             failed;  // memory ran out naming it
};

// dj_internal_test_report_recorder
//   struct: a disk sink that names on the console each file it wrote, so a
// run that stops part way still says what it left.
struct dj_internal_test_report_recorder
{
    struct dj_output_disk_sink           disk;     // the disk sink's state
    struct dj_output_sink                inner;    // the sink written through
    const struct dj_test_report_builder* builder;  // the console
    size_t                               written;  // how many were written
};

/**
 * @brief Releases rendered documents.
 *
 * @param[in,out] _docs   the documents, or `NULL`.
 * @param[in]     _count  how many.
 */
static
void
d_internal_test_report_builder_docs_free(
    struct dj_internal_test_report_doc* _docs,
    size_t                              _count
)
{
    size_t i = 0;

    // nothing rendered
    if (_docs == NULL)
    {
        return;
    }

    for (i = 0; i < _count; ++i)
    {
        d_string_free_contents(&_docs[i].name);
        d_string_free_contents(&_docs[i].bytes);
    }

    free(_docs);

    return;
}

/**
 * @brief Renders the documents the `split` asks for: one for each module,
 *        each a report of its own with the run's cover, or one for the
 *        whole run, named by `output_file` or by the pattern.
 *
 * @warning Allocates.
 *
 * @param[in]  _builder  the builder.
 * @param[out] _docs     the documents; the caller frees them.
 * @param[out] _count    how many.
 * @return `false`, with no documents, when memory could not be had or the
 *         PDF could not be made.
 */
static
bool
d_internal_test_report_builder_render(
    const struct dj_test_report_builder* _builder,
    struct dj_internal_test_report_doc** _docs,
    size_t*                              _count
)
{
    const struct dj_test_report* report  = &_builder->report;
    const char*                  pattern = _builder->file_name_pattern.text;
    const bool                   split   =
        (_builder->options.split == D_TEST_SUITE_SPLIT_PER_MODULE);
    const size_t                 count   = (split) ? report->module_count
                                                   : 1u;
    struct dj_internal_test_report_doc* docs = NULL;
    size_t                              i    = 0;
    bool                                ok   = true;

    *_docs  = NULL;
    *_count = 0;

    // nothing to render: no module, one a module
    if (count == 0u)
    {
        return true;
    }

    docs = (struct dj_internal_test_report_doc*)calloc(count,
                                                       sizeof(*docs));

    // no memory for the list
    if (docs == NULL)
    {
        return false;
    }

    // one for each module, as a report of its own with the run's cover: a
    // view of the module, nothing copied
    for (i = 0;
         ( (ok)     &&
           (split)  &&
           (i < count) );
         ++i)
    {
        struct dj_test_report one = {0};

        one.title        = report->title;
        one.subtitle     = report->subtitle;
        one.author       = report->author;
        one.modules      = &report->modules[i];
        one.module_count = 1u;

        ok = d_test_report_render_pdf_table(&one,
                                            NULL,
                                            &docs[i].bytes);
        ok = (ok) &&
             d_test_report_file_name(
                 pattern,
                 d_test_report_text(&report->modules[i].name),
                 i,
                 d_test_report_text(&report->title),
                 "pdf",
                 &docs[i].name);
    }

    // one for the whole run, at the chosen path or named by the pattern
    if (!split)
    {
        ok = d_test_report_render_pdf_table(report,
                                            NULL,
                                            &docs[0].bytes);

        // a path was set
        if ( (_builder->options.output_file != NULL) &&
             (_builder->options.output_file[0] != '\0') )
        {
            ok = (ok) &&
                 d_string_assign_cstr(&docs[0].name,
                                      _builder->options.output_file);
        }
        else
        {
            ok = (ok) &&
                 d_test_report_file_name(
                     pattern,
                     "report",
                     0u,
                     d_test_report_text(&report->title),
                     "pdf",
                     &docs[0].name);
        }
    }

    // a document that could not be made: none is written
    if (!ok)
    {
        d_internal_test_report_builder_docs_free(docs,
                                                 count);

        return false;
    }

    *_docs  = docs;
    *_count = count;

    return true;
}

/**
 * @brief Names a file written on the console, when the console is on.
 *
 * @param[in] _builder  the builder.
 * @param[in] _path     the file's path.
 */
static
void
d_internal_test_report_builder_wrote(
    const struct dj_test_report_builder* _builder,
    const char*                          _path
)
{
    // the console is off
    if (!_builder->console)
    {
        return;
    }

    d_internal_test_report_builder_put(_builder,
                                       "\nwrote report: ");
    d_internal_test_report_builder_put(_builder,
                                       _path);
    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return;
}

/**
 * @brief Writes bytes to the file at a path, as they are.
 *
 * @param[in] _path   the path.
 * @param[in] _bytes  the bytes.
 * @return `false`, having written nothing, on an empty path or a file that
 *         would not open; `false` too on a short write.
 */
static
bool
d_internal_test_report_builder_write_file(
    const struct dj_string* _path,
    const struct dj_string* _bytes
)
{
    FILE*  file    = NULL;
    size_t written = 0;

    // no path
    if ( (_path->text == NULL) ||
         (_path->size == 0u) )
    {
        return false;
    }

    file = d_file_open_stream(_path->text,
                              "wb");

    // it would not open
    if (file == NULL)
    {
        return false;
    }

    // an empty document is a file of no bytes
    if (_bytes->size != 0u)
    {
        written = fwrite(_bytes->text,
                         1u,
                         _bytes->size,
                         file);
    }

    (void)d_file_close_stream(file);

    return (written == _bytes->size);
}

/**
 * @brief A dj_doc_producer_fn over a rendered document: its bytes.
 *
 * @param[in]     _context  the document.
 * @param[in,out] _out      the bytes, appended.
 * @return 1, or 0 when memory could not be had.
 */
static
int32_t
d_internal_test_report_builder_produce(
    void*             _context,
    struct dj_string* _out
)
{
    const struct dj_internal_test_report_doc* doc =
        (const struct dj_internal_test_report_doc*)_context;

    return d_string_append(_out,
                           &doc->bytes) ? 1 : 0;
}

/**
 * @brief A dj_output_naming_fn that keeps each name: the name and its
 *        extension, with no index, as the C++ builder's m_kept_name.
 *
 * @param[in]     _context  unused.
 * @param[in]     _name     the name.
 * @param[in]     _ext      its extension.
 * @param[in]     _index    unused.
 * @param[in]     _total    unused.
 * @param[in,out] _out      the file's name, appended.
 * @return 1, or 0 when memory could not be had.
 */
static
int32_t
d_internal_test_report_builder_kept_name(
    void*             _context,
    const char*       _name,
    const char*       _ext,
    size_t            _index,
    size_t            _total,
    struct dj_string* _out
)
{
    (void)_context;
    (void)_index;
    (void)_total;

    return ( (d_string_append_cstr(_out,
                                   (_name != NULL) ? _name : "")) &&
             (d_string_append_cstr(_out,
                                   (_ext != NULL) ? _ext : "")) ) ? 1 : 0;
}

/**
 * @brief A dj_output_path_fn for the container: the path the options
 *        chose, or the name the packaging gives it, kept to name on the
 *        console.
 *
 * @param[in]     _context  a struct dj_internal_test_report_container.
 * @param[in]     _name     the container's name.
 * @param[in,out] _path     its path, appended.
 * @return 1, or 0 when memory could not be had.
 */
static
int32_t
d_internal_test_report_builder_container_path(
    void*             _context,
    const char*       _name,
    struct dj_string* _path
)
{
    struct dj_internal_test_report_container* where =
        (struct dj_internal_test_report_container*)_context;
    const char* const chosen =
        ( (where->chosen != NULL) &&
          (where->chosen[0] != '\0') ) ? where->chosen : _name;

    // the path, and a copy to name on the console
    if ( (!d_string_append_cstr(_path,
                                (chosen != NULL) ? chosen : "")) ||
         (!d_string_assign_cstr(&where->path,
                                (chosen != NULL) ? chosen : "")) )
    {
        where->failed = true;

        return 0;
    }

    return 1;
}

/**
 * @brief A dj_output_sink's write_item over a recorder: writes through the
 *        disk sink, and names the file on the console once it is on disk.
 *
 * @param[in] _context  a struct dj_internal_test_report_recorder.
 * @param[in] _name     the file's path.
 * @param[in] _bytes    its bytes.
 * @param[in] _size     how many.
 * @return 1 when it was written, else 0.
 */
static
int32_t
d_internal_test_report_builder_record(
    void*       _context,
    const char* _name,
    const void* _bytes,
    size_t      _size
)
{
    struct dj_internal_test_report_recorder* recorder =
        (struct dj_internal_test_report_recorder*)_context;
    const int32_t written = d_output_sink_write(&recorder->inner,
                                                _name,
                                                _bytes,
                                                _size);

    // named only once it is on disk
    if (written != 0)
    {
        ++recorder->written;
        d_internal_test_report_builder_wrote(recorder->builder,
                                             _name);
    }

    return written;
}

/**
 * @brief Writes each document loose, a file a document.
 *
 * @param[in] _builder  the builder.
 * @param[in] _docs     the documents.
 * @param[in] _count    how many.
 * @return how many were written.
 */
static
size_t
d_internal_test_report_builder_write_loose(
    const struct dj_test_report_builder*      _builder,
    const struct dj_internal_test_report_doc* _docs,
    size_t                                    _count
)
{
    size_t written = 0;
    size_t i       = 0;

    for (i = 0; i < _count; ++i)
    {
        // named once it is on disk
        if (d_internal_test_report_builder_write_file(&_docs[i].name,
                                                      &_docs[i].bytes))
        {
            ++written;
            d_internal_test_report_builder_wrote(_builder,
                                                 _docs[i].name.text);
        }
    }

    return written;
}

/**
 * @brief Bundles the documents into one container, as the packaging says,
 *        each entry its document's name without its folders, and writes it
 *        to `output_file`, or to "report" and the format's extension.
 *
 * @warning Allocates.
 *
 * @param[in] _builder  the builder.
 * @param[in] _docs     the documents.
 * @param[in] _count    how many.
 * @return 1 when the container was written, else 0.
 */
static
size_t
d_internal_test_report_builder_write_archived(
    const struct dj_test_report_builder* _builder,
    struct dj_internal_test_report_doc*  _docs,
    size_t                               _count
)
{
    struct dj_doc_bundle                     bundle = {0};
    struct dj_output_config                  config = _builder->packaging;
    struct dj_internal_test_report_container where  = {0};
    size_t                                   i      = 0;
    bool                                     ok     = true;

    where.chosen = _builder->options.output_file;

    d_doc_bundle_init(&bundle);

    // each document, under its name without its folders
    for (i = 0;
         ( (ok) &&
           (i < _count) );
         ++i)
    {
        const char* base  = _docs[i].name.text;
        const char* slash = NULL;

        for (slash = base; *slash != '\0'; ++slash)
        {
            // a folder ends here
            if ( (*slash == '/') ||
                 (*slash == '\\') )
            {
                base = slash + 1;
            }
        }

        ok = (d_doc_bundle_add(&bundle,
                               base,
                               "",
                               &d_internal_test_report_builder_produce,
                               &_docs[i]) != 0);
    }

    // each entry keeps its name; the container is "report", unless named
    config.naming         = &d_internal_test_report_builder_kept_name;
    config.naming_context = NULL;
    config.archive_name   = "report";

    ok = (ok)  &&
         (d_doc_bundle_write_to_disk(
              &bundle,
              &config,
              &d_internal_test_report_builder_container_path,
              &where) != 0);
    ok = (ok)  &&
         (!where.failed);

    // named once it is on disk
    if (ok)
    {
        d_internal_test_report_builder_wrote(_builder,
                                             d_test_report_text(&where.path));
    }

    d_string_free_contents(&where.path);
    d_doc_bundle_free(&bundle);

    return (ok) ? 1u : 0u;
}

/**
 * @brief Compresses each document on its own with the packaging's codec,
 *        and writes each where its loose file would have gone, with the
 *        codec's suffix.
 *
 * @warning Allocates.
 *
 * @param[in] _builder  the builder.
 * @param[in] _docs     the documents.
 * @param[in] _count    how many.
 * @return how many were written; a run that stops part way counts those
 *         written before it stopped.
 */
static
size_t
d_internal_test_report_builder_write_compressed(
    const struct dj_test_report_builder* _builder,
    struct dj_internal_test_report_doc*  _docs,
    size_t                               _count
)
{
    struct dj_doc_bundle                    bundle   = {0};
    struct dj_output_config                 config   = _builder->packaging;
    struct dj_internal_test_report_recorder recorder = {0};
    struct dj_output_sink                   sink     = {0};
    size_t                                  i        = 0;
    bool                                    ok       = true;

    recorder.inner   = d_output_disk_sink(&recorder.disk,
                                          NULL,
                                          NULL);
    recorder.builder = _builder;
    sink.write_item  = &d_internal_test_report_builder_record;
    sink.context     = &recorder;

    d_doc_bundle_init(&bundle);

    // each document under its own path, which the sink writes as it is
    for (i = 0;
         ( (ok) &&
           (i < _count) );
         ++i)
    {
        ok = (d_doc_bundle_add(&bundle,
                               _docs[i].name.text,
                               "",
                               &d_internal_test_report_builder_produce,
                               &_docs[i]) != 0);
    }

    config.naming         = &d_internal_test_report_builder_kept_name;
    config.naming_context = NULL;

    // a failure stops the run; what was written before it stays named
    if (ok)
    {
        (void)d_doc_bundle_write(&bundle,
                                 &config,
                                 &sink);
    }

    d_doc_bundle_free(&bundle);

    return recorder.written;
}

/**
 * @brief Writes the documents the options ask for, and names each on the
 *        console: a PDF for `document` D_DOC_FORMAT_PDF, as `split` and the
 *        packaging say; nothing for any other format.
 *
 * @warning Allocates.
 *
 * @param[in] _builder  the builder.
 */
static
void
d_internal_test_report_builder_documents(
    const struct dj_test_report_builder* _builder
)
{
    struct dj_internal_test_report_doc* docs    = NULL;
    size_t                              count   = 0;
    size_t                              written = 0;

    // no PDF was asked for
    if (_builder->options.document != (int)D_DOC_FORMAT_PDF)
    {
        return;
    }

    // rendered, then written as the packaging says; with nothing rendered
    // (a run split by module with no module), nothing is written, as a
    // container of nothing is no report
    if ( (d_internal_test_report_builder_render(_builder,
                                                &docs,
                                                &count)) &&
         (count != 0u) )
    {
        switch (_builder->packaging.pack)
        {
            case D_PACK_MODE_ARCHIVE:
            {
                written =
                    d_internal_test_report_builder_write_archived(_builder,
                                                                  docs,
                                                                  count);

                break;
            }

            case D_PACK_MODE_COMPRESS:
            {
                written =
                    d_internal_test_report_builder_write_compressed(_builder,
                                                                    docs,
                                                                    count);

                break;
            }

            default:
            {
                written = d_internal_test_report_builder_write_loose(_builder,
                                                                     docs,
                                                                     count);

                break;
            }
        }
    }

    d_internal_test_report_builder_docs_free(docs,
                                             count);

    // nothing was written, and the console is on
    if ( (written == 0u) &&
         (_builder->console) )
    {
        d_internal_test_report_builder_put(
            _builder,
            "\n(report document was not written)\n");
    }

    return;
}


//==============================================================================
// 2.  THE BUILDER
//==============================================================================

// 2.1    Making and configuring
//------------------------------------------------------------------------------

/*
d_test_report_builder_init
  Makes a builder with the C suites' default options, the console on.
*/
void
d_test_report_builder_init(
    struct dj_test_report_builder* _builder
)
{
    d_test_report_builder_init_with(_builder,
                                    NULL);

    return;
}

/*
d_test_report_builder_init_with
  Makes a builder seeded with the caller's options, the console on.
*/
void
d_test_report_builder_init_with(
    struct dj_test_report_builder*      _builder,
    const struct dj_test_suite_options* _options
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    memset(_builder,
           0,
           sizeof(*_builder));

    d_test_report_init(&_builder->report);

    _builder->packaging = d_test_report_packaging_init();

    // the caller's options, or the defaults
    if (_options != NULL)
    {
        _builder->options = *_options;
    }
    else
    {
        d_test_suite_options_init(&_builder->options);
    }

    _builder->console = true;

    return;
}

/*
d_test_report_builder_free
  Releases the report, and closes the output file the builder opened.
*/
void
d_test_report_builder_free(
    struct dj_test_report_builder* _builder
)
{
    struct dj_test_suite_options options   = {0};
    struct dj_output_config      packaging = {0};

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    // the output file it opened
    if (_builder->opened != NULL)
    {
        (void)fclose(_builder->opened);
    }

    d_test_report_free(&_builder->report);
    d_string_free_contents(&_builder->file_name_pattern);

    options   = _builder->options;
    packaging = _builder->packaging;

    d_test_report_builder_init_with(_builder,
                                    &options);

    _builder->packaging = packaging;

    return;
}

/*
d_test_report_builder_set_title
  Sets the report's title.
*/
bool
d_test_report_builder_set_title(
    struct dj_test_report_builder* _builder,
    const char*                    _title
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    return ( (_title == NULL) ||
             (d_string_assign_cstr(&_builder->report.title,
                                   _title)) );
}

/*
d_test_report_builder_set_subtitle
  Sets the report's subtitle.
*/
bool
d_test_report_builder_set_subtitle(
    struct dj_test_report_builder* _builder,
    const char*                    _subtitle
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    return ( (_subtitle == NULL) ||
             (d_string_assign_cstr(&_builder->report.subtitle,
                                   _subtitle)) );
}

/*
d_test_report_builder_set_author
  Sets the report's author.
*/
bool
d_test_report_builder_set_author(
    struct dj_test_report_builder* _builder,
    const char*                    _author
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    return ( (_author == NULL) ||
             (d_string_assign_cstr(&_builder->report.author,
                                   _author)) );
}

/*
d_test_report_builder_set_description
  Sets the run's description.
*/
bool
d_test_report_builder_set_description(
    struct dj_test_report_builder* _builder,
    const char*                    _description
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    return ( (_description == NULL) ||
             (d_string_assign_cstr(&_builder->report.description,
                                   _description)) );
}

/*
d_test_report_builder_set_notes
  Sets the report's notes.
*/
bool
d_test_report_builder_set_notes(
    struct dj_test_report_builder* _builder,
    const char*                    _notes
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    return ( (_notes == NULL) ||
             (d_string_assign_cstr(&_builder->report.notes,
                                   _notes)) );
}

/*
d_test_report_builder_set_console
  Turns the console on or off.
*/
void
d_test_report_builder_set_console(
    struct dj_test_report_builder* _builder,
    bool                           _on
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->console = _on;

    return;
}

/*
d_test_report_builder_set_file
  Sends the console to a file, over the options' stream.
*/
void
d_test_report_builder_set_file(
    struct dj_test_report_builder* _builder,
    FILE*                          _file
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->file = _file;

    return;
}

// 2.2    Recording
//------------------------------------------------------------------------------

/*
d_test_report_builder_module
  Opens a new module, prints its banner, and makes it the module later calls
record into.
*/
struct dj_test_report_module*
d_test_report_builder_module(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description
)
{
    struct dj_test_report_module* module = NULL;

    // parameter validation
    if (_builder == NULL)
    {
        return NULL;
    }

    module = d_test_report_add_module(&_builder->report,
                                      (_name != NULL) ? _name : "",
                                      _description);

    // the module was had, or what follows is lost until the next
    if (module != NULL)
    {
        _builder->module_index   = _builder->report.module_count - 1;
        _builder->have_module    = true;
        _builder->module_dropped = false;
        _builder->unit_dropped   = false;
    }
    else
    {
        _builder->module_dropped = true;
        _builder->lost           = true;
    }

    // the options may have changed since the last module
    d_internal_test_report_builder_refresh(_builder);

    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');
    d_internal_test_report_builder_put(_builder,
                                       "TESTING MODULE: ");
    d_internal_test_report_builder_put(_builder,
                                       _name);
    d_internal_test_report_builder_put(_builder,
                                       "\n");
    d_internal_test_report_builder_put_rule(_builder,
                                            '=');

    // its description, when it has one
    if ( (_description != NULL) &&
         (_description[0] != '\0') )
    {
        d_internal_test_report_builder_put(_builder,
                                           "description: ");
        d_internal_test_report_builder_put(_builder,
                                           _description);
        d_internal_test_report_builder_put(_builder,
                                           "\n");
        d_internal_test_report_builder_put_rule(_builder,
                                                '=');
    }

    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return module;
}

/*
d_test_report_builder_run
  Runs a boolean unit test, records it as a unit of one check, and prints its
line at once.
*/
bool
d_test_report_builder_run(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    fn_test_case                   _test
)
{
    bool ok = false;

    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    // a module first, as the test may print
    (void)d_internal_test_report_builder_ensure(_builder);

    ok = (_test != NULL) ? _test() : false;

    d_test_report_builder_unit(_builder,
                               _name,
                               ok);

    return ok;
}

/*
d_test_report_builder_unit
  Records a unit whose result is already known, and prints its line.
*/
void
d_test_report_builder_unit(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    bool                           _ok
)
{
    struct dj_test_report_module* module = NULL;

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    module = d_internal_test_report_builder_ensure(_builder);

    // recorded, or lost
    if ( (module == NULL) ||
         (d_test_report_module_add_result_unit(module,
                                               (_name != NULL) ? _name : "",
                                               _ok) == NULL) )
    {
        _builder->lost = true;
    }

    d_internal_test_report_builder_unit_line(_builder,
                                             _name,
                                             _ok);

    return;
}

/*
d_test_report_builder_open_unit
  Opens a unit of several checks in the current module and prints its band.
*/
void
d_test_report_builder_open_unit(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description
)
{
    struct dj_test_report_module* module = NULL;

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    module = d_internal_test_report_builder_ensure(_builder);

    // recorded, or what follows is lost until the next unit
    if ( (module != NULL) &&
         (d_test_report_module_add_unit(module,
                                        (_name != NULL) ? _name : "",
                                        _description) != NULL) )
    {
        _builder->unit_dropped = false;
    }
    else
    {
        _builder->unit_dropped = true;
        _builder->lost         = true;
    }

    d_internal_test_report_builder_put(_builder,
                                       "  --- Testing ");
    d_internal_test_report_builder_put(_builder,
                                       _name);
    d_internal_test_report_builder_put(_builder,
                                       " ---\n");

    return;
}

/*
d_test_report_builder_check
  Records a check with its expression and the values expected and found, and
prints its line.
*/
void
d_test_report_builder_check(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    const char*                    _expected,
    const char*                    _actual,
    bool                           _ok
)
{
    struct dj_test_report_unit* unit  = NULL;
    int                         where = D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT;

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    where = d_internal_test_report_builder_target(_builder,
                                                     &unit);

    // no unit is open
    if (where == D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT)
    {
        return;
    }

    // recorded, or lost
    if ( (unit == NULL) ||
         (d_test_report_unit_add_result_detail(
              unit,
              (_expression != NULL) ? _expression : "",
              (_expected != NULL) ? _expected : "",
              (_actual != NULL) ? _actual : "",
              _ok) == NULL) )
    {
        _builder->lost = true;
    }

    d_internal_test_report_builder_put(_builder,
                                       "    ");
    d_internal_test_report_builder_put_symbol(_builder,
                                              _ok);
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put(_builder,
                                       _expression);
    d_internal_test_report_builder_put(_builder,
                                       "  (expected ");
    d_internal_test_report_builder_put(_builder,
                                       _expected);
    d_internal_test_report_builder_put(_builder,
                                       ", got ");
    d_internal_test_report_builder_put(_builder,
                                       _actual);
    d_internal_test_report_builder_put(_builder,
                                       ")\n");

    return;
}

/*
d_test_report_builder_check_test
  Records a result with a name and a descriptor in prose, and prints its line.
*/
void
d_test_report_builder_check_test(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description,
    bool                           _ok
)
{
    struct dj_test_report_unit* unit  = NULL;
    int                         where = D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT;

    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    where = d_internal_test_report_builder_target(_builder,
                                                     &unit);

    // no unit is open
    if (where == D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT)
    {
        return;
    }

    // recorded, or lost
    if ( (unit == NULL) ||
         (d_test_report_unit_add_check_detail(
              unit,
              (_description != NULL) ? _description : "",
              (_ok) ? D_TEST_STATUS_PASSED : D_TEST_STATUS_FAILED,
              (_name != NULL) ? _name : "",
              NULL,
              NULL) == NULL) )
    {
        _builder->lost = true;
    }

    d_internal_test_report_builder_put(_builder,
                                       "    ");
    d_internal_test_report_builder_put_symbol(_builder,
                                              _ok);
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put(_builder,
                                       _name);
    d_internal_test_report_builder_put(_builder,
                                       "  ");
    d_internal_test_report_builder_put(_builder,
                                       _description);
    d_internal_test_report_builder_put(_builder,
                                       "\n");

    return;
}

/*
d_test_report_builder_take_row
  Records a row built whole, taking what it holds, and prints its lines.
*/
void
d_test_report_builder_take_row(
    struct dj_test_report_builder* _builder,
    struct dj_test_report_check*   _row
)
{
    struct dj_test_report_unit* unit  = NULL;
    int                         where = D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT;

    // parameter validation
    if ( (_builder == NULL) ||
         (_row == NULL) )
    {
        return;
    }

    where = d_internal_test_report_builder_target(_builder,
                                                     &unit);

    // no unit is open
    if (where == D_INTERNAL_TEST_REPORT_BUILDER_NO_UNIT)
    {
        return;
    }

    // printed while the row still holds its texts
    d_internal_test_report_builder_row_lines(_builder,
                                             _row);

    // recorded, or lost and still the caller's
    if ( (unit == NULL) ||
         (d_test_report_unit_take_check(unit,
                                        _row) == NULL) )
    {
        _builder->lost = true;
    }

    return;
}

/*
d_test_report_builder_close_unit
  Prints the current unit's closing line: passed, failed or not run.
*/
void
d_test_report_builder_close_unit(
    const struct dj_test_report_builder* _builder
)
{
    struct dj_test_report_unit* unit    = NULL;
    bool                        reached = false;
    size_t                      i       = 0;

    // parameter validation
    if ( (_builder == NULL)    ||
         (!_builder->console)  ||
         (d_internal_test_report_builder_target(_builder,
                                                   &unit) !=
              D_INTERNAL_TEST_REPORT_BUILDER_UNIT) )
    {
        return;
    }

    reached = (unit->check_count == 0);

    // reached when any of its rows ran
    for (i = 0; i < unit->check_count; ++i)
    {
        reached = ( (reached) ||
                    (!unit->checks[i].not_run) );
    }

    d_internal_test_report_builder_put(_builder,
                                       "    ");

    // the run stopped before all of it
    if (!reached)
    {
        d_internal_test_report_builder_put_paint(_builder,
                                                 "[NOT RUN]",
                                                 false,
                                                 true);
        d_internal_test_report_builder_put(_builder,
                                           " ");
        d_internal_test_report_builder_put_text(_builder,
                                                &unit->name);
        d_internal_test_report_builder_put(_builder,
                                           " unit test not run\n");

        return;
    }

    d_internal_test_report_builder_put_symbol(_builder,
                                              d_test_report_unit_passed(unit));
    d_internal_test_report_builder_put(_builder,
                                       " ");
    d_internal_test_report_builder_put_text(_builder,
                                            &unit->name);
    d_internal_test_report_builder_put(_builder,
                                       (d_test_report_unit_passed(unit))
                                           ? " unit test passed\n"
                                           : " unit test failed\n");

    return;
}

// 2.3    Finishing
//------------------------------------------------------------------------------

/*
d_test_report_builder_finish
  Prints each module's box of results, the summary across modules, the
overall assessment and a last tally, then flushes the console.
*/
int
d_test_report_builder_finish(
    struct dj_test_report_builder* _builder
)
{
    FILE*              file    = NULL;
    struct dj_ostream* ostream = NULL;
    size_t             not_run = 0;
    bool               timed   = false;
    double             elapsed = 0.0;
    size_t             m       = 0;

    // parameter validation
    if (_builder == NULL)
    {
        return 1;
    }

    d_internal_test_report_builder_refresh(_builder);

    // the run's figures: the rows a stop left, and their time
    for (m = 0; m < _builder->report.module_count; ++m)
    {
        d_internal_test_report_builder_figures(&_builder->report.modules[m],
                                               &not_run,
                                               &timed,
                                               &elapsed);
    }

    // the console is on
    if (_builder->console)
    {
        // each module's box of results
        for (m = 0; m < _builder->report.module_count; ++m)
        {
            d_internal_test_report_builder_module_results(
                _builder,
                &_builder->report.modules[m]);
        }

        // the summary across modules, and the assessment
        d_internal_test_report_builder_comprehensive(_builder);
        d_internal_test_report_builder_assessment(_builder,
                                                  not_run);
    }

    // the documents, named on the console when it is on
    d_internal_test_report_builder_documents(_builder);

    // the console is on
    if (_builder->console)
    {
        // the last tally: unit tests across the run, with the tests a stop
        // left and the tests' time when there are any
        d_internal_test_report_builder_put(_builder,
                                           "\npassed: ");
        d_internal_test_report_builder_put_size(
            _builder,
            d_test_report_passed_units(&_builder->report));
        d_internal_test_report_builder_put(_builder,
                                           "   failed: ");
        d_internal_test_report_builder_put_size(
            _builder,
            d_test_report_failed_units(&_builder->report));

        // a stop left tests not run
        if (not_run != 0)
        {
            d_internal_test_report_builder_put(_builder,
                                               "   not run: ");
            d_internal_test_report_builder_put_size(_builder,
                                                    not_run);
        }

        // the tests were timed
        if (timed)
        {
            d_internal_test_report_builder_put(_builder,
                                               "   time: ");
            d_internal_test_report_builder_put_time(_builder,
                                                    elapsed);
        }

        d_internal_test_report_builder_put(_builder,
                                           "\n");
    }

    d_internal_test_report_builder_where(_builder,
                                         &file,
                                         &ostream);

    // an ostream's buffered bytes reach it before the run returns, and the
    // output file's reach the disk
    if (ostream != NULL)
    {
        (void)d_ostream_flush(ostream);
    }
    else if (_builder->opened != NULL)
    {
        (void)fflush(_builder->opened);
    }

    // a lost result or a lost report fails the run
    if ( (_builder->lost) ||
         (_builder->unopened) )
    {
        return 1;
    }

    return d_test_report_exit_code(&_builder->report);
}

// 2.4    The documents
//------------------------------------------------------------------------------

/*
d_test_report_builder_use_pdf
  Chooses the PDF document and, when given, its path.
*/
void
d_test_report_builder_use_pdf(
    struct dj_test_report_builder* _builder,
    const char*                    _output_file
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->options.document = (int)D_DOC_FORMAT_PDF;

    // a path, when one was given
    if ( (_output_file != NULL) &&
         (_output_file[0] != '\0') )
    {
        _builder->options.output_file = _output_file;
    }

    return;
}

/*
d_test_report_builder_set_document
  Sets the document to write.
*/
void
d_test_report_builder_set_document(
    struct dj_test_report_builder* _builder,
    int                            _format
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->options.document = _format;

    return;
}

/*
d_test_report_builder_set_output_file
  Sets the document's path.
*/
void
d_test_report_builder_set_output_file(
    struct dj_test_report_builder* _builder,
    const char*                    _output_file
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->options.output_file = _output_file;

    return;
}

/*
d_test_report_builder_set_split
  Chooses one document for the whole run or one a module.
*/
void
d_test_report_builder_set_split(
    struct dj_test_report_builder* _builder,
    int                            _split
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->options.split = _split;

    return;
}

/*
d_test_report_builder_set_file_name_pattern
  Sets the pattern each document's file is named by.
*/
bool
d_test_report_builder_set_file_name_pattern(
    struct dj_test_report_builder* _builder,
    const char*                    _pattern
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return false;
    }

    // none: the default
    if (_pattern == NULL)
    {
        d_string_clear(&_builder->file_name_pattern);

        return true;
    }

    return d_string_assign_cstr(&_builder->file_name_pattern,
                                _pattern);
}

/*
d_test_report_builder_set_packaging
  Sets how the documents are packed.
*/
void
d_test_report_builder_set_packaging(
    struct dj_test_report_builder* _builder,
    const struct dj_output_config* _packaging
)
{
    // parameter validation
    if (_builder == NULL)
    {
        return;
    }

    _builder->packaging = (_packaging != NULL)
                              ? *_packaging
                              : d_test_report_packaging_init();

    return;
}


//==============================================================================
// 3.  RUNNING A TABLE OF TESTS
//==============================================================================

/*
d_test_report_run_named_tests
  Runs a table of named tests as the units of one module, printing the live
console report.
*/
int
d_test_report_run_named_tests(
    const char*                         _module,
    const char*                         _description,
    const char* const*                  _names,
    const fn_test_case*                 _tests,
    size_t                              _count,
    const struct dj_test_suite_options* _options
)
{
    struct dj_test_report_builder builder = {0};
    size_t                        i    = 0;
    int                           code = 0;

    // parameter validation
    if ( (_count != 0) &&
         ( (_names == NULL) ||
           (_tests == NULL) ) )
    {
        return 1;
    }

    d_test_report_builder_init_with(&builder,
                                    _options);

    (void)d_test_report_builder_module(&builder,
                                       _module,
                                       _description);

    // each test
    for (i = 0; i < _count; ++i)
    {
        (void)d_test_report_builder_run(&builder,
                                        _names[i],
                                        _tests[i]);
    }

    code = d_test_report_builder_finish(&builder);

    d_test_report_builder_free(&builder);

    return code;
}


//==============================================================================
// 4.  CHECKS OF A VALUE
//==============================================================================

/*
d_test_report_builder_check_int
  Records "expression == expected" for signed integers, in decimal.
*/
bool
d_test_report_builder_check_int(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    dj_test_int                    _expected,
    dj_test_int                    _actual
)
{
    char       expected[24] = {0};
    char       actual[24]   = {0};
    const bool ok = (_expected == _actual);

    d_test_report_builder_check(
        _builder,
        _expression,
        d_internal_test_report_builder_signed(_expected,
                                              expected),
        d_internal_test_report_builder_signed(_actual,
                                              actual),
        ok);

    return ok;
}

/*
d_test_report_builder_check_uint
  Records "expression == expected" for unsigned integers, in decimal.
*/
bool
d_test_report_builder_check_uint(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    dj_test_uint                   _expected,
    dj_test_uint                   _actual
)
{
    char       expected[24] = {0};
    char       actual[24]   = {0};
    const bool ok = (_expected == _actual);

    d_test_report_builder_check(
        _builder,
        _expression,
        d_internal_test_report_builder_decimal(_expected,
                                               false,
                                               expected),
        d_internal_test_report_builder_decimal(_actual,
                                               false,
                                               actual),
        ok);

    return ok;
}

/*
d_test_report_builder_check_bool
  Records "expression == expected" for truth values, as "true" or "false".
*/
bool
d_test_report_builder_check_bool(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    bool                           _expected,
    bool                           _actual
)
{
    const bool ok = (_expected == _actual);

    d_test_report_builder_check(_builder,
                                _expression,
                                (_expected) ? "true" : "false",
                                (_actual) ? "true" : "false",
                                ok);

    return ok;
}

/*
d_test_report_builder_check_str
  Records "expression == expected" for C strings, compared and shown as they
are.
*/
bool
d_test_report_builder_check_str(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    const char*                    _expected,
    const char*                    _actual
)
{
    const char* const expected = (_expected != NULL) ? _expected : "";
    const char* const actual   = (_actual != NULL) ? _actual : "";
    const bool        ok       = (strcmp(expected,
                                         actual) == 0);

    d_test_report_builder_check(_builder,
                                _expression,
                                expected,
                                actual,
                                ok);

    return ok;
}
