/*******************************************************************************
* djinterp [tools]                                                       djman.c
*
* djman, declared in djman.h: one command, the root's, over parse.man.
*   A RUN. The operand is read whole and told by its first byte: a JSON
* object is a description or a manifest, by its `format`; anything else is
* an mdoc page. A description is read with its prose, the second operand,
* into a page; an mdoc page alone. Every diagnostic the readers and the
* renderer give is said in the kit's shape, FILE:LINE:COLUMN, a warning as
* a warning; a page with an error is not written, and the run ends in
* trouble, or, at --check, in "no". The page is written in --format's form,
* mdoc by default, to -o's file or to standard output.
*   A PAGE'S HEAD. The section is --section's, or 1; the date --date's, else
* the day SOURCE_DATE_EPOCH names, in UTC, as reproducible builds read it,
* else today's; the system line --os's, else the program and its version. An
* mdoc page keeps its own, as written, where it gives them.
*   A MANIFEST (djinterp.man/1.0) names pages: each a `description`, with
* its `prose` where it has one, or an mdoc `page`; and where its forms go,
* `mdoc`, `man` and `wiki`, paths from the manifest's folder. A page may
* give its `section`, `date`, `os` and `spans`, and the manifest `spans`
* for all of them. --spans, --section, --date and --os stand over what the
* manifest gives; --format, -o and a second operand are a manifest's usage
* error. The run's status is its worst page's.
*   SPANS. How the prose's code spans are read: `forms` by their form,
* `markup` by their mark, both as `forms,markup`, `options` as an option
* where they begin with -, `off` never (HELP_JSON.md, code spans). The knob
* D_CFG_PARSE_MAN_SPANS is the default, a manifest's entry stands over it,
* and --spans over both.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/djman/djman.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./djman.h"  // corresponding header
// std
#include <stddef.h>  // size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, realloc, strtoll
#include <string.h>  // memcmp, memcpy, memset, strchr, strcmp, strlen
#include <time.h>    // time, time_t, struct tm
// djinterp
#include "../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../inc/djinterp/c/dtime.h"  // d_gmtime, d_localtime
#include "../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../inc/djinterp/c/util/sink_common.h"         // d_sink_emit
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // operands
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../inc/djinterp/modules/parse/c/json/json.h"  // the manifest
#include "../../../../inc/djinterp/modules/parse/c/json/json_tree.h"  // its tree
#include "../../../../inc/djinterp/modules/parse/c/man/man.h"    // the renderer
#include "../../../../inc/djinterp/tools/cli/c/cli_io.h"         // files
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, int32_t


//==============================================================================
// 1.  THE RUN
//==============================================================================

// D_INTERNAL_DJMAN_ITEMS
//   constant: the most diagnostics a page's run keeps; the readers stop at
// a full sink, and say so.
#define D_INTERNAL_DJMAN_ITEMS  256u

// D_INTERNAL_DJMAN_TEXT
//   constant: the bytes of the kept diagnostics' messages, and of their
// facts.
#define D_INTERNAL_DJMAN_TEXT   65536u

// D_INTERNAL_DJMAN_ROOM
//   constant: the room for a path, an option's value, a page's date.
#define D_INTERNAL_DJMAN_ROOM   4096u

// D_INTERNAL_DJMAN_FORMATS
//   constant: how many forms a page is written in: mdoc, man(7), the wiki.
#define D_INTERNAL_DJMAN_FORMATS  3u

// D_INTERNAL_DJMAN_MANIFEST
//   constant: a manifest's format, before its minor version.
#define D_INTERNAL_DJMAN_MANIFEST  "djinterp.man/1."

// dj_internal_djman_months
//   table: the months' names, as mdoc(7) writes a date.
static const char* const dj_internal_djman_months[12] =
{
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"
};

// dj_internal_djman_formats
//   table: the forms' names, as --format and a manifest give them, in the
// order of enum dj_parse_man_format from D_PARSE_MAN_FORMAT_MDOC.
static const char* const dj_internal_djman_formats[D_INTERNAL_DJMAN_FORMATS] =
{
    "mdoc", "man", "wiki"
};

// dj_internal_djman_run
//   struct: a run's choices, as its options gave them: the program, whether
// --spans, --section, --date and --os were given and their values, the form
// and file -o and --format give, and whether it only checks.
struct dj_internal_djman_run
{
    struct dj_cli_program* program;
    unsigned               spans;
    uint8_t                spans_given;
    uint8_t                section;
    uint8_t                format;
    uint8_t                check;
    char                   date[D_INTERNAL_DJMAN_ROOM];
    char                   os[D_INTERNAL_DJMAN_ROOM];
    char                   output[D_INTERNAL_DJMAN_ROOM];
    uint8_t                date_given;
    uint8_t                os_given;
    uint8_t                output_given;
    uint8_t                format_given;
};

// dj_internal_djman_page
//   struct: one page to make: its input, its prose, what it gives of its
// own head and spans, and where each form goes; NULL for a form not
// written, "-" for standard output.
struct dj_internal_djman_page
{
    const char* input;
    const char* prose;
    const char* date;
    const char* os;
    const char* outputs[D_INTERNAL_DJMAN_FORMATS];
    unsigned    spans;
    uint8_t     spans_given;
    uint8_t     section;
    uint8_t     reserved[2];
};

// dj_internal_djman_buffer
//   struct: a page's form as it is written, held whole until it goes out,
// and whether it could not grow.
struct dj_internal_djman_buffer
{
    char*   data;
    size_t  used;
    size_t  capacity;
    uint8_t failed;
    uint8_t reserved[7];
};

/**
 * @brief The worse of two exit statuses: trouble over no, no over done.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return the worse.
 */
static
int
d_internal_djman_worse(
    int _a,
    int _b
)
{
    return (_a > _b) ? _a : _b;
}

/**
 * @brief Copies an option's last value, as an option given twice takes it
 *        (R8), NUL-terminated.
 *
 * @param[in]  _command  the command.
 * @param[in]  _name     the option's name, or an operand's.
 * @param[in]  _place    which value: 0 the first, or (size_t)-1 the last.
 * @param[out] _buffer   where it is copied.
 * @param[in]  _size     its bytes.
 * @return true where it was given and fits.
 */
static
bool
d_internal_djman_value(
    const struct dj_arg_command* _command,
    const char*                  _name,
    size_t                       _place,
    char*                        _buffer,
    size_t                       _size
)
{
    size_t                           count  = 0u;
    const struct dj_pack_text* const values =
        d_arg_option_values(d_arg_command_option(_command,
                                                 _name),
                            &count);
    size_t                           at     = 0u;

    _buffer[0] = '\0';

    // not given, or not so many
    if ( (values == NULL)  ||
         (count == 0u)     ||
         ( (_place != (size_t)-1) &&
           (_place >= count) ) )
    {
        return false;
    }

    at = (_place == (size_t)-1) ? count - 1u : _place;

    // too long for the room
    if (values[at].length >= _size)
    {
        return false;
    }

    memcpy(_buffer,
           values[at].data,
           values[at].length);
    _buffer[values[at].length] = '\0';

    return true;
}

/**
 * @brief Reads a spans mode by its names: off, forms, markup, forms and
 *        markup together, or options.
 *
 * @param[in]  _text  the names, comma-separated.
 * @param[out] _mode  D_PARSE_MAN_SPANS_* bits.
 * @return true where the names are a mode.
 */
static
bool
d_internal_djman_spans(
    const char* _text,
    unsigned*   _mode
)
{
    static const char* const names[4] =
    {
        "off", "forms", "markup", "options"
    };
    static const unsigned bits[4] =
    {
        D_PARSE_MAN_SPANS_OFF,     D_PARSE_MAN_SPANS_FORMS,
        D_PARSE_MAN_SPANS_MARKUP,  D_PARSE_MAN_SPANS_OPTIONS
    };
    const char* at    = _text;
    unsigned    mode  = 0u;
    bool        named = false;
    uint32_t    i     = 0u;

    // each name to its comma
    while (*at != '\0')
    {
        const char*  end   = strchr(at,
                                    ',');
        const size_t size  = (end != NULL) ? (size_t)(end - at) : strlen(at);
        bool         found = false;

        for (i = 0u; i < 4u; ++i)
        {
            if ( (strlen(names[i]) == size) &&
                 (memcmp(names[i],
                         at,
                         size) == 0) )
            {
                // off stands alone
                if ( (i == 0u) &&
                     (named) )
                {
                    return false;
                }

                mode  |= bits[i];
                found  = true;
            }
        }

        if (!found)
        {
            return false;
        }

        named = true;
        at    = (end != NULL) ? end + 1u : at + size;
    }

    // a mode the renderer has: off, forms, markup, both, or options alone
    if ( (!named) ||
         ( ((mode & D_PARSE_MAN_SPANS_OPTIONS) != 0u) &&
           (mode != D_PARSE_MAN_SPANS_OPTIONS) ) )
    {
        return false;
    }

    *_mode = mode;

    return true;
}

/**
 * @brief Writes a day as mdoc(7) writes a date: "December 20, 2026".
 *
 * @param[in]  _day     the day.
 * @param[out] _buffer  where it is written.
 * @param[in]  _size    its bytes.
 */
static
void
d_internal_djman_day(
    const struct tm* _day,
    char*            _buffer,
    size_t           _size
)
{
    const int month = ( (_day->tm_mon >= 0) &&
                        (_day->tm_mon < 12) )
                      ? _day->tm_mon
                      : 0;

    (void)snprintf(_buffer,
                   _size,
                   "%s %d, %d",
                   dj_internal_djman_months[month],
                   _day->tm_mday,
                   _day->tm_year + 1900);

    return;
}

/**
 * @brief A run's date, where --date gives none: the day SOURCE_DATE_EPOCH
 *        names, in UTC, else today, in local time.
 *
 * @param[in]  _program  the program, to say a variable it cannot read.
 * @param[out] _buffer   where it is written.
 * @param[in]  _size     its bytes.
 */
static
void
d_internal_djman_today(
    const struct dj_cli_program* _program,
    char*                        _buffer,
    size_t                       _size
)
{
    char      epoch[32];  // filled before it is read
    size_t    length = 0u;
    struct tm day    = { 0 };
    time_t    now    = time(NULL);
    time_t    when   = 0;

    // a build's own time, where it gives one
    if (d_getenv_copy("SOURCE_DATE_EPOCH",
                      epoch,
                      sizeof(epoch),
                      &length) == 0)
    {
        char*           end   = NULL;
        const long long value = strtoll(epoch,
                                        &end,
                                        10);

        when = (time_t)value;

        if ( (length != 0u)  &&
             (end != NULL)   &&
             (*end == '\0')  &&
             (value >= 0)    &&
             (d_gmtime(&when,
                       &day) != NULL) )
        {
            d_internal_djman_day(&day,
                                 _buffer,
                                 _size);

            return;
        }

        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_WARNING,
                     "SOURCE_DATE_EPOCH is no count of seconds; the page "
                     "is dated today");
    }

    // today, or, where the clock gives none, no date: mdoc's $Mdocdate$
    if (d_localtime(&now,
                    &day) != NULL)
    {
        d_internal_djman_day(&day,
                             _buffer,
                             _size);
    }
    else
    {
        _buffer[0] = '\0';
    }

    return;
}


//==============================================================================
// 2.  DIAGNOSTICS AND FILES
//==============================================================================

/**
 * @brief Says each diagnostic a sink holds, in the kit's shape: the file
 *        its span is in, by the source's id, its line and column.
 *
 * @param[in] _program  the program.
 * @param[in] _sink     the sink.
 * @param[in] _names    the files' names, by source id.
 * @param[in] _count    how many.
 */
static
void
d_internal_djman_say(
    const struct dj_cli_program*     _program,
    const struct dj_parse_diag_sink* _sink,
    const char* const*               _names,
    uint32_t                         _count
)
{
    uint32_t i = 0u;

    for (i = 0u; i < _sink->count; ++i)
    {
        const struct dj_parse_diagnostic* diag    = d_parse_diag_at(_sink,
                                                                    i);
        const char*                       message = (diag != NULL)
                                                    ? d_parse_diag_message(
                                                          _sink,
                                                          diag)
                                                    : NULL;
        const char*                       file    = NULL;
        int                               level   = 0;

        if (diag == NULL)
        {
            continue;
        }

        file  = (diag->span.source < _count) ? _names[diag->span.source]
                                             : NULL;
        level = (diag->severity >= (uint8_t)D_PARSE_SEVERITY_ERROR)
                ? (int)D_CLI_SEVERITY_ERROR
                : ( (diag->severity == (uint8_t)D_PARSE_SEVERITY_WARNING)
                    ? (int)D_CLI_SEVERITY_WARNING
                    : (int)D_CLI_SEVERITY_NOTE );
        d_cli_report_at(_program,
                        level,
                        file,
                        (long)diag->span.line,
                        (long)diag->span.column,
                        "%s",
                        (message != NULL) ? message : "a diagnostic whose "
                                                      "message was not kept");
    }

    return;
}

/*
d_internal_djman_collect
  A form's bytes after those before them, the room doubled as it fills.
*/
static
bool
d_internal_djman_collect(
    void*       _ctx,
    const char* _bytes,
    size_t      _size
)
{
    struct dj_internal_djman_buffer* buffer =
        (struct dj_internal_djman_buffer*)_ctx;

    // room for them
    if (buffer->used + _size > buffer->capacity)
    {
        size_t capacity = (buffer->capacity != 0u) ? buffer->capacity
                                                   : 4096u;
        char*  data     = NULL;

        while (capacity < buffer->used + _size)
        {
            capacity *= 2u;
        }

        data = (char*)realloc(buffer->data,
                              capacity);

        // the room could not grow
        if (data == NULL)
        {
            buffer->failed = 1u;

            return false;
        }

        buffer->data     = data;
        buffer->capacity = capacity;
    }

    memcpy(buffer->data + buffer->used,
           _bytes,
           _size);
    buffer->used += _size;

    return true;
}

/**
 * @brief Writes a page in a form to a file, or to standard output for "-".
 *
 * @param[in] _program  the program.
 * @param[in] _page     the page.
 * @param[in] _format   enum dj_parse_man_format.
 * @param[in] _path     the file, or "-".
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE having said why.
 */
static
int
d_internal_djman_emit(
    struct dj_cli_program*          _program,
    const struct dj_parse_man_page* _page,
    enum dj_parse_man_format        _format,
    const char*                     _path
)
{
    struct dj_internal_djman_buffer buffer = { 0 };
    int                             status = D_CLI_EXIT_OK;

    // the form whole, before any of it goes out
    if ( (!d_parse_man_write(_page,
                             _format,
                             d_internal_djman_collect,
                             &buffer)) ||
         (buffer.failed != 0u) )
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "out of memory writing the page");
        free(buffer.data);

        return D_CLI_EXIT_TROUBLE;
    }

    // standard output, watched, or the file
    if (strcmp(_path,
               "-") == 0)
    {
        struct dj_cli_watch       watch = { 0 };
        const struct dj_pack_sink out   = d_cli_program_watched(_program,
                                                                &watch);

        if (d_sink_emit(out,
                        buffer.data,
                        buffer.used) != 1)
        {
            status = d_cli_output_error(_program,
                                        &watch);
        }
    }
    else
    {
        const int failed = d_cli_write_file(_path,
                                            buffer.data,
                                            buffer.used);

        if (failed != 0)
        {
            status = d_cli_file_error(_program,
                                      "write",
                                      _path,
                                      failed);
        }
    }

    free(buffer.data);

    return status;
}


//==============================================================================
// 3.  A PAGE
//==============================================================================

/**
 * @brief Whether a text, past its spaces and a byte-order mark, opens a
 *        JSON object.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its bytes.
 * @return true where it does.
 */
static
bool
d_internal_djman_json(
    const char* _text,
    size_t      _length
)
{
    size_t at = 0u;

    // a byte-order mark
    if ( (_length >= 3u) &&
         (memcmp(_text,
                 "\xEF\xBB\xBF",
                 3u) == 0) )
    {
        at = 3u;
    }

    while ( (at < _length) &&
            ( (_text[at] == ' ')   ||
              (_text[at] == '\t')  ||
              (_text[at] == '\r')  ||
              (_text[at] == '\n') ) )
    {
        ++at;
    }

    return ( (at < _length) &&
             (_text[at] == '{') );
}

/**
 * @brief Builds a page from its input, read already, and its prose: a
 *        description's, with its prose where it has one, or an mdoc page's.
 *
 * @param[in]     _run     the run.
 * @param[in]     _page    the page's files and choices.
 * @param[in]     _text    the input's text.
 * @param[in]     _length  its bytes.
 * @param[in,out] _built   the page to build, empty.
 * @param[in,out] _sink    where the diagnostics go.
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE where the prose could not be
 *         read, having said why.
 */
static
int
d_internal_djman_build(
    const struct dj_internal_djman_run*  _run,
    const struct dj_internal_djman_page* _page,
    const char*                          _text,
    size_t                               _length,
    struct dj_parse_man_page*            _built,
    struct dj_parse_diag_sink*           _sink
)
{
    struct dj_parse_man_options options = { 0 };
    struct dj_source            input   = { 0 };
    struct dj_source            prose   = { 0 };
    struct dj_parse_man_help    help    = { 0 };
    char*                       ptext   = NULL;
    size_t                      plength = 0u;

    d_parse_man_options_init(&options);
    options.section = (_run->section != 0u) ? _run->section
                      : ( (_page->section != 0u) ? _page->section : 1u );
    options.spans   = (_run->spans_given != 0u) ? _run->spans
                      : ( (_page->spans_given != 0u) ? _page->spans
                                                     : options.spans );
    options.date    = (_run->date_given != 0u) ? _run->date : _page->date;
    options.os      = (_run->os_given != 0u) ? _run->os : _page->os;
    d_source_init(&input,
                  _text,
                  _length,
                  _page->input);
    input.id = 1u;

    // an mdoc page: no prose, and its own head where it gives one
    if (!d_internal_djman_json(_text,
                               _length))
    {
        if (_page->prose != NULL)
        {
            return d_cli_usage_error(_run->program,
                                     NULL,
                                     "%s is an mdoc page, which takes no "
                                     "prose",
                                     _page->input);
        }

        (void)d_parse_man_page_from_mdoc(_built,
                                         &input,
                                         &options,
                                         _sink);

        return D_CLI_EXIT_OK;
    }

    // the prose, where it has one
    if (_page->prose != NULL)
    {
        const int failed = d_cli_read_file(_page->prose,
                                           &ptext,
                                           &plength);

        if (failed != 0)
        {
            return d_cli_file_error(_run->program,
                                    "read",
                                    _page->prose,
                                    failed);
        }

        d_source_init(&prose,
                      ptext,
                      plength,
                      _page->prose);
        prose.id = 2u;
    }

    // a description that reads builds its page
    if (d_parse_man_help_read(&help,
                              &input,
                              _sink))
    {
        (void)d_parse_man_page_from_help(_built,
                                         &help,
                                         (ptext != NULL) ? &prose : NULL,
                                         &options,
                                         _sink);
    }

    d_parse_man_help_release(&help);
    d_cli_free(ptext);

    return D_CLI_EXIT_OK;
}

/**
 * @brief Makes one page from its input, read already: built, its
 *        diagnostics said, and, with no error, each form written.
 *
 * @param[in] _run     the run.
 * @param[in] _page    the page's files and choices.
 * @param[in] _text    the input's text.
 * @param[in] _length  its bytes.
 * @return the page's exit status.
 */
static
int
d_internal_djman_make(
    const struct dj_internal_djman_run*  _run,
    const struct dj_internal_djman_page* _page,
    const char*                          _text,
    size_t                               _length
)
{
    static struct dj_parse_diagnostic items[D_INTERNAL_DJMAN_ITEMS];
    static char                       text[D_INTERNAL_DJMAN_TEXT];
    static char                       facts[D_INTERNAL_DJMAN_TEXT];
    struct dj_parse_diag_sink         sink   = { 0 };
    struct dj_parse_man_page          built  = { 0 };
    const char*                       names[3];  // filled before it is read
    int                               status = D_CLI_EXIT_OK;
    uint32_t                          errors = 0u;
    uint32_t                          i      = 0u;

    names[0] = NULL;
    names[1] = _page->input;
    names[2] = _page->prose;
    d_parse_diag_sink_init(&sink,
                           items,
                           D_INTERNAL_DJMAN_ITEMS,
                           text,
                           D_INTERNAL_DJMAN_TEXT);
    d_parse_diag_sink_facts(&sink,
                            facts,
                            D_INTERNAL_DJMAN_TEXT);
    d_parse_man_page_init(&built);
    status = d_internal_djman_build(_run,
                                    _page,
                                    _text,
                                    _length,
                                    &built,
                                    &sink);
    d_internal_djman_say(_run->program,
                         &sink,
                         names,
                         3u);

    // an error said, or none and no page: no page written, and the answer
    // no at --check, else trouble
    for (i = 0u; i < sink.count; ++i)
    {
        const struct dj_parse_diagnostic* diag = d_parse_diag_at(&sink,
                                                                 i);

        errors += ( (diag != NULL) &&
                    (diag->severity >= (uint8_t)D_PARSE_SEVERITY_ERROR) )
                  ? 1u
                  : 0u;
    }

    if ( (status == D_CLI_EXIT_OK) &&
         ( (errors != 0u)        ||
           (built.errors != 0u)  ||
           (built.failed != 0u)  ||
           (built.count == 0u) ) )
    {
        status = (_run->check != 0u) ? D_CLI_EXIT_NO : D_CLI_EXIT_TROUBLE;
    }

    // each form asked for, unless only checking
    for (i = 0u; i < D_INTERNAL_DJMAN_FORMATS; ++i)
    {
        if ( (status == D_CLI_EXIT_OK)  &&
             (_run->check == 0u)        &&
             (_page->outputs[i] != NULL) )
        {
            status = d_internal_djman_emit(
                         _run->program,
                         &built,
                         (enum dj_parse_man_format)
                         (i + (uint32_t)D_PARSE_MAN_FORMAT_MDOC),
                         _page->outputs[i]);
        }
    }

    d_parse_man_page_release(&built);

    return status;
}

/**
 * @brief Reads a page's input and makes the page.
 *
 * @param[in] _run   the run.
 * @param[in] _page  the page's files and choices.
 * @return the page's exit status.
 */
static
int
d_internal_djman_page(
    const struct dj_internal_djman_run*  _run,
    const struct dj_internal_djman_page* _page
)
{
    char*     text   = NULL;
    size_t    length = 0u;
    int       status = D_CLI_EXIT_OK;
    const int failed = d_cli_read_file(_page->input,
                                       &text,
                                       &length);

    // the input could not be read
    if (failed != 0)
    {
        return d_cli_file_error(_run->program,
                                "read",
                                _page->input,
                                failed);
    }

    status = d_internal_djman_make(_run,
                                   _page,
                                   text,
                                   length);
    d_cli_free(text);

    return status;
}


//==============================================================================
// 4.  A MANIFEST
//==============================================================================

// dj_internal_djman_manifest
//   struct: a manifest being read: the run, its path, its folder's length
// with its last separator, its tree, and the spans it gives its pages.
struct dj_internal_djman_manifest
{
    const struct dj_internal_djman_run* run;
    const char*                         path;
    size_t                              folder;
    struct dj_parse_json_tree*          tree;
    unsigned                            spans;
    uint8_t                             spans_given;
    uint8_t                             reserved[3];
};

/**
 * @brief Says a manifest's error at a node of it.
 *
 * @param[in] _manifest  the manifest.
 * @param[in] _node      the node, or D_PARSE_JSON_NO_NODE.
 * @param[in] _what      what is wrong.
 * @return D_CLI_EXIT_TROUBLE.
 */
static
int
d_internal_djman_refuse(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _node,
    const char*                              _what
)
{
    const struct dj_parse_json_node* node =
        (_node != D_PARSE_JSON_NO_NODE)
        ? d_parse_json_tree_node(_manifest->tree,
                                 _node)
        : NULL;

    d_cli_report_at(_manifest->run->program,
                    (int)D_CLI_SEVERITY_ERROR,
                    _manifest->path,
                    (node != NULL) ? (long)node->span.line : 0L,
                    (node != NULL) ? (long)node->span.column : 0L,
                    "%s",
                    _what);

    return D_CLI_EXIT_TROUBLE;
}

/**
 * @brief A member's string, NUL-terminated, as the tree keeps it.
 *
 * @param[in]  _manifest  the manifest.
 * @param[in]  _object    the object.
 * @param[in]  _name      the member's name.
 * @param[out] _node      the member's node, or D_PARSE_JSON_NO_NODE.
 * @return the string; NULL where the member is not there or no string.
 */
static
const char*
d_internal_djman_string(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _object,
    const char*                              _name,
    uint32_t*                                _node
)
{
    const struct dj_parse_json_node* node = NULL;
    uint32_t                         size = 0u;

    *_node = d_parse_json_tree_member(_manifest->tree,
                                      _object,
                                      _name,
                                      (uint32_t)strlen(_name));
    node   = (*_node != D_PARSE_JSON_NO_NODE)
             ? d_parse_json_tree_node(_manifest->tree,
                                      *_node)
             : NULL;

    return ( (node != NULL) &&
             (node->kind == (uint8_t)D_PARSE_JSON_STRING) )
           ? d_parse_json_tree_text(_manifest->tree,
                                    *_node,
                                    &size)
           : NULL;
}

/**
 * @brief A path of the manifest's, from its folder where it is not
 *        absolute.
 *
 * @param[in]  _manifest  the manifest.
 * @param[in]  _path      the path as given.
 * @param[out] _buffer    where the path from here is written.
 * @param[in]  _size      its bytes.
 * @return true where it fits.
 */
static
bool
d_internal_djman_path(
    const struct dj_internal_djman_manifest* _manifest,
    const char*                              _path,
    char*                                    _buffer,
    size_t                                   _size
)
{
    const size_t length   = strlen(_path);
    const bool   absolute = ( (_path[0] == '/')      ||
                              (_path[0] == '\\')     ||
                              ( (length >= 2u) &&
                                (_path[1] == ':') )  ||
                              (strcmp(_path,
                                      "-") == 0) );
    const size_t folder   = absolute ? 0u : _manifest->folder;

    // too long for the room
    if (folder + length + 1u > _size)
    {
        return false;
    }

    memcpy(_buffer,
           _manifest->path,
           folder);
    memcpy(_buffer + folder,
           _path,
           length + 1u);

    return true;
}

/**
 * @brief Reads a spans member, where it is there.
 *
 * @param[in]  _manifest  the manifest.
 * @param[in]  _object    the object it is a member of.
 * @param[out] _mode      its mode.
 * @param[out] _given     whether it is there.
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE having said why.
 */
static
int
d_internal_djman_manifest_spans(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _object,
    unsigned*                                _mode,
    uint8_t*                                 _given
)
{
    uint32_t    node  = D_PARSE_JSON_NO_NODE;
    const char* spans = d_internal_djman_string(_manifest,
                                                _object,
                                                "spans",
                                                &node);

    *_given = 0u;

    // not there
    if (node == D_PARSE_JSON_NO_NODE)
    {
        return D_CLI_EXIT_OK;
    }

    if ( (spans == NULL) ||
         (!d_internal_djman_spans(spans,
                                  _mode)) )
    {
        return d_internal_djman_refuse(_manifest,
                                       node,
                                       "spans is off, forms, markup, "
                                       "forms,markup or options");
    }

    *_given = 1u;

    return D_CLI_EXIT_OK;
}

/**
 * @brief Reads where each form of a manifest's page goes: a path for each of
 *        mdoc, man and wiki it names, one at least unless the run only
 *        checks.
 *
 * @param[in]     _manifest  the manifest.
 * @param[in]     _object    the page's object.
 * @param[in,out] _page      the page, given its outputs.
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE where the manifest is
 *         refused.
 */
static
int
d_internal_djman_manifest_outputs(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _object,
    struct dj_internal_djman_page*           _page
)
{
    static char paths[D_INTERNAL_DJMAN_FORMATS][D_INTERNAL_DJMAN_ROOM];
    uint32_t    node    = D_PARSE_JSON_NO_NODE;
    uint32_t    written = 0u;
    uint32_t    i       = 0u;

    for (i = 0u; i < D_INTERNAL_DJMAN_FORMATS; ++i)
    {
        const char* out = d_internal_djman_string(
                              _manifest,
                              _object,
                              dj_internal_djman_formats[i],
                              &node);

        if (node == D_PARSE_JSON_NO_NODE)
        {
            continue;
        }

        if ( (out == NULL) ||
             (!d_internal_djman_path(_manifest,
                                     out,
                                     paths[i],
                                     D_INTERNAL_DJMAN_ROOM)) )
        {
            return d_internal_djman_refuse(_manifest,
                                           node,
                                           "a form's file is a path");
        }

        _page->outputs[i]  = paths[i];
        written           += 1u;
    }

    if ( (written == 0u) &&
         (_manifest->run->check == 0u) )
    {
        return d_internal_djman_refuse(_manifest,
                                       _object,
                                       "a page names a file for one form "
                                       "at least: mdoc, man or wiki");
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Reads a manifest's page's section, date, operating system line and
 *        spans, where it gives them, and takes the manifest's spans where it
 *        gives none.
 *
 * @param[in]     _manifest  the manifest.
 * @param[in]     _object    the page's object.
 * @param[in,out] _page      the page, given what it names.
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE where the manifest is
 *         refused.
 */
static
int
d_internal_djman_manifest_head(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _object,
    struct dj_internal_djman_page*           _page
)
{
    uint32_t node   = d_parse_json_tree_member(_manifest->tree,
                                               _object,
                                               "section",
                                               7u);
    uint32_t other  = D_PARSE_JSON_NO_NODE;
    int      status = D_CLI_EXIT_OK;

    if (node != D_PARSE_JSON_NO_NODE)
    {
        struct dj_parse_json_integer integer = { 0 };
        int32_t                      value   = 0;

        if ( (d_parse_json_tree_integer(_manifest->tree,
                                        node,
                                        &integer) !=
              (int)D_PARSE_JSON_INTEGER_EXACT)    ||
             (!d_parse_json_integer_i32(&integer,
                                        &value))  ||
             (value < 1)                          ||
             (value > 9) )
        {
            return d_internal_djman_refuse(_manifest,
                                           node,
                                           "section is a number from 1 to "
                                           "9");
        }

        _page->section = (uint8_t)value;
    }

    _page->date = d_internal_djman_string(_manifest,
                                          _object,
                                          "date",
                                          &node);
    _page->os   = d_internal_djman_string(_manifest,
                                          _object,
                                          "os",
                                          &other);
    status      = d_internal_djman_manifest_spans(_manifest,
                                                  _object,
                                                  &_page->spans,
                                                  &_page->spans_given);

    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    // the manifest's spans where the page gives none
    if ( (_page->spans_given == 0u) &&
         (_manifest->spans_given != 0u) )
    {
        _page->spans       = _manifest->spans;
        _page->spans_given = 1u;
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Reads one page of a manifest and makes it.
 *
 * @param[in] _manifest  the manifest.
 * @param[in] _object    the page's object.
 * @return the page's exit status.
 */
static
int
d_internal_djman_manifest_page(
    const struct dj_internal_djman_manifest* _manifest,
    uint32_t                                 _object
)
{
    static char                   paths[2][D_INTERNAL_DJMAN_ROOM];
    struct dj_internal_djman_page page        = { 0 };
    uint32_t                      node        = D_PARSE_JSON_NO_NODE;
    uint32_t                      other       = D_PARSE_JSON_NO_NODE;
    const char*                   description = d_internal_djman_string(
                                                    _manifest,
                                                    _object,
                                                    "description",
                                                    &node);
    const char*                   mdoc        = d_internal_djman_string(
                                                    _manifest,
                                                    _object,
                                                    "page",
                                                    &other);
    const char*                   prose       = NULL;
    int                           status      = D_CLI_EXIT_OK;

    // a description or an mdoc page, one of them
    if ( ( (description == NULL) &&
           (mdoc == NULL) ) ||
         ( (description != NULL) &&
           (mdoc != NULL) ) )
    {
        return d_internal_djman_refuse(_manifest,
                                       _object,
                                       "a page names its description or "
                                       "its mdoc page, one of them, as a "
                                       "string");
    }

    if (!d_internal_djman_path(_manifest,
                               (description != NULL) ? description : mdoc,
                               paths[0],
                               D_INTERNAL_DJMAN_ROOM))
    {
        return d_internal_djman_refuse(_manifest,
                                       (description != NULL) ? node : other,
                                       "a path too long");
    }

    page.input = paths[0];
    prose      = d_internal_djman_string(_manifest,
                                         _object,
                                         "prose",
                                         &node);

    // its prose, with a description only
    if (node != D_PARSE_JSON_NO_NODE)
    {
        if ( (prose == NULL)        ||
             (description == NULL)  ||
             (!d_internal_djman_path(_manifest,
                                     prose,
                                     paths[1],
                                     D_INTERNAL_DJMAN_ROOM)) )
        {
            return d_internal_djman_refuse(_manifest,
                                           node,
                                           "prose is a path, beside a "
                                           "description");
        }

        page.prose = paths[1];
    }

    // where each form goes
    status = d_internal_djman_manifest_outputs(_manifest,
                                               _object,
                                               &page);

    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    // its section, date, line and spans, where it gives them
    status = d_internal_djman_manifest_head(_manifest,
                                            _object,
                                            &page);

    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    return d_internal_djman_page(_manifest->run,
                                 &page);
}

/**
 * @brief Reads a manifest, its format checked, and makes each page it
 *        names, in its order.
 *
 * @param[in] _run     the run.
 * @param[in] _path    its path.
 * @param[in] _tree    its tree, read.
 * @return the worst page's exit status.
 */
static
int
d_internal_djman_manifest(
    const struct dj_internal_djman_run* _run,
    const char*                         _path,
    struct dj_parse_json_tree*          _tree
)
{
    struct dj_internal_djman_manifest manifest = { 0 };
    const uint32_t                    root     = d_parse_json_tree_root(_tree);
    uint32_t                          node     = D_PARSE_JSON_NO_NODE;
    const struct dj_parse_json_node*  pages    = NULL;
    uint32_t                          at       = D_PARSE_JSON_NO_NODE;
    int                               status   = D_CLI_EXIT_OK;
    size_t                            i        = 0u;

    manifest.run  = _run;
    manifest.path = _path;
    manifest.tree = _tree;

    // its folder, to its last separator
    for (i = strlen(_path); i > 0u; --i)
    {
        if ( (_path[i - 1u] == '/') ||
             (_path[i - 1u] == '\\') )
        {
            manifest.folder = i;

            break;
        }
    }

    status = d_internal_djman_manifest_spans(&manifest,
                                             root,
                                             &manifest.spans,
                                             &manifest.spans_given);

    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    node  = d_parse_json_tree_member(_tree,
                                     root,
                                     "pages",
                                     5u);
    pages = (node != D_PARSE_JSON_NO_NODE)
            ? d_parse_json_tree_node(_tree,
                                     node)
            : NULL;

    // its pages, an array of objects
    if ( (pages == NULL) ||
         (pages->kind != (uint8_t)D_PARSE_JSON_ARRAY) )
    {
        return d_internal_djman_refuse(&manifest,
                                       (node != D_PARSE_JSON_NO_NODE) ? node
                                                                      : root,
                                       "a manifest's pages are an array");
    }

    at = pages->first;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        const struct dj_parse_json_node* page =
            d_parse_json_tree_node(_tree,
                                   at);

        status = d_internal_djman_worse(
                     status,
                     (page->kind == (uint8_t)D_PARSE_JSON_OBJECT)
                     ? d_internal_djman_manifest_page(&manifest,
                                                      at)
                     : d_internal_djman_refuse(&manifest,
                                               at,
                                               "a page is an object"));
        at     = page->next;
    }

    return status;
}


//==============================================================================
// 5.  THE PROGRAM
//==============================================================================

/**
 * @brief Reads --format: mdoc, man or wiki; mdoc where it is not given.
 *
 * @param[in,out] _run      the run, given its form.
 * @param[in]     _command  the command line.
 * @return D_CLI_EXIT_OK, or the usage error's status.
 */
static
int
d_internal_djman_format(
    struct dj_internal_djman_run* _run,
    const struct dj_arg_command*  _command
)
{
    char     value[D_INTERNAL_DJMAN_ROOM];  // filled before it is read
    uint32_t i = 0u;

    // the form, mdoc by default
    _run->format = 0u;

    if (d_internal_djman_value(_command,
                               "--format",
                               (size_t)-1,
                               value,
                               sizeof(value)))
    {
        for (i = 0u; i < D_INTERNAL_DJMAN_FORMATS; ++i)
        {
            if (strcmp(value,
                       dj_internal_djman_formats[i]) == 0)
            {
                break;
            }
        }

        if (i == D_INTERNAL_DJMAN_FORMATS)
        {
            return d_cli_usage_error(_run->program,
                                     NULL,
                                     "--format is mdoc, man or wiki, not "
                                     "'%s'",
                                     value);
        }

        _run->format       = (uint8_t)i;
        _run->format_given = 1u;
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Makes what a JSON input names, as its format member says: a
 *        manifest's pages, or a description's page.
 *
 * @param[in] _run     the run.
 * @param[in] _page    the run's page, for a description.
 * @param[in] _text    the input's text.
 * @param[in] _length  its bytes.
 * @return the run's exit status.
 */
static
int
d_internal_djman_from_json(
    const struct dj_internal_djman_run*  _run,
    const struct dj_internal_djman_page* _page,
    const char*                          _text,
    size_t                               _length
)
{
    struct dj_parse_json_tree   tree   = { 0 };
    struct dj_parse_json_reader reader = { 0 };
    struct dj_source            source = { 0 };
    uint32_t                    node   = D_PARSE_JSON_NO_NODE;
    uint32_t                    size   = 0u;
    const char*                 format = NULL;
    int                         status = D_CLI_EXIT_OK;

    d_source_init(&source,
                  _text,
                  _length,
                  _page->input);
    source.id = 1u;

    if (!d_parse_json_tree_init_heap(&tree))
    {
        d_cli_report(_run->program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "out of memory reading %s",
                     _page->input);

        return D_CLI_EXIT_TROUBLE;
    }

    d_parse_json_reader_init(&reader,
                             &source,
                             NULL,
                             D_PARSE_JSON_OPT_NONE);

    if (d_parse_json_tree_read(&tree,
                               &reader))
    {
        node   = d_parse_json_tree_member(&tree,
                                          d_parse_json_tree_root(&tree),
                                          "format",
                                          6u);
        format = (node != D_PARSE_JSON_NO_NODE)
                 ? d_parse_json_tree_text(&tree,
                                          node,
                                          &size)
                 : NULL;
    }

    // a manifest: its pages, with no operand or file of the run's
    if ( (format != NULL)                             &&
         (size >= strlen(D_INTERNAL_DJMAN_MANIFEST))  &&
         (memcmp(format,
                 D_INTERNAL_DJMAN_MANIFEST,
                 strlen(D_INTERNAL_DJMAN_MANIFEST)) == 0) )
    {
        status = ( (_page->prose != NULL)      ||
                   (_run->output_given != 0u)  ||
                   (_run->format_given != 0u) )
                 ? d_cli_usage_error(_run->program,
                                     NULL,
                                     "a manifest names its pages' prose, "
                                     "forms and files itself")
                 : d_internal_djman_manifest(_run,
                                             _page->input,
                                             &tree);
    }
    else
    {
        status = d_internal_djman_make(_run,
                                       _page,
                                       _text,
                                       _length);
    }

    d_parse_json_tree_release(&tree);

    return status;
}

/**
 * @brief Reads the run's options into its choices, saying a value none
 *        takes.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _command  the root.
 * @return D_CLI_EXIT_OK, or D_CLI_EXIT_TROUBLE having said why.
 */
static
int
d_internal_djman_options(
    struct dj_internal_djman_run* _run,
    const struct dj_arg_command*  _command
)
{
    char      value[D_INTERNAL_DJMAN_ROOM];  // filled before it is read
    const int status = d_internal_djman_format(_run,
                                               _command);

    // the form, mdoc by default
    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    // the spans, the section, the head
    if (d_internal_djman_value(_command,
                               "--spans",
                               (size_t)-1,
                               value,
                               sizeof(value)))
    {
        if (!d_internal_djman_spans(value,
                                    &_run->spans))
        {
            return d_cli_usage_error(_run->program,
                                     NULL,
                                     "--spans is off, forms, markup, "
                                     "forms,markup or options, not '%s'",
                                     value);
        }

        _run->spans_given = 1u;
    }

    if (d_internal_djman_value(_command,
                               "--section",
                               (size_t)-1,
                               value,
                               sizeof(value)))
    {
        if ( (value[0] < '1')  ||
             (value[0] > '9')  ||
             (value[1] != '\0') )
        {
            return d_cli_usage_error(_run->program,
                                     NULL,
                                     "--section is a number from 1 to 9, "
                                     "not '%s'",
                                     value);
        }

        _run->section = (uint8_t)(value[0] - '0');
    }

    _run->date_given   = d_internal_djman_value(_command,
                                                "--date",
                                                (size_t)-1,
                                                _run->date,
                                                sizeof(_run->date))
                         ? 1u
                         : 0u;
    _run->os_given     = d_internal_djman_value(_command,
                                                "--os",
                                                (size_t)-1,
                                                _run->os,
                                                sizeof(_run->os))
                         ? 1u
                         : 0u;
    _run->output_given = d_internal_djman_value(_command,
                                                "--output",
                                                (size_t)-1,
                                                _run->output,
                                                sizeof(_run->output))
                         ? 1u
                         : 0u;
    _run->check        = (d_arg_option_count(d_arg_command_option(
                                                 _command,
                                                 "--check")) > 0u)
                         ? 1u
                         : 0u;

    // no --date: the build's day, or today
    if (_run->date_given == 0u)
    {
        d_internal_djman_today(_run->program,
                               _run->date,
                               sizeof(_run->date));
        _run->date_given = (_run->date[0] != '\0') ? 1u : 0u;
    }

    return D_CLI_EXIT_OK;
}

/*
d_internal_djman_main
  The run's choices, then its operand read: a manifest's pages made, or the
one page of a description or an mdoc page.
*/
static
int
d_internal_djman_main(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    static struct dj_internal_djman_run run;
    static char                         input[D_INTERNAL_DJMAN_ROOM];
    static char                         prose[D_INTERNAL_DJMAN_ROOM];
    struct dj_internal_djman_page       page   = { 0 };
    char*                               text   = NULL;
    size_t                              length = 0u;
    int                                 status = D_CLI_EXIT_OK;
    int                                 failed = 0;

    (void)_context;
    memset(&run,
           0,
           sizeof(run));
    run.program = _program;
    status      = d_internal_djman_options(&run,
                                           _command);

    if (status != D_CLI_EXIT_OK)
    {
        return status;
    }

    (void)d_internal_djman_value(_command,
                                 "INPUT",
                                 0u,
                                 input,
                                 sizeof(input));
    failed = d_cli_read_file(input,
                             &text,
                             &length);

    // the operand could not be read
    if (failed != 0)
    {
        return d_cli_file_error(_program,
                                "read",
                                input,
                                failed);
    }

    page.input = input;
    page.prose = d_internal_djman_value(_command,
                                        "PROSE",
                                        0u,
                                        prose,
                                        sizeof(prose))
                 ? prose
                 : NULL;
    page.outputs[run.format] = (run.output_given != 0u) ? run.output : "-";

    // not JSON: an mdoc page
    if (!d_internal_djman_json(text,
                               length))
    {
        status = d_internal_djman_make(&run,
                                       &page,
                                       text,
                                       length);
        d_cli_free(text);

        return status;
    }

    // JSON: its format says a manifest or a description
    status = d_internal_djman_from_json(&run,
                                        &page,
                                        text,
                                        length);
    d_cli_free(text);

    return status;
}

/*
d_djman_program_make
  The kit's program, its options and operands, and its work.
*/
bool
d_djman_program_make(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    struct dj_arg_command* root    = &_parser->command;
    struct dj_arg_option*  input   = NULL;
    struct dj_arg_option*  prose   = NULL;
    struct dj_arg_option*  format  = NULL;
    struct dj_arg_option*  output  = NULL;
    struct dj_arg_option*  spans   = NULL;
    struct dj_arg_option*  section = NULL;
    struct dj_arg_option*  date    = NULL;
    struct dj_arg_option*  os      = NULL;

    // the program, its name and version, one command
    if (d_cli_program_init(_program,
                           _parser,
                           "djman",
                           D_VERSION_STRING,
                           0u) != D_ARG_OK)
    {
        return false;
    }

    input   = d_arg_command_add_option(root,
                                       "INPUT",
                                       "a help description, a manifest, "
                                       "or an mdoc page");
    prose   = d_arg_command_add_option(root,
                                       "PROSE",
                                       "the description's prose, "
                                       "CommonMark");
    format  = d_arg_command_add_option(root,
                                       "--format",
                                       "the page's form: mdoc, man or "
                                       "wiki; mdoc by default");
    output  = d_arg_command_add_option(root,
                                       "-o,--output",
                                       "the file the page is written to; "
                                       "standard output by default");
    spans   = d_arg_command_add_option(root,
                                       "--spans",
                                       "how code spans are read: off, "
                                       "forms, markup, forms,markup or "
                                       "options");
    section = d_arg_command_add_option(root,
                                       "--section",
                                       "the page's section, 1 to 9; 1 by "
                                       "default");
    date    = d_arg_command_add_option(root,
                                       "--date",
                                       "the page's date; SOURCE_DATE_EPOCH's "
                                       "day, or today, by default");
    os      = d_arg_command_add_option(root,
                                       "--os",
                                       "the page's system line; the program "
                                       "and its version by default");
    (void)d_arg_command_add_flag(root,
                                 "--check",
                                 "read and check the page, and write "
                                 "nothing");

    // the options' values' names, and how many operands
    if ( (input == NULL)    ||
         (prose == NULL)    ||
         (format == NULL)   ||
         (output == NULL)   ||
         (spans == NULL)    ||
         (section == NULL)  ||
         (date == NULL)     ||
         (os == NULL) )
    {
        return false;
    }

    d_arg_option_set_required(input,
                              true);
    d_arg_option_set_expected_range(prose,
                                    0,
                                    1);
    (void)d_arg_option_set_type_name(format,
                                     "FORMAT");
    (void)d_arg_option_set_type_name(output,
                                     "FILE");
    (void)d_arg_option_set_type_name(spans,
                                     "MODE");
    (void)d_arg_option_set_type_name(section,
                                     "N");
    (void)d_arg_option_set_type_name(date,
                                     "DATE");
    (void)d_arg_option_set_type_name(os,
                                     "TEXT");

    return (d_cli_program_set_main(_program,
                                   d_internal_djman_main,
                                   NULL,
                                   NULL) == D_ARG_OK);
}
