/*******************************************************************************
* djinterp [wasm]                                                   probe_file.c
*
* What a module alone can answer of files, sorting and errors. With the host
* holding one file, named by D_WASM_CHECK_FILE (main): qsort keeps equal
* elements in order and sorts a large array; nothing can be written (a mode
* that writes, remove, rename and tmpfile get EROFS; a write to a file
* stream EBADF); standard output cannot seek (ESPIPE) or be read (EBADF);
* freopen gets ENOSYS; strerror says ENOENT and an unknown number. With a
* host that holds no files (the export d_probe_file_none): fopen gets
* ENOSYS. A line per check, then 0 when all held.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_file.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <errno.h>   // errno and its names
#include <stdio.h>   // the streams and files
#include <stdlib.h>  // qsort, getenv
#include <string.h>  // strcmp, strerror


static int g_failed = 0;

/**
 * @brief Prints one check's result, and counts it if it failed.
 *
 * @param[in] _what  what was checked.
 * @param[in] _held  nonzero when it held.
 */
static
void
d_probe_file_check(
    const char* _what,
    int         _held
)
{
    printf("%s %s\n",
           _held ? "held:  " : "FAILED:",
           _what);
    g_failed += _held ? 0 : 1;

    return;
}

/**
 * @brief qsort's comparison by the key, the first of two unsigned.
 *
 * @param[in] _a  the first pair.
 * @param[in] _b  the second.
 * @return less than, equal to or greater than 0, as the first key is below, at
 *         or above the second.
 *
 * By the first of two unsigned, the key, alone.
 */
static
int
d_probe_file_by_key(
    const void* _a,
    const void* _b
)
{
    const unsigned a = ((const unsigned*)_a)[0];
    const unsigned b = ((const unsigned*)_b)[0];

    return (a > b) - (a < b);
}

static
void
d_probe_file_sorting(void)
{
    static unsigned records[20000][2];
    unsigned        state  = 7u;
    int             stable = 1;
    int             sorted = 1;

    // few keys, many of each: the second field is the place each began in
    for (unsigned i = 0; i < 20000u; ++i)
    {
        state         = state * 1103515245u + 12345u;
        records[i][0] = (state >> 16) % 17u;
        records[i][1] = i;
    }

    qsort(records,
          20000u,
          sizeof(records[0]),
          d_probe_file_by_key);

    for (unsigned i = 1; i < 20000u; ++i)
    {
        sorted = sorted && (records[i - 1][0] <= records[i][0]);
        stable = stable && ( (records[i - 1][0] != records[i][0]) ||
                             (records[i - 1][1] < records[i][1]) );
    }

    d_probe_file_check("qsort sorts 20,000 elements",
                       sorted);
    d_probe_file_check("qsort keeps equal elements in their order",
                       stable);

    return;
}

int
main(void)
{
    const char* name = getenv("D_WASM_CHECK_FILE");
    FILE*       file = (name != NULL) ? fopen(name,
                                              "r") : NULL;

    d_probe_file_sorting();
    d_probe_file_check("the host's file opens",
                       file != NULL);

    errno = 0;
    d_probe_file_check("fopen to write: NULL, EROFS",
                       (fopen(name,
                              "w") == NULL) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("fopen to append: NULL, EROFS",
                       (fopen(name,
                              "a") == NULL) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("fopen r+: NULL, EROFS",
                       (fopen(name,
                              "r+") == NULL) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("remove: -1, EROFS",
                       (remove(name) == -1) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("rename: -1, EROFS",
                       (rename(name,
                               "other") == -1) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("tmpfile: NULL, EROFS",
                       (tmpfile() == NULL) && (errno == EROFS));
    errno = 0;
    d_probe_file_check("fputs to a file: EOF, EBADF, its error",
                       (fputs("x",
                              file) == EOF) && (errno == EBADF) &&
                       (ferror(file) != 0));
    errno = 0;
    d_probe_file_check("fgetc of standard output: EOF, EBADF",
                       (fgetc(stdout) == EOF) && (errno == EBADF));
    clearerr(stdout);
    errno = 0;
    d_probe_file_check("ftell of standard output: -1, ESPIPE",
                       (ftell(stdout) == -1L) && (errno == ESPIPE));
    errno = 0;
    d_probe_file_check("freopen: NULL, ENOSYS",
                       (freopen(name,
                                "r",
                                stdout) == NULL) &&
                       (errno == ENOSYS));
    d_probe_file_check("strerror(ENOENT) is \"No such file\"",
                       strcmp(strerror(ENOENT),
                              "No such file") == 0);
    d_probe_file_check("strerror(9999) is \"Unknown error 9999\"",
                       strcmp(strerror(9999),
                              "Unknown error 9999") == 0);
    d_probe_file_check("fclose",
                       fclose(file) == 0);

    return g_failed;
}

__attribute__((export_name("d_probe_file_none"))) int
d_probe_file_none(void)
{
    errno = 0;
    d_probe_file_check("a host with no files: fopen NULL, ENOSYS",
                       (fopen("anything",
                              "r") == NULL) &&
                       (errno == ENOSYS));

    return g_failed;
}
