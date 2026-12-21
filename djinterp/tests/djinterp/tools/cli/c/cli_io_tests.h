/*******************************************************************************
* djinterp [tools]                                                cli_io_tests.h
*
* The suite of the command-line kit's streams and files (cli_io.c): which
* names are the standard streams; the standard sinks; whether a stream is a
* terminal, and how wide; whether text written to it should be coloured, as
* `--color`, NO_COLOR and TERM decide; reading a file whole, standard input
* among them, its bytes as they are; writing a file whole or not at all -
* a new one, one replaced with its permissions kept, one a symbolic link
* leads to, a device and a FIFO written to, a directory refused, standard
* output - and nothing left behind; and every call given nothing.
*   What the system has decides what is tested: symbolic links, FIFOs,
* devices and permission bits where the system is POSIX; the standard
* streams' redirection everywhere.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_io_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_IO_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_IO_TESTS_H 1

// std
#include <stdbool.h>                   // bool
#include <stddef.h>                    // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


/**
 * @brief Tests the standard streams.
 *
 * @note The names that are a standard stream, the two sinks, and the streams
 *       that are no terminal whatever the runner's are.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_streams(void);

/**
 * @brief Tests the colour mode.
 *
 * @note The two modes that decide alone, then what refuses `auto`: NO_COLOR
 *       with a value, TERM=dumb, a stream that is only read or none; then
 *       `auto` itself; and a mode no word names, read as `auto`. NO_COLOR is
 *       set again after, as the runner set it, and TERM put back.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_colour(void);

/**
 * @brief Tests the columns help is laid out in.
 *
 * @note Off a terminal, COLUMNS alone says, when it is a whole number from 1 to
 *       10000; on one, the terminal says, whatever COLUMNS holds. COLUMNS is
 *       put back after.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_columns(void);

/**
 * @brief Tests reading files.
 *
 * @note A file of bytes no conversion may touch, an empty one, a big one; then
 *       one that is not there and a directory, each refused with nothing given.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_reading(void);

/**
 * @brief Tests writing files.
 *
 * @note The files every system writes; the modes and links of POSIX systems;
 *       then the directory must hold what the section made and nothing else.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_writing(void);

/**
 * @brief Tests writing to a device and a FIFO.
 *
 * @note A device and a FIFO are written to, not replaced: /dev/null is still
 *       the null device after, the FIFO still a FIFO, and its reader has the
 *       bytes. Where the system has neither, there is nothing to write.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_special(void);

/**
 * @brief Tests `-` as a standard stream.
 *
 * @note `-` read is standard input, to its end, its bytes as they are; `-`
 *       written is standard output, through the kit's sink, its bytes as they
 *       are - an LF never a CRLF (R18).
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_standard(void);

/**
 * @brief Tests every call given nothing.
 *
 * @note EINVAL for every pointer the calls need and were not given; nothing
 *       freed, nothing standard.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_io_nulls(void);

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  dj_tests_cli_io[];
extern const struct dj_test_block_spec dj_tests_cli_io_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_IO_TESTS_H
