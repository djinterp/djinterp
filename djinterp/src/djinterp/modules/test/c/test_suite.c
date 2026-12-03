/*******************************************************************************
* djinterp [c][test]                                                test_suite.c
*
* DTest's C face: the suite, its builders, the spec runner and the report.
*   A suite keeps its nodes (modules, blocks and tests) in one array, in the
* order they were opened, and the checks worth reporting in a second, in the
* order they were made. Every check goes to the test opened last, and opening a
* module or a block closes the open test, so the checks of any one test sit
* together, after its node and before the next test's: the report walks both
* arrays in step and needs no index.
*
*   Only failing checks are kept, unless the options ask for every check: a
* kit such as dckdint's makes six hundred thousand checks a configuration, and
* keeping each would cost tens of megabytes for lines nobody asked to see.
*
*   Notes go in the second array too, each against the node opened last,
* which is the open test when one is open; so the array stays in node order,
* a heading's notes sit after its node and before the next node's records, and
* the report's walk takes them in the same step. Every note is kept: whether
* it is printed depends on a verdict not known until the run ends.
*
*   A text check compares two texts a line at a time, in place: a line ends at
* an LF, less a CR just before it, so neither side is copied to drop its CRs.
* A file is read whole first. The check's note is written only when it fails.
*
*   A check sink takes the place of every suite while it is installed: the
* spec macros, and a check made with no suite, hand it what they would have
* counted or kept. A spec test this file runs hides it, and gives it back.
*
*
* path:      /src/djinterp/modules/test/c/test_suite.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.02
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // corresponding header

// std
#include <errno.h>   // errno
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memchr, memcpy, strerror(_s), strlen, strncmp, strstr
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul, d_ckd_add
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // is a terminal
#include "../../../../../inc/djinterp/c/text/ostream_format.h"  // d_ostream_vprintf
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// D_INTERNAL_TEST_SUITE_NONE
//   constant: no node of this kind is open.
#define D_INTERNAL_TEST_SUITE_NONE ((size_t)-1)

// D_INTERNAL_TEST_SUITE_GROWTH
//   constant: the capacity an empty array first grows to.
#define D_INTERNAL_TEST_SUITE_GROWTH 16

// D_INTERNAL_TEST_SUITE_KIND_*
//   constant: what a node is.
#define D_INTERNAL_TEST_SUITE_KIND_MODULE 0
#define D_INTERNAL_TEST_SUITE_KIND_BLOCK  1
#define D_INTERNAL_TEST_SUITE_KIND_TEST   2

// dj_test_suite_node
//   struct: a module, block or test, with a test's tallies.
struct dj_test_suite_node
{
    int     kind;           // D_INTERNAL_TEST_SUITE_KIND_*
    char*   name;           // owned
    char*   descriptor;     // owned; may be NULL
    char*   skip_reason;    // owned; may be NULL
    bool    skipped;        // a test marked skipped
    size_t  checks;         // a test's checks
    size_t  checks_failed;  // a test's failed checks
    bool    not_run;        // a test reached after the run stopped
    bool    closed;         // a test that has ended, and been accounted
    bool    timed;          // a test the run timed
    uint64_t started_ns;    // when a timed test started
    uint64_t elapsed_ns;    // a timed test's time, once it has ended
};

// dj_test_suite_record
//   struct: a check or a note kept for the report.
struct dj_test_suite_record
{
    size_t node;     // the test it was made against; a note's node, any kind
    bool   note;     // a note, whose text is all it holds
    bool   result;   // whether it held
    char*  text;     // the expression, the check's name, or the note; owned
    char*  message;  // owned; may be NULL
    char*  file;     // owned; may be NULL
    int    line;
    bool   updated;  // a failed check that rewrote its expected text
};

// dj_test_suite
//   struct: the suite, defined here so that callers depend on its functions
// only.
struct dj_test_suite
{
    struct dj_test_suite_options options;
    struct dj_test_suite_node*   nodes;
    size_t                       node_count;
    size_t                       node_capacity;
    struct dj_test_suite_record* records;
    size_t                       record_count;
    size_t                       record_capacity;
    size_t                       open_module;
    size_t                       open_block;
    size_t                       open_test;
    size_t                       open_last;   // the node describe applies to
    bool                         error;       // a node or check was lost
    bool                         told_open;   // a check opened a test, noted
    bool                         stopped;     // the run ended early
    size_t                       failures;    // tests failed so far
};

// g_d_test_suite_current
//   variable: the suite a spec test is running in, for D_TEST_REQUIRE; NULL
// outside d_test_suite_add_module's call of a test function. Calls nest: each
// restores the suite it found.
static struct dj_test_suite* g_d_test_suite_current = NULL;

// g_d_test_suite_sink
//   variable: the check sink installed (d_test_suite_set_check_sink), which
// takes the place of any suite; NULL when none is. A spec test hides it for
// its length.
static const struct dj_test_check_sink* g_d_test_suite_sink = NULL;

// g_d_test_suite_update
//   variable: the update mode for checks made with no suite
// (d_test_suite_set_update_default), as the C++ face's runs make them.
static bool g_d_test_suite_update = (D_INTERNAL_TEST_SUITE_UPDATE != 0);

// g_d_test_suite_updated
//   variable: how many expected texts checks made with no suite rewrote
// (d_test_suite_updated_count).
static size_t g_d_test_suite_updated = 0;

// g_d_test_suite_stop_asked
//   variable: a stop asked with no suite while a check sink was installed,
// for the runner that installed it (d_test_suite_take_stop).
static bool g_d_test_suite_stop_asked = false;

// D_INTERNAL_TEST_SUITE_CONSOLE
//   constant: the console stream a report goes to when nothing else is set
// (D_CFG_TEST_OUTPUT_STREAM).
#if ( D_INTERNAL_TEST_SUITE_OUTPUT_STREAM == 1 )
    #define D_INTERNAL_TEST_SUITE_CONSOLE stderr
#else
    #define D_INTERNAL_TEST_SUITE_CONSOLE stdout
#endif  // D_INTERNAL_TEST_SUITE_OUTPUT_STREAM

//==============================================================================
// 1.  STORAGE AND OUTPUT
//==============================================================================

/**
 * @brief Copies a string for the suite to own.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @param[in]     _text   the string; `NULL` copies to `NULL`.
 * @return the copy, or `NULL` for `NULL` or when allocation failed.
 */
static char*
d_internal_test_suite_strdup(
    struct dj_test_suite* _suite,
    const char*           _text
)
{
    // a NULL string copies to NULL
    if (!_text)
    {
        return NULL;
    }

    const size_t length = strlen(_text);
    char*        copy   = (char*)malloc(length + 1);

    // allocation failed: the suite records the error
    if (!copy)
    {
        _suite->error = true;

        return NULL;
    }

    memcpy(copy,
           _text,
           length + 1);

    return copy;
}

/**
 * @brief Makes room for one more element in a suite array.
 *
 * @param[in,out] _suite     the suite, whose error flag a failure sets.
 * @param[in,out] _array     the array's pointer.
 * @param[in]     _count     the elements it holds.
 * @param[in,out] _capacity  the elements it has room for.
 * @param[in]     _size      the size of one element.
 * @return `true` if one more fits, `false` if the array could not grow.
 *
 * Doubles the capacity, with both the doubling and the byte count taken
 * through d_ckd_*, so a count that cannot be represented fails as an
 * allocation would rather than wrapping.
 */
static bool
d_internal_test_suite_reserve(
    struct dj_test_suite* _suite,
    void**                _array,
    size_t                _count,
    size_t*               _capacity,
    size_t                _size
)
{
    // room for one more already
    if (_count < *_capacity)
    {
        return true;
    }

    size_t capacity = D_INTERNAL_TEST_SUITE_GROWTH;

    // start at the growth step, or double; a doubling that overflows fails
    if ( (*_capacity != 0) &&
         (d_ckd_mul(&capacity,
                    *_capacity,
                    (size_t)2)) )
    {
        _suite->error = true;

        return false;
    }

    size_t bytes = 0;

    // the byte count must be representable too
    if (d_ckd_mul(&bytes,
                  capacity,
                  _size))
    {
        _suite->error = true;

        return false;
    }

    void* grown = realloc(*_array,
                          bytes);

    // realloc failed: the array is as it was
    if (!grown)
    {
        _suite->error = true;

        return false;
    }

    *_array    = grown;
    *_capacity = capacity;

    return true;
}

/**
 * @brief Ends the open test: takes its time, and counts a failure towards
 *        the run's stop.
 *
 * @param[in,out] _suite  the suite.
 *
 * Called when another node opens and when a spec test returns, so each test
 * is ended, and counted, once. A test still open when the suite reports is
 * timed to that moment.
 */
static void
d_internal_test_suite_close_test(
    struct dj_test_suite* _suite
)
{
    // no test open, or one already ended
    if ( (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE) ||
         (_suite->nodes[_suite->open_test].closed) )
    {
        return;
    }

    struct dj_test_suite_node* const test = &_suite->nodes[_suite->open_test];

    test->closed = true;

    // a timed test's time
    if (test->timed)
    {
        const uint64_t now = d_clock_ns();

        test->elapsed_ns = (now >= test->started_ns) ? (now - test->started_ns)
                                                     : 0u;
    }

    // a skipped or not-run test is no failure
    if ( (test->skipped) ||
         (test->not_run) )
    {
        return;
    }

    // a failed check, or none at all, is a failure; enough of them stop
    if ( (test->checks_failed != 0) ||
         (test->checks == 0) )
    {
        _suite->failures++;

        if ( (_suite->options.stop_on_failure) ||
             ( (_suite->options.max_failures != 0) &&
               (_suite->failures >= _suite->options.max_failures) ) )
        {
            _suite->stopped = true;
        }
    }

    return;
}

/**
 * @brief Appends a node and makes it the open one of its kind.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _kind   D_INTERNAL_TEST_SUITE_KIND_*.
 * @param[in]     _name   the node's name; copied; `NULL` reads as "".
 * @return `true` if the node was appended, `false` otherwise.
 *
 * Opening a module closes the open block and test; opening a block closes
 * the open test. That is what keeps each test's checks contiguous.
 */
static bool
d_internal_test_suite_open(
    struct dj_test_suite* _suite,
    int                   _kind,
    const char*           _name
)
{
    // parameter validation
    if (!_suite)
    {
        return false;
    }

    void* nodes = _suite->nodes;

    // make room for the node
    if (!d_internal_test_suite_reserve(_suite,
                                       &nodes,
                                       _suite->node_count,
                                       &_suite->node_capacity,
                                       sizeof(struct dj_test_suite_node)))
    {
        return false;
    }

    _suite->nodes = (struct dj_test_suite_node*)nodes;

    // whatever opens, the open test has ended
    d_internal_test_suite_close_test(_suite);

    struct dj_test_suite_node* node = &_suite->nodes[_suite->node_count];

    memset(node,
           0,
           sizeof(*node));
    node->kind = _kind;
    node->name = d_internal_test_suite_strdup(_suite,
                                              _name ? _name : "");

    // the name could not be copied
    if (!node->name)
    {
        return false;
    }

    // a module closes the open block and test; a block, the open test
    if (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
    {
        _suite->open_module = _suite->node_count;
        _suite->open_block  = D_INTERNAL_TEST_SUITE_NONE;
        _suite->open_test   = D_INTERNAL_TEST_SUITE_NONE;
    }
    else if (_kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
    {
        _suite->open_block = _suite->node_count;
        _suite->open_test  = D_INTERNAL_TEST_SUITE_NONE;
    }
    else
    {
        _suite->open_test = _suite->node_count;

        // a test after a stop is not run; any other is timed when asked
        if (_suite->stopped)
        {
            node->not_run = true;
            node->closed  = true;
        }
        else if (_suite->options.timing)
        {
            node->timed      = true;
            node->started_ns = d_clock_ns();
        }
    }

    _suite->open_last = _suite->node_count;
    _suite->node_count++;

    return true;
}

/**
 * @brief Appends an empty record.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @return the record, zeroed, or `NULL` if the array could not grow.
 */
static struct dj_test_suite_record*
d_internal_test_suite_append(
    struct dj_test_suite* _suite
)
{
    void* records = _suite->records;

    // make room for the record
    if (!d_internal_test_suite_reserve(_suite,
                                       &records,
                                       _suite->record_count,
                                       &_suite->record_capacity,
                                       sizeof(struct dj_test_suite_record)))
    {
        return NULL;
    }

    _suite->records = (struct dj_test_suite_record*)records;

    struct dj_test_suite_record* record =
        &_suite->records[_suite->record_count];

    memset(record,
           0,
           sizeof(*record));
    _suite->record_count++;

    return record;
}

/**
 * @brief Keeps a check for the report.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether it held.
 * @param[in]     _text     the expression or name; copied.
 * @param[in]     _message  copied; may be `NULL`.
 * @param[in]     _file     copied; may be `NULL`.
 * @param[in]     _line     the source line.
 */
static void
d_internal_test_suite_keep(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _text,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite_record* record = d_internal_test_suite_append(_suite);

    // no room for the check: the suite records the error
    if (!record)
    {
        return;
    }

    record->node    = _suite->open_test;
    record->result  = _result;
    record->text    = d_internal_test_suite_strdup(_suite,
                                                   _text ? _text : "");
    record->message = d_internal_test_suite_strdup(_suite,
                                                   _message);
    record->file    = d_internal_test_suite_strdup(_suite,
                                                   _file);
    record->line    = _line;

    return;
}

/**
 * @brief Keeps a note against the node opened last.
 *
 * @param[in,out] _suite  the suite; a node is open.
 * @param[in]     _text   the note, malloc'd; the suite takes it, kept or not.
 * @return `true` if kept, `false` if the array could not grow.
 */
static bool
d_internal_test_suite_keep_note(
    struct dj_test_suite* _suite,
    char*                 _text
)
{
    struct dj_test_suite_record* record = d_internal_test_suite_append(_suite);

    // no room for the note: its text is freed
    if (!record)
    {
        free(_text);

        return false;
    }

    record->node   = _suite->open_last;
    record->note   = true;
    record->result = true;
    record->text   = _text;

    return true;
}

// dj_test_suite_writer
//   struct: a note being written: a string that grows as text is put on it.
struct dj_test_suite_writer
{
    char*  text;      // malloc'd and NUL-terminated once anything is put
    size_t length;    // its length
    size_t capacity;  // the bytes allocated
    bool   failed;    // an allocation failed, and the text is lost
};

/**
 * @brief Puts bytes on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  how many.
 *
 * Doubles the capacity as needed, through d_ckd_*; once an allocation has
 * failed, the note puts nothing more, and the caller finds it failed.
 */
static void
d_internal_test_suite_put(
    struct dj_test_suite_writer* _writer,
    const char*                  _bytes,
    size_t                       _length
)
{
    size_t needed = 0;

    // a failed note stays failed; the bytes and a NUL must be representable
    if ( (_writer->failed) ||
         (d_ckd_add(&needed,
                    _writer->length,
                    _length)) ||
         (d_ckd_add(&needed,
                    needed,
                    (size_t)1)) )
    {
        _writer->failed = true;

        return;
    }

    size_t capacity = (_writer->capacity != 0) ? _writer->capacity : 128;

    // double until the bytes fit; a doubling that overflows fails
    while (capacity < needed)
    {
        // the doubling must be representable
        if (d_ckd_mul(&capacity,
                      capacity,
                      (size_t)2))
        {
            _writer->failed = true;

            return;
        }
    }

    // grow, when the bytes do not fit already
    if (capacity != _writer->capacity)
    {
        char* const grown = (char*)realloc(_writer->text,
                                           capacity);

        // realloc failed: the note is lost
        if (!grown)
        {
            _writer->failed = true;

            return;
        }

        _writer->text     = grown;
        _writer->capacity = capacity;
    }

    memcpy(_writer->text + _writer->length,
           _bytes,
           _length);
    _writer->length               += _length;
    _writer->text[_writer->length] = '\0';

    return;
}

/**
 * @brief Puts a string on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _text    the string; `NULL` puts nothing.
 */
static void
d_internal_test_suite_puts(
    struct dj_test_suite_writer* _writer,
    const char*                  _text
)
{
    // a NULL string puts nothing
    if (_text)
    {
        d_internal_test_suite_put(_writer,
                                  _text,
                                  strlen(_text));
    }

    return;
}

/**
 * @brief Puts a count, in decimal, on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _count   the count.
 */
static void
d_internal_test_suite_put_count(
    struct dj_test_suite_writer* _writer,
    size_t                       _count
)
{
    char digits[24] = {0};

    snprintf(digits,
             sizeof(digits),
             "%lu",
             (unsigned long)_count);
    d_internal_test_suite_puts(_writer,
                               digits);

    return;
}

/**
 * @brief Puts bytes on a note between quotes, escaped so that what is shown
 *        can be read back as exactly those bytes.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _start   the first byte shown.
 * @param[in]     _end     one past the last byte shown.
 * @param[in]     _length  how many bytes there are in all; "..." follows the
 *                         closing quote when _end falls short of it, and
 *                         precedes the opening quote when _start is not 0.
 *
 * A tab is \t, a CR \r, any other control byte \xNN, a quote \" and a
 * backslash \\; every other byte is itself, a UTF-8 sequence included.
 */
static void
d_internal_test_suite_put_quoted(
    struct dj_test_suite_writer* _writer,
    const char*                  _bytes,
    size_t                       _start,
    size_t                       _end,
    size_t                       _length
)
{
    // a front that was cut
    if (_start > 0)
    {
        d_internal_test_suite_puts(_writer,
                                   "...");
    }

    d_internal_test_suite_puts(_writer,
                               "\"");

    // each byte shown, escaped where it would read as something else
    for (size_t i = _start; i < _end; i++)
    {
        const unsigned char byte      = (unsigned char)_bytes[i];
        char                escape[8] = {0};

        // the named escapes, then the other control bytes, then the byte
        if (byte == '\t')
        {
            d_internal_test_suite_puts(_writer,
                                       "\\t");
        }
        else if (byte == '\r')
        {
            d_internal_test_suite_puts(_writer,
                                       "\\r");
        }
        else if ( (byte == '"') ||
                  (byte == '\\') )
        {
            escape[0] = '\\';
            escape[1] = (char)byte;
            d_internal_test_suite_puts(_writer,
                                       escape);
        }
        else if ( (byte < 0x20) ||
                  (byte == 0x7f) )
        {
            snprintf(escape,
                     sizeof(escape),
                     "\\x%02x",
                     (unsigned int)byte);
            d_internal_test_suite_puts(_writer,
                                       escape);
        }
        else
        {
            d_internal_test_suite_put(_writer,
                                      &_bytes[i],
                                      1);
        }
    }

    d_internal_test_suite_puts(_writer,
                               "\"");

    // an end that was cut
    if (_end < _length)
    {
        d_internal_test_suite_puts(_writer,
                                   "...");
    }

    return;
}

// dj_test_suite_out
//   struct: where a report is being written: the ostream when one is set,
// else the C stream; with neither, nowhere. A file the run opened for its
// output is kept to be closed.
struct dj_test_suite_out
{
    struct dj_ostream* ostream;    // wins when set
    FILE*              file;       // written when there is no ostream
    FILE*              opened;     // the output file the run opened; or NULL
    bool               color;      // verdicts and the result in colour
    bool               timing;     // times printed
    int                time_unit;  // D_TEST_SUITE_TIME_*
    uint64_t           now_ns;     // the report's moment, for an open test
};

/**
 * @brief Opens a file with the C library, as every platform allows it.
 *
 * @param[in] _path  the file.
 * @param[in] _mode  an fopen mode.
 * @return the stream, or `NULL` with errno set.
 *
 * Microsoft's runtime is given fopen_s, which returns the errno fopen would
 * have set: it deprecates fopen (C4996), which /sdl makes an error.
 */
static FILE*
d_internal_test_suite_fopen(
    const char* _path,
    const char* _mode
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    FILE*         file   = NULL;
    const errno_t opened = fopen_s(&file,
                                   _path,
                                   _mode);

    // fopen_s answers with the reason, which errno is given
    if (opened != 0)
    {
        errno = opened;

        return NULL;
    }

    return file;
#else
    return fopen(_path,
                 _mode);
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
static const char*
d_internal_test_suite_reason(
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
 * @brief Finds where a report goes, opening the output file when the options
 *        name one.
 *
 * @param[out] _out      the destination.
 * @param[in]  _options  the options.
 * @return `true`, or `false` when the output file could not be opened, with
 *         errno set; the destination is then nowhere.
 *
 * The first of these that is set wins: the output, by name; the ostream; the
 * stream; and the console stream (D_CFG_TEST_OUTPUT_STREAM). Whether the
 * report is in colour is settled here, by the options and the destination.
 */
static bool
d_internal_test_suite_out_open(
    struct dj_test_suite_out*           _out,
    const struct dj_test_suite_options* _options
)
{
    _out->ostream   = NULL;
    _out->file      = NULL;
    _out->opened    = NULL;
    _out->color     = false;
    _out->timing    = _options->timing;
    _out->time_unit = _options->time_unit;
    _out->now_ns    = 0;

    // an output by name: nowhere, or a file the run opens
    if (_options->output)
    {
        // no report at all
        if (strcmp(_options->output,
                   D_TEST_SUITE_OUTPUT_NONE) == 0)
        {
            return true;
        }

        _out->opened = d_internal_test_suite_fopen(_options->output,
                                                   "w");
        _out->file   = _out->opened;
        _out->color  = ( (_out->opened) &&
                         (d_test_suite_color_on(_options->color,
                                                _out->opened,
                                                NULL)) );

        return (_out->opened != NULL);
    }

    // the ostream wins over the stream; the stream over the console
    if (_options->ostream)
    {
        _out->ostream = _options->ostream;
    }
    else
    {
        _out->file = (_options->stream) ? _options->stream
                                        : D_INTERNAL_TEST_SUITE_CONSOLE;
    }

    _out->color = d_test_suite_color_on(_options->color,
                                        _out->file,
                                        _out->ostream);

    return true;
}

/**
 * @brief Flushes a report's destination, and closes the file the run opened.
 *
 * @param[in,out] _out  the destination; nowhere afterwards.
 */
static void
d_internal_test_suite_out_close(
    struct dj_test_suite_out* _out
)
{
    // the stream's buffered bytes reach their destination
    if (_out->ostream)
    {
        (void)d_ostream_flush(_out->ostream);
    }

    // a file the run opened is closed; any other is flushed and left open
    if (_out->opened)
    {
        fclose(_out->opened);
    }
    else if (_out->file)
    {
        fflush(_out->file);
    }

    _out->ostream = NULL;
    _out->file    = NULL;
    _out->opened  = NULL;
    _out->color   = false;

    return;
}

/**
 * @brief Writes bytes to a report's destination.
 *
 * @param[in] _out     the destination.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 */
static void
d_internal_test_suite_out_write(
    const struct dj_test_suite_out* _out,
    const char*                     _bytes,
    size_t                          _length
)
{
    // nothing to write
    if (_length == 0)
    {
        return;
    }

    // the ostream, the file, or nowhere
    if (_out->ostream)
    {
        (void)d_ostream_write(_out->ostream,
                              _bytes,
                              _length);
    }
    else if (_out->file)
    {
        (void)fwrite(_bytes,
                     1,
                     _length,
                     _out->file);
    }

    return;
}

/**
 * @brief Writes a string to a report's destination.
 *
 * @param[in] _out   the destination.
 * @param[in] _text  the string; `NULL` writes nothing.
 */
static void
d_internal_test_suite_out_puts(
    const struct dj_test_suite_out* _out,
    const char*                     _text
)
{
    // a NULL string writes nothing
    if (_text)
    {
        d_internal_test_suite_out_write(_out,
                                        _text,
                                        strlen(_text));
    }

    return;
}

/**
 * @brief Writes one character to a report's destination.
 *
 * @param[in] _out        the destination.
 * @param[in] _character  the character.
 */
static void
d_internal_test_suite_out_putc(
    const struct dj_test_suite_out* _out,
    char                            _character
)
{
    d_internal_test_suite_out_write(_out,
                                    &_character,
                                    1);

    return;
}

/**
 * @brief Writes printf-formatted text to a report's destination.
 *
 * @param[in] _out     the destination.
 * @param[in] _format  a printf format.
 * @param[in] ...      its arguments.
 */
static void
d_internal_test_suite_out_printf(
    const struct dj_test_suite_out* _out,
    const char*                     _format,
    ...
) D_FORMAT_PRINTF(2, 3);

static void
d_internal_test_suite_out_printf(
    const struct dj_test_suite_out* _out,
    const char*                     _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    // the ostream, the file, or nowhere
    if (_out->ostream)
    {
        (void)d_ostream_vprintf(_out->ostream,
                                _format,
                                args);
    }
    else if (_out->file)
    {
        (void)vfprintf(_out->file,
                       _format,
                       args);
    }

    va_end(args);

    return;
}

//==============================================================================
// 2.  LIFETIME AND OPTIONS
//==============================================================================

/*
d_test_suite_new
  Every open index starts at NONE, so a check made before any test is open is
caught by d_test_suite_check rather than written to a node that is not there.
*/
struct dj_test_suite*
d_test_suite_new(void)
{
    struct dj_test_suite* suite = malloc(sizeof(*suite));

    // allocation failed
    if (!suite)
    {
        return NULL;
    }

    memset(suite,
           0,
           sizeof(*suite));
    d_test_suite_options_init(&suite->options);

    suite->open_module = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_block  = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_test   = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_last   = D_INTERNAL_TEST_SUITE_NONE;

    return suite;
}

/*
d_test_suite_free
  Strings first, then the two arrays, then the suite: every string is owned by
exactly one node or record.
*/
void
d_test_suite_free(
    struct dj_test_suite* _suite
)
{
    // parameter validation
    if (!_suite)
    {
        return;
    }

    // every node's strings
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        free(_suite->nodes[i].name);
        free(_suite->nodes[i].descriptor);
        free(_suite->nodes[i].skip_reason);
    }

    // every record's strings
    for (size_t i = 0; i < _suite->record_count; i++)
    {
        free(_suite->records[i].text);
        free(_suite->records[i].message);
        free(_suite->records[i].file);
    }

    free(_suite->nodes);
    free(_suite->records);

    // a spec run in progress must not reach a freed suite
    if (g_d_test_suite_current == _suite)
    {
        g_d_test_suite_current = NULL;
    }

    free(_suite);

    return;
}

/*
d_test_suite_options_init
  Each option is its knob (cfg_test_suite.h). The table is on by default
because the C++ entry points print it too: the two faces' consoles then read
alike.
*/
void
d_test_suite_options_init(
    struct dj_test_suite_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->show            = D_INTERNAL_TEST_SUITE_SHOW;
    _options->table           = (D_INTERNAL_TEST_SUITE_TABLE != 0);
    _options->color           = D_INTERNAL_TEST_SUITE_COLOR;
    _options->stream          = NULL;
    _options->filter          = NULL;
    _options->ostream         = NULL;
    _options->output          = NULL;
    _options->timing          = (D_INTERNAL_TEST_SUITE_TIMING != 0);
    _options->time_unit       = D_INTERNAL_TEST_SUITE_TIME_UNIT;
    _options->stop_on_failure = (D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE != 0);
    _options->max_failures    = (size_t)D_INTERNAL_TEST_SUITE_MAX_FAILURES;
    _options->repeat          = (size_t)D_INTERNAL_TEST_SUITE_REPEAT;
    _options->repeat_until    = D_INTERNAL_TEST_SUITE_REPEAT_UNTIL;
    _options->update          = (D_INTERNAL_TEST_SUITE_UPDATE != 0);

    return;
}

/**
 * @brief Prints a runner's usage.
 *
 * @param[in] _out      where to print it.
 * @param[in] _program  the program's name; may be `NULL`.
 */
static void
d_internal_test_suite_usage(
    const struct dj_test_suite_out* _out,
    const char*                     _program
)
{
    d_internal_test_suite_out_printf(
        _out,
        "usage: %s [--failures | --tests | --checks] [--no-table]\n"
        "          [--filter=TEXT] [--output=WHERE] [--color=WHEN]\n"
        "          [--timing] [--time-unit=UNIT] [--stop-on-failure]\n"
        "          [--max-failures=N] [--repeat=N] [--repeat-until=WHEN]\n"
        "          [--update] [--help]\n"
        "  --failures          list only failing and skipped tests\n"
        "  --tests             list every test (the default)\n"
        "  --checks            list every check as well\n"
        "  --no-table          leave out each module's results table\n"
        "  --filter=TEXT       run only tests whose module/block/test path\n"
        "                      contains TEXT\n"
        "  --output=WHERE      write the report to stdout (the default),\n"
        "                      stderr, none (no report) or a file's path\n"
        "  --color=WHEN        auto (on a terminal, the default), always\n"
        "                      or never\n"
        "  --timing            time each test, each block and the run\n"
        "  --time-unit=UNIT    ns, us, ms, s or auto (the default)\n"
        "  --stop-on-failure   end the run at the first failing test\n"
        "  --max-failures=N    end it once N tests have failed\n"
        "  --repeat=N          run every test N times, from 1 to 1000000\n"
        "  --repeat-until=WHEN all (the default) or failure\n"
        "  --update            rewrite each expected text read from a file\n"
        "                      that differs, and fail the run to say so\n",
        (_program) ? _program : "tests");

    return;
}

/**
 * @brief Where a runner's usage goes: where its report would, when that is a
 *        stream; otherwise the console stream given.
 *
 * @param[out] _out      the destination.
 * @param[in]  _options  the options.
 * @param[in]  _console  stdout for the usage asked for, stderr for an error.
 *
 * A named output is not opened for the usage, which is not a report.
 */
static void
d_internal_test_suite_usage_out(
    struct dj_test_suite_out*           _out,
    const struct dj_test_suite_options* _options,
    FILE*                               _console
)
{
    _out->ostream = (_options->output) ? NULL : _options->ostream;
    _out->file    = ( (!_options->output) &&
                      (_options->stream) ) ? _options->stream : _console;
    _out->opened  = NULL;

    return;
}

/**
 * @brief Reads one `--output=WHERE` into options.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _where    the text after the '='; points into argv.
 * @return `true`, or `false` when WHERE is empty.
 *
 * The command line overrides what the program set: stdout and stderr become
 * the stream, with no ostream and no output; anything else is the output, by
 * name.
 */
static bool
d_internal_test_suite_parse_output(
    struct dj_test_suite_options* _options,
    const char*                   _where
)
{
    // an empty destination names nothing
    if (_where[0] == '\0')
    {
        return false;
    }

    _options->ostream = NULL;
    _options->output  = NULL;

    // a console stream, or a destination by name
    if (strcmp(_where,
               "stdout") == 0)
    {
        _options->stream = stdout;
    }
    else if (strcmp(_where,
                    "stderr") == 0)
    {
        _options->stream = stderr;
    }
    else
    {
        _options->output = _where;
    }

    return true;
}

/**
 * @brief Reads a count from a command line value.
 *
 * @param[in]  _text  the digits.
 * @param[in]  _low   the least count allowed.
 * @param[in]  _high  the most.
 * @param[out] _out   receives the count.
 * @return `true`, or `false` for an empty value, a character that is not a
 *         digit, or a count outside [_low, _high].
 */
static bool
d_internal_test_suite_parse_count(
    const char* _text,
    size_t      _low,
    size_t      _high,
    size_t*     _out
)
{
    size_t count = 0;

    // an empty value is no count
    if (_text[0] == '\0')
    {
        return false;
    }

    // each digit, refusing anything else and any count past the most
    for (const char* c = _text; *c != '\0'; c++)
    {
        if ( (*c < '0') ||
             (*c > '9') )
        {
            return false;
        }

        count = (count * 10) + (size_t)(*c - '0');

        if (count > _high)
        {
            return false;
        }
    }

    // a count below the least
    if (count < _low)
    {
        return false;
    }

    *_out = count;

    return true;
}

/**
 * @brief Finds a word in a list, for a command line value.
 *
 * @param[in]  _text   the value.
 * @param[in]  _words  the words, a `NULL` last; a word's index is its value.
 * @param[out] _out    receives the index.
 * @return `true` when the value is one of the words.
 */
static bool
d_internal_test_suite_parse_word(
    const char*        _text,
    const char* const* _words,
    int*               _out
)
{
    // each word in turn
    for (int i = 0; _words[i]; i++)
    {
        if (strcmp(_text,
                   _words[i]) == 0)
        {
            *_out = i;

            return true;
        }
    }

    return false;
}

/**
 * @brief Reads one of the run's settings from the command line: colour,
 *        timing, stopping early, repeating, updating.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return `true` when the argument was such a setting and its value was
 *         good; `false` for any other argument, and for a bad value.
 */
static bool
d_internal_test_suite_parse_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the value words, each list in its constants' order
    static const char* const colors[] = { "auto", "always", "never", NULL };
    static const char* const units[]  = { "ns", "us", "ms", "s", "auto",
                                          NULL };
    static const char* const untils[] = { "all", "failure", NULL };

    // the switches, which take no value
    if (strcmp(_arg,
               "--timing") == 0)
    {
        _options->timing = true;

        return true;
    }

    if (strcmp(_arg,
               "--stop-on-failure") == 0)
    {
        _options->stop_on_failure = true;

        return true;
    }

    if (strcmp(_arg,
               "--update") == 0)
    {
        _options->update = true;

        return true;
    }

    // the settings with a value
    if (strncmp(_arg,
                "--color=",
                8) == 0)
    {
        return d_internal_test_suite_parse_word(_arg + 8,
                                                colors,
                                                &_options->color);
    }

    if (strncmp(_arg,
                "--time-unit=",
                12) == 0)
    {
        return d_internal_test_suite_parse_word(_arg + 12,
                                                units,
                                                &_options->time_unit);
    }

    if (strncmp(_arg,
                "--max-failures=",
                15) == 0)
    {
        return d_internal_test_suite_parse_count(_arg + 15,
                                                 0,
                                                 (size_t)2147483647,
                                                 &_options->max_failures);
    }

    if (strncmp(_arg,
                "--repeat=",
                9) == 0)
    {
        return d_internal_test_suite_parse_count(_arg + 9,
                                                 1,
                                                 (size_t)1000000,
                                                 &_options->repeat);
    }

    if (strncmp(_arg,
                "--repeat-until=",
                15) == 0)
    {
        return d_internal_test_suite_parse_word(_arg + 15,
                                                untils,
                                                &_options->repeat_until);
    }

    return false;
}

/*
d_test_suite_options_parse
  Strict on purpose: a misspelt option that ran every test anyway would look
like a filter that matched everything. The usage goes to the options' stream
when one is set, so a suite that tests its own runner keeps it off the
console.
*/
int
d_test_suite_options_parse(
    struct dj_test_suite_options* _options,
    int                           _argc,
    char**                        _argv
)
{
    // parameter validation
    if ( (!_options) ||
         (_argc < 1) ||
         (!_argv) )
    {
        return 0;
    }

    const char* arg = NULL;

    // each argument after the program's name
    for (int i = 1; i < _argc; i++)
    {
        arg = _argv[i];

        // a NULL argument is skipped, not refused
        if (!arg)
        {
            continue;
        }

        // the report's detail, the table, the filter, the usage
        if (strcmp(arg,
                   "--failures") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_FAILURES;
        }
        else if (strcmp(arg,
                        "--tests") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_TESTS;
        }
        else if (strcmp(arg,
                        "--checks") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_CHECKS;
        }
        else if (strcmp(arg,
                        "--no-table") == 0)
        {
            _options->table = false;
        }
        else if (strncmp(arg,
                         "--filter=",
                         9) == 0)
        {
            _options->filter = (arg[9] != '\0') ? (arg + 9) : NULL;
        }
        else if ( (strncmp(arg,
                           "--output=",
                           9) == 0) &&
                  (d_internal_test_suite_parse_output(_options,
                                                      arg + 9)) )
        {
            continue;
        }
        else if (d_internal_test_suite_parse_setting(_options,
                                                     arg))
        {
            continue;
        }
        else if ( (strcmp(arg,
                          "--help") == 0) ||
                  (strcmp(arg,
                          "-h") == 0) )
        {
            struct dj_test_suite_out help = {0};

            d_internal_test_suite_usage_out(&help,
                                            _options,
                                            stdout);
            d_internal_test_suite_usage(&help,
                                        _argv[0]);
            d_internal_test_suite_out_close(&help);

            return 1;
        }
        else
        {
            struct dj_test_suite_out usage = {0};

            d_internal_test_suite_usage_out(&usage,
                                            _options,
                                            stderr);
            d_internal_test_suite_out_printf(&usage,
                                             "%s: unknown argument '%s'\n",
                                             (_argv[0]) ? _argv[0] : "tests",
                                             arg);
            d_internal_test_suite_usage(&usage,
                                        _argv[0]);
            d_internal_test_suite_out_close(&usage);

            return -1;
        }
    }

    return 0;
}

/*
d_test_suite_set_options
  A copy, so the caller's struct may go out of scope; the filter is a pointer
into the caller's text, which is why the contract asks it to outlive the run.
*/
void
d_test_suite_set_options(
    struct dj_test_suite*               _suite,
    const struct dj_test_suite_options* _options
)
{
    // parameter validation
    if ( (!_suite) ||
         (!_options) )
    {
        return;
    }

    _suite->options = *_options;

    return;
}

//==============================================================================
// 3.  BUILDING
//==============================================================================

/*
d_test_suite_module
  Opening closes whatever block and test were open.
*/
bool
d_test_suite_module(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_MODULE,
                                      _name);
}

/*
d_test_suite_block
  A block opened before any module still counts: the report shows it at the
top level.
*/
bool
d_test_suite_block(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_BLOCK,
                                      _name);
}

/*
d_test_suite_test
  The test stays open until the next open of any kind.
*/
bool
d_test_suite_test(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_TEST,
                                      _name);
}

/*
d_test_suite_describe
  Applies to the node opened last, whatever its kind, which is the order a
section writes them in: open, then describe.
*/
bool
d_test_suite_describe(
    struct dj_test_suite* _suite,
    const char*           _descriptor
)
{
    // parameter validation; a descriptor needs a node
    if ( (!_suite) ||
         (_suite->open_last == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    struct dj_test_suite_node* node = &_suite->nodes[_suite->open_last];

    free(node->descriptor);
    node->descriptor = d_internal_test_suite_strdup(_suite,
                                                    _descriptor);

    return ( (node->descriptor != NULL) ||
             (_descriptor == NULL) );
}

/**
 * @brief Formats a note into a buffer of its own length.
 *
 * @param[in]  _format     the printf format.
 * @param[in]  _args       its arguments, which are used up.
 * @param[out] _no_memory  set to whether a `NULL` return was for want of
 *                         memory.
 * @return the text, which the caller frees; `NULL` if vsnprintf refused the
 *         format, or memory ran out.
 *
 * Measures, then formats: a note has no length limit, and nothing is
 * truncated.
 */
static char*
d_internal_test_suite_vformat(
    const char* _format,
    va_list     _args,
    bool*       _no_memory
)
{
    va_list measure;

    *_no_memory = false;

    va_copy(measure,
            _args);

    const int length = vsnprintf(NULL,
                                 0,
                                 _format,
                                 measure);

    va_end(measure);

    // a format vsnprintf refuses gives no text
    if (length < 0)
    {
        return NULL;
    }

    char* text = (char*)malloc((size_t)length + 1);

    // allocation failed, which the caller may record
    if (!text)
    {
        *_no_memory = true;

        return NULL;
    }

    // a second pass that disagrees with the first gives no text
    if (vsnprintf(text,
                  (size_t)length + 1,
                  _format,
                  _args) != length)
    {
        free(text);

        return NULL;
    }

    return text;
}

/*
d_test_suite_vnote
  A format vsnprintf refuses records nothing and is not a suite error, since
the checks are unaffected; memory that runs out is.
*/
bool
d_test_suite_vnote(
    struct dj_test_suite* _suite,
    const char*           _format,
    va_list               _args
)
{
    bool no_memory = false;

    // parameter validation; a note needs a node
    if ( (!_suite)  ||
         (!_format) ||
         (_suite->open_last == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    char* const text = d_internal_test_suite_vformat(_format,
                                                     _args,
                                                     &no_memory);

    // no text: the suite records the error if memory ran out
    if (!text)
    {
        if (no_memory)
        {
            _suite->error = true;
        }

        return false;
    }

    return d_internal_test_suite_keep_note(_suite,
                                           text);
}

/*
d_test_suite_note
  The variadic form of d_test_suite_vnote.
*/
bool
d_test_suite_note(
    struct dj_test_suite* _suite,
    const char*           _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const bool recorded = d_test_suite_vnote(_suite,
                                             _format,
                                             args);

    va_end(args);

    return recorded;
}

/**
 * @brief Notes, on the test a check has just opened, that the check opened it.
 *
 * @param[in,out] _suite  the suite; the check's test is open.
 * @param[in]     _text   the check's text; may be `NULL`.
 *
 * Called the first time a check opens a test in a suite, and never again for
 * it: one note tells a suite's author what happened, and a suite that means
 * to check this way is not told on every test.
 */
static void
d_internal_test_suite_tell_open(
    struct dj_test_suite* _suite,
    const char*           _text
)
{
    struct dj_test_suite_writer note = { NULL, 0, 0, false };

    _suite->told_open = true;

    d_internal_test_suite_puts(&note,
                               "the check \"");
    d_internal_test_suite_puts(&note,
                               (_text) ? _text : "");
    d_internal_test_suite_puts(&note,
                               "\" opened this test, named after it, as no "
                               "test was open;\ncall d_test_suite_test before "
                               "checking to name a test (said once a suite)");

    // a note that could not be written is lost, and the suite says so
    if ( (note.failed) ||
         (!note.text) )
    {
        free(note.text);
        _suite->error = true;

        return;
    }

    d_internal_test_suite_keep_note(_suite,
                                    note.text);

    return;
}

/**
 * @brief Counts a check against the open test, opening one first if none is.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether the check held.
 * @param[in]     _text     the expression or name.
 * @param[in]     _message  may be `NULL`.
 * @param[in]     _file     may be `NULL`.
 * @param[in]     _line     the source line.
 * @return `_result`.
 */
static bool
d_internal_test_suite_count(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _text,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    // no suite: the sink installed takes the check, if one is
    if ( (!_suite) &&
         (g_d_test_suite_sink) )
    {
        if (g_d_test_suite_sink->check)
        {
            g_d_test_suite_sink->check(g_d_test_suite_sink->context,
                                       _result,
                                       (_text) ? _text : "",
                                       _message,
                                       _file,
                                       _line);
        }

        return _result;
    }

    // no suite and no sink: a failure has nowhere to go but stderr
    if (!_suite)
    {
        // a passing check without a suite says nothing
        if (!_result)
        {
            // where the check was made, when the caller knew
            if (_file)
            {
                fprintf(stderr,
                        "%s:%d: ",
                        _file,
                        _line);
            }

            fprintf(stderr,
                    "check failed (no suite): %s\n",
                    (_text) ? _text : "");
        }

        return _result;
    }

    // a check with no test open opens one named after it
    if (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE)
    {
        // a test that could not be opened loses the check
        if (!d_test_suite_test(_suite,
                               _text))
        {
            return _result;
        }

        // the first time in a suite, a note on the test says what happened
        if (!_suite->told_open)
        {
            d_internal_test_suite_tell_open(_suite,
                                            _text);
        }
    }

    struct dj_test_suite_node* test = &_suite->nodes[_suite->open_test];

    // a test the run did not reach counts nothing
    if (test->not_run)
    {
        return _result;
    }

    test->checks++;

    // a failure counts against the test
    if (!_result)
    {
        test->checks_failed++;
    }

    // a failing check is always kept; a passing one at --checks
    if ( (!_result) ||
         (_suite->options.show == D_TEST_SUITE_SHOW_CHECKS) )
    {
        d_internal_test_suite_keep(_suite,
                                   _result,
                                   _text,
                                   _message,
                                   _file,
                                   _line);
    }

    return _result;
}

/*
d_test_suite_check
  A thin wrapper: the expression is the check's text.
*/
bool
d_test_suite_check(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _expr,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_suite_count(_suite,
                                       _result,
                                       _expr,
                                       NULL,
                                       _file,
                                       _line);
}

/*
d_test_suite_check_msg
  As d_test_suite_check, with the leaf's name as the text and its message kept
beside it.
*/
bool
d_test_suite_check_msg(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _name,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_suite_count(_suite,
                                       _result,
                                       _name,
                                       _message,
                                       _file,
                                       _line);
}

/*
d_test_suite_skip
  A skipped test keeps any checks it made before it was skipped; the report
counts it as skipped all the same, since the skip is the test's own verdict.
*/
bool
d_test_suite_skip(
    struct dj_test_suite* _suite,
    const char*           _reason
)
{
    // parameter validation; skipping needs an open test
    if ( (!_suite) ||
         (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    struct dj_test_suite_node* test = &_suite->nodes[_suite->open_test];

    test->skipped = true;
    free(test->skip_reason);
    test->skip_reason = d_internal_test_suite_strdup(_suite,
                                                     _reason);

    return ( (test->skip_reason != NULL) ||
             (_reason == NULL) );
}

/*
d_test_suite_require
  The spec macros' way in: the suite is the one d_test_suite_add_module set,
or none, in which case d_internal_test_suite_count hands the check to the
sink installed, or writes a failure to stderr. A sink takes the place of the
suite.
*/
bool
d_test_suite_require(
    bool        _result,
    const char* _expr,
    const char* _file,
    int         _line
)
{
    return d_internal_test_suite_count((g_d_test_suite_sink)
                                           ? NULL
                                           : g_d_test_suite_current,
                                       _result,
                                       _expr,
                                       NULL,
                                       _file,
                                       _line);
}

/*
d_test_suite_str_equal
  The standalone framework's d_test_str_equal, under the face's prefix; the
converter maps D_ASSERT_STR_EQUAL onto it.
*/
bool
d_test_suite_str_equal(
    const char* _a,
    const char* _b
)
{
    // two NULLs are equal; one NULL is not
    if ( (!_a) ||
         (!_b) )
    {
        return (_a == _b);
    }

    return (strcmp(_a,
                   _b) == 0);
}

/*
d_test_suite_skip_current
  A sink takes the skip; outside a spec run, with none, there is no test to
mark, and nothing to say.
*/
void
d_test_suite_skip_current(
    const char* _reason
)
{
    // a sink takes the place of the suite
    if (g_d_test_suite_sink)
    {
        if (g_d_test_suite_sink->skip)
        {
            g_d_test_suite_sink->skip(g_d_test_suite_sink->context,
                                      _reason);
        }

        return;
    }

    // outside a spec run there is no test to mark
    if (g_d_test_suite_current)
    {
        d_test_suite_skip(g_d_test_suite_current,
                          _reason);
    }

    return;
}

/*
d_test_suite_note_current
  A sink takes the note, formatted. Outside a spec run, with none, there is no
suite, and d_test_suite_vnote refuses a NULL one, so the note is dropped.
*/
bool
d_test_suite_note_current(
    const char* _format,
    ...
)
{
    va_list args;
    bool    recorded = false;

    va_start(args,
             _format);

    // a sink takes the place of the suite; with no note function, it drops it
    if (g_d_test_suite_sink)
    {
        bool  no_memory = false;
        char* text      = NULL;

        if ( (g_d_test_suite_sink->note) &&
             (_format) )
        {
            text = d_internal_test_suite_vformat(_format,
                                                 args,
                                                 &no_memory);
        }

        if (text)
        {
            g_d_test_suite_sink->note(g_d_test_suite_sink->context,
                                      text);
            free(text);
            recorded = true;
        }
    }
    else
    {
        recorded = d_test_suite_vnote(g_d_test_suite_current,
                                      _format,
                                      args);
    }

    va_end(args);

    return recorded;
}

/*
d_test_suite_set_check_sink
  The pointer is kept, not the struct copied, so a sink's context may change
while it is installed.
*/
const struct dj_test_check_sink*
d_test_suite_set_check_sink(
    const struct dj_test_check_sink* _sink
)
{
    const struct dj_test_check_sink* const previous = g_d_test_suite_sink;

    g_d_test_suite_sink = _sink;

    return previous;
}

//==============================================================================
// 4.  SPECS
//==============================================================================

/**
 * @brief Whether a spec test's path passes the options' filter.
 *
 * @param[in] _filter  the filter text; `NULL` passes everything.
 * @param[in] _module  the module's name; may be `NULL`.
 * @param[in] _block   the block's name; may be `NULL`.
 * @param[in] _test    the test's name; may be `NULL`.
 * @return `true` if the test runs.
 *
 * The path is module/block/test, so a filter can name a whole module, a block
 * within it, or one test. A path too long for the buffer is matched name by
 * name instead, which can only widen the match.
 */
static bool
d_internal_test_suite_selected(
    const char* _filter,
    const char* _module,
    const char* _block,
    const char* _test
)
{
    // no filter selects everything
    if (!_filter)
    {
        return true;
    }

    char path[512] = {0};

    const int written = snprintf(path,
                                 sizeof(path),
                                 "%s/%s/%s",
                                 (_module) ? _module : "",
                                 (_block) ? _block : "",
                                 (_test) ? _test : "");

    // a path too long for the buffer is not selected
    if ( (written > 0) &&
         ((size_t)written < sizeof(path)) )
    {
        return (strstr(path,
                       _filter) != NULL);
    }

    return ( ( (_module) &&
               (strstr(_module,
                       _filter)) ) ||
             ( (_block) &&
               (strstr(_block,
                       _filter)) ) ||
             ( (_test) &&
               (strstr(_test,
                       _filter)) ) );
}

/**
 * @brief Runs one spec test as the open test.
 *
 * @param[in,out] _suite  the suite, with the test just opened.
 * @param[in]     _case   the row.
 *
 * The function's return is the test's own verdict: false fails it even when
 * every require held, and a test that made no require is counted as one check
 * of that return, which is what a C++ spec test's bool is.
 */
static void
d_internal_test_suite_run_case(
    struct dj_test_suite*           _suite,
    const struct dj_test_case_spec* _case
)
{
    struct dj_test_suite_node* test   = &_suite->nodes[_suite->open_test];
    const size_t               checks = test->checks;
    const size_t               failed = test->checks_failed;

    // a test the run did not reach runs nothing
    if (test->not_run)
    {
        return;
    }

    // a row with no function fails its test
    if (!_case->fn)
    {
        d_internal_test_suite_count(_suite,
                                    false,
                                    "no test function",
                                    NULL,
                                    NULL,
                                    0);

        return;
    }

    // restored, not cleared: a test may run a suite of its own (DTest's own
    // suite does), and the outer test's requires must still reach the outer;
    // a sink installed outside is hidden, and given back, the same way
    struct dj_test_suite*                  outer      = g_d_test_suite_current;
    const struct dj_test_check_sink* const outer_sink = g_d_test_suite_sink;

    g_d_test_suite_current = _suite;
    g_d_test_suite_sink    = NULL;

    const bool returned = _case->fn();

    g_d_test_suite_current = outer;
    g_d_test_suite_sink    = outer_sink;

    // the function may have grown the array: take the node again
    test = &_suite->nodes[_suite->open_test];

    // returning false fails the test, unless a require already did
    if ( (!returned) &&
         (test->checks_failed == failed) )
    {
        d_internal_test_suite_count(_suite,
                                    false,
                                    "the test returned false",
                                    NULL,
                                    NULL,
                                    0);
    }
    else if ( (returned)               &&
              (test->checks == checks) &&
              (!test->skipped) )
    {
        d_internal_test_suite_count(_suite,
                                    true,
                                    "the test returned true",
                                    NULL,
                                    NULL,
                                    0);
    }

    // the test ends as it returns, so its time leaves out what comes next
    d_internal_test_suite_close_test(_suite);

    return;
}

/*
d_test_suite_add_module
  Modules and blocks open lazily, at their first selected test, so a filter
leaves no empty headings behind it.
*/
bool
d_test_suite_add_module(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module
)
{
    // parameter validation
    if ( (!_suite) ||
         (!_module) )
    {
        return false;
    }

    bool module_open = false;

    // each block of the spec
    for (size_t b = 0; b < _module->count; b++)
    {
        const struct dj_test_block_spec* const block      = &_module->blocks[b];
        bool                                   block_open = false;

        // each test of the block
        for (size_t t = 0; t < block->count; t++)
        {
            const struct dj_test_case_spec* const test = &block->tests[t];

            // a test the filter leaves out opens nothing
            if (!d_internal_test_suite_selected(_suite->options.filter,
                                                _module->name,
                                                block->name,
                                                test->name))
            {
                continue;
            }

            // the module opens with its first selected test
            if (!module_open)
            {
                module_open = ( (d_test_suite_module(_suite,
                                                     _module->name)) &&
                                (d_test_suite_describe(_suite,
                                                       _module->descriptor)) );
            }

            // the block opens with its first selected test
            if (!block_open)
            {
                block_open = ( (d_test_suite_block(_suite,
                                                   block->name)) &&
                               (d_test_suite_describe(_suite,
                                                      block->descriptor)) );
            }

            // a node that could not be opened ends the module
            if ( (!module_open)                   ||
                 (!block_open)                    ||
                 (!d_test_suite_test(_suite,
                                     test->name)) ||
                 (!d_test_suite_describe(_suite,
                                         test->descriptor)) )
            {
                return false;
            }

            d_internal_test_suite_run_case(_suite,
                                           test);
        }
    }

    return (!_suite->error);
}

//==============================================================================
// 5.  REPORT
//==============================================================================

/**
 * @brief A test's verdict word, as the report and the table print it.
 *
 * @param[in] _test  a test node.
 * @return "NOT RUN" (reached after the run stopped), "SKIP", "FAIL" (a
 *         failed check, or no check at all) or "PASS".
 */
static const char*
d_internal_test_suite_verdict(
    const struct dj_test_suite_node* _test
)
{
    // a test the run did not reach has no verdict of its own
    if (_test->not_run)
    {
        return "NOT RUN";
    }

    // a skipped test is neither passed nor failed
    if (_test->skipped)
    {
        return "SKIP";
    }

    // a failed check, or no check at all, fails the test
    if ( (_test->checks_failed != 0) ||
         (_test->checks == 0) )
    {
        return "FAIL";
    }

    return "PASS";
}

/**
 * @brief A test's time, in nanoseconds.
 *
 * @param[in] _test    a test node.
 * @param[in] _now_ns  the report's moment, which ends a test still open.
 * @return the time, or 0 for a test that was not timed.
 */
static double
d_internal_test_suite_elapsed(
    const struct dj_test_suite_node* _test,
    uint64_t                         _now_ns
)
{
    // an untimed test has no time
    if (!_test->timed)
    {
        return 0.0;
    }

    // a test still open ends at the report's moment
    if (!_test->closed)
    {
        return (_now_ns >= _test->started_ns)
                   ? (double)(_now_ns - _test->started_ns)
                   : 0.0;
    }

    return (double)_test->elapsed_ns;
}

/**
 * @brief The time of the tests beneath a heading.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @param[in] _now_ns   the report's moment.
 * @return the sum of their times.
 */
static double
d_internal_test_suite_span_elapsed(
    const struct dj_test_suite* _suite,
    size_t                      _heading,
    uint64_t                    _now_ns
)
{
    const int rank = _suite->nodes[_heading].kind;
    double    sum  = 0.0;

    // each node until the next heading of this rank or above
    for (size_t i = _heading + 1; i < _suite->node_count; i++)
    {
        // a heading of this rank or above ends the span
        if (_suite->nodes[i].kind <= rank)
        {
            break;
        }

        sum += d_internal_test_suite_elapsed(&_suite->nodes[i],
                                             _now_ns);
    }

    return sum;
}

/**
 * @brief Prints a time, " (1.234 ms)", when the report is timed.
 *
 * @param[in] _out  the destination.
 * @param[in] _ns   the time.
 */
static void
d_internal_test_suite_put_time(
    const struct dj_test_suite_out* _out,
    double                          _ns
)
{
    char text[48] = {0};

    // an untimed report prints no time
    if (!_out->timing)
    {
        return;
    }

    (void)d_test_suite_format_time(_ns,
                                   _out->time_unit,
                                   text,
                                   sizeof(text));
    d_internal_test_suite_out_printf(_out,
                                     " (%s)",
                                     text);

    return;
}

/**
 * @brief Prints a verdict word, in its colour when the report has colour.
 *
 * @param[in] _out   the destination.
 * @param[in] _word  "PASS", "FAIL", "SKIP", "NOT RUN", or a result.
 */
static void
d_internal_test_suite_put_verdict(
    const struct dj_test_suite_out* _out,
    const char*                     _word
)
{
    // plain, without colour
    if (!_out->color)
    {
        d_internal_test_suite_out_puts(_out,
                                       _word);

        return;
    }

    d_internal_test_suite_out_puts(_out,
                                   (_word[0] == 'P') ? D_TEST_SUITE_SGR_PASS
                                 : (_word[0] == 'F') ? D_TEST_SUITE_SGR_FAIL
                                 : (_word[0] == 'E') ? D_TEST_SUITE_SGR_FAIL
                                 : D_TEST_SUITE_SGR_SKIP);
    d_internal_test_suite_out_puts(_out,
                                   _word);
    d_internal_test_suite_out_puts(_out,
                                   D_TEST_SUITE_SGR_RESET);

    return;
}

/**
 * @brief Counts what a suite recorded.
 *
 * @param[in]  _suite    the suite.
 * @param[in]  _now_ns   the report's moment, which ends a test still open.
 * @param[out] _summary  the counts.
 */
static void
d_internal_test_suite_tally(
    const struct dj_test_suite* _suite,
    uint64_t                    _now_ns,
    struct dj_test_summary*     _summary
)
{
    memset(_summary,
           0,
           sizeof(*_summary));

    const struct dj_test_suite_node* node = NULL;

    // each node, once
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        node = &_suite->nodes[i];

        // a module counts once; a test by its verdict
        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            _summary->modules++;
        }
        else if (node->kind == D_INTERNAL_TEST_SUITE_KIND_TEST)
        {
            _summary->tests++;
            _summary->checks        += node->checks;
            _summary->checks_failed += node->checks_failed;
            _summary->elapsed_ns    += d_internal_test_suite_elapsed(node,
                                                                     _now_ns);

            // not run, a skip, a failure or a pass
            if (node->not_run)
            {
                _summary->tests_not_run++;
            }
            else if (node->skipped)
            {
                _summary->tests_skipped++;
            }
            else if (d_internal_test_suite_verdict(node)[0] == 'F')
            {
                _summary->tests_failed++;
            }
        }
    }

    // each kept check that rewrote its expected text
    for (size_t r = 0; r < _suite->record_count; r++)
    {
        if (_suite->records[r].updated)
        {
            _summary->checks_updated++;
        }
    }

    return;
}

/**
 * @brief Prints one kept check beneath its test.
 *
 * @param[in] _out     the destination.
 * @param[in] _record  the check.
 */
static void
d_internal_test_suite_print_record(
    const struct dj_test_suite_out*    _out,
    const struct dj_test_suite_record* _record
)
{
    d_internal_test_suite_out_printf(_out,
                                     "          %s ",
                                     (_record->result) ? "ok  " : "FAIL");

    // where the check was made, when the macro knew
    if (_record->file)
    {
        d_internal_test_suite_out_printf(_out,
                                         "%s:%d: ",
                                         _record->file,
                                         _record->line);
    }

    d_internal_test_suite_out_printf(_out,
                                     "%s",
                                     (_record->text) ? _record->text : "");

    // the check's message, when it has one
    if (_record->message)
    {
        d_internal_test_suite_out_printf(_out,
                                         " - %s",
                                         _record->message);
    }

    d_internal_test_suite_out_putc(_out,
                                   '\n');

    return;
}

/**
 * @brief Whether a test beneath a heading failed, or, with `_skips`, failed
 *        or was skipped.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @param[in] _skips    whether a skipped test counts.
 * @return `true` for such a test before the next heading of the heading's
 *         rank or above.
 */
static bool
d_internal_test_suite_beneath(
    const struct dj_test_suite* _suite,
    size_t                      _heading,
    bool                        _skips
)
{
    const int rank = _suite->nodes[_heading].kind;

    // each node until the next heading of this rank or above
    for (size_t i = _heading + 1; i < _suite->node_count; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // a heading of this rank or above ends the heading's span
        if (node->kind <= rank)
        {
            break;
        }

        // only tests have verdicts
        if (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)
        {
            continue;
        }

        const char* const word = d_internal_test_suite_verdict(node);

        // a failure, or a skip when skips count
        if ( (word[0] == 'F') ||
             ( (_skips) &&
               (word[0] == 'S') ) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a heading holds a test the report lists.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @return `true` when the options list every test, or when a test beneath the
 *         heading did not pass.
 */
static bool
d_internal_test_suite_heading_listed(
    const struct dj_test_suite* _suite,
    size_t                      _heading
)
{
    // every heading is listed unless the report lists failures only
    if (_suite->options.show != D_TEST_SUITE_SHOW_FAILURES)
    {
        return true;
    }

    return d_internal_test_suite_beneath(_suite,
                                         _heading,
                                         true);
}

/**
 * @brief Prints a note, a line of output per line of its text.
 *
 * @param[in] _out     the destination.
 * @param[in] _text    the note; may be `NULL`.
 * @param[in] _indent  the columns before "note", which the lines after the
 *                     first keep, plus the word's own width.
 *
 * A final newline ends the note rather than opening an empty line.
 */
static void
d_internal_test_suite_print_note(
    const struct dj_test_suite_out* _out,
    const char*                     _text,
    int                             _indent
)
{
    const char* line  = (_text) ? _text : "";
    bool        first = true;

    // one output line per line of the note
    for (;;)
    {
        const char* const end    = strchr(line,
                                          '\n');
        const size_t      length = (end) ? (size_t)(end - line) : strlen(line);

        d_internal_test_suite_out_printf(_out,
                                         "%*s%s%.*s\n",
                                         _indent,
                                         "",
                                         (first) ? "note " : "     ",
                                         (int)length,
                                         line);

        first = false;

        // the text ends here, or at a final newline, which opens no line
        if ( (!end) ||
             (end[1] == '\0') )
        {
            break;
        }

        line = end + 1;
    }

    return;
}

/**
 * @brief Prints a node's line: a module's or block's heading, or a test's
 *        verdict, as the options list it.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _out    the destination.
 * @param[in]  _index  the node.
 * @param[in]  _kept   whether the node has kept records.
 * @param[out] _notes  whether the node's notes are printed.
 * @return whether the node is listed, and so its kept checks with it.
 *
 * A heading's notes cost a scan of its tests, which only a heading that has
 * notes pays.
 */
static bool
d_internal_test_suite_print_node(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _index,
    bool                            _kept,
    bool*                           _notes
)
{
    const struct dj_test_suite_node* const node  = &_suite->nodes[_index];
    const bool                             every =
        (_suite->options.show == D_TEST_SUITE_SHOW_CHECKS);

    // a heading: listed, and its notes, by the tests beneath it
    if (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)
    {
        const bool listed = d_internal_test_suite_heading_listed(_suite,
                                                                 _index);

        *_notes = false;

        // a heading with nothing listed beneath it is left out
        if (!listed)
        {
            return false;
        }

        // a module's heading carries its descriptor; either, its time
        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            d_internal_test_suite_out_printf(
                _out,
                "\nmodule %s%s%s",
                node->name,
                (node->descriptor) ? " - " : "",
                (node->descriptor) ? node->descriptor : "");
        }
        else
        {
            d_internal_test_suite_out_printf(_out,
                                             "  block %s",
                                             node->name);
        }

        d_internal_test_suite_put_time(
            _out,
            d_internal_test_suite_span_elapsed(_suite,
                                               _index,
                                               _out->now_ns));
        d_internal_test_suite_out_putc(_out,
                                       '\n');

        // a heading pays for a scan of its tests only when it has notes
        if (_kept)
        {
            *_notes = ( (every) ||
                        (d_internal_test_suite_beneath(_suite,
                                                       _index,
                                                       false)) );
        }

        return true;
    }

    const char* const word   = d_internal_test_suite_verdict(node);
    const bool        listed =
        ( (_suite->options.show != D_TEST_SUITE_SHOW_FAILURES) ||
          (word[0] == 'F') ||
          (word[0] == 'S') );

    *_notes = ( (listed) &&
                ( (every) ||
                  (word[0] == 'F') ) );

    // an unlisted test prints nothing, nor its checks
    if (!listed)
    {
        return false;
    }

    d_internal_test_suite_out_puts(_out,
                                   "    [");
    d_internal_test_suite_put_verdict(_out,
                                      word);
    d_internal_test_suite_out_printf(_out,
                                     "] %s",
                                     node->name);

    // a skip gives its reason; a test with no checks says so; a test the
    // run did not reach says nothing more
    if (node->not_run)
    {
        d_internal_test_suite_out_putc(_out,
                                       '\n');

        return true;
    }
    else if (node->skipped)
    {
        d_internal_test_suite_out_printf(
            _out,
            ": %s",
            (node->skip_reason) ? node->skip_reason : "skipped");
    }
    else if (node->checks == 0)
    {
        d_internal_test_suite_out_printf(_out,
                                         ": no checks");
    }

    d_internal_test_suite_put_time(_out,
                                   d_internal_test_suite_elapsed(node,
                                                                 _out->now_ns));
    d_internal_test_suite_out_putc(_out,
                                   '\n');

    return true;
}

/**
 * @brief Prints the tree: headings, tests and their kept checks.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 *
 * Walks the nodes and the records in step; a record belongs to the node it
 * names, and every record of a node follows that node and precedes the next
 * node's. A heading's records are notes; a test's are checks and notes, in
 * the order they were made.
 */
static void
d_internal_test_suite_print_tree(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
)
{
    size_t r = 0;

    // the nodes and the records in step
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        // whether this node has records, which follow it
        const bool kept = ( (r < _suite->record_count) &&
                            (_suite->records[r].node == i) );

        bool       notes  = false;
        const bool listed = d_internal_test_suite_print_node(_suite,
                                                             _out,
                                                             i,
                                                             kept,
                                                             &notes);

        // a module's notes sit at its blocks' depth, a block's at its tests'
        const int indent =
            (_suite->nodes[i].kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
                ? 2
            : (_suite->nodes[i].kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
                ? 4
                : 10;

        // the records of this node, which follow it
        while ( (r < _suite->record_count) &&
                (_suite->records[r].node == i) )
        {
            const struct dj_test_suite_record* const record =
                &_suite->records[r];

            // a note prints by its own rule; a check with its node
            if (record->note)
            {
                // the node's notes were asked for
                if (notes)
                {
                    d_internal_test_suite_print_note(_out,
                                                     record->text,
                                                     indent);
                }
            }
            else if (listed)
            {
                d_internal_test_suite_print_record(_out,
                                                   record);
            }

            r++;
        }
    }

    return;
}

/**
 * @brief The columns a table cell takes once escaped.
 *
 * @param[in] _text  the cell's text; may be `NULL`.
 * @return its display width: the escape turns a bar and a newline into one
 *         column each, as the width counts them, and drops a carriage
 *         return, which the width does not count.
 */
static size_t
d_internal_test_suite_cell_length(
    const char* _text
)
{
    return (_text) ? d_internal_test_suite_display_width(_text,
                                                         strlen(_text))
                   : 0;
}

/**
 * @brief Prints a table cell, escaped as test_defaults.hpp's pipe_escape
 *        does, and padded to a width in display columns: "| " text padding
 *        " ".
 *
 * @param[in] _out    the destination.
 * @param[in] _text   the cell's text; may be `NULL`.
 * @param[in] _width  the column's width.
 */
static void
d_internal_test_suite_cell(
    const struct dj_test_suite_out* _out,
    const char*                     _text,
    size_t                          _width
)
{
    d_internal_test_suite_out_puts(_out,
                                   "| ");

    size_t length = d_internal_test_suite_cell_length(_text);

    // every byte, with the table's separator replaced
    while ( (_text) &&
            (*_text) )
    {
        // a bar would end the cell: it prints as a slash
        if (*_text == '|')
        {
            d_internal_test_suite_out_putc(_out,
                                           '/');
        }
        else if (*_text == '\n')
        {
            d_internal_test_suite_out_putc(_out,
                                           ' ');
        }
        else if (*_text != '\r')
        {
            d_internal_test_suite_out_putc(_out,
                                           *_text);
        }

        _text++;
    }

    // pad the cell to its column's width, in display columns
    for (; length < _width; length++)
    {
        d_internal_test_suite_out_putc(_out,
                                       ' ');
    }

    d_internal_test_suite_out_putc(_out,
                                   ' ');

    return;
}

/**
 * @brief The widths of a module's results table: each column as wide as its
 *        header or its widest cell, in display columns.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _first  the module's node.
 * @param[in]  _end    the node after the module's last.
 * @param[out] _width  the four columns' widths: RESULT, #, TEST, DESCRIPTION.
 */
static void
d_internal_test_suite_table_widths(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _first,
    size_t                          _end,
    size_t                          _width[5]
)
{
    size_t n = 0;

    // each column as wide as its header: "RESULT", "#", "TEST", "DESCRIPTION"
    // and, when the report is timed, "TIME"
    _width[0] = 6;
    _width[1] = 1;
    _width[2] = 4;
    _width[3] = 11;
    _width[4] = 4;

    // the widths: each column as wide as its widest cell
    for (size_t i = _first; i < _end; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // only tests have rows
        if (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)
        {
            continue;
        }

        char number[24] = {0};

        n++;
        snprintf(number,
                 sizeof(number),
                 "%lu",
                 (unsigned long)n);

        // the number column
        if (strlen(number) > _width[1])
        {
            _width[1] = strlen(number);
        }

        // the name column
        if (d_internal_test_suite_cell_length(node->name) > _width[2])
        {
            _width[2] = d_internal_test_suite_cell_length(node->name);
        }

        // the descriptor column
        if (d_internal_test_suite_cell_length(node->descriptor) > _width[3])
        {
            _width[3] = d_internal_test_suite_cell_length(node->descriptor);
        }

        // the result column, which a test not run widens
        if (strlen(d_internal_test_suite_verdict(node)) > _width[0])
        {
            _width[0] = strlen(d_internal_test_suite_verdict(node));
        }

        // the time column, when the report is timed
        if (_out->timing)
        {
            char         time[48] = {0};
            const size_t length   =
                d_test_suite_format_time(
                    d_internal_test_suite_elapsed(node,
                                                  _out->now_ns),
                    _out->time_unit,
                    time,
                    sizeof(time));

            if (length > _width[4])
            {
                _width[4] = length;
            }
        }
    }

    return;
}

/**
 * @brief Prints a table's RESULT cell, the word in its colour when the report
 *        has colour.
 *
 * @param[in] _out    the destination.
 * @param[in] _word   the verdict.
 * @param[in] _width  the column's width.
 */
static void
d_internal_test_suite_verdict_cell(
    const struct dj_test_suite_out* _out,
    const char*                     _word,
    size_t                          _width
)
{
    d_internal_test_suite_out_puts(_out,
                                   "| ");
    d_internal_test_suite_put_verdict(_out,
                                      _word);

    // pad the cell to its column's width
    for (size_t length = strlen(_word); length < _width; length++)
    {
        d_internal_test_suite_out_putc(_out,
                                       ' ');
    }

    d_internal_test_suite_out_putc(_out,
                                   ' ');

    return;
}

/**
 * @brief Prints one module's results table, in test_defaults.hpp's columns:
 *        RESULT | # | TEST | DESCRIPTION.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 * @param[in] _first  the module's node.
 * @param[in] _end    the node after the module's last.
 *
 * Two passes over the module's tests: the widths (by
 * d_internal_test_suite_table_widths), then the rows. The caption
 * and the rule are C++'s, so a reader that slices one face's table out of a
 * console stream slices the other's too.
 */
static void
d_internal_test_suite_print_table(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _first,
    size_t                          _end
)
{
    size_t     width[5] = {0};
    size_t     n        = 0;
    const bool timed    = _out->timing;

    d_internal_test_suite_table_widths(_suite,
                                       _out,
                                       _first,
                                       _end,
                                       width);

    d_internal_test_suite_out_printf(_out,
                                     "\n|-- results table (%s) --|\n",
                                     _suite->nodes[_first].name);
    d_internal_test_suite_cell(_out,
                               "RESULT",
                               width[0]);
    d_internal_test_suite_cell(_out,
                               "#",
                               width[1]);
    d_internal_test_suite_cell(_out,
                               "TEST",
                               width[2]);
    d_internal_test_suite_cell(_out,
                               "DESCRIPTION",
                               width[3]);

    // the time column, last, so the first four read alike timed or not
    if (timed)
    {
        d_internal_test_suite_cell(_out,
                                   "TIME",
                                   width[4]);
    }

    d_internal_test_suite_out_puts(_out,
                                   "|\n|");

    // the header row's length less "|", its final "|" and the newline
    const size_t rule = (width[0] + width[1] + width[2] + width[3]) +
                        ( (timed) ? (width[4] + 3) : 0 ) +
                        (4 * 3) + 1 - 2;

    // the rule beneath the header
    for (size_t i = 0; i < rule; i++)
    {
        d_internal_test_suite_out_putc(_out,
                                       '-');
    }

    d_internal_test_suite_out_puts(_out,
                                   "|\n");

    n = 0;

    // a row per test
    for (size_t i = _first; i < _end; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // only tests have rows
        if (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)
        {
            continue;
        }

        char number[24] = {0};

        n++;
        snprintf(number,
                 sizeof(number),
                 "%lu",
                 (unsigned long)n);
        d_internal_test_suite_verdict_cell(_out,
                                           d_internal_test_suite_verdict(node),
                                           width[0]);
        d_internal_test_suite_cell(_out,
                                   number,
                                   width[1]);
        d_internal_test_suite_cell(_out,
                                   node->name,
                                   width[2]);
        d_internal_test_suite_cell(_out,
                                   node->descriptor,
                                   width[3]);

        // the test's time, when the report is timed
        if (timed)
        {
            char time[48] = {0};

            (void)d_test_suite_format_time(
                d_internal_test_suite_elapsed(node,
                                              _out->now_ns),
                _out->time_unit,
                time,
                sizeof(time));
            d_internal_test_suite_cell(_out,
                                       time,
                                       width[4]);
        }

        d_internal_test_suite_out_puts(_out,
                                       "|\n");
    }

    return;
}

/**
 * @brief Prints every module's results table.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 */
static void
d_internal_test_suite_print_tables(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
)
{
    size_t first = D_INTERNAL_TEST_SUITE_NONE;

    // each module's span, ended by the next module or the end
    for (size_t i = 0; i <= _suite->node_count; i++)
    {
        // only a module, or the end, closes a span
        if ( (i < _suite->node_count) &&
             (_suite->nodes[i].kind != D_INTERNAL_TEST_SUITE_KIND_MODULE) )
        {
            continue;
        }

        // a span with a module before it gets its table
        if (first != D_INTERNAL_TEST_SUITE_NONE)
        {
            d_internal_test_suite_print_table(_suite,
                                              _out,
                                              first,
                                              i);
        }

        first = i;
    }

    return;
}

/**
 * @brief Writes a suite's report, the summary last, and gives its exit code.
 *
 * @param[in] _suite    the suite.
 * @param[in] _out      the destination.
 * @param[in] _summary  the suite's counts.
 * @param[in] _opened   whether the destination could be had; when not, the
 *                      run is an error, whatever its tests did.
 * @return D_TEST_SUITE_EXIT_PASSED, _FAILED or _ERROR.
 */
static int
d_internal_test_suite_report(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _summary,
    bool                            _opened
)
{
    d_internal_test_suite_print_tree(_suite,
                                     _out);

    // the results tables, when the options ask for them
    if (_suite->options.table)
    {
        d_internal_test_suite_print_tables(_suite,
                                           _out);
    }

    int code = 0;

    // an error proves nothing; a failure, a test not run, or no test at all
    // fails the run
    if ( (_suite->error) ||
         (!_opened) )
    {
        code = D_TEST_SUITE_EXIT_ERROR;
    }
    else if ( (_summary->tests_failed != 0)  ||
              (_summary->tests_not_run != 0) ||
              (_summary->tests == 0) )
    {
        code = D_TEST_SUITE_EXIT_FAILED;
    }
    else
    {
        code = D_TEST_SUITE_EXIT_PASSED;
    }

    d_internal_test_suite_out_printf(
        _out,
        "\n-- summary --\n"
        "  modules: %lu\n"
        "  tests:   %lu (%lu passed, %lu failed, %lu skipped",
        (unsigned long)_summary->modules,
        (unsigned long)_summary->tests,
        (unsigned long)(_summary->tests - _summary->tests_failed
                                        - _summary->tests_skipped
                                        - _summary->tests_not_run),
        (unsigned long)_summary->tests_failed,
        (unsigned long)_summary->tests_skipped);

    // the tests a stop left, when there are any
    if (_summary->tests_not_run != 0)
    {
        d_internal_test_suite_out_printf(_out,
                                         ", %lu not run",
                                         (unsigned long)_summary->tests_not_run);
    }

    d_internal_test_suite_out_printf(_out,
                                     ")\n  checks:  %lu (%lu failed",
                                     (unsigned long)_summary->checks,
                                     (unsigned long)_summary->checks_failed);

    // the checks that rewrote their expected text, when any did
    if (_summary->checks_updated != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            ", %lu updated",
            (unsigned long)_summary->checks_updated);
    }

    d_internal_test_suite_out_puts(_out,
                                   ")\n");

    // the tests' time, when they were timed
    if (_out->timing)
    {
        char time[48] = {0};

        (void)d_test_suite_format_time(_summary->elapsed_ns,
                                       _out->time_unit,
                                       time,
                                       sizeof(time));
        d_internal_test_suite_out_printf(_out,
                                         "  time:    %s\n",
                                         time);
    }

    d_internal_test_suite_out_puts(_out,
                                   "  result:  ");
    d_internal_test_suite_put_verdict(
        _out,
        (code == D_TEST_SUITE_EXIT_PASSED) ? "PASSED"
        : (code == D_TEST_SUITE_EXIT_FAILED) ? "FAILED"
        : "ERROR");
    d_internal_test_suite_out_puts(
        _out,
        (code == D_TEST_SUITE_EXIT_PASSED) ? "\n"
        : (code == D_TEST_SUITE_EXIT_FAILED)
            ? ( (_summary->tests_not_run != 0) ? " (stopped early)\n" : "\n" )
        : (_suite->error) ? " (a node or check could not be recorded)\n"
        : " (the report's output could not be opened)\n");

    // a run that rewrote expected texts says what to do next
    if (_summary->checks_updated != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            "\n%lu expected %s updated: review %s (git diff), then run "
            "again\n",
            (unsigned long)_summary->checks_updated,
            (_summary->checks_updated == 1) ? "text" : "texts",
            (_summary->checks_updated == 1) ? "it" : "them");
    }

    return code;
}

/*
d_test_suite_run
  A run with no test at all fails: a runner that ran nothing has proved
nothing, and saying PASSED would hide a broken spec or an overeager filter.
An output file that cannot be opened is an error, said on stderr, since the
report it was to hold is lost.
*/
int
d_test_suite_run(
    const struct dj_test_suite* _suite,
    struct dj_test_summary*     _summary
)
{
    // parameter validation
    if (!_suite)
    {
        return D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite_out out     = {0};
    struct dj_test_summary   summary = {0};
    const bool               opened  =
        d_internal_test_suite_out_open(&out,
                                       &_suite->options);

    // the report is lost, but the counts are not
    if (!opened)
    {
        char reason[128] = {0};

        fprintf(stderr,
                "error: could not open the report's output '%s': %s\n",
                _suite->options.output,
                d_internal_test_suite_reason(errno,
                                             reason,
                                             sizeof(reason)));
    }

    // the report's moment ends a test still open
    if (out.timing)
    {
        out.now_ns = d_clock_ns();
    }

    d_internal_test_suite_tally(_suite,
                                out.now_ns,
                                &summary);

    const int code = d_internal_test_suite_report(_suite,
                                                  &out,
                                                  &summary,
                                                  opened);

    d_internal_test_suite_out_close(&out);

    // the caller's copy of the counts
    if (_summary)
    {
        *_summary = summary;
    }

    return code;
}

/*
d_test_suite_stop
  A NULL suite is the suite a spec run is in; with a check sink installed and
no suite, it is the runner that installed the sink, which takes the stop with
d_test_suite_take_stop.
*/
void
d_test_suite_stop(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (g_d_test_suite_sink) ? NULL
                                      : g_d_test_suite_current;

    // the suite stops; with none, the runner behind the sink is told
    if (suite)
    {
        suite->stopped = true;
    }
    else if (g_d_test_suite_sink)
    {
        g_d_test_suite_stop_asked = true;
    }

    return;
}

/*
d_test_suite_stopped
  As d_test_suite_stop finds its suite.
*/
bool
d_test_suite_stopped(
    const struct dj_test_suite* _suite
)
{
    const struct dj_test_suite* const suite =
        (_suite)              ? _suite
      : (g_d_test_suite_sink) ? NULL
      : g_d_test_suite_current;

    return ( (suite) &&
             (suite->stopped) );
}

/**
 * @brief Prints the totals of a repeated run.
 *
 * @param[in] _out     the destination.
 * @param[in] _total   the runs' counts, summed.
 * @param[in] _runs    how many runs ran.
 * @param[in] _failed  how many of them failed.
 * @param[in] _code    the runs' exit code.
 */
static void
d_internal_test_suite_print_runs(
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _total,
    size_t                          _runs,
    size_t                          _failed,
    int                             _code
)
{
    d_internal_test_suite_out_printf(
        _out,
        "\n-- runs --\n"
        "  runs:    %lu (%lu passed, %lu failed)\n"
        "  tests:   %lu (%lu failed, %lu skipped, %lu not run)\n"
        "  checks:  %lu (%lu failed)\n",
        (unsigned long)_runs,
        (unsigned long)(_runs - _failed),
        (unsigned long)_failed,
        (unsigned long)_total->tests,
        (unsigned long)_total->tests_failed,
        (unsigned long)_total->tests_skipped,
        (unsigned long)_total->tests_not_run,
        (unsigned long)_total->checks,
        (unsigned long)_total->checks_failed);

    // the runs' time, when they were timed
    if (_out->timing)
    {
        char time[48] = {0};

        (void)d_test_suite_format_time(_total->elapsed_ns,
                                       _out->time_unit,
                                       time,
                                       sizeof(time));
        d_internal_test_suite_out_printf(_out,
                                         "  time:    %s\n",
                                         time);
    }

    d_internal_test_suite_out_puts(_out,
                                   "  result:  ");
    d_internal_test_suite_put_verdict(
        _out,
        (_code == D_TEST_SUITE_EXIT_PASSED) ? "PASSED"
        : (_code == D_TEST_SUITE_EXIT_FAILED) ? "FAILED"
        : "ERROR");
    d_internal_test_suite_out_putc(_out,
                                   '\n');

    return;
}

/**
 * @brief Adds one run's counts to the totals.
 *
 * @param[in,out] _total    the totals.
 * @param[in]     _summary  the run's counts.
 */
static void
d_internal_test_suite_add_summary(
    struct dj_test_summary*       _total,
    const struct dj_test_summary* _summary
)
{
    _total->modules        += _summary->modules;
    _total->tests          += _summary->tests;
    _total->tests_failed   += _summary->tests_failed;
    _total->tests_skipped  += _summary->tests_skipped;
    _total->checks         += _summary->checks;
    _total->checks_failed  += _summary->checks_failed;
    _total->tests_not_run  += _summary->tests_not_run;
    _total->checks_updated += _summary->checks_updated;
    _total->elapsed_ns     += _summary->elapsed_ns;

    return;
}

/*
d_test_run_modules
  Every module is added even after one fails to record, so the report shows
as much as the suite managed to hold. An output by name is opened here, once,
and the suite writes to it as its stream, so the heading and the report share
the file; one that cannot be opened ends the run before any test, with an
error.
  A repeated run builds a suite per run, each reported in full under its own
heading, then prints the runs' totals: it fails when any run failed, and is
an error when any run was.
*/
int
d_test_run_modules(
    int                                      _argc,
    char**                                   _argv,
    const char*                              _title,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count
)
{
    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);

    const int parsed = d_test_suite_options_parse(&options,
                                                  _argc,
                                                  _argv);

    // --help exits passed; a refused argument, with an error
    if (parsed != 0)
    {
        return (parsed > 0) ? D_TEST_SUITE_EXIT_PASSED
                            : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite_out out = {0};

    // the report's destination, opened when it is a file
    if (!d_internal_test_suite_out_open(&out,
                                        &options))
    {
        char reason[128] = {0};

        fprintf(stderr,
                "error: could not open the report's output '%s': %s\n",
                options.output,
                d_internal_test_suite_reason(errno,
                                             reason,
                                             sizeof(reason)));

        return D_TEST_SUITE_EXIT_ERROR;
    }

    // the file opened is the suite's stream; no output names it again
    if (out.opened)
    {
        options.stream = out.opened;
        options.output = NULL;
    }

    const size_t           runs   = (options.repeat != 0) ? options.repeat : 1;
    struct dj_test_summary total  = {0};
    size_t                 ran    = 0;
    size_t                 failed = 0;
    int                    code   = D_TEST_SUITE_EXIT_PASSED;

    // the heading goes where the report goes
    d_internal_test_suite_out_printf(&out,
                                     "== %s ==\n",
                                     (_title) ? _title : "tests");

    // each run, a suite of its own
    for (size_t run = 0; run < runs; run++)
    {
        struct dj_test_suite*  suite   = d_test_suite_new();
        struct dj_test_summary summary = {0};

        // allocation failed
        if (!suite)
        {
            d_internal_test_suite_out_close(&out);
            fprintf(stderr,
                    "fatal: could not create the test suite\n");

            return D_TEST_SUITE_EXIT_ERROR;
        }

        d_test_suite_set_options(suite,
                                 &options);

        // a repeated run's own heading
        if (runs > 1)
        {
            d_internal_test_suite_out_printf(&out,
                                             "\n-- run %lu of %lu --\n",
                                             (unsigned long)(run + 1),
                                             (unsigned long)runs);
        }

        // every module spec, in order
        for (size_t i = 0; i < _count; i++)
        {
            // a NULL array adds nothing
            if (_modules)
            {
                d_test_suite_add_module(suite,
                                        _modules[i]);
            }
        }

        const int this_code = d_test_suite_run(suite,
                                               &summary);

        d_test_suite_free(suite);
        d_internal_test_suite_add_summary(&total,
                                          &summary);
        ran++;

        // an error outranks a failure, which outranks a pass
        if (this_code != D_TEST_SUITE_EXIT_PASSED)
        {
            failed++;
            code = ( (code == D_TEST_SUITE_EXIT_ERROR) ||
                     (this_code == D_TEST_SUITE_EXIT_ERROR) )
                       ? D_TEST_SUITE_EXIT_ERROR
                       : D_TEST_SUITE_EXIT_FAILED;

            // hunting a flaky test ends at its first failing run
            if (options.repeat_until == D_TEST_SUITE_REPEAT_UNTIL_FAILURE)
            {
                break;
            }
        }
    }

    // a repeated run's totals
    if (runs > 1)
    {
        d_internal_test_suite_print_runs(&out,
                                         &total,
                                         ran,
                                         failed,
                                         code);
    }

    d_internal_test_suite_out_close(&out);

    return code;
}

//==============================================================================
// 6.  TEXT
//==============================================================================

// D_INTERNAL_TEST_SUITE_TEXT_*
//   constant: whether a side of a text check could be had.
#define D_INTERNAL_TEST_SUITE_TEXT_OK         0
#define D_INTERNAL_TEST_SUITE_TEXT_NONE       1  // no bytes and no path
#define D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE 2  // the file could not be read
#define D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY  3  // the file did not fit

// D_INTERNAL_TEST_SUITE_DIFF_*
//   constant: what a text comparison found first.
#define D_INTERNAL_TEST_SUITE_DIFF_NONE 0  // every line the same
#define D_INTERNAL_TEST_SUITE_DIFF_LINE 1  // a line differs
#define D_INTERNAL_TEST_SUITE_DIFF_ENDS 2  // one side ran out of lines first

// D_INTERNAL_TEST_SUITE_TEXT_SHOWN
//   constant: the longest line a note shows whole; a longer one is shown as
// this many bytes around the column.
#define D_INTERNAL_TEST_SUITE_TEXT_SHOWN 120

// D_INTERNAL_TEST_SUITE_TEXT_READ
//   constant: the bytes a file's buffer first holds; it doubles from there.
#define D_INTERNAL_TEST_SUITE_TEXT_READ 4096

// dj_test_suite_side
//   struct: one side of a text check, as it is compared.
struct dj_test_suite_side
{
    const char* bytes;   // the text; NULL when it could not be had
    size_t      length;  // its length
    char*       owned;   // a file's bytes, freed after the check
    int         state;   // D_INTERNAL_TEST_SUITE_TEXT_*
    int         error;   // errno, when a file could not be read
    const char* path;    // the file, for the note
};

// dj_test_suite_line
//   struct: one line of a side: its bytes, without its LF or a CR before it.
struct dj_test_suite_line
{
    size_t start;  // its first byte
    size_t end;    // one past its last
};

// dj_test_suite_diff
//   struct: the first difference between two sides' lines.
struct dj_test_suite_diff
{
    int                       kind;      // D_INTERNAL_TEST_SUITE_DIFF_*
    size_t                    line;      // lines alike before it, plus a
                                         // line that differs
    size_t                    column;    // the first differing byte, from 1
    struct dj_test_suite_line got;       // got's line; or the next line of
                                         // the side that goes on
    struct dj_test_suite_line want;      // want's line
    bool                      got_ends;  // got ran out first, not want
    size_t                    more;      // the lines the other side has left
};

/*
d_test_text_buffer
  A NULL buffer of length 0 is the empty text, as an empty range is; with any
other length it is no text, so the check fails rather than reading nothing.
*/
struct dj_test_text
d_test_text_buffer(
    const char* _text,
    size_t      _length
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    text.text   = ( (!_text) &&
                    (_length == 0) ) ? "" : _text;
    text.length = (text.text) ? _length : 0;

    return text;
}

/*
d_test_text_cstr
  NULL is no text, as d_test_suite_str_equal holds NULL apart from "".
*/
struct dj_test_text
d_test_text_cstr(
    const char* _text
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    // a string up to its NUL; NULL stays no text
    if (_text)
    {
        text.text   = _text;
        text.length = strlen(_text);
    }

    return text;
}

/*
d_test_text_file
  Nothing is read until the check: the file is read whole then, and freed
after it.
*/
struct dj_test_text
d_test_text_file(
    const char* _path
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    text.path = _path;

    return text;
}

/**
 * @brief Reads a side's file whole, in binary.
 *
 * @param[in,out] _side  the side, with its path; receives the bytes, or the
 *                       state and errno of a file that could not be read.
 *
 * Reads until a read gives nothing, so a file whose size is not known in
 * advance (a pipe, a file still growing) is read as far as it goes.
 */
static void
d_internal_test_suite_read(
    struct dj_test_suite_side* _side
)
{
    errno = 0;

    FILE* const file = d_internal_test_suite_fopen(_side->path,
                                                   "rb");

    // a file that cannot be opened
    if (!file)
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE;
        _side->error = errno;

        return;
    }

    size_t capacity = 0;
    size_t got      = 0;

    // read until a read gives nothing: the end, or an error
    do
    {
        // a full buffer grows: to the first size, then by doubling
        if (_side->length == capacity)
        {
            size_t grown_capacity = D_INTERNAL_TEST_SUITE_TEXT_READ;

            // the doubling must be representable
            if ( (capacity != 0) &&
                 (d_ckd_mul(&grown_capacity,
                            capacity,
                            (size_t)2)) )
            {
                _side->state = D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY;

                break;
            }

            char* const grown = (char*)realloc(_side->owned,
                                               grown_capacity);

            // realloc failed: what was read is freed with the side
            if (!grown)
            {
                _side->state = D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY;

                break;
            }

            _side->owned = grown;
            capacity     = grown_capacity;
        }

        got = fread(_side->owned + _side->length,
                    1,
                    capacity - _side->length,
                    file);
        _side->length += got;
    } while (got != 0);

    // a read that stopped on an error, not at the end
    if ( (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (ferror(file)) )
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE;
        _side->error = errno;
    }

    fclose(file);

    // the bytes, when every one was read
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK)
    {
        _side->bytes = _side->owned;
    }

    return;
}

/**
 * @brief Has one side of a text check: its bytes, or why there are none.
 *
 * @param[out] _side  the side.
 * @param[in]  _text  what the caller gave.
 */
static void
d_internal_test_suite_side(
    struct dj_test_suite_side* _side,
    struct dj_test_text        _text
)
{
    memset(_side,
           0,
           sizeof(*_side));

    // bytes in memory are compared where they are
    if (_text.text)
    {
        _side->bytes  = _text.text;
        _side->length = _text.length;

        return;
    }

    // no bytes and no file: no text
    if (!_text.path)
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_NONE;

        return;
    }

    _side->path = _text.path;
    d_internal_test_suite_read(_side);

    return;
}

/**
 * @brief Takes the next line of a side.
 *
 * @param[in]     _side  the side.
 * @param[in,out] _at    where the line starts; moved past its LF.
 * @param[out]    _line  the line, without its LF or a CR just before it.
 * @return `true` if there was a line, `false` at the end of the side.
 *
 * A text that ends with an LF has no line after it; one that does not ends
 * with a line that has no LF.
 */
static bool
d_internal_test_suite_next_line(
    const struct dj_test_suite_side* _side,
    size_t*                          _at,
    struct dj_test_suite_line*       _line
)
{
    // no line left
    if (*_at >= _side->length)
    {
        return false;
    }

    const char* const lf = (const char*)memchr(_side->bytes + *_at,
                                               '\n',
                                               _side->length - *_at);

    _line->start = *_at;

    // the last line, with no LF: it runs to the end
    if (!lf)
    {
        _line->end = _side->length;
        *_at       = _side->length;

        return true;
    }

    _line->end = (size_t)(lf - _side->bytes);
    *_at       = _line->end + 1;

    // a CR just before the LF is not the line's
    if ( (_line->end > _line->start) &&
         (_side->bytes[_line->end - 1] == '\r') )
    {
        _line->end--;
    }

    return true;
}

/**
 * @brief Whether a side ends cleanly: empty, or with an LF.
 *
 * @param[in] _side  the side.
 * @return `true` if it is empty or its last byte is an LF.
 */
static bool
d_internal_test_suite_ends_clean(
    const struct dj_test_suite_side* _side
)
{
    return ( (_side->length == 0) ||
             (_side->bytes[_side->length - 1] == '\n') );
}

/**
 * @brief Finds the first line in which two sides differ.
 *
 * @param[in]  _got   the actual side.
 * @param[in]  _want  the expected side.
 * @param[out] _diff  what was found.
 *
 * Lines are compared byte for byte; the first that differs gives its column,
 * which is one past the shorter line when one line begins the other. When a
 * side runs out first, the other's remaining lines are counted.
 */
static void
d_internal_test_suite_compare(
    const struct dj_test_suite_side* _got,
    const struct dj_test_suite_side* _want,
    struct dj_test_suite_diff*       _diff
)
{
    size_t                    at_got  = 0;
    size_t                    at_want = 0;
    struct dj_test_suite_line got     = { 0, 0 };
    struct dj_test_suite_line want    = { 0, 0 };

    memset(_diff,
           0,
           sizeof(*_diff));

    // a line from each side, until they differ or both end
    for (;;)
    {
        const bool has_got  = d_internal_test_suite_next_line(_got,
                                                              &at_got,
                                                              &got);
        const bool has_want = d_internal_test_suite_next_line(_want,
                                                              &at_want,
                                                              &want);

        // both ended together: no line differs
        if ( (!has_got) &&
             (!has_want) )
        {
            return;
        }

        // one ended: the other's next line, and how many it has left
        if ( (!has_got) ||
             (!has_want) )
        {
            const struct dj_test_suite_side* const other =
                (has_got) ? _got : _want;
            size_t                                 at    =
                (has_got) ? at_got : at_want;
            struct dj_test_suite_line              rest  = { 0, 0 };

            _diff->kind     = D_INTERNAL_TEST_SUITE_DIFF_ENDS;
            _diff->got_ends = (!has_got);
            _diff->got      = (has_got) ? got : want;
            _diff->more     = 1;

            // count the rest of the side that goes on
            while (d_internal_test_suite_next_line(other,
                                                   &at,
                                                   &rest))
            {
                _diff->more++;
            }

            return;
        }

        const size_t got_length  = got.end - got.start;
        const size_t want_length = want.end - want.start;
        const size_t shorter     = (got_length < want_length) ? got_length
                                                              : want_length;
        size_t       i           = 0;

        _diff->line++;

        // the bytes the lines share, while they agree
        while ( (i < shorter) &&
                (_got->bytes[got.start + i] == _want->bytes[want.start + i]) )
        {
            i++;
        }

        // a byte that differs, or one line longer than the other
        if ( (i < shorter) ||
             (got_length != want_length) )
        {
            _diff->kind   = D_INTERNAL_TEST_SUITE_DIFF_LINE;
            _diff->column = i + 1;
            _diff->got    = got;
            _diff->want   = want;

            return;
        }
    }
}

/**
 * @brief Puts one side's line on a note, labelled, quoted, and cut to a
 *        window when it is long.
 *
 * @param[in,out] _note   the note.
 * @param[in]     _label  what precedes the line ("\n  got:  ", ...).
 * @param[in]     _side   the side.
 * @param[in]     _line   the line.
 * @param[in]     _start  the window's first byte, from the line's start.
 */
static void
d_internal_test_suite_put_line(
    struct dj_test_suite_writer*     _note,
    const char*                      _label,
    const struct dj_test_suite_side* _side,
    struct dj_test_suite_line        _line,
    size_t                           _start
)
{
    const size_t length = _line.end - _line.start;
    size_t       end    = _start + D_INTERNAL_TEST_SUITE_TEXT_SHOWN;

    // a window that reaches past the line stops at its end
    if ( (end > length) ||
         (end < _start) )
    {
        end = length;
    }

    d_internal_test_suite_puts(_note,
                               _label);
    d_internal_test_suite_put_quoted(_note,
                                     _side->bytes + _line.start,
                                     (_start < length) ? _start : length,
                                     end,
                                     length);

    return;
}

/**
 * @brief Where two lines' window starts: 0 when both fit, otherwise the
 *        column's byte less half the window, held inside the longer line.
 *
 * @param[in] _column   the first differing byte, from 1.
 * @param[in] _longest  the longer line's length.
 * @return the first byte shown of each line.
 *
 * Both lines share one window, so the bytes at the column stay level.
 */
static size_t
d_internal_test_suite_window(
    size_t _column,
    size_t _longest
)
{
    const size_t half  = D_INTERNAL_TEST_SUITE_TEXT_SHOWN / 2;
    size_t       start = 0;

    // lines that fit are shown whole
    if (_longest <= D_INTERNAL_TEST_SUITE_TEXT_SHOWN)
    {
        return 0;
    }

    start = ((_column - 1) > half) ? ((_column - 1) - half) : 0;

    // a window held inside the longer line, never short of its full width
    if (start > (_longest - D_INTERNAL_TEST_SUITE_TEXT_SHOWN))
    {
        start = _longest - D_INTERNAL_TEST_SUITE_TEXT_SHOWN;
    }

    return start;
}

/**
 * @brief Writes the note of two sides that differ.
 *
 * @param[in,out] _note  the note.
 * @param[in]     _name  the check's name.
 * @param[in]     _got   the actual side.
 * @param[in]     _want  the expected side.
 * @param[in]     _diff  the first difference between their lines.
 *
 * The first line says what differs; the lines after it show it. A side that
 * ends without a final newline, when the other does not, is said last.
 */
static void
d_internal_test_suite_write_diff(
    struct dj_test_suite_writer*     _note,
    const char*                      _name,
    const struct dj_test_suite_side* _got,
    const struct dj_test_suite_side* _want,
    const struct dj_test_suite_diff* _diff
)
{
    const bool got_clean  = d_internal_test_suite_ends_clean(_got);
    const bool want_clean = d_internal_test_suite_ends_clean(_want);

    d_internal_test_suite_puts(_note,
                               _name);
    d_internal_test_suite_puts(_note,
                               ": ");

    // a line that differs, a side that ran out, or only the end
    if (_diff->kind == D_INTERNAL_TEST_SUITE_DIFF_LINE)
    {
        const size_t got_length  = _diff->got.end - _diff->got.start;
        const size_t want_length = _diff->want.end - _diff->want.start;
        const size_t start       =
            d_internal_test_suite_window(_diff->column,
                                         (got_length > want_length)
                                             ? got_length
                                             : want_length);

        d_internal_test_suite_puts(_note,
                                   "line ");
        d_internal_test_suite_put_count(_note,
                                        _diff->line);
        d_internal_test_suite_puts(_note,
                                   " differs, at column ");
        d_internal_test_suite_put_count(_note,
                                        _diff->column);
        d_internal_test_suite_put_line(_note,
                                       "\n  got:  ",
                                       _got,
                                       _diff->got,
                                       start);
        d_internal_test_suite_put_line(_note,
                                       "\n  want: ",
                                       _want,
                                       _diff->want,
                                       start);
    }
    else if (_diff->kind == D_INTERNAL_TEST_SUITE_DIFF_ENDS)
    {
        const char* const ended = (_diff->got_ends) ? "got" : "want";
        const char* const other = (_diff->got_ends) ? "want" : "got";

        d_internal_test_suite_puts(_note,
                                   ended);

        // an empty side has no line to end after
        if (_diff->line == 0)
        {
            d_internal_test_suite_puts(_note,
                                       " is empty, ");
        }
        else
        {
            d_internal_test_suite_puts(_note,
                                       " ends after line ");
            d_internal_test_suite_put_count(_note,
                                            _diff->line);
            d_internal_test_suite_puts(_note,
                                       ", ");
        }

        d_internal_test_suite_puts(_note,
                                   other);
        d_internal_test_suite_puts(_note,
                                   " has ");
        d_internal_test_suite_put_count(_note,
                                        _diff->more);
        d_internal_test_suite_puts(_note,
                                   (_diff->line == 0) ? " line" : " more line");
        d_internal_test_suite_puts(_note,
                                   (_diff->more == 1) ? "" : "s");
        d_internal_test_suite_put_line(_note,
                                       (_diff->got_ends) ? "\n  want: "
                                                         : "\n  got:  ",
                                       (_diff->got_ends) ? _want : _got,
                                       _diff->got,
                                       0);
    }
    else
    {
        d_internal_test_suite_puts(_note,
                                   "only the final newline differs");
    }

    // one side without a final newline, said after any line that differs
    if (got_clean != want_clean)
    {
        d_internal_test_suite_puts(_note,
                                   (got_clean) ? "\n  want: " : "\n  got:  ");
        d_internal_test_suite_puts(_note,
                                   "ends without a final newline");
    }

    return;
}

/**
 * @brief Puts on a note why a side could not be compared, when it could not.
 *
 * @param[in,out] _note   the note.
 * @param[in]     _label  what precedes the reason ("\n  got:  ", ...).
 * @param[in]     _side   the side.
 */
static void
d_internal_test_suite_put_unread(
    struct dj_test_suite_writer*     _note,
    const char*                      _label,
    const struct dj_test_suite_side* _side
)
{
    // a side that was had says nothing
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK)
    {
        return;
    }

    d_internal_test_suite_puts(_note,
                               _label);

    // no text, or a file that could not be read or held
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_NONE)
    {
        d_internal_test_suite_puts(_note,
                                   "no text (NULL)");

        return;
    }

    d_internal_test_suite_puts(_note,
                               (_side->state ==
                                D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)
                                   ? "out of memory reading "
                                   : "cannot read ");
    d_internal_test_suite_put_quoted(_note,
                                     _side->path,
                                     0,
                                     strlen(_side->path),
                                     strlen(_side->path));

    // the system's reason, when it gave one
    if ( (_side->state == D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE) &&
         (_side->error != 0) )
    {
        char              reason[128] = {0};
        const char* const text        =
            d_internal_test_suite_reason(_side->error,
                                         reason,
                                         sizeof(reason));

        d_internal_test_suite_puts(_note,
                                   ": ");
        d_internal_test_suite_puts(_note,
                                   text);
    }

    return;
}

/**
 * @brief Places a failed text check's note: beneath the check, in the sink,
 *        or after the check's line on stderr.
 *
 * @param[in,out] _suite  the suite the check went to; `NULL` for the sink
 *                        installed, or stderr when there is none.
 * @param[in,out] _note   the note; a suite that keeps it takes its text.
 */
static void
d_internal_test_suite_place_note(
    struct dj_test_suite*        _suite,
    struct dj_test_suite_writer* _note
)
{
    // no suite: the sink, or stderr; a suite: the check's test, which is
    // open now
    if ( (!_suite) &&
         (g_d_test_suite_sink) )
    {
        // a sink that takes notes
        if (g_d_test_suite_sink->note)
        {
            g_d_test_suite_sink->note(g_d_test_suite_sink->context,
                                      _note->text);
        }
    }
    else if (!_suite)
    {
        fprintf(stderr,
                "%s\n",
                _note->text);
    }
    else if (_suite->open_test != D_INTERNAL_TEST_SUITE_NONE)
    {
        d_internal_test_suite_keep_note(_suite,
                                        _note->text);
        _note->text = NULL;
    }

    return;
}

/**
 * @brief Writes a file whole, as the update mode rewrites an expected text.
 *
 * @param[in] _path    the file.
 * @param[in] _bytes   its new bytes.
 * @param[in] _length  how many.
 * @return 0, or the errno of the open, the write or the close that failed.
 *
 * Binary, so the bytes reach the file as the test produced them, line ends
 * and all.
 */
static int
d_internal_test_suite_write_file(
    const char* _path,
    const char* _bytes,
    size_t      _length
)
{
    errno = 0;

    FILE* const file = d_internal_test_suite_fopen(_path,
                                                   "wb");

    // a file that cannot be opened
    if (!file)
    {
        return (errno != 0) ? errno : EIO;
    }

    const size_t wrote = (_length != 0) ? fwrite(_bytes,
                                                 1,
                                                 _length,
                                                 file)
                                        : 0;
    int          error = 0;

    // a short write, then a close that could not flush
    if (wrote != _length)
    {
        error = (errno != 0) ? errno : EIO;
    }

    if ( (fclose(file) != 0) &&
         (error == 0) )
    {
        error = (errno != 0) ? errno : EIO;
    }

    return error;
}

/**
 * @brief Counts a check that rewrote its expected text.
 *
 * @param[in,out] _suite  the suite found for the check; `NULL` for the sink
 *                        installed, or stderr when there is none.
 * @param[in]     _name   the check's name.
 * @param[in]     _path   the file rewritten.
 * @param[in]     _file   may be `NULL`.
 * @param[in]     _line   the source line.
 * @return `false`.
 */
static bool
d_internal_test_suite_count_updated(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _path,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite_writer message = { NULL, 0, 0, false };

    d_internal_test_suite_puts(&message,
                               "updated ");
    d_internal_test_suite_puts(&message,
                               (_path) ? _path : "");

    // a message memory could not hold is the suite's error
    if ( (_suite) &&
         (message.failed) )
    {
        _suite->error = true;
    }

    const size_t kept = (_suite) ? _suite->record_count : 0;

    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      (_name) ? _name : "text",
                                      (message.failed) ? NULL : message.text,
                                      _file,
                                      _line);

    // the record the check kept is marked; with no suite, the count grows
    if (!_suite)
    {
        g_d_test_suite_updated++;
    }
    else if (_suite->record_count > kept)
    {
        _suite->records[_suite->record_count - 1].updated = true;
    }

    free(message.text);

    return false;
}

/*
d_test_suite_check_text_at
  The note is written before the check is counted and kept after it, so the
report shows the failing check, then where the texts differ. A NULL suite is
the sink installed, or the suite being run; with neither, both go to stderr.
*/
bool
d_test_suite_check_text_at(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (g_d_test_suite_sink) ? NULL
                                      : g_d_test_suite_current;
    const char* const           name  = (_name) ? _name : "text";
    struct dj_test_suite_writer note  = { NULL, 0, 0, false };
    struct dj_test_suite_side   got   = {0};
    struct dj_test_suite_side   want  = {0};
    struct dj_test_suite_diff   diff  = {0};
    bool                        same  = false;

    d_internal_test_suite_side(&got,
                               _actual);
    d_internal_test_suite_side(&want,
                               _expected);

    // both sides had: compare them; otherwise, say which could not be
    if ( (got.state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (want.state == D_INTERNAL_TEST_SUITE_TEXT_OK) )
    {
        d_internal_test_suite_compare(&got,
                                      &want,
                                      &diff);
        same = ( (diff.kind == D_INTERNAL_TEST_SUITE_DIFF_NONE) &&
                 (d_internal_test_suite_ends_clean(&got) ==
                  d_internal_test_suite_ends_clean(&want)) );
    }

    // the update mode: an expected file that differs, or is missing, is
    // rewritten with what the test produced, and the check fails to say so
    if ( (!same)                                            &&
         (got.state == D_INTERNAL_TEST_SUITE_TEXT_OK)       &&
         (!_expected.text)                                  &&
         (_expected.path)                                   &&
         (want.state != D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY) &&
         (d_test_suite_updating(suite)) )
    {
        const int error = d_internal_test_suite_write_file(_expected.path,
                                                           got.bytes,
                                                           got.length);

        // rewritten: counted as updated, with no diff, which git shows
        if (error == 0)
        {
            free(got.owned);
            free(want.owned);

            return d_internal_test_suite_count_updated(suite,
                                                       name,
                                                       _expected.path,
                                                       _file,
                                                       _line);
        }

        // not rewritten: the check fails as it would have, and says why
        char reason[128] = {0};

        d_internal_test_suite_puts(&note,
                                   name);
        d_internal_test_suite_puts(&note,
                                   ": could not update ");
        d_internal_test_suite_puts(&note,
                                   _expected.path);
        d_internal_test_suite_puts(&note,
                                   ": ");
        d_internal_test_suite_puts(&note,
                                   d_internal_test_suite_reason(
                                       error,
                                       reason,
                                       sizeof(reason)));
        d_internal_test_suite_puts(&note,
                                   "\n");
    }

    // both sides had and different: the difference written up
    if ( (got.state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (want.state == D_INTERNAL_TEST_SUITE_TEXT_OK) )
    {

        // a difference is written up only when there is one
        if (!same)
        {
            d_internal_test_suite_write_diff(&note,
                                             name,
                                             &got,
                                             &want,
                                             &diff);
        }
    }
    else
    {
        d_internal_test_suite_puts(&note,
                                   name);
        d_internal_test_suite_puts(&note,
                                   ": could not compare");
        d_internal_test_suite_put_unread(&note,
                                         "\n  got:  ",
                                         &got);
        d_internal_test_suite_put_unread(&note,
                                         "\n  want: ",
                                         &want);
    }

    // a file or a note that memory could not hold is the suite's error
    if ( (suite) &&
         ( (got.state == D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)  ||
           (want.state == D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY) ||
           (note.failed) ) )
    {
        suite->error = true;
    }

    const bool result = d_internal_test_suite_count(suite,
                                                    same,
                                                    name,
                                                    NULL,
                                                    _file,
                                                    _line);

    // the note: beneath the check, or after its line on stderr
    if ( (!same)        &&
         (note.text)    &&
         (!note.failed) )
    {
        d_internal_test_suite_place_note(suite,
                                         &note);
    }

    free(note.text);
    free(got.owned);
    free(want.owned);

    return result;
}

/*
d_test_suite_updating
  As d_test_suite_check_text finds its suite: a NULL suite is the sink
installed, whose runner set the switch, or the suite a spec run is in.
*/
bool
d_test_suite_updating(
    const struct dj_test_suite* _suite
)
{
    const struct dj_test_suite* const suite =
        (_suite)              ? _suite
      : (g_d_test_suite_sink) ? NULL
      : g_d_test_suite_current;

    return (suite) ? suite->options.update : g_d_test_suite_update;
}

/*
d_test_suite_check_updated
  As d_test_suite_check_text finds its suite.
*/
bool
d_test_suite_check_updated(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _path
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (g_d_test_suite_sink) ? NULL
                                      : g_d_test_suite_current;

    return d_internal_test_suite_count_updated(suite,
                                               _name,
                                               _path,
                                               NULL,
                                               0);
}

/*
d_test_suite_set_update_default
  Read by d_test_suite_updating when there is no suite; the mode it replaces
is given back, as d_test_suite_set_check_sink gives back the sink.
*/
bool
d_test_suite_set_update_default(
    bool _update
)
{
    const bool was = g_d_test_suite_update;

    g_d_test_suite_update = _update;

    return was;
}

/*
d_test_suite_check_text
  d_test_suite_check_text_at without a place: the check's name says which it
is.
*/
bool
d_test_suite_check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected
)
{
    return d_test_suite_check_text_at(_suite,
                                      _name,
                                      _actual,
                                      _expected,
                                      NULL,
                                      0);
}

//==============================================================================
// 7.  SHARED WITH THE C++ FACE
//==============================================================================

// dj_test_suite_width_range
//   struct: a run of code points that share a display width.
struct dj_test_suite_width_range
{
    uint32_t first;
    uint32_t last;
};

// g_d_test_suite_zero_width
//   variable: the code points that take no column: the combining marks of the
// Combining Diacritical Marks blocks and of Hebrew's and Arabic's points, the
// zero-width spaces and joiners, the invisible operators, and the variation
// selectors. In order, for the scan.
static const struct dj_test_suite_width_range g_d_test_suite_zero_width[] =
{
    { 0x0300u,  0x036Fu  }, { 0x0483u,  0x0489u  }, { 0x0591u,  0x05BDu  },
    { 0x0610u,  0x061Au  }, { 0x064Bu,  0x065Fu  }, { 0x1AB0u,  0x1AFFu  },
    { 0x1DC0u,  0x1DFFu  }, { 0x200Bu,  0x200Fu  }, { 0x2060u,  0x2064u  },
    { 0x20D0u,  0x20FFu  }, { 0xFE00u,  0xFE0Fu  }, { 0xFE20u,  0xFE2Fu  },
    { 0xFEFFu,  0xFEFFu  }, { 0xE0100u, 0xE01EFu }
};

// g_d_test_suite_wide
//   variable: the code points that take two columns: East Asian wide and
// fullwidth characters (Hangul, the CJK blocks, the fullwidth forms) and the
// emoji shown wide by default. In order, for the scan.
static const struct dj_test_suite_width_range g_d_test_suite_wide[] =
{
    { 0x1100u,  0x115Fu  }, { 0x231Au,  0x231Bu  }, { 0x2329u,  0x232Au  },
    { 0x23E9u,  0x23ECu  }, { 0x23F0u,  0x23F0u  }, { 0x23F3u,  0x23F3u  },
    { 0x25FDu,  0x25FEu  }, { 0x2614u,  0x2615u  }, { 0x2648u,  0x2653u  },
    { 0x267Fu,  0x267Fu  }, { 0x2693u,  0x2693u  }, { 0x26A1u,  0x26A1u  },
    { 0x26AAu,  0x26ABu  }, { 0x26BDu,  0x26BEu  }, { 0x26C4u,  0x26C5u  },
    { 0x26CEu,  0x26CEu  }, { 0x26D4u,  0x26D4u  }, { 0x26EAu,  0x26EAu  },
    { 0x26F2u,  0x26F3u  }, { 0x26F5u,  0x26F5u  }, { 0x26FAu,  0x26FAu  },
    { 0x26FDu,  0x26FDu  }, { 0x2705u,  0x2705u  }, { 0x270Au,  0x270Bu  },
    { 0x2728u,  0x2728u  }, { 0x274Cu,  0x274Cu  }, { 0x274Eu,  0x274Eu  },
    { 0x2753u,  0x2755u  }, { 0x2757u,  0x2757u  }, { 0x2795u,  0x2797u  },
    { 0x27B0u,  0x27B0u  }, { 0x27BFu,  0x27BFu  }, { 0x2B1Bu,  0x2B1Cu  },
    { 0x2B50u,  0x2B50u  }, { 0x2B55u,  0x2B55u  }, { 0x2E80u,  0x303Eu  },
    { 0x3041u,  0x33FFu  }, { 0x3400u,  0x4DBFu  }, { 0x4E00u,  0x9FFFu  },
    { 0xA000u,  0xA4CFu  }, { 0xA960u,  0xA97Fu  }, { 0xAC00u,  0xD7A3u  },
    { 0xF900u,  0xFAFFu  }, { 0xFE10u,  0xFE19u  }, { 0xFE30u,  0xFE6Fu  },
    { 0xFF00u,  0xFF60u  }, { 0xFFE0u,  0xFFE6u  }, { 0x1F300u, 0x1F64Fu },
    { 0x1F680u, 0x1F6FFu }, { 0x1F900u, 0x1F9FFu }, { 0x20000u, 0x2FFFDu },
    { 0x30000u, 0x3FFFDu }
};

/**
 * @brief Whether a code point lies in one of a table's ranges.
 *
 * @param[in] _table  the ranges, in order.
 * @param[in] _count  how many.
 * @param[in] _code   the code point.
 * @return `true` if it does.
 */
static bool
d_internal_test_suite_in_ranges(
    const struct dj_test_suite_width_range* _table,
    size_t                                  _count,
    uint32_t                                _code
)
{
    // each range, until one holds the code point or lies beyond it
    for (size_t i = 0; i < _count; i++)
    {
        // past the code point: no later range can hold it
        if (_code < _table[i].first)
        {
            return false;
        }

        // within this range
        if (_code <= _table[i].last)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Decodes one UTF-8 sequence.
 *
 * @param[in]  _bytes   the bytes, from the sequence's first.
 * @param[in]  _length  how many there are.
 * @param[out] _code    receives the code point.
 * @return the sequence's length, or 0 when the bytes begin no valid one: a
 *         stray continuation byte, a cut or overlong sequence, a surrogate,
 *         or a code point past U+10FFFF.
 */
static size_t
d_internal_test_suite_utf8(
    const unsigned char* _bytes,
    size_t               _length,
    uint32_t*            _code
)
{
    const unsigned char lead  = _bytes[0];
    size_t              count = 0;
    uint32_t            code  = 0;
    uint32_t            least = 0;

    // the lead byte gives the length and the lowest code point it may carry
    if (lead < 0x80u)
    {
        *_code = lead;

        return 1;
    }
    else if ((lead & 0xE0u) == 0xC0u)
    {
        count = 2;
        code  = lead & 0x1Fu;
        least = 0x80u;
    }
    else if ((lead & 0xF0u) == 0xE0u)
    {
        count = 3;
        code  = lead & 0x0Fu;
        least = 0x800u;
    }
    else if ((lead & 0xF8u) == 0xF0u)
    {
        count = 4;
        code  = lead & 0x07u;
        least = 0x10000u;
    }
    else
    {
        return 0;
    }

    // a sequence cut short
    if (count > _length)
    {
        return 0;
    }

    // each continuation byte adds six bits
    for (size_t i = 1; i < count; i++)
    {
        // a byte that does not continue the sequence
        if ((_bytes[i] & 0xC0u) != 0x80u)
        {
            return 0;
        }

        code = (code << 6) | (uint32_t)(_bytes[i] & 0x3Fu);
    }

    // overlong, a surrogate, or past Unicode
    if ( (code < least) ||
         ( (code >= 0xD800u) &&
           (code <= 0xDFFFu) ) ||
         (code > 0x10FFFFu) )
    {
        return 0;
    }

    *_code = code;

    return count;
}

/*
d_internal_test_suite_display_width
  A terminal shows a byte that begins no valid sequence as one replacement
character, so it is counted as one column and the scan goes on at the next
byte.
*/
size_t
d_internal_test_suite_display_width(
    const char* _text,
    size_t      _length
)
{
    // no text takes no columns
    if (!_text)
    {
        return 0;
    }

    const unsigned char* const bytes   = (const unsigned char*)_text;
    size_t                     columns = 0;
    size_t                     i       = 0;

    // each sequence, or each stray byte
    while (i < _length)
    {
        uint32_t     code  = 0;
        const size_t count = d_internal_test_suite_utf8(bytes + i,
                                                        _length - i,
                                                        &code);

        // a byte that begins no valid sequence: one column, and on
        if (count == 0)
        {
            columns++;
            i++;

            continue;
        }

        i += count;

        // a carriage return and a zero-width point take none; a wide one two
        if ( (code == '\r') ||
             (d_internal_test_suite_in_ranges(
                  g_d_test_suite_zero_width,
                  sizeof(g_d_test_suite_zero_width) /
                      sizeof(g_d_test_suite_zero_width[0]),
                  code)) )
        {
            continue;
        }

        columns += (d_internal_test_suite_in_ranges(
                        g_d_test_suite_wide,
                        sizeof(g_d_test_suite_wide) /
                            sizeof(g_d_test_suite_wide[0]),
                        code)) ? 2 : 1;
    }

    return columns;
}


/*
d_test_suite_color_on
  NO_COLOR is honoured as no-color.org asks: set to anything but the empty
text, it turns colour off. TERM=dumb is a terminal that shows escapes as
text. On Windows a C stream is not asked: a console shows colour only once
its mode allows escapes, which a console ostream sets and says it has.
*/
bool
d_test_suite_color_on(
    int                      _color,
    FILE*                    _stream,
    const struct dj_ostream* _ostream
)
{
    char   term[8] = {0};
    size_t length  = 0;

    // always and never need no asking
    if (_color == D_TEST_SUITE_COLOR_ALWAYS)
    {
        return true;
    }

    if (_color != D_TEST_SUITE_COLOR_AUTO)
    {
        return false;
    }

    // NO_COLOR set to anything, and TERM set to dumb, turn it off
    const int no_color = d_getenv_copy("NO_COLOR",
                                       NULL,
                                       0,
                                       &length);

    if ( ( (no_color == 0) ||
           (no_color == ERANGE) ) &&
         (length != 0) )
    {
        return false;
    }

    if ( (d_getenv_copy("TERM",
                        term,
                        sizeof(term),
                        NULL) == 0) &&
         (strcmp(term,
                 "dumb") == 0) )
    {
        return false;
    }

    // an ostream says what it is; a C stream is asked through c/filesys
    if (_ostream)
    {
        struct dj_ostream_info info = {0};

        return ( (d_ostream_query(_ostream,
                                  &info) != 0) &&
                 (info.is_terminal != 0)        &&
                 (info.has_vt != 0) );
    }

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    (void)_stream;

    return false;
#else
    return ( (_stream) &&
             (d_file_is_terminal_stream(_stream) == 1) );
#endif  // D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
}

/*
d_test_suite_console
  The knob is read when the library is built, so both faces agree.
*/
FILE*
d_test_suite_console(void)
{
    return D_INTERNAL_TEST_SUITE_CONSOLE;
}

/*
d_test_suite_format_time
  Nanoseconds print whole; the larger units with three decimals, so a column
of times lines up.
*/
size_t
d_test_suite_format_time(
    double _ns,
    int    _unit,
    char*  _buffer,
    size_t _size
)
{
    static const char* const names[4] = { "ns", "us", "ms", "s" };
    static const double      scale[4] = { 1.0, 1e3, 1e6, 1e9 };
    const double             ns       = (_ns > 0.0) ? _ns : 0.0;
    int                      unit     = _unit;

    // parameter validation: a buffer must be given its room
    if ( (!_buffer) &&
         (_size != 0) )
    {
        return 0;
    }

    // automatic: the largest unit the time is at least one of
    if ( (unit < D_TEST_SUITE_TIME_NS) ||
         (unit > D_TEST_SUITE_TIME_S) )
    {
        unit = (ns >= 1e9) ? D_TEST_SUITE_TIME_S
             : (ns >= 1e6) ? D_TEST_SUITE_TIME_MS
             : (ns >= 1e3) ? D_TEST_SUITE_TIME_US
             : D_TEST_SUITE_TIME_NS;
    }

    const int length = (unit == D_TEST_SUITE_TIME_NS)
                           ? snprintf(_buffer,
                                      _size,
                                      "%.0f ns",
                                      ns)
                           : snprintf(_buffer,
                                      _size,
                                      "%.3f %s",
                                      ns / scale[unit],
                                      names[unit]);

    return (length > 0) ? (size_t)length : 0;
}

/*
d_test_suite_updated_count
  Not reset: a runner reads it before and after what it runs.
*/
size_t
d_test_suite_updated_count(void)
{
    return g_d_test_suite_updated;
}

/*
d_test_suite_take_stop
  Cleared as it is read, so each stop is taken once.
*/
bool
d_test_suite_take_stop(void)
{
    const bool asked = g_d_test_suite_stop_asked;

    g_d_test_suite_stop_asked = false;

    return asked;
}


//==============================================================================
// 8.  THE TEST DJIN
//==============================================================================

// the abstract machine, only when a build opts in (test_suite.h, 3.8)
#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // the names each CHOICE variable takes, with their values
    static const struct dj_option_env_name
    d_internal_test_suite_show_names[] =
    {
        { "failures", (int64_t)D_TEST_SUITE_SHOW_FAILURES },
        { "tests",    (int64_t)D_TEST_SUITE_SHOW_TESTS },
        { "checks",   (int64_t)D_TEST_SUITE_SHOW_CHECKS }
    };

    static const struct dj_option_env_name
    d_internal_test_suite_color_names[] =
    {
        { "auto",   (int64_t)D_TEST_SUITE_COLOR_AUTO },
        { "always", (int64_t)D_TEST_SUITE_COLOR_ALWAYS },
        { "never",  (int64_t)D_TEST_SUITE_COLOR_NEVER }
    };

    static const struct dj_option_env_name
    d_internal_test_suite_unit_names[] =
    {
        { "ns",   (int64_t)D_TEST_SUITE_TIME_NS },
        { "us",   (int64_t)D_TEST_SUITE_TIME_US },
        { "ms",   (int64_t)D_TEST_SUITE_TIME_MS },
        { "s",    (int64_t)D_TEST_SUITE_TIME_S },
        { "auto", (int64_t)D_TEST_SUITE_TIME_AUTO }
    };

    static const struct dj_option_env_name
    d_internal_test_suite_until_names[] =
    {
        { "all",     (int64_t)D_TEST_SUITE_REPEAT_ALL },
        { "failure", (int64_t)D_TEST_SUITE_REPEAT_UNTIL_FAILURE }
    };

    // d_internal_test_suite_env_vars
    //   constant: the schema, each default pinned to its knob, in the order
    // of D_TEST_SUITE_ENV_VAR_COUNT's list.
    static const struct dj_option_env_var
    d_internal_test_suite_env_vars[D_TEST_SUITE_ENV_VAR_COUNT] =
    {
        D_OPTION_ENV_CHOICE_KNOB("test_show",
                                 d_internal_test_suite_show_names,
                                 D_CFG_TEST_SHOW,
                                 "which tests the report lists"),
        D_OPTION_ENV_BOOL_KNOB("test_table",
                               D_CFG_TEST_TABLE,
                               "print each module's results table"),
        D_OPTION_ENV_CHOICE_KNOB("test_color",
                                 d_internal_test_suite_color_names,
                                 D_CFG_TEST_COLOR,
                                 "colour the verdicts and the result"),
        D_OPTION_ENV_BOOL_KNOB("test_timing",
                               D_CFG_TEST_TIMING,
                               "time each test, each block and the run"),
        D_OPTION_ENV_CHOICE_KNOB("test_time_unit",
                                 d_internal_test_suite_unit_names,
                                 D_CFG_TEST_TIME_UNIT,
                                 "the unit times print in"),
        D_OPTION_ENV_BOOL_KNOB("test_stop_on_failure",
                               D_CFG_TEST_STOP_ON_FAILURE,
                               "end the run at the first failing test"),
        D_OPTION_ENV_INT_RANGE_KNOB("test_max_failures",
                                    D_CFG_TEST_MAX_FAILURES,
                                    0,
                                    2147483647,
                                    "end the run once this many tests "
                                    "have failed; 0 for no limit"),
        D_OPTION_ENV_INT_RANGE_KNOB("test_repeat",
                                    D_CFG_TEST_REPEAT,
                                    1,
                                    1000000,
                                    "how many times to run every test"),
        D_OPTION_ENV_CHOICE_KNOB("test_repeat_until",
                                 d_internal_test_suite_until_names,
                                 D_CFG_TEST_REPEAT_UNTIL,
                                 "run all the times, or until a run fails"),
        D_OPTION_ENV_BOOL_KNOB("test_update",
                               D_CFG_TEST_UPDATE,
                               "rewrite each expected text read from a "
                               "file that differs"),
        D_OPTION_ENV_TEXT("test_filter",
                          NULL,
                          "run only tests whose path contains this"),
        D_OPTION_ENV_TEXT("test_output",
                          NULL,
                          "stdout, stderr, none, or a file's path")
    };

    /**
     * @brief Finds one of the schema's variables in a frame.
     *
     * @param[in]  _env   the frame.
     * @param[in]  _name  the variable's name.
     * @param[out] _var   receives its index.
     * @return `true` when the frame declares it.
     */
    static bool
    d_internal_test_suite_env_find(
        const struct dj_option_env* _env,
        const char*                 _name,
        uint32_t*                   _var
    )
    {
        const struct dj_option_result found = d_option_env_find(_env,
                                                                _name,
                                                                strlen(_name));

        // a frame without the schema keeps the knob's default
        if (!found.is_ok)
        {
            return false;
        }

        *_var = found.payload.value;

        return true;
    }

    /**
     * @brief Reads one INT or CHOICE variable, or keeps a default.
     *
     * @param[in] _env      the frame.
     * @param[in] _scope    the scope.
     * @param[in] _name     the variable's name.
     * @param[in] _default  what to give when the frame does not declare it.
     * @return the value in force, or `_default`.
     */
    static int64_t
    d_internal_test_suite_env_int(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name,
        int64_t                     _default
    )
    {
        uint32_t var = 0;

        return (d_internal_test_suite_env_find(_env,
                                               _name,
                                               &var))
                   ? d_option_env_int(_env,
                                      _scope,
                                      var)
                   : _default;
    }

    /**
     * @brief Reads one BOOL variable, or keeps a default.
     *
     * @param[in] _env      the frame.
     * @param[in] _scope    the scope.
     * @param[in] _name     the variable's name.
     * @param[in] _default  what to give when the frame does not declare it.
     * @return the value in force, or `_default`.
     */
    static bool
    d_internal_test_suite_env_bool(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name,
        bool                        _default
    )
    {
        uint32_t var = 0;

        return (d_internal_test_suite_env_find(_env,
                                               _name,
                                               &var))
                   ? d_option_env_bool(_env,
                                       _scope,
                                       var)
                   : _default;
    }

    /**
     * @brief Reads one TEXT variable: `NULL` when the frame does not declare
     *        it, or its value is empty.
     *
     * @param[in] _env    the frame.
     * @param[in] _scope  the scope.
     * @param[in] _name   the variable's name.
     * @return the frame's text, borrowed, or `NULL`.
     */
    static const char*
    d_internal_test_suite_env_text(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name
    )
    {
        uint32_t var = 0;

        // not declared
        if (!d_internal_test_suite_env_find(_env,
                                            _name,
                                            &var))
        {
            return NULL;
        }

        const char* const text = d_option_env_text(_env,
                                                   _scope,
                                                   var);

        return ( (text) &&
                 (text[0] != '\0') ) ? text : NULL;
    }

    /*
    d_test_suite_env_vars
      The table is constant, so frames may borrow it for as long as they live.
    */
    const struct dj_option_env_var*
    d_test_suite_env_vars(void)
    {
        return d_internal_test_suite_env_vars;
    }

    /*
    d_test_suite_options_from_env
      Starts from the knobs (d_test_suite_options_init) and takes each
    variable the frame declares.
    */
    bool
    d_test_suite_options_from_env(
        const struct dj_option_env*   _env,
        uint32_t                      _scope,
        struct dj_test_suite_options* _out
    )
    {
        // parameter validation
        if (!_out)
        {
            return false;
        }

        d_test_suite_options_init(_out);

        // a missing frame reads as the knobs
        if (!_env)
        {
            return true;
        }

        _out->show            = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_show",
                                    (int64_t)_out->show);
        _out->table           = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "test_table",
                                    _out->table);
        _out->color           = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_color",
                                    (int64_t)_out->color);
        _out->timing          = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "test_timing",
                                    _out->timing);
        _out->time_unit       = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_time_unit",
                                    (int64_t)_out->time_unit);
        _out->stop_on_failure = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "test_stop_on_failure",
                                    _out->stop_on_failure);
        _out->max_failures    = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_max_failures",
                                    (int64_t)_out->max_failures);
        _out->repeat          = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_repeat",
                                    (int64_t)_out->repeat);
        _out->repeat_until    = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "test_repeat_until",
                                    (int64_t)_out->repeat_until);
        _out->update          = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "test_update",
                                    _out->update);
        _out->filter          = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "test_filter");

        const char* const output = d_internal_test_suite_env_text(
                                       _env,
                                       _scope,
                                       "test_output");

        // the output reads as --output does
        if (output)
        {
            (void)d_internal_test_suite_parse_output(_out,
                                                     output);
        }

        return true;
    }
#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64
