/*******************************************************************************
* djinterp [tools]                                                      checks.c
*
* What bitwisedom's checks share, declared in checks.h: the runner's own
* arguments, texts that grow, and programs started with their arguments as
* given - by fork and execvp on POSIX, by CreateProcessW on Windows.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/checks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./checks.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // fflush, fprintf, stderr
#include <stdlib.h>   // realloc, free
#include <string.h>   // memcpy, memset, strchr, strlen, strncmp
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_open,
                                                           // d_file_dup2_fd
#include "../../../../inc/djinterp/c/filesys/file_dir.h"   // d_dir_set_current
#include "../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_read_all
#include "../../../../inc/djinterp/c/string_fn.h"          // d_strerror_r

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #include <wchar.h>    // wchar_t, wcslen
    #include <windows.h>  // CreateProcessW, CreateFileW, the environment
#else
    #include <errno.h>      // errno, EINTR
    #include <fcntl.h>      // O_RDONLY, O_WRONLY, O_CREAT, O_TRUNC
    #include <sys/types.h>  // pid_t
    #include <sys/wait.h>   // waitpid, WIFEXITED and its kin
    #include <unistd.h>     // fork, execvp, _exit, STDIN_FILENO and its kin
#endif


// D_TESTS_BITWISEDOM_NAME_MAX
//   constant: the longest name of a variable set or unset in a program's
// environment, its NUL's byte included; a longer one is not changed.
#define D_TESTS_BITWISEDOM_NAME_MAX 256

// dj_internal_tests_bitwisedom_values
//   variable: the KEY=VALUE arguments the runner was given, as they were
// given, in order.
static const char*
dj_internal_tests_bitwisedom_values[D_TESTS_BITWISEDOM_VALUES_MAX];

// dj_internal_tests_bitwisedom_value_count
//   variable: how many dj_internal_tests_bitwisedom_values holds.
static size_t dj_internal_tests_bitwisedom_value_count = 0u;


//==============================================================================
// 1.  THE RUNNER'S COMMAND LINE
//==============================================================================

/*
d_tests_bitwisedom_take
  argv[0] is handed on first; then each argument after the kind is a value
or DTest's, by its form, in order.
*/
const char*
d_tests_bitwisedom_take(
    int    _argc,
    char** _argv,
    char** _words,
    int*   _count
)
{
    int handed = 0;

    // no kind: nothing to run
    if (_argc < 2)
    {
        fprintf(stderr,
                "bitwisedom_checks: no check named: cli, header, bitfield or "
                "platform\n");

        return NULL;
    }

    _words[handed++] = _argv[0];

    // each argument after the kind: a value, or DTest's
    for (int at = 2; at < _argc; ++at)
    {
        const char* const argument = _argv[at];
        const bool        value    = ( (argument[0] != '-') &&
                                       (strchr(argument,
                                               '=') != NULL) );

        // a value, kept while there is room
        if (value)
        {
            // no room for another value: the run stops
            if (dj_internal_tests_bitwisedom_value_count ==
                D_TESTS_BITWISEDOM_VALUES_MAX)
            {
                fprintf(stderr,
                        "bitwisedom_checks: more than %d values\n",
                        D_TESTS_BITWISEDOM_VALUES_MAX);

                return NULL;
            }

            const size_t slot = dj_internal_tests_bitwisedom_value_count++;

            dj_internal_tests_bitwisedom_values[slot] = argument;

            continue;
        }

        // DTest's, handed on while there is room
        if (handed == D_TESTS_BITWISEDOM_RUNNER_MAX)
        {
            fprintf(stderr,
                    "bitwisedom_checks: more than %d arguments for DTest\n",
                    D_TESTS_BITWISEDOM_RUNNER_MAX);

            return NULL;
        }

        _words[handed++] = _argv[at];
    }

    _words[handed] = NULL;
    *_count        = handed;

    return _argv[1];
}

/*
d_tests_bitwisedom_value
  The values are searched from the last, so that a key given again wins.
*/
const char*
d_tests_bitwisedom_value(
    const char* _key
)
{
    const size_t length = strlen(_key);

    // from the last value given to the first
    for (size_t at = dj_internal_tests_bitwisedom_value_count; at > 0u; --at)
    {
        const char* const value = dj_internal_tests_bitwisedom_values[at - 1u];

        // the key, then its `=`
        if ( (strncmp(value,
                      _key,
                      length) == 0) &&
             (value[length] == '=') )
        {
            return value + length + 1u;
        }
    }

    return "";
}


//==============================================================================
// 2.  TEXTS
//==============================================================================

/*
d_tests_bitwisedom_text_add
  The room at least doubles as it grows, and always keeps a byte for the
NUL.
*/
bool
d_tests_bitwisedom_text_add(
    struct dj_tests_bitwisedom_text* _text,
    const char*                      _bytes,
    size_t                           _size
)
{
    const size_t needed = _text->length + _size + 1u;

    // more room, when the bytes and their NUL do not fit
    if (needed > _text->capacity)
    {
        size_t capacity = (_text->capacity < 64u) ? 64u : _text->capacity;

        // doubled until they fit
        while (capacity < needed)
        {
            capacity *= 2u;
        }

        char* const grown = (char*)realloc(_text->data,
                                           capacity);

        // no memory for the larger text
        if (grown == NULL)
        {
            return false;
        }

        _text->data     = grown;
        _text->capacity = capacity;
    }

    // the bytes, when there are any
    if (_size > 0u)
    {
        memcpy(_text->data + _text->length,
               _bytes,
               _size);
    }

    _text->length              += _size;
    _text->data[_text->length]  = '\0';

    return true;
}

/*
d_tests_bitwisedom_text_free
  free is given NULL for a text that never grew, which it allows.
*/
void
d_tests_bitwisedom_text_free(
    struct dj_tests_bitwisedom_text* _text
)
{
    free(_text->data);

    memset(_text,
           0,
           sizeof(*_text));

    return;
}


//==============================================================================
// 3.  PROGRAMS
//==============================================================================

/**
 * @brief Counts a NULL-terminated list's entries.
 *
 * @param[in] _list  the list; NULL is empty.
 * @return how many entries come before its NULL.
 */
static
size_t
d_internal_bitwisedom_list_count(
    const char* const* _list
)
{
    size_t count = 0u;

    // to the NULL that ends it
    while ( (_list != NULL) &&
            (_list[count] != NULL) )
    {
        ++count;
    }

    return count;
}

/**
 * @brief Makes the words a program is started with: its emulator's, then
 *        its own.
 *
 * @param[in]  _run      the program.
 * @param[out] _storage  receives the emulator's words, each ended by a NUL;
 *                       freed by the caller with d_tests_bitwisedom_text_free.
 * @param[out] _words    receives the words, then a NULL; room for
 *                       D_TESTS_BITWISEDOM_WORDS_MAX and the NULL.
 * @return whether they fit, and there was memory for them.
 *
 * The emulator's words are copied with a NUL in place of each `;`, and an
 * empty one left out, as CMake leaves an empty element of a list out of a
 * command.
 */
static
bool
d_internal_bitwisedom_words(
    const struct dj_tests_bitwisedom_run* _run,
    struct dj_tests_bitwisedom_text*      _storage,
    const char**                          _words
)
{
    const char* const prefix = (_run->prefix == NULL) ? "" : _run->prefix;
    const size_t      own    = d_internal_bitwisedom_list_count(_run->argv);
    size_t            count  = 0u;

    // the emulator's words, their `;`s made NULs
    if (!d_tests_bitwisedom_text_add(_storage,
                                     prefix,
                                     strlen(prefix) + 1u))
    {
        return false;
    }

    // each word of the copy, an empty one passed over
    for (size_t at = 0u; at < _storage->length; ++at)
    {
        const bool starts = ( (at == 0u) ||
                              (_storage->data[at - 1u] == '\0') );

        // a separator: it ends the word before it
        if (_storage->data[at] == ';')
        {
            _storage->data[at] = '\0';
        }

        // a word starts here: kept, while there is room
        if ( (starts) &&
             (_storage->data[at] != '\0') )
        {
            // no room for another word
            if (count == D_TESTS_BITWISEDOM_WORDS_MAX)
            {
                return false;
            }

            _words[count++] = _storage->data + at;
        }
    }

    // the program's own words
    if (count + own > D_TESTS_BITWISEDOM_WORDS_MAX)
    {
        return false;
    }

    // each, after the emulator's
    for (size_t at = 0u; at < own; ++at)
    {
        _words[count++] = _run->argv[at];
    }

    _words[count] = NULL;

    return (count > 0u);
}

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/**
 * @brief Adds UTF-8 text to a wide text, as UTF-16.
 *
 * @param[in,out] _wide   the wide text, as bytes; its length a whole
 *                        number of wchar_t.
 * @param[in]     _utf8   the text.
 * @param[in]     _size   its length in bytes.
 * @return whether it converted, and there was memory for it.
 */
static
bool
d_internal_bitwisedom_widen(
    struct dj_tests_bitwisedom_text* _wide,
    const char*                      _utf8,
    size_t                           _size
)
{
    // nothing to convert
    if (_size == 0u)
    {
        return true;
    }

    const int units = MultiByteToWideChar(CP_UTF8,
                                          0,
                                          _utf8,
                                          (int)_size,
                                          NULL,
                                          0);

    // not UTF-8, or nothing to convert
    if (units <= 0)
    {
        return false;
    }

    static const char zeros[64] = {0};
    const size_t      bytes     = (size_t)units * sizeof(wchar_t);
    const size_t      at        = _wide->length;

    // room for it, a run of zeros at a time; then the conversion into it
    for (size_t added = 0u; added < bytes; added += sizeof(zeros))
    {
        const size_t run = ( (bytes - added) < sizeof(zeros) )
                               ? (bytes - added)
                               : sizeof(zeros);

        // no room for this run of zeros
        if (!d_tests_bitwisedom_text_add(_wide,
                                         zeros,
                                         run))
        {
            return false;
        }
    }

    return (MultiByteToWideChar(CP_UTF8,
                                0,
                                _utf8,
                                (int)_size,
                                (wchar_t*)(void*)(_wide->data + at),
                                units) == units);
}

/**
 * @brief Adds one argument to a command line, quoted as the C runtime reads
 *        its command line back.
 *
 * @param[in,out] _line      the command line, as UTF-8.
 * @param[in]     _argument  the argument.
 * @return whether there was memory for it.
 *
 * An argument without a blank or a quote goes as it is. Any other goes in
 * quotes: a run of backslashes before a quote doubled, and the quote after
 * them escaped; a run before the closing quote doubled; any other run as it
 * is.
 */
static
bool
d_internal_bitwisedom_quote(
    struct dj_tests_bitwisedom_text* _line,
    const char*                      _argument
)
{
    const bool plain = ( (_argument[0] != '\0') &&
                         (strpbrk(_argument,
                                  " \t\n\v\"") == NULL) );
    size_t     slashes = 0u;
    bool       held    = true;

    // as it is
    if (plain)
    {
        return d_tests_bitwisedom_text_add(_line,
                                           _argument,
                                           strlen(_argument));
    }

    held = d_tests_bitwisedom_text_add(_line,
                                       "\"",
                                       1u);

    // each byte, its backslashes counted until what follows them is known
    for (const char* at = _argument; *at != '\0'; ++at)
    {
        // a backslash: counted, its meaning not yet known
        if (*at == '\\')
        {
            ++slashes;

            continue;
        }

        // a quote: the backslashes before it doubled, and it escaped
        if (*at == '"')
        {
            slashes = slashes * 2u + 1u;
        }

        // the backslashes, then the byte
        while (slashes > 0u)
        {
            // a backslash added; a failure fails the quote
            if (!d_tests_bitwisedom_text_add(_line,
                                             "\\",
                                             1u))
            {
                held = false;
            }

            --slashes;
        }

        // the byte added; a failure fails the quote
        if (!d_tests_bitwisedom_text_add(_line,
                                         at,
                                         1u))
        {
            held = false;
        }
    }

    // the backslashes before the closing quote, doubled
    for (size_t count = slashes * 2u; count > 0u; --count)
    {
        // a backslash added; a failure fails the quote
        if (!d_tests_bitwisedom_text_add(_line,
                                         "\\",
                                         1u))
        {
            held = false;
        }
    }

    // the closing quote added; a failure fails the quote
    if (!d_tests_bitwisedom_text_add(_line,
                                     "\"",
                                     1u))
    {
        held = false;
    }

    return held;
}

/**
 * @brief Says whether an entry of an environment block names a variable a
 *        list sets or unsets.
 *
 * @param[in] _entry  the entry, NAME=VALUE.
 * @param[in] _list   the list: NAME=VALUE, or NAME; NULL is empty.
 * @return whether it does; names compared as Windows compares them,
 *         without regard to the case of an ASCII letter.
 */
static
bool
d_internal_bitwisedom_named(
    const wchar_t*     _entry,
    const char* const* _list
)
{
    // each name of the list
    for (size_t at = 0u;
         ( (_list != NULL) &&
           (_list[at] != NULL) );
         ++at)
    {
        const char* const name = _list[at];
        size_t            used = 0u;

        // the two names, a letter at a time
        while ( (name[used] != '\0')     &&
                (name[used] != '=')      &&
                (_entry[used] != L'\0')  &&
                (_entry[used] != L'=') )
        {
            wchar_t ours   = (wchar_t)(unsigned char)name[used];
            wchar_t theirs = _entry[used];

            // the name's letter in upper case, as Windows compares names
            if ( (ours >= L'a') &&
                 (ours <= L'z') )
            {
                ours = (wchar_t)(ours - L'a' + L'A');
            }

            // the entry's letter in upper case, the same
            if ( (theirs >= L'a') &&
                 (theirs <= L'z') )
            {
                theirs = (wchar_t)(theirs - L'a' + L'A');
            }

            // a letter that differs: not this name
            if (ours != theirs)
            {
                break;
            }

            ++used;
        }

        // both ended together: the same name
        if ( ( (name[used] == '\0') ||
               (name[used] == '=') ) &&
             (_entry[used] == L'=') )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Makes the environment block a program is started with.
 *
 * @param[in]  _run    the program.
 * @param[out] _block  receives the block: this process's variables less
 *                     those the program's sets and unsets, then its sets,
 *                     each ended by a NUL, then a NUL.
 * @return whether there was memory for it, and its text converted.
 */
static
bool
d_internal_bitwisedom_block(
    const struct dj_tests_bitwisedom_run* _run,
    struct dj_tests_bitwisedom_text*      _block
)
{
    const wchar_t  nul     = L'\0';
    wchar_t* const current = GetEnvironmentStringsW();
    bool           held    = (current != NULL);

    // this process's variables, but those changed
    for (const wchar_t* entry = current;
         ( (held) &&
           (*entry != L'\0') );
         entry += wcslen(entry) + 1u)
    {
        // a variable the program sets or unsets: left out here
        if ( (d_internal_bitwisedom_named(entry,
                                          _run->set)) ||
             (d_internal_bitwisedom_named(entry,
                                          _run->unset)) )
        {
            continue;
        }

        held = d_tests_bitwisedom_text_add(_block,
                                           (const char*)entry,
                                           (wcslen(entry) + 1u) *
                                           sizeof(wchar_t));
    }

    // this process's block given back
    if (current != NULL)
    {
        FreeEnvironmentStringsW(current);
    }

    // the program's own, each ended by a NUL
    for (size_t at = 0u;
         ( (held) &&
           (at < d_internal_bitwisedom_list_count(_run->set)) );
         ++at)
    {
        held = ( (d_internal_bitwisedom_widen(_block,
                                              _run->set[at],
                                              strlen(_run->set[at]))) &&
                 (d_tests_bitwisedom_text_add(_block,
                                              (const char*)&nul,
                                              sizeof(nul))) );
    }

    // the NUL that ends the block
    return ( (held) &&
             (d_tests_bitwisedom_text_add(_block,
                                          (const char*)&nul,
                                          sizeof(nul))) );
}

/**
 * @brief Opens a file a program reads or writes, as a handle it inherits.
 *
 * @param[in] _path    the file; NULL for NUL, the empty input.
 * @param[in] _write   whether the program writes it, made empty first.
 * @return the handle; INVALID_HANDLE_VALUE when it could not be opened.
 */
static
HANDLE
d_internal_bitwisedom_handle(
    const char* _path,
    bool        _write
)
{
    struct dj_tests_bitwisedom_text wide       = {0};
    SECURITY_ATTRIBUTES             attributes = {0};
    const wchar_t                   nul        = L'\0';
    const char* const               path       =
        (_path == NULL) ? "NUL" : _path;
    HANDLE                          handle     = INVALID_HANDLE_VALUE;

    attributes.nLength        = sizeof(attributes);
    attributes.bInheritHandle = TRUE;

    // the path as UTF-16, then the file
    if ( (d_internal_bitwisedom_widen(&wide,
                                      path,
                                      strlen(path))) &&
         (d_tests_bitwisedom_text_add(&wide,
                                      (const char*)&nul,
                                      sizeof(nul))) )
    {
        handle = CreateFileW((const wchar_t*)(void*)wide.data,
                             (_write) ? GENERIC_WRITE : GENERIC_READ,
                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &attributes,
                             (_write) ? CREATE_ALWAYS : OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL,
                             NULL);
    }

    d_tests_bitwisedom_text_free(&wide);

    return handle;
}

/**
 * @brief Starts a program by CreateProcessW, and waits for it.
 *
 * @param[in]  _run     the program.
 * @param[in]  _words   its words, its emulator's first, then a NULL.
 * @param[out] _status  receives the code it exited with.
 * @return 0 when it ran; -1 when it could not be started.
 */
static
int
d_internal_bitwisedom_start(
    const struct dj_tests_bitwisedom_run* _run,
    const char* const*                    _words,
    int*                                  _status
)
{
    struct dj_tests_bitwisedom_text line     = {0};
    struct dj_tests_bitwisedom_text wide     = {0};
    struct dj_tests_bitwisedom_text block    = {0};
    struct dj_tests_bitwisedom_text work     = {0};
    STARTUPINFOW                    startup  = {0};
    PROCESS_INFORMATION             process  = {0};
    const wchar_t                   nul      = L'\0';
    const HANDLE                    input    =
        d_internal_bitwisedom_handle(_run->input,
                                     false);
    const HANDLE                    output   =
        d_internal_bitwisedom_handle(_run->output,
                                     true);
    const HANDLE                    error    =
        d_internal_bitwisedom_handle(_run->error,
                                     true);
    bool                            held     = true;
    BOOL                            started  = FALSE;

    // the command line: each word quoted, a space between
    for (size_t at = 0u;
         ( (held) &&
           (_words[at] != NULL) );
         ++at)
    {
        // a space before each word but the first
        if (at > 0u)
        {
            held = d_tests_bitwisedom_text_add(&line,
                                               " ",
                                               1u);
        }

        held = ( (held) &&
                 (d_internal_bitwisedom_quote(&line,
                                              _words[at])) );
    }

    // the line and the directory as UTF-16, and the environment
    held = ( (held)                                      &&
             (d_internal_bitwisedom_widen(&wide,
                                          line.data,
                                          line.length))  &&
             (d_tests_bitwisedom_text_add(&wide,
                                          (const char*)&nul,
                                          sizeof(nul)))  &&
             (d_internal_bitwisedom_block(_run,
                                          &block)) );

    // the directory as UTF-16 too, when one is given
    if ( (held) &&
         (_run->work != NULL) )
    {
        held = ( (d_internal_bitwisedom_widen(&work,
                                              _run->work,
                                              strlen(_run->work))) &&
                 (d_tests_bitwisedom_text_add(&work,
                                              (const char*)&nul,
                                              sizeof(nul))) );
    }

    startup.cb         = sizeof(startup);
    startup.dwFlags    = STARTF_USESTDHANDLES;
    startup.hStdInput  = input;
    startup.hStdOutput = output;
    startup.hStdError  = error;

    // started only with all three files open
    if ( (held)                            &&
         (input != INVALID_HANDLE_VALUE)   &&
         (output != INVALID_HANDLE_VALUE)  &&
         (error != INVALID_HANDLE_VALUE) )
    {
        fflush(NULL);

        started = CreateProcessW(NULL,
                                 (wchar_t*)(void*)wide.data,
                                 NULL,
                                 NULL,
                                 TRUE,
                                 CREATE_UNICODE_ENVIRONMENT,
                                 block.data,
                                 (_run->work == NULL)
                                     ? NULL
                                     : (const wchar_t*)(void*)work.data,
                                 &startup,
                                 &process);
    }

    // the files are the program's now, or no one's
    if (input != INVALID_HANDLE_VALUE)
    {
        CloseHandle(input);
    }

    // its standard output, the same
    if (output != INVALID_HANDLE_VALUE)
    {
        CloseHandle(output);
    }

    // its standard error, the same
    if (error != INVALID_HANDLE_VALUE)
    {
        CloseHandle(error);
    }

    d_tests_bitwisedom_text_free(&line);
    d_tests_bitwisedom_text_free(&wide);
    d_tests_bitwisedom_text_free(&block);
    d_tests_bitwisedom_text_free(&work);

    // not started: no status
    if (!started)
    {
        return -1;
    }

    // its end, and how it ended
    DWORD code = 0u;

    WaitForSingleObject(process.hProcess,
                        INFINITE);
    GetExitCodeProcess(process.hProcess,
                       &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    *_status = (int)code;

    return 0;
}

#else

/**
 * @brief In the child, between fork and exec: its files, its directory and
 *        its environment, then the program; never returns.
 *
 * @param[in] _run    the program.
 * @param[in] _words  its words, its emulator's first, then a NULL.
 *
 * Anything that fails ends the child with 127, as a shell ends one whose
 * program it could not start.
 */
static
void
d_internal_bitwisedom_become(
    const struct dj_tests_bitwisedom_run* _run,
    const char* const*                    _words
)
{
    const int input  =
        d_file_open((_run->input == NULL) ? "/dev/null" : _run->input,
                    O_RDONLY);
    const int output = d_file_open(_run->output,
                                   O_WRONLY | O_CREAT | O_TRUNC,
                                   0644);
    const int error  = d_file_open(_run->error,
                                   O_WRONLY | O_CREAT | O_TRUNC,
                                   0644);

    // the three streams, then the directory
    if ( (input < 0)                          ||
         (output < 0)                         ||
         (error < 0)                          ||
         (d_file_dup2_fd(input,
                         STDIN_FILENO) < 0)   ||
         (d_file_dup2_fd(output,
                         STDOUT_FILENO) < 0)  ||
         (d_file_dup2_fd(error,
                         STDERR_FILENO) < 0)  ||
         ( (_run->work != NULL) &&
           (d_dir_set_current(_run->work) != 0) ) )
    {
        _exit(127);
    }

    // the variables unset
    for (size_t at = 0u;
         at < d_internal_bitwisedom_list_count(_run->unset);
         ++at)
    {
        (void)unsetenv(_run->unset[at]);
    }

    // the variables set, each name copied out of its NAME=VALUE
    for (size_t at = 0u; at < d_internal_bitwisedom_list_count(_run->set); ++at)
    {
        const char* const setting = _run->set[at];
        const char* const equals  = strchr(setting,
                                           '=');

        char name[D_TESTS_BITWISEDOM_NAME_MAX] = {0};

        // no name, or one too long: passed over
        if ( (equals == NULL) ||
             ((size_t)(equals - setting) >= sizeof(name)) )
        {
            continue;
        }

        memcpy(name,
               setting,
               (size_t)(equals - setting));
        (void)setenv(name,
                     equals + 1,
                     1);
    }

    execvp(_words[0],
           (char* const*)_words);

    // not started: the log says why
    const int failed      = errno;
    char      reason[128] = {0};

    (void)d_strerror_r(failed,
                       reason,
                       sizeof(reason));
    (void)fprintf(stderr,
                  "cannot start %s: %s\n",
                  _words[0],
                  reason);
    _exit(127);

    return;
}

/**
 * @brief Starts a program by fork and execvp, and waits for it.
 *
 * @param[in]  _run     the program.
 * @param[in]  _words   its words, its emulator's first, then a NULL.
 * @param[out] _status  receives its exit status, as d_tests_bitwisedom_run
 *                      says it.
 * @return 0 when it ran; -1 when it could not be started or waited for.
 */
static
int
d_internal_bitwisedom_start(
    const struct dj_tests_bitwisedom_run* _run,
    const char* const*                    _words,
    int*                                  _status
)
{
    int raw = 0;

    // nothing of this process's buffers written twice
    fflush(NULL);

    const pid_t child = fork();

    // no child: the program not started
    if (child < 0)
    {
        return -1;
    }

    // the child: it becomes the program, and leaves only by _exit
    if (child == 0)
    {
        d_internal_bitwisedom_become(_run,
                                     _words);
    }

    // its end, waited for through signals
    while (waitpid(child,
                   &raw,
                   0) < 0)
    {
        // cut short by a signal: waited for again; any other error stops
        if (errno != EINTR)
        {
            return -1;
        }
    }

    // a code, or a signal
    if (WIFEXITED(raw))
    {
        *_status = WEXITSTATUS(raw);
    }
    else if (WIFSIGNALED(raw))
    {
        *_status = 128 + WTERMSIG(raw);
    }
    else
    {
        *_status = -1;
    }

    return 0;
}

#endif  // D_ENV_IS_OS_WINDOWS

/*
d_tests_bitwisedom_run
  The words are made first; the system's start does the rest.
*/
int
d_tests_bitwisedom_run(
    const struct dj_tests_bitwisedom_run* _run,
    int*                                  _status
)
{
    struct dj_tests_bitwisedom_text storage = {0};
    int                             result  = -1;

    const char* words[D_TESTS_BITWISEDOM_WORDS_MAX + 1u] = {0};

    // started only with its words made
    if (d_internal_bitwisedom_words(_run,
                                    &storage,
                                    words))
    {
        result = d_internal_bitwisedom_start(_run,
                                             words,
                                             _status);
    }

    d_tests_bitwisedom_text_free(&storage);

    return result;
}

/*
d_tests_bitwisedom_ran
  The command line is noted as its words joined by spaces, unquoted: for a
reader, not for a shell.
*/
bool
d_tests_bitwisedom_ran(
    const char*        _what,
    const char*        _prefix,
    const char* const* _argv,
    const char*        _work,
    const char*        _log
)
{
    struct dj_tests_bitwisedom_run  run     = {0};
    struct dj_tests_bitwisedom_text command = {0};
    int                             status  = -1;
    size_t                          size    = 0u;

    run.prefix = _prefix;
    run.argv   = _argv;
    run.work   = _work;
    run.output = _log;
    run.error  = _log;

    const int  started = d_tests_bitwisedom_run(&run,
                                                &status);
    const bool held    = ( (started == 0) &&
                           (status == 0) );

    (void)d_test_suite_require(held,
                               _what,
                               __FILE__,
                               __LINE__);

    // what it wrote, and how it was run, for a failure
    if (!held)
    {
        char* const written = (char*)d_file_read_all(_log,
                                                     &size);
        bool        made    = true;

        // the emulator's words, then the program's, a space between
        if ( (_prefix != NULL) &&
             (_prefix[0] != '\0') )
        {
            made = d_tests_bitwisedom_text_add(&command,
                                               _prefix,
                                               strlen(_prefix));
        }

        // each of the program's words, a space before it
        for (size_t at = 0u;
             ( (made) &&
               (_argv[at] != NULL) );
             ++at)
        {
            made = ( (d_tests_bitwisedom_text_add(&command,
                                                  " ",
                                                  (command.length > 0u)
                                                      ? 1u
                                                      : 0u)) &&
                     (d_tests_bitwisedom_text_add(&command,
                                                  _argv[at],
                                                  strlen(_argv[at]))) );
        }

        (void)d_test_suite_note_current("%s\n%s, status %d; it wrote:\n%s",
                                        ( (made) &&
                                          (command.data != NULL) )
                                            ? command.data
                                            : "",
                                        (started == 0)
                                            ? "it ran"
                                            : "it could not be started",
                                        status,
                                        (written == NULL) ? "" : written);
        D_CFG_FILE_FREE(written);
        d_tests_bitwisedom_text_free(&command);
    }

    return held;
}
