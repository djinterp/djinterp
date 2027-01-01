/*******************************************************************************
* djinterp [tools]                                                cli_io_tests.c
*
* The suite of the command-line kit's streams and files, declared in
* cli_io_tests.h.
*   The file sections work in a scratch directory of their own, which is the
* working directory while they run (arg_tests_files.h); what the kit makes
* there that the scratch directory did not is removed by the section. A
* standard stream is redirected for a moment (d_tests_cli_redirect), so
* that what the kit reads from standard input and writes to standard
* output is a file the section reads.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_io_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./cli_io_tests.h"  // corresponding header
// std
#include <errno.h>    // EINVAL, EISDIR, ELOOP, ENOENT
#include <fcntl.h>    // O_RDWR, O_NONBLOCK
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // remove
#include <stdlib.h>   // malloc, free
#include <string.h>   // memcmp, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_open
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_fd
#include "../../../../../inc/djinterp/tools/cli/c/cli_io.h"  // the kit's streams and files
#include "../../../modules/parse/c/cli/arg_parser/arg_tests_files.h"  // scratch directories
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs
#include "./cli_tests_support.h"  // checks, the environment

#if (D_TESTS_ARG_FILES_POSIX == 1)
    #include <dirent.h>     // opendir, readdir, closedir
    #include <sys/stat.h>   // stat, lstat, umask, S_IS*
#endif


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_TESTS_CLI_IO_BIG
//   constant: the size of the file the round trips write, past every buffer
// the kit or the runtime keeps.
#define D_TESTS_CLI_IO_BIG     (1024u * 1024u + 7u)

// dj_internal_bytes
//   constant: text a file holds that no conversion may touch: a NUL, a CR
// before an LF, a lone CR, a byte that is no UTF-8, and UTF-8 that is.
static const char dj_internal_bytes[] = "a\0b\r\nc\rd\xff" "e\xc3\xa9\n";

/**
 * @brief Makes the bytes of the big round trip: every byte value, over and
 *        over, so that a byte moved or converted shows.
 *
 * @return the bytes, D_TESTS_CLI_IO_BIG of them, to be freed with free;
 *         NULL when there is no room.
 */
static
char*
d_internal_cli_io_big(void)
{
    char* const bytes = (char*)malloc(D_TESTS_CLI_IO_BIG);

    // each byte a pattern of its index
    for (size_t index = 0u;
         ( (bytes != NULL) &&
           (index < D_TESTS_CLI_IO_BIG) );
         ++index)
    {
        bytes[index] = (char)(unsigned char)((index * 7u) & 0xFFu);
    }

    return bytes;
}


//==============================================================================
// 1.  STREAMS
//==============================================================================

/*
d_tests_cli_io_streams
  The names that are a standard stream, the two sinks, and the streams that are
no terminal whatever the runner's are.
  Tests the following:
  - S01: only `-` is a standard stream
  - S02: the sinks of standard output and error
  - S03: no terminal past the standard streams
*/
bool
d_tests_cli_io_streams(void)
{
    const struct dj_pack_sink out  = d_cli_sink_output();
    const struct dj_pack_sink err  = d_cli_sink_error();
    bool                      held = true;

    held = ( (D_TESTS_CLI_CHECK(( (d_cli_is_standard("-"))    &&
                                  (!d_cli_is_standard("--"))  &&
                                  (!d_cli_is_standard(""))    &&
                                  (!d_cli_is_standard("-x"))  &&
                                  (!d_cli_is_standard(" -"))  &&
                                  (!d_cli_is_standard("./-")) ),
                                "S01",
                                "only `-` is a standard stream")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(( (out.write != NULL)    &&
                                  (err.write != NULL)    &&
                                  (out.context == NULL)  &&
                                  (err.context != NULL) ),
                                "S02",
                                "the sinks of standard output and error")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(( (!d_cli_is_terminal(-1))  &&
                                  (!d_cli_is_terminal(3))   &&
                                  (!d_cli_is_terminal(99)) ),
                                "S03",
                                "no terminal past the standard streams")) &&
             (held) );

    return held;
}


//==============================================================================
// 2.  COLOUR
//==============================================================================

/**
 * @brief Sets NO_COLOR and TERM, each to a value or unset, and says whether
 *        a stream in a mode should be coloured then.
 *
 * @param[in] _no_colour  NO_COLOR's value, or NULL to unset it.
 * @param[in] _terminal   TERM's value, or NULL to unset it.
 * @param[in] _stream     the stream.
 * @param[in] _mode       the dj_cli_colour mode.
 * @return d_cli_colour_wanted's answer.
 */
static
bool
d_internal_cli_io_wanted(
    const char* _no_colour,
    const char* _terminal,
    int         _stream,
    int         _mode
)
{
    (void)d_tests_cli_setenv("NO_COLOR",
                             _no_colour);
    (void)d_tests_cli_setenv("TERM",
                             _terminal);

    return d_cli_colour_wanted(_stream,
                               _mode);
}

/**
 * @brief `auto` where nothing refuses colour: yes for a terminal that takes
 *        sequences, and nothing else - which is what the runner's own
 *        streams decide.
 *
 * @return whether every check held.
 */
static
bool
d_internal_cli_io_colour_auto(void)
{
    const bool out = d_internal_cli_io_wanted(NULL,
                                              "xterm",
                                              (int)D_CLI_STREAM_OUTPUT,
                                              (int)D_CLI_COLOUR_AUTO);
    const bool err = d_internal_cli_io_wanted(NULL,
                                              "xterm",
                                              (int)D_CLI_STREAM_ERROR,
                                              (int)D_CLI_COLOUR_AUTO);

#if (D_INTERNAL_CLI_COLOUR == 1)
    return D_TESTS_CLI_CHECK(
               ( ( (!out) ||
                   (d_cli_is_terminal((int)D_CLI_STREAM_OUTPUT)) ) &&
                 ( (!err) ||
                   (d_cli_is_terminal((int)D_CLI_STREAM_ERROR)) ) ),
               "C04",
               "auto colours a terminal, and nothing else");
#else
    return D_TESTS_CLI_CHECK(( (!out) &&
                               (!err) ),
                             "C04",
                             "nothing is coloured without colour");
#endif
}

/**
 * @brief No colour for standard input, nor for a stream that is none; and
 *        a mode no word names is read as `auto`.
 *
 * @return whether every check held.
 */
static
bool
d_internal_cli_io_colour_odd(void)
{
    return D_TESTS_CLI_CHECK(
               ( (!d_internal_cli_io_wanted(NULL,
                                            "xterm",
                                            (int)D_CLI_STREAM_INPUT,
                                            (int)D_CLI_COLOUR_AUTO))  &&
                 (!d_internal_cli_io_wanted(NULL,
                                            "xterm",
                                            7,
                                            (int)D_CLI_COLOUR_AUTO))  &&
                 (d_internal_cli_io_wanted(NULL,
                                           "xterm",
                                           (int)D_CLI_STREAM_ERROR,
                                           9) ==
                  d_internal_cli_io_wanted(NULL,
                                           "xterm",
                                           (int)D_CLI_STREAM_ERROR,
                                           (int)D_CLI_COLOUR_AUTO)) ),
               "C03",
               "no colour for input or no stream; a mode no word names is "
               "auto");
}

/*
d_tests_cli_io_colour
  The two modes that decide alone, then what refuses `auto`: NO_COLOR with a
value, TERM=dumb, a stream that is only read or none; then `auto` itself; and a
mode no word names, read as `auto`. NO_COLOR is set again after, as the runner
set it, and TERM put back.
  Tests the following:
  - C01: always and never, whatever else holds
  - sets NO_COLOR and TERM, each to a value or unset, and says whether a stream
    in a mode should be coloured then
  - C02: NO_COLOR and TERM=dumb refuse auto
  - no colour for standard input, nor for a stream that is none; and a mode no
    word names is read as `auto`
  - `auto` where nothing refuses colour: yes for a terminal that takes
    sequences, and nothing else - which is what the runner's own streams decide
*/
bool
d_tests_cli_io_colour(void)
{
    char       saved[256] = {0};
    const bool had        = (d_getenv_copy("TERM",
                                           saved,
                                           sizeof(saved),
                                           NULL) == 0);
    bool       held       = true;
    const bool on         = (D_INTERNAL_CLI_COLOUR == 1);

    held = ( (D_TESTS_CLI_CHECK(
                ( (d_internal_cli_io_wanted("1",
                                            "xterm",
                                            (int)D_CLI_STREAM_ERROR,
                                            (int)D_CLI_COLOUR_ALWAYS) == on)  &&
                  (d_internal_cli_io_wanted(NULL,
                                            "dumb",
                                            (int)D_CLI_STREAM_OUTPUT,
                                            (int)D_CLI_COLOUR_ALWAYS) == on)  &&
                  (!d_internal_cli_io_wanted(NULL,
                                             "xterm",
                                             (int)D_CLI_STREAM_ERROR,
                                             (int)D_CLI_COLOUR_NEVER)) ),
                "C01",
                "always and never, whatever else holds")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(
                ( (!d_internal_cli_io_wanted("1",
                                             "xterm",
                                             (int)D_CLI_STREAM_ERROR,
                                             (int)D_CLI_COLOUR_AUTO))  &&
                  (!d_internal_cli_io_wanted("",
                                             "dumb",
                                             (int)D_CLI_STREAM_ERROR,
                                             (int)D_CLI_COLOUR_AUTO))  &&
                  (!d_internal_cli_io_wanted(NULL,
                                             "dumb",
                                             (int)D_CLI_STREAM_OUTPUT,
                                             (int)D_CLI_COLOUR_AUTO)) ),
                "C02",
                "NO_COLOR and TERM=dumb refuse auto")) &&
             (held) );
    held = ( (d_internal_cli_io_colour_odd()) &&
             (held) );
    held = ( (d_internal_cli_io_colour_auto()) &&
             (held) );

    (void)d_tests_cli_setenv("NO_COLOR",
                             "1");
    (void)d_tests_cli_setenv("TERM",
                             (had) ? saved : NULL);

    return held;
}


//==============================================================================
// 3.  COLUMNS
//==============================================================================

/**
 * @brief Sets COLUMNS and says how wide the kit then says the terminal is.
 *
 * @param[in] _columns  COLUMNS's value, or NULL to unset it.
 * @return d_cli_terminal_columns's answer.
 */
static
size_t
d_internal_cli_io_columns_with(
    const char* _columns
)
{
    (void)d_tests_cli_setenv("COLUMNS",
                             _columns);

    return d_cli_terminal_columns();
}

/*
d_tests_cli_io_columns
  Off a terminal, COLUMNS alone says, when it is a whole number from 1 to 10000;
on one, the terminal says, whatever COLUMNS holds. COLUMNS is put back after.
  Tests the following:
  - T01: a terminal says how wide it is
  - sets COLUMNS and says how wide the kit then says the terminal is
  - T01: COLUMNS, when it is a whole number from 1 to 10000
*/
bool
d_tests_cli_io_columns(void)
{
    char       saved[64] = {0};
    const bool had       = (d_getenv_copy("COLUMNS",
                                          saved,
                                          sizeof(saved),
                                          NULL) == 0);
    bool       held      = true;

    // a terminal answers for itself
    if (d_cli_is_terminal((int)D_CLI_STREAM_OUTPUT))
    {
        held = D_TESTS_CLI_CHECK(d_internal_cli_io_columns_with("abc") > 0u,
                                 "T01",
                                 "a terminal says how wide it is");
    }
    else
    {
        held = D_TESTS_CLI_CHECK(
                   ( (d_internal_cli_io_columns_with("120") == 120u)      &&
                     (d_internal_cli_io_columns_with("1") == 1u)          &&
                     (d_internal_cli_io_columns_with("10000") == 10000u)  &&
                     (d_internal_cli_io_columns_with("10001") == 0u)      &&
                     (d_internal_cli_io_columns_with("0") == 0u)          &&
                     (d_internal_cli_io_columns_with("-80") == 0u)        &&
                     (d_internal_cli_io_columns_with("80x") == 0u)        &&
                     (d_internal_cli_io_columns_with("abc") == 0u)        &&
                     (d_internal_cli_io_columns_with("") == 0u)           &&
                     (d_internal_cli_io_columns_with(NULL) == 0u) ),
                   "T01",
                   "COLUMNS, when it is a whole number from 1 to 10000");
    }

    (void)d_tests_cli_setenv("COLUMNS",
                             (had) ? saved : NULL);

    return held;
}


//==============================================================================
// 4.  READING
//==============================================================================

/**
 * @brief Reads a file with the kit and checks it came to the bytes given,
 *        a NUL after them; and frees what was read.
 *
 * @param[in] _tag     the case's tag.
 * @param[in] _name    the file's name.
 * @param[in] _bytes   what it holds.
 * @param[in] _length  how many.
 * @return whether it did.
 */
static
bool
d_internal_cli_io_read_back(
    const char* _tag,
    const char* _name,
    const char* _bytes,
    size_t      _length
)
{
    char*      data   = NULL;
    size_t     length = 99u;
    const int  status = d_cli_read_file(_name,
                                        &data,
                                        &length);
    const bool held   = ( (status == 0)               &&
                          (data != NULL)              &&
                          (length == _length)         &&
                          ( (_length == 0u) ||
                            (memcmp(data,
                                    _bytes,
                                    _length) == 0) )  &&
                          (data[length] == '\0') );

    d_cli_free(data);

    return D_TESTS_CLI_CHECK(held,
                             _tag,
                             "the file read whole, its bytes as they are, "
                             "and a NUL after them");
}

/**
 * @brief Makes the files the reading section reads: bytes no conversion
 *        may touch, an empty file, a big one, and a directory.
 *
 * @param[in,out] _files  the scratch directory.
 * @param[in]     _big    the big file's bytes.
 * @return whether everything was made.
 */
static
bool
d_internal_cli_io_to_read(
    struct dj_tests_arg_files* _files,
    const char*                _big
)
{
    return ( (d_tests_arg_files_file(_files,
                                     "empty.txt",
                                     ""))                              &&
             (d_tests_arg_files_folder(_files,
                                       "dir"))                         &&
             (d_tests_cli_file_write("bytes.bin",
                                     dj_internal_bytes,
                                     sizeof(dj_internal_bytes) - 1u))  &&
             (d_tests_cli_file_write("big.bin",
                                     _big,
                                     D_TESTS_CLI_IO_BIG)) );
}

/*
d_tests_cli_io_reading
  A file of bytes no conversion may touch, an empty one, a big one; then one
that is not there and a directory, each refused with nothing given.
  Tests the following:
  - makes the bytes of the big round trip: every byte value, over and over, so
    that a byte moved or converted shows
  - R01: the scratch directory could not be made
  - R01: the files to read could not be made
  - makes the files the reading section reads: bytes no conversion may touch, an
    empty file, a big one, and a directory
  - reads a file with the kit and checks it came to the bytes given, a NUL after
    them; and frees what was read
  - R04: a file that is not there: ENOENT
  - R05: a directory: EISDIR
*/
bool
d_tests_cli_io_reading(void)
{
    struct dj_tests_arg_files files = {0};
    char* const               big   = d_internal_cli_io_big();
    char*                     data  = (char*)&files;
    bool                      held  = ( (big != NULL) &&
                                        (d_tests_arg_files_enter(&files)) );

    // a scratch directory to read in
    if (!D_TESTS_CLI_CHECK(held,
                           "R01",
                           "the scratch directory could not be made"))
    {
        free(big);

        return false;
    }

    held = ( (D_TESTS_CLI_CHECK(d_internal_cli_io_to_read(&files,
                                                          big),
                                "R01",
                                "the files to read could not be made")) &&
             (d_internal_cli_io_read_back("R01",
                                          "bytes.bin",
                                          dj_internal_bytes,
                                          sizeof(dj_internal_bytes) - 1u)) );
    held = ( (d_internal_cli_io_read_back("R02",
                                          "empty.txt",
                                          "",
                                          0u)) &&
             (held) );
    held = ( (d_internal_cli_io_read_back("R03",
                                          "big.bin",
                                          big,
                                          D_TESTS_CLI_IO_BIG)) &&
             (held) );

    size_t size = 99u;
    held = ( (D_TESTS_CLI_CHECK(( (d_cli_read_file("missing.txt",
                                                   &data,
                                                   &size) == ENOENT)  &&
                                  (data == NULL)                      &&
                                  (size == 0u) ),
                                "R04",
                                "a file that is not there: ENOENT")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(( (d_cli_read_file("dir",
                                                   &data,
                                                   &size) == EISDIR)  &&
                                  (data == NULL)                      &&
                                  (size == 0u) ),
                                "R05",
                                "a directory: EISDIR")) &&
             (held) );

    (void)remove("bytes.bin");
    (void)remove("big.bin");
    d_tests_arg_files_leave(&files);
    free(big);

    return held;
}


//==============================================================================
// 5.  WRITING
//==============================================================================

#if (D_TESTS_ARG_FILES_POSIX == 1)

/**
 * @brief A file's permission bits.
 *
 * @param[in] _name  the file's name.
 * @return the bits, or 0 when it has no status.
 */
static
unsigned int
d_internal_cli_io_mode(
    const char* _name
)
{
    struct stat status = {0};

    return (stat(_name,
                 &status) == 0)
           ? ((unsigned int)status.st_mode & 07777u)
           : 0u;
}

/**
 * @brief Whether the working directory holds exactly the names given: what
 *        a write made beside a file - its replacement - is gone.
 *
 * @param[in] _names  the names, NULL after the last.
 * @return `true` if it holds those and nothing else.
 */
static
bool
d_internal_cli_io_only(
    const char* const* _names
)
{
    DIR* const directory = opendir(".");
    size_t     wanted    = 0u;

    // the names, counted
    while (_names[wanted] != NULL)
    {
        ++wanted;
    }

    size_t found = 0u;
    bool   only  = (directory != NULL);

    // each entry of the directory
    for (struct dirent* each = (only) ? readdir(directory) : NULL;
         each != NULL;
         each = readdir(directory))
    {
        bool known = ( (strcmp(each->d_name,
                               ".") == 0) ||
                       (strcmp(each->d_name,
                               "..") == 0) );

        // one of the names, or not
        for (size_t index = 0u;
             ( (!known) &&
               (index < wanted) );
             ++index)
        {
            known = (strcmp(each->d_name,
                            _names[index]) == 0);
            found += (known) ? 1u : 0u;
        }

        only = ( (only) &&
                 (known) );
    }

    // a directory opened: closed
    if (directory != NULL)
    {
        (void)closedir(directory);
    }

    return ( (only) &&
             (found == wanted) );
}

/**
 * @brief Sets the process's file mode mask: umask, which POSIX's file API
 *        has and no other system's does, so filesys has no portable form of
 *        it. Where filesys finds no POSIX API, the mask is left as it is.
 *
 * @param[in] _mask  the mask to set.
 * @return the mask it replaced; `_mask` where none was set.
 */
static
mode_t
d_internal_cli_io_umask(
    mode_t _mask
)
{
#if D_CFG_IS_ON(D_CFG_FILE_HAS_POSIX)
    return umask(_mask);
#else
    return _mask;
#endif
}

/**
 * @brief The permission bits a write gives: a new file's under the umask;
 *        a replaced file's own, whatever they were, but its set-user-ID bit,
 *        which a rewritten file does not keep.
 *
 * @param[in,out] _files  the scratch directory.
 * @return whether every check held.
 */
static
bool
d_internal_cli_io_modes(
    struct dj_tests_arg_files* _files
)
{
    const mode_t mask = d_internal_cli_io_umask(022);
    bool         held = ( (d_tests_arg_files_file(_files,
                                                  "private.txt",
                                                  "old"))  &&
                          (d_tests_arg_files_mode(_files,
                                                  "private.txt",
                                                  0600u))  &&
                          (d_tests_arg_files_file(_files,
                                                  "tool.sh",
                                                  "old"))  &&
                          (d_tests_arg_files_mode(_files,
                                                  "tool.sh",
                                                  0755u))  &&
                          (d_tests_arg_files_file(_files,
                                                  "owner.sh",
                                                  "old"))  &&
                          (d_tests_arg_files_mode(_files,
                                                  "owner.sh",
                                                  04755u)) );

    held =
        ( (D_TESTS_CLI_CHECK(held,
                             "W03",
                             "the files to replace could not be made")) &&
          (D_TESTS_CLI_CHECK(
               ( (d_cli_write_file("fresh.txt",
                                   "x",
                                   1u) == 0)                       &&
                 (d_internal_cli_io_mode("fresh.txt") == 0644u)    &&
                 (d_cli_write_file("private.txt",
                                   "new",
                                   3u) == 0)                       &&
                 (d_internal_cli_io_mode("private.txt") == 0600u)  &&
                 (d_cli_write_file("tool.sh",
                                   "new",
                                   3u) == 0)                       &&
                 (d_internal_cli_io_mode("tool.sh") == 0755u)      &&
                 (d_cli_write_file("owner.sh",
                                   "new",
                                   3u) == 0)                       &&
                 (d_internal_cli_io_mode("owner.sh") == 0755u) ),
               "W03",
               "a new file's mode under the umask; a replaced file's kept")) );

    (void)remove("fresh.txt");
    (void)d_internal_cli_io_umask(mask);

    return held;
}

/**
 * @brief Writing through symbolic links: the file a link leads to is
 *        replaced and the link kept; a link that leads nowhere is replaced
 *        as a file would be; a link that cannot be followed - round a loop
 *        - fails the write, and is kept.
 *
 * @param[in,out] _files  the scratch directory.
 * @return whether every check held.
 */
static
bool
d_internal_cli_io_links(
    struct dj_tests_arg_files* _files
)
{
    struct stat status = {0};
    bool        held   = ( (d_tests_arg_files_file(_files,
                                                   "target.txt",
                                                   "old"))          &&
                           (d_tests_arg_files_link(_files,
                                                   "link.txt",
                                                   "target.txt"))   &&
                           (d_tests_arg_files_link(_files,
                                                   "dangling.txt",
                                                   "nowhere.txt"))  &&
                           (d_tests_arg_files_link(_files,
                                                   "loop.txt",
                                                   "loop.txt")) );

    held = ( (D_TESTS_CLI_CHECK(held,
                                "W04",
                                "the links could not be made")) &&
             (D_TESTS_CLI_CHECK(( (d_cli_write_file("link.txt",
                                                    "through",
                                                    7u) == 0)   &&
                                  (d_tests_cli_file_holds("target.txt",
                                                          "through",
                                                          7u))  &&
                                  (lstat("link.txt",
                                         &status) == 0)         &&
                                  (S_ISLNK(status.st_mode)) ),
                                "W04",
                                "a link's file replaced, and the link kept")) );
    held = ( (D_TESTS_CLI_CHECK(( (d_cli_write_file("dangling.txt",
                                                    "file",
                                                    4u) == 0)  &&
                                  (lstat("dangling.txt",
                                         &status) == 0)        &&
                                  (S_ISREG(status.st_mode))    &&
                                  (d_tests_cli_file_holds("dangling.txt",
                                                          "file",
                                                          4u)) ),
                                "W05",
                                "a link that leads nowhere replaced by a "
                                "file")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(( (d_cli_write_file("loop.txt",
                                                    "x",
                                                    1u) == ELOOP)  &&
                                  (lstat("loop.txt",
                                         &status) == 0)            &&
                                  (S_ISLNK(status.st_mode)) ),
                                "W08",
                                "a link round a loop refused, and kept")) &&
             (held) );

    return held;
}

#endif  // D_TESTS_ARG_FILES_POSIX

/**
 * @brief Writing files on every system: a new one, one replaced, an empty
 *        one, a big one; a directory and a missing directory refused, with
 *        nothing made.
 *
 * @param[in,out] _files  the scratch directory.
 * @param[in]     _big    the big round trip's bytes.
 * @return whether every check held.
 */
static
bool
d_internal_cli_io_files(
    struct dj_tests_arg_files* _files,
    const char*                _big
)
{
    bool held = ( (d_tests_arg_files_file(_files,
                                          "old.txt",
                                          "the old text, longer")) &&
                  (d_tests_arg_files_folder(_files,
                                            "dir")) );

    held = ( (D_TESTS_CLI_CHECK(held,
                                "W01",
                                "the files to write over could not be made")) &&
             (D_TESTS_CLI_CHECK(
                  ( (d_cli_write_file("new.bin",
                                      dj_internal_bytes,
                                      sizeof(dj_internal_bytes) - 1u) == 0) &&
                    (d_tests_cli_file_holds("new.bin",
                                            dj_internal_bytes,
                                            sizeof(dj_internal_bytes) - 1u)) ),
                  "W01",
                  "a new file, its bytes as they are")) );
    held = ( (D_TESTS_CLI_CHECK(
                  ( (d_cli_write_file("old.txt",
                                      "new",
                                      3u) == 0)                  &&
                    (d_tests_cli_file_holds("old.txt",
                                            "new",
                                            3u))                 &&
                    (d_cli_write_file("empty.txt",
                                      NULL,
                                      0u) == 0)                  &&
                    (d_tests_cli_file_holds("empty.txt",
                                            "",
                                            0u))                 &&
                    (d_cli_write_file("big.bin",
                                      _big,
                                      D_TESTS_CLI_IO_BIG) == 0)  &&
                    (d_tests_cli_file_holds("big.bin",
                                            _big,
                                            D_TESTS_CLI_IO_BIG)) ),
                  "W02",
                  "a file replaced, an empty one, a big one")) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(( (d_cli_write_file("dir",
                                                    "x",
                                                    1u) == EISDIR) &&
                                  (d_cli_write_file("nowhere/x.txt",
                                                    "x",
                                                    1u) == ENOENT) ),
                                "W06",
                                "a directory, and a directory that is not "
                                "there, refused")) &&
             (held) );

    return held;
}

/*
d_tests_cli_io_writing
  The files every system writes; the modes and links of POSIX systems; then the
directory must hold what the section made and nothing else.
  Tests the following:
  - makes the bytes of the big round trip: every byte value, over and over, so
    that a byte moved or converted shows
  - W01: the scratch directory could not be made
  - writing files on every system: a new one, one replaced, an empty one, a big
    one; a directory and a missing directory refused, with nothing made
  - the permission bits a write gives: a new file's under the umask, a replaced
    file's own, whatever they were, but its set-user-ID bit
  - writing through symbolic links: the file a link leads to is replaced and the
    link kept; a link that leads nowhere is replaced as a file would be; a link
    that cannot be followed - round a loop - fails the write, and is kept
  - W07: nothing left beside a file written
  - whether the working directory holds exactly the names given: what a write
    made beside a file - its replacement - is gone
*/
bool
d_tests_cli_io_writing(void)
{
    struct dj_tests_arg_files files = {0};
    char* const               big   = d_internal_cli_io_big();
    bool                      held  = ( (big != NULL) &&
                                        (d_tests_arg_files_enter(&files)) );

    // a scratch directory to write in
    if (!D_TESTS_CLI_CHECK(held,
                           "W01",
                           "the scratch directory could not be made"))
    {
        free(big);

        return false;
    }

    held = d_internal_cli_io_files(&files,
                                   big);

#if (D_TESTS_ARG_FILES_POSIX == 1)
    static const char* const made[] =
    {
        "old.txt", "dir", "new.bin", "empty.txt", "big.bin",
        "private.txt", "tool.sh", "owner.sh", "target.txt", "link.txt",
        "dangling.txt", "loop.txt", NULL
    };

    held = ( (d_internal_cli_io_modes(&files)) &&
             (held) );
    held = ( (d_internal_cli_io_links(&files)) &&
             (held) );
    held = ( (D_TESTS_CLI_CHECK(d_internal_cli_io_only(made),
                                "W07",
                                "nothing left beside a file written")) &&
             (held) );
#endif

    (void)remove("new.bin");
    (void)remove("empty.txt");
    (void)remove("big.bin");
    d_tests_arg_files_leave(&files);
    free(big);

    return held;
}


//==============================================================================
// 6.  WHAT NO FILE STANDS IN FOR
//==============================================================================

#if (D_TESTS_ARG_FILES_POSIX == 1)

/**
 * @brief Writes a FIFO with a reader already on it, and reads back what was
 *        written: the FIFO written to, and still a FIFO.
 *
 * @param[in,out] _files  the scratch directory.
 * @return whether it held.
 */
static
bool
d_internal_cli_io_fifo(
    struct dj_tests_arg_files* _files
)
{
    char       got[16] = {0};
    const int  reader  = d_tests_arg_files_fifo(_files,
                                                "fifo")
                         ? d_file_open("fifo",
                                       O_RDWR | O_NONBLOCK)
                         : -1;
    const bool wrote   = ( (reader >= 0) &&
                           (d_cli_write_file("fifo",
                                             "piped",
                                             5u) == 0) );
    const long read_   = (wrote) ? (long)d_file_read_fd(reader,
                                                        got,
                                                        sizeof(got))
                                 : -1L;

    // a reader opened: closed
    if (reader >= 0)
    {
        (void)d_file_close_fd(reader);
    }

    struct stat status = {0};

    return D_TESTS_CLI_CHECK(( (read_ == 5L)          &&
                               (memcmp(got,
                                       "piped",
                                       5u) == 0)      &&
                               (lstat("fifo",
                                      &status) == 0)  &&
                               (S_ISFIFO(status.st_mode)) ),
                             "D02",
                             "a FIFO written to, and still a FIFO");
}

#endif  // D_TESTS_ARG_FILES_POSIX

#if (D_TESTS_ARG_FILES_POSIX == 1)

/*
d_tests_cli_io_special
  A device and a FIFO are written to, not replaced: /dev/null is still the null
device after, the FIFO still a FIFO, and its reader has the bytes.
  Tests the following:
  - D01: /dev/null written to, and still the null device
  - D02: the scratch directory could not be made
  - writes a FIFO with a reader already on it, and reads back what was written:
    the FIFO written to, and still a FIFO
*/
bool
d_tests_cli_io_special(void)
{
    struct dj_tests_arg_files files  = {0};
    struct stat               status = {0};
    bool                      held   =
        D_TESTS_CLI_CHECK(( (d_cli_write_file("/dev/null",
                                              "nothing",
                                              7u) == 0)  &&
                            (stat("/dev/null",
                                  &status) == 0)         &&
                            (S_ISCHR(status.st_mode)) ),
                          "D01",
                          "/dev/null written to, and still "
                          "the null device");

    // a scratch directory for the FIFO
    if (!D_TESTS_CLI_CHECK(d_tests_arg_files_enter(&files),
                           "D02",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = ( (d_internal_cli_io_fifo(&files)) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}

#else

/*
d_tests_cli_io_special
  Where the system has neither a device nor a FIFO, there is nothing to write.
  Tests the following:
  - nothing, on such a system
*/
bool
d_tests_cli_io_special(void)
{
    return true;
}

#endif  // D_TESTS_ARG_FILES_POSIX


//==============================================================================
// 7.  STANDARD STREAMS
//==============================================================================

/*
d_tests_cli_io_standard
  `-` read is standard input, to its end, its bytes as they are; `-` written is
standard output, through the kit's sink, its bytes as they are - an LF never a
CRLF (R18).
  Tests the following:
  - I01: the scratch directory could not be made
  - I01: standard input read whole, its bytes as they are
  - I02: standard output written, its bytes as they are
*/
bool
d_tests_cli_io_standard(void)
{
    struct dj_tests_arg_files files = {0};
    bool                      held  = d_tests_arg_files_enter(&files);

    // a scratch directory for the streams' files
    if (!D_TESTS_CLI_CHECK(held,
                           "I01",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = d_tests_cli_file_write("in.bin",
                                  dj_internal_bytes,
                                  sizeof(dj_internal_bytes) - 1u);

    int saved = d_tests_cli_redirect(0,
                                     "in.bin");

    char*     data   = NULL;
    size_t    length = 0u;
    const int read_  = (saved >= 0) ? d_cli_read_file("-",
                                                      &data,
                                                      &length)
                                    : -1;

    d_tests_cli_restore(0,
                        saved);
    held = D_TESTS_CLI_CHECK(( (held)                                      &&
                               (read_ == 0)                                &&
                               (length == sizeof(dj_internal_bytes) - 1u)  &&
                               (memcmp(data,
                                       dj_internal_bytes,
                                       length) == 0) ),
                             "I01",
                             "standard input read whole, its bytes as "
                             "they are");
    d_cli_free(data);

    saved = d_tests_cli_redirect(1,
                                 "out.bin");

    const int wrote =
        (saved >= 0) ? d_cli_write_file("-",
                                        dj_internal_bytes,
                                        sizeof(dj_internal_bytes) - 1u)
                     : -1;

    d_tests_cli_restore(1,
                        saved);
    held = ( (D_TESTS_CLI_CHECK(
                  ( (wrote == 0) &&
                    (d_tests_cli_file_holds("out.bin",
                                            dj_internal_bytes,
                                            sizeof(dj_internal_bytes) - 1u)) ),
                  "I02",
                  "standard output written, its bytes as they "
                  "are")) &&
             (held) );

    (void)remove("in.bin");
    (void)remove("out.bin");
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 8.  NULLS
//==============================================================================

/*
d_tests_cli_io_nulls
  EINVAL for every pointer the calls need and were not given; nothing freed,
nothing standard.
  Tests the following:
  - N01: EINVAL for what the calls were not given
*/
bool
d_tests_cli_io_nulls(void)
{
    d_cli_free(NULL);

    char*  data   = NULL;
    size_t length = 0u;

    return D_TESTS_CLI_CHECK(( (d_cli_read_file(NULL,
                                                &data,
                                                &length) == EINVAL)  &&
                               (d_cli_read_file("x",
                                                NULL,
                                                &length) == EINVAL)  &&
                               (d_cli_read_file("x",
                                                &data,
                                                NULL) == EINVAL)     &&
                               (d_cli_write_file(NULL,
                                                 "x",
                                                 1u) == EINVAL)      &&
                               (d_cli_write_file("x",
                                                 NULL,
                                                 1u) == EINVAL)      &&
                               (!d_cli_is_standard(NULL)) ),
                             "N01",
                             "EINVAL for what the calls were not given");
}


//==============================================================================
// THE SUITE
//==============================================================================

// dj_tests_cli_io
//   constant: the suite's sections, in the order they run.
const struct dj_test_case_spec dj_tests_cli_io[] =
{
    { "cli_io_streams",
      "the standard streams' names, the two sinks, no terminal",
      d_tests_cli_io_streams, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_colour",
      "colour's modes, and what refuses auto",
      d_tests_cli_io_colour, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_columns",
      "COLUMNS off a terminal, the terminal's width on one",
      d_tests_cli_io_columns, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_reading",
      "files read byte for byte; missing ones refused",
      d_tests_cli_io_reading, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_writing",
      "files written, POSIX modes and links kept",
      d_tests_cli_io_writing, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_special",
      "a device and a FIFO written to, not replaced",
      d_tests_cli_io_special, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_standard",
      "`-` as standard input and output, bytes as they are",
      d_tests_cli_io_standard, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_io_nulls",
      "EINVAL for every pointer not given",
      d_tests_cli_io_nulls, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_tests_cli_io_block
//   constant: dj_tests_cli_io as a block of the C face's spec form.
const struct dj_test_block_spec dj_tests_cli_io_block =
{
    "io",
    "the streams and files the kit reads and writes (cli_io.c)",
    dj_tests_cli_io,
    sizeof(dj_tests_cli_io) / sizeof(dj_tests_cli_io[0]),
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};
