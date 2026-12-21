/*******************************************************************************
* djinterp [tools]                                           cli_tests_support.c
*
* What the command-line kit's C suites share, declared in
* cli_tests_support.h.
*   A difference is a note on the test running, which DTest's report prints
* beneath the failed test. With D_TESTS_CLI_DUMP set in the environment, each
* case run also prints what it came to, on standard output, as the table
* entry that would hold it, and a text that differs prints whole: a
* maintainer who changed the kit's words on purpose reads those, checks them,
* and puts them in the table.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_tests_support.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./cli_tests_support.h"  // corresponding header
// std
#include <errno.h>    // ERANGE
#include <fcntl.h>    // O_RDONLY, O_WRONLY, O_CREAT, O_TRUNC
#include <stdarg.h>   // va_list, va_start, va_end
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // fread, fwrite, ferror; printf and its kin
#include <stdlib.h>   // setenv, unsetenv, _putenv, realloc, free
#include <string.h>   // memcmp, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"           // framework root
#include "../../../../../inc/djinterp/c/dstdlib.h"            // d_getenv_copy
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // streams
#include "../../../../../inc/djinterp/c/util/sink_common.h"   // dj_pack_text
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // d_arg_command_option
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // dj_arg_buffer
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_formatter.h"  // d_arg_formatter_set_line_width
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // d_arg_option_values
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../../inc/djinterp/tools/cli/c/cli_program.h"  // dj_cli_program, d_cli_kit_build

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #include <io.h>       // _dup, _dup2, _close, _open
#else
    #include <unistd.h>   // dup, dup2, close
#endif


// D_TESTS_CLI_DUP
//   macro: the runtime's dup, as each system spells it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_TESTS_CLI_DUP    _dup
#else
    #define D_TESTS_CLI_DUP    dup
#endif

// D_TESTS_CLI_DUP2
//   macro: the runtime's dup2, as each system spells it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_TESTS_CLI_DUP2   _dup2
#else
    #define D_TESTS_CLI_DUP2   dup2
#endif

// D_TESTS_CLI_CLOSE
//   macro: the runtime's close, as each system spells it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_TESTS_CLI_CLOSE  _close
#else
    #define D_TESTS_CLI_CLOSE  close
#endif

// D_TESTS_CLI_OPEN
//   macro: the runtime's open, as each system spells it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_TESTS_CLI_OPEN   _open
#else
    #define D_TESTS_CLI_OPEN   open
#endif

// D_TESTS_CLI_BINARY
//   constant: the flag that keeps a Windows descriptor's bytes as they
// are; 0 elsewhere.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_TESTS_CLI_BINARY _O_BINARY
#else
    #define D_TESTS_CLI_BINARY 0
#endif


//==============================================================================
// 1.  COMMAND LINES
//==============================================================================

/**
 * @brief Appends a byte to the words' text, keeping room for the NUL that
 *        ends the word.
 *
 * @param[in,out] _words  the words.
 * @param[in,out] _used   the text's length.
 * @param[in]     _byte   the byte.
 * @return whether there was room.
 */
static
bool
d_internal_cli_put(
    struct dj_tests_cli_words* _words,
    size_t*                    _used,
    char                       _byte
)
{
    // room for it and for a NUL after it
    if (*_used + 2u > sizeof(_words->text))
    {
        return false;
    }

    _words->text[(*_used)++] = _byte;

    return true;
}

/*
d_tests_cli_split
  A word starts at the first byte that is not a space outside quotes, and
ends at the next such space; a quote toggles quoting and is not kept.
*/
bool
d_tests_cli_split(
    const char*                _line,
    struct dj_tests_cli_words* _words
)
{
    memset(_words,
           0,
           sizeof(*_words));

    size_t used    = 0u;
    bool   quoted  = false;
    bool   in_word = false;
    bool   room    = true;

    // each character, while the words have room
    for (const char* at = _line;
         ( (room) &&
           (*at != '\0') );
         ++at)
    {
        // a space outside quotes ends the word it follows
        if ( (*at == ' ') &&
             (!quoted) )
        {
            room    = ( (!in_word) ||
                        (d_internal_cli_put(_words,
                                            &used,
                                            '\0')) );
            in_word = false;

            continue;
        }

        // a word begins, while there is room for one
        if (!in_word)
        {
            room    = (_words->count < D_TESTS_CLI_WORDS_MAX);
            in_word = true;

            // a new word, where there is room for one
            if (room)
            {
                _words->items[_words->count++] = &_words->text[used];
            }
        }

        quoted = (*at == '\'') ? (!quoted) : quoted;
        room   = ( (room) &&
                   ( (*at == '\'') ||
                     (d_internal_cli_put(_words,
                                         &used,
                                         *at)) ) );
    }

    room                         = ( (room) &&
                                     ( (!in_word) ||
                                       (d_internal_cli_put(_words,
                                                           &used,
                                                           '\0')) ) );
    _words->items[_words->count] = NULL;

    return ( (room) &&
             (!quoted) );
}


//==============================================================================
// 2.  PROGRAMS
//==============================================================================

/*
d_tests_cli_start
  The parser, the fixture's program, then the case's buffers and width.
*/
bool
d_tests_cli_start(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser,
    dj_tests_cli_make_fn   _make,
    struct dj_arg_buffer*  _out,
    struct dj_arg_buffer*  _err
)
{
    memset(_program,
           0,
           sizeof(*_program));

    // the parser
    if (d_arg_parser_init(_parser,
                          "a probe of the kit",
                          "prog") != D_ARG_OK)
    {
        return false;
    }

    // the fixture's program
    if (!_make(_program,
               _parser))
    {
        d_tests_cli_finish(_program,
                           _parser);

        return false;
    }

    d_cli_program_set_output(_program,
                             d_arg_buffer_sink(_out),
                             d_arg_buffer_sink(_err));

    // the width a fixture chose, or the cases' own
    if (_parser->formatter.line_width == 0u)
    {
        d_arg_formatter_set_line_width(&_parser->formatter,
                                       (size_t)D_TESTS_CLI_WIDTH);
    }

    return true;
}

/*
d_tests_cli_finish
  The program, then the parser it was over.
*/
void
d_tests_cli_finish(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    d_cli_program_release(_program);
    d_arg_parser_release(_parser);

    return;
}


//==============================================================================
// 3.  CASES
//==============================================================================

/**
 * @brief Prints text as a C string literal's contents: a quote, a
 *        backslash and each control character escaped.
 *
 * @param[in] _text    the text; may be NULL for none.
 * @param[in] _length  its length.
 */
static
void
d_internal_cli_print_escaped(
    const char* _text,
    size_t      _length
)
{
    // each byte
    for (size_t index = 0u;
         ( (_text != NULL) &&
           (index < _length) );
         ++index)
    {
        const unsigned char each = (unsigned char)_text[index];

        // a line break, a quote and a backslash escaped; else as is
        if (each == '\n')
        {
            printf("\\n");
        }
        else if ( (each == '"') ||
                  (each == '\\') )
        {
            printf("\\%c",
                   (char)each);
        }
        else if (each < 0x20u)
        {
            printf("\\%03o",
                   (unsigned int)each);
        }
        else
        {
            (void)putchar((int)each);
        }
    }

    return;
}

/**
 * @brief Prints text as C string literals, one for each of its lines, each
 *        on a line of its own after an indent.
 *
 * @param[in] _text    the text; may be NULL for none.
 * @param[in] _length  its length.
 */
static
void
d_internal_cli_print_literal(
    const char* _text,
    size_t      _length
)
{
    printf("      \"");

    const char*       at  = _text;
    const char* const end = (_text != NULL) ? (_text + _length) : NULL;

    // each byte
    for (;
         ( (at != NULL) &&
           (at < end) );
         ++at)
    {
        d_internal_cli_print_escaped(at,
                                     1u);

        // a line break ends a line of the literal, but the last
        if ( (*at == '\n') &&
             (at + 1 < end) )
        {
            printf("\"\n      \"");
        }
    }

    printf("\"");

    return;
}

/**
 * @brief Whether D_TESTS_CLI_DUMP is set in the environment, to whatever
 *        value.
 *
 * @return `true` if it is set.
 */
static
bool
d_internal_cli_dump_asked(void)
{
    // a value there, whatever its length: ERANGE, with no room for it
    return (d_getenv_copy("D_TESTS_CLI_DUMP",
                          NULL,
                          0u,
                          NULL) == ERANGE);
}

/**
 * @brief Prints what a case came to as the table entry that would hold it,
 *        when D_TESTS_CLI_DUMP is set: the output and the error output each
 *        a string literal per line.
 *
 * @param[in] _case    the case.
 * @param[in] _status  the status it came to.
 * @param[in] _out     its output.
 * @param[in] _err     its error output.
 */
static
void
d_internal_cli_dump(
    const struct dj_tests_cli_case* _case,
    int                             _status,
    const struct dj_arg_buffer*     _out,
    const struct dj_arg_buffer*     _err
)
{
    // asked for by the environment alone
    if (!d_internal_cli_dump_asked())
    {
        return;
    }

    printf("    { \"%s\",\n      \"%s\",\n      %d,\n",
           _case->tag,
           _case->line,
           _status);

    const struct dj_arg_buffer* const parts[2] = { _out, _err };

    // the output, then the error output
    for (size_t part = 0u; part < 2u; ++part)
    {
        d_internal_cli_print_literal(parts[part]->data,
                                     parts[part]->length);
        printf("%s\n",
               (part == 0u) ? "," : " },");
    }

    (void)fflush(stdout);

    return;
}

/*
d_tests_cli_case_run
  The words, a program of the case's own, the run; then the status and the
two outputs compared, the program released before the buffers it wrote
into.
*/
bool
d_tests_cli_case_run(
    const struct dj_tests_cli_case* _case,
    dj_tests_cli_make_fn            _make
)
{
    struct dj_tests_cli_words words   = {0};
    struct dj_cli_program     program = {0};
    struct dj_arg_parser      parser  = {0};
    struct dj_arg_buffer      out     = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer      err     = D_ARG_BUFFER_INIT;

    // a command line the table should not hold, or no program
    const bool made = ( (d_tests_cli_split(_case->line,
                                           &words)) &&
                        (d_tests_cli_start(&program,
                                           &parser,
                                           _make,
                                           &out,
                                           &err)) );

    // no program for the case
    if (!D_TESTS_CLI_CHECK(made,
                           _case->tag,
                           "the case's program could not be made"))
    {
        return false;
    }

    const int status = d_cli_program_run(&program,
                                         words.count,
                                         words.items);

    char said[64] = {0};

    (void)snprintf(said,
                   sizeof(said),
                   "status: expected %d, was %d",
                   _case->status,
                   status);

    bool held = D_TESTS_CLI_CHECK(status == _case->status,
                                  _case->tag,
                                  said);

    d_internal_cli_dump(_case,
                        status,
                        &out,
                        &err);
    d_tests_cli_finish(&program,
                       &parser);
    held = ( (d_tests_cli_same(_case->tag,
                               "out",
                               _case->out,
                               out.data,
                               out.length)) &&
             (held) );
    held = ( (d_tests_cli_same(_case->tag,
                               "err",
                               _case->err,
                               err.data,
                               err.length)) &&
             (held) );
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return held;
}

/*
d_tests_cli_cases_run
  Every case, whatever the one before came to.
*/
bool
d_tests_cli_cases_run(
    const struct dj_tests_cli_case* _cases,
    size_t                          _count,
    dj_tests_cli_make_fn            _make
)
{
    bool held = true;

    // each case, all run whatever fails
    for (size_t index = 0u; index < _count; ++index)
    {
        held = ( (d_tests_cli_case_run(&_cases[index],
                                       _make)) &&
                 (held) );
    }

    return held;
}


//==============================================================================
// 4.  CHECKS
//==============================================================================

/**
 * @brief Whether two texts are the same once each CR just before an LF is
 *        passed over, on either side, as DTest's text check passes over it.
 *
 * @param[in] _a         one text.
 * @param[in] _a_length  its length.
 * @param[in] _b         the other.
 * @param[in] _b_length  its length.
 * @return whether they are the same but for such CRs.
 */
static
bool
d_internal_cli_same_but_cr(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length
)
{
    size_t a = 0u;
    size_t b = 0u;

    // each byte of the two, a CR before a LF passed over
    for (;;)
    {
        // a CR before a LF in the one
        if ( (a + 1u < _a_length)  &&
             (_a[a] == '\r')       &&
             (_a[a + 1u] == '\n') )
        {
            ++a;
        }

        // and in the other
        if ( (b + 1u < _b_length)  &&
             (_b[b] == '\r')       &&
             (_b[b + 1u] == '\n') )
        {
            ++b;
        }

        // one at its end: the same only if both are
        if ( (a == _a_length) ||
             (b == _b_length) )
        {
            return ( (a == _a_length) &&
                     (b == _b_length) );
        }

        // a byte that differs
        if (_a[a] != _b[b])
        {
            return false;
        }

        ++a;
        ++b;
    }
}

/**
 * @brief Writes a byte as a C literal writes it, into room for at most
 *        five bytes and a NUL; `the end` past the text's end.
 *
 * @param[out] _room    the room.
 * @param[in]  _size    its size, 8 or more.
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[in]  _at      the byte's offset.
 */
static
void
d_internal_cli_byte(
    char*       _room,
    size_t      _size,
    const char* _text,
    size_t      _length,
    size_t      _at
)
{
    const unsigned char each = (_at < _length) ? (unsigned char)_text[_at]
                                               : 0u;

    // the end; a line break or CR escaped; another in octal; else as is
    if (_at >= _length)
    {
        (void)snprintf(_room,
                       _size,
                       "the end");
    }
    else if (each == '\n')
    {
        (void)snprintf(_room,
                       _size,
                       "\"\\n\"");
    }
    else if (each == '\r')
    {
        (void)snprintf(_room,
                       _size,
                       "\"\\r\"");
    }
    else if ( (each < 0x20u) ||
              (each >= 0x7fu) )
    {
        (void)snprintf(_room,
                       _size,
                       "\"\\%03o\"",
                       (unsigned int)each);
    }
    else
    {
        (void)snprintf(_room,
                       _size,
                       "\"%c\"",
                       (char)each);
    }

    return;
}

/*
d_tests_cli_same
  One check named `[tag] what`: DTest's text check, which notes the line and
column where the texts differ; or, where they differ only in a CR just
before an LF, which that check passes over, a failed check of the kit's own,
noting the byte. With D_TESTS_CLI_DUMP set, a difference prints the whole
text too.
*/
bool
d_tests_cli_same(
    const char* _tag,
    const char* _what,
    const char* _expected,
    const char* _actual,
    size_t      _length
)
{
    const char* const actual = (_actual != NULL) ? _actual : "";
    const size_t      length = (_actual != NULL) ? _length : 0u;
    const size_t      wanted = strlen(_expected);
    char              name[D_TESTS_CLI_NAME_MAX] = {0};
    bool              held = ( (wanted == length) &&
                               (memcmp(_expected,
                                       actual,
                                       length) == 0) );

    (void)snprintf(name,
                   sizeof(name),
                   "[%s] %s",
                   _tag,
                   _what);

    // every byte counts: a CR the text check would pass over fails here
    if ( (!held) &&
         (d_internal_cli_same_but_cr(_expected,
                                     wanted,
                                     actual,
                                     length)) )
    {
        size_t at = 0u;

        // the bytes the two share at the start
        while ( (at < wanted)  &&
                (at < length)  &&
                (_expected[at] == actual[at]) )
        {
            ++at;
        }

        char got[8] = {0};

        d_internal_cli_byte(got,
                            sizeof(got),
                            actual,
                            length,
                            at);

        char want[8] = {0};

        d_internal_cli_byte(want,
                            sizeof(want),
                            _expected,
                            wanted,
                            at);
        (void)d_test_suite_require(false,
                                   name,
                                   __FILE__,
                                   __LINE__);
        (void)D_TEST_NOTE("%s: byte %lu is %s, not %s: a CR before an LF "
                          "counts here",
                          name,
                          (unsigned long)at,
                          got,
                          want);
    }
    else
    {
        held = D_TEST_CHECK_TEXT(NULL,
                                 name,
                                 d_test_text_buffer(actual,
                                                    length),
                                 d_test_text_buffer(_expected,
                                                    wanted));
    }

    // the whole of it, to be checked and put where it is expected
    if ( (!held) &&
         (d_internal_cli_dump_asked()) )
    {
        printf("    %s, all of it:\n",
               name);
        d_internal_cli_print_literal(actual,
                                     length);
        printf("\n");
        (void)fflush(stdout);
    }

    return held;
}

/*
d_tests_cli_check
  The verdict, already a check; a failure noted under the tag.
*/
bool
d_tests_cli_check(
    bool        _held,
    const char* _tag,
    const char* _what
)
{
    // a check that failed: said
    if (!_held)
    {
        (void)D_TEST_NOTE("[%s] %s",
                          _tag,
                          _what);
    }

    return _held;
}


//==============================================================================
// 5.  THE ENVIRONMENT
//==============================================================================

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/*
d_tests_cli_setenv
  _putenv, which copies its text, updates the wide environment as well, and
removes a variable given nothing.
*/
bool
d_tests_cli_setenv(
    const char* _name,
    const char* _value
)
{
    char setting[512] = {0};

    // NAME=VALUE, or NAME= to remove it
    if (strlen(_name) + ((_value != NULL) ? strlen(_value) : 0u) + 2u >
        sizeof(setting))
    {
        return false;
    }

    (void)snprintf(setting,
                   sizeof(setting),
                   "%s=%s",
                   _name,
                   (_value != NULL) ? _value : "");

    return (_putenv(setting) == 0);
}

#else

/*
d_tests_cli_setenv
  setenv, or unsetenv for nothing.
*/
bool
d_tests_cli_setenv(
    const char* _name,
    const char* _value
)
{
    return (_value != NULL)
           ? (setenv(_name,
                     _value,
                     1) == 0)
           : (unsetenv(_name) == 0);
}

#endif  // D_ENV_IS_OS_WINDOWS


//==============================================================================
// 6.  A COMMAND'S WORK
//==============================================================================

/*
d_tests_cli_print
  vsnprintf into a line's room, then the program's output sink.
*/
void
d_tests_cli_print(
    const struct dj_cli_program* _program,
    const char*                  _format,
    ...
)
{
    va_list arguments;

    va_start(arguments,
             _format);

    char      text[512] = {0};
    const int length    = vsnprintf(text,
                                    sizeof(text),
                                    _format,
                                    arguments);

    va_end(arguments);

    // nothing to write, or nowhere to write it
    if ( (length <= 0) ||
         (_program->out.write == NULL) )
    {
        return;
    }

    (void)_program->out.write(_program->out.context,
                              text,
                              ((size_t)length < sizeof(text))
                              ? (size_t)length
                              : (sizeof(text) - 1u));

    return;
}

/*
d_tests_cli_values
  The option looked up; each value appended after a `,`, cut where the room
ends.
*/
const char*
d_tests_cli_values(
    const struct dj_arg_command* _command,
    const char*                  _name,
    char*                        _text,
    size_t                       _size
)
{
    const struct dj_arg_option* const option = d_arg_command_option(_command,
                                                                    _name);
    size_t                            count  = 0u;
    const struct dj_pack_text* const  values = (option != NULL)
                                              ? d_arg_option_values(option,
                                                                    &count)
                                              : NULL;

    (void)snprintf(_text,
                   _size,
                   "%s",
                   (option == NULL) ? "?" : "-");

    size_t used = 0u;

    // each value, while the text has room
    for (size_t index = 0u;
         ( (index < count) &&
           (used < _size) );
         ++index)
    {
        const bool empty = (values[index].length == 0u);
        const int  wrote = snprintf(_text + used,
                                    _size - used,
                                    "%s%.*s",
                                    (index > 0u) ? "," : "",
                                    (empty) ? 2 : (int)values[index].length,
                                    (empty) ? "''" : values[index].data);

        used += (wrote > 0) ? (size_t)wrote : 0u;
    }

    return _text;
}


//==============================================================================
// 7.  FILES
//==============================================================================

/*
d_tests_cli_file_read
  fread in blocks, the buffer grown for each, until a short block; an error
reading, or no room, is no file read.
*/
char*
d_tests_cli_file_read(
    const char* _name,
    size_t*     _length
)
{
    FILE* const file = d_file_open_stream(_name,
                                          "rb");

    *_length = 0u;

    char*  bytes = NULL;
    size_t size  = 0u;
    bool   done  = false;

    // each block, until the end
    while ( (file != NULL) &&
            (!done) )
    {
        char* const grown = (char*)realloc(bytes,
                                           size + 4096u);

        // no memory
        if (!grown)
        {
            break;
        }

        const size_t got = fread(grown + size,
                                 1u,
                                 4096u,
                                 file);

        bytes = grown;
        size  += got;
        done  = (got < 4096u);
    }

    // a block short of an error, or no file
    if ( (file == NULL)  ||
         (!done)         ||
         (ferror(file)) )
    {
        free(bytes);

        // an open file closed
        if (file != NULL)
        {
            (void)d_file_close_stream(file);
        }

        return NULL;
    }

    (void)d_file_close_stream(file);

    *_length = size;

    return bytes;
}

/*
d_tests_cli_file_write
  fwrite, then filesys's close, which reports what the writes deferred.
*/
bool
d_tests_cli_file_write(
    const char* _name,
    const char* _bytes,
    size_t      _length
)
{
    FILE* const file = d_file_open_stream(_name,
                                          "wb");
    bool        done = (file != NULL);

    // open: written, then closed
    if (done)
    {
        done = (fwrite(_bytes,
                       1u,
                       _length,
                       file) == _length);
        done = ( (d_file_close_stream(file) == 0) &&
                 (done) );
    }

    return done;
}

/*
d_tests_cli_file_holds
  The file read, its length and bytes compared.
*/
bool
d_tests_cli_file_holds(
    const char* _name,
    const char* _bytes,
    size_t      _length
)
{
    size_t      length = 0u;
    char* const held   = d_tests_cli_file_read(_name,
                                               &length);
    const bool  same   = ( (held != NULL)       &&
                           (length == _length)  &&
                           ( (_length == 0u) ||
                             (memcmp(held,
                                     _bytes,
                                     _length) == 0) ) );

    free(held);

    return same;
}


//==============================================================================
// 8.  THE STANDARD STREAMS
//==============================================================================

/**
 * @brief The C stream over a standard stream's descriptor.
 *
 * @param[in] _stream  0, 1 or 2.
 * @return stdin, stdout or stderr.
 */
static
FILE*
d_internal_cli_stream(
    int _stream
)
{
    return (_stream == 0) ? stdin
         : (_stream == 1) ? stdout
                          : stderr;
}

/*
d_tests_cli_redirect
  What the C streams hold is flushed first, so that none of it lands in the
file; the stream's error and end-of-file are cleared after, so that it
reads and writes the file afresh.
*/
int
d_tests_cli_redirect(
    int         _stream,
    const char* _name
)
{
    (void)fflush(stdout);
    (void)fflush(stderr);

    const int flags = (_stream == 0)
                      ? (O_RDONLY | D_TESTS_CLI_BINARY)
                      : (O_WRONLY | O_CREAT | O_TRUNC | D_TESTS_CLI_BINARY);
    const int file  = D_TESTS_CLI_OPEN(_name,
                                       flags,
                                       0644);
    const int saved = (file >= 0) ? D_TESTS_CLI_DUP(_stream) : -1;

    // the file in the stream's place
    if ( (saved >= 0) &&
         (D_TESTS_CLI_DUP2(file,
                           _stream) < 0) )
    {
        (void)D_TESTS_CLI_CLOSE(saved);
        (void)D_TESTS_CLI_CLOSE(file);

        return -1;
    }

    // a file opened: closed, the stream holding it
    if (file >= 0)
    {
        (void)D_TESTS_CLI_CLOSE(file);
    }

    clearerr(d_internal_cli_stream(_stream));

    return saved;
}

/*
d_tests_cli_restore
  Flushed, put back, cleared.
*/
void
d_tests_cli_restore(
    int _stream,
    int _saved
)
{
    (void)fflush(stdout);
    (void)fflush(stderr);

    // a stream saved: put back
    if (_saved >= 0)
    {
        (void)D_TESTS_CLI_DUP2(_saved,
                               _stream);
        (void)D_TESTS_CLI_CLOSE(_saved);
    }

    clearerr(d_internal_cli_stream(_stream));

    return;
}


//==============================================================================
// 9.  THE VERSION
//==============================================================================

/*
d_tests_cli_kit_line
  The kit's record, each part said as the grammar says it.
*/
void
d_tests_cli_kit_line(
    char*  _text,
    size_t _size
)
{
    char version[48] = {0};

    version[0] = '\0';
    const struct dj_cli_build* const kit = d_cli_kit_build();

    // the kit's version, where it has one
    if (kit->major >= 0)
    {
        (void)snprintf(version,
                       sizeof(version),
                       " %d.%d.%d",
                       kit->major,
                       kit->minor,
                       kit->patch);
    }

    (void)snprintf(_text,
                   _size,
                   "kit: %s%s%s%s%s%s\n",
                   (kit->language != NULL) ? kit->language : "",
                   (kit->language != NULL) ? ", " : "",
                   (kit->compiler != NULL) ? kit->compiler : "unknown",
                   version,
                   (kit->type != NULL) ? ", " : "",
                   (kit->type != NULL) ? kit->type : "");

    return;
}


//==============================================================================
// 10. THE RUNNERS
//==============================================================================

/*
d_tests_cli_take_modules
  The first argument, when it is no option, taken; the others copied into
`_words`, main's own list left as it was.
*/
const char*
d_tests_cli_take_modules(
    int          _argc,
    char* const* _argv,
    char**       _words,
    int*         _count
)
{
    // parameter validation
    if ( (_words == NULL) ||
         (_count == NULL) )
    {
        return NULL;
    }

    const char* directory = NULL;

    // a first argument that is no option names the directory
    if ( (_argv != NULL)     &&
         (_argc >= 2)        &&
         (_argv[1] != NULL)  &&
         (_argv[1][0] != '-') )
    {
        directory = _argv[1];
    }

    int count = 0;

    // each argument
    for (int index = 0;
         ( (_argv != NULL)  &&
           (index < _argc)  &&
           (_argv[index] != NULL) );
         ++index)
    {
        // the directory's is taken
        if ( (index == 1) &&
             (directory != NULL) )
        {
            continue;
        }

        // no room for more
        if (count == D_TESTS_CLI_RUNNER_MAX)
        {
            (void)fprintf(stderr,
                          "only the first %d arguments are read\n",
                          D_TESTS_CLI_RUNNER_MAX);

            break;
        }

        _words[count++] = _argv[index];
    }

    _words[count] = NULL;
    *_count       = count;

    return directory;
}
