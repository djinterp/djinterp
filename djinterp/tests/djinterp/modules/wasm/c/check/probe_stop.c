/*******************************************************************************
* djinterp [wasm]                                                   probe_stop.c
*
* How a module stops, and how its streams fail. With no argument (main), a
* failed assert: the host must be told the expression, the file, the line
* and the function, and the module must then trap. The export
* d_probe_stop_streams writes to standard output and reports on standard
* error, for a host that takes one byte of each write to standard output and
* then refuses that stream: the writes must come back short, with the
* stream's error and ENOSPC, then EBADF.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_stop.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <assert.h>  // assert
#include <errno.h>   // errno, EBADF, ENOSPC
#include <stdio.h>   // the streams


__attribute__((export_name("d_probe_stop_streams"))) int
d_probe_stop_streams(void)
{
    errno = 0;

    const int put         = fputs("abc",
                                  stdout);
    const int short_error = ferror(stdout);
    const int short_errno = errno;

    clearerr(stdout);
    errno = 0;

    const int    printed       = printf("%d",
                                        12345);
    const int    refused_errno = errno;
    const size_t written       = fwrite("xy",
                                        1,
                                        2,
                                        stdout);

    fprintf(stderr, "fputs %d ferror %d ENOSPC %d\n", put, short_error,
            short_errno == ENOSPC);
    fprintf(stderr, "printf %d EBADF %d fwrite %zu\n", printed,
            refused_errno == EBADF, written);
    clearerr(stdout);
    fprintf(stderr,
            "cleared %d\n",
            ferror(stdout));

    return 0;
}

int
main(void)
{
    int two = 2;

    assert(two + two == 5);

    return 0;
}
