/*******************************************************************************
* djinterp [wasm]                                                probe_ostream.c
*
* The console stream (c/util/ostream/ostream_console.h) in a module, for
* module.sh: d_probe_ostream_write makes one, writes through it between two
* printfs, and reports the last errno it met. The host decides how much of each
* write it takes, so the driver sees both the order the bytes arrive in and how
* a stream whose host is full, or lacks it, says so.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_ostream.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <errno.h>  // errno, EBADF, ENOSPC
#include <stdio.h>  // printf
// djinterp
#include <djinterp/c/util/ostream/ostream.h>          // d_ostream_write
#include <djinterp/c/util/ostream/ostream_console.h>  // the console stream


// D_PROBE_OSTREAM_TEXT
//   constant: what the stream writes: UTF-8, a control character and a CR LF,
// each of which must arrive as it is.
#define D_PROBE_OSTREAM_TEXT "caf\xC3\xA9 \x01\r\n"

/**
 * @brief The console's backend and what its stream says of itself.
 *
 * @param[in] _channel  D_OSTREAM_CONSOLE_OUT or _ERR.
 * @param[in] _flags    the stream's flags.
 * @return the backend times 100, plus 4 for a terminal, 2 for escape sequences
 *         and 1 for bytes that arrive as they are; -1 where there is no stream.
 */
__attribute__((export_name("d_probe_ostream_info")))
int
d_probe_ostream_info(
    int _channel,
    int _flags
);

/**
 * @brief Writes "[", the text through the stream, then "]", the brackets with
 *        printf.
 *
 * @param[in] _channel  D_OSTREAM_CONSOLE_OUT or _ERR.
 * @param[in] _flags    the stream's flags.
 * @return 0 when every byte went; 1 for ENOSPC, 2 for EBADF, 3 for any other
 *         reason; -1 where there is no stream.
 */
__attribute__((export_name("d_probe_ostream_write")))
int
d_probe_ostream_write(
    int _channel,
    int _flags
);

/*
d_probe_ostream_info
  A stream made for the question alone, and asked.
*/
int
d_probe_ostream_info(
    int _channel,
    int _flags
)
{
    struct dj_ostream         os;       // filled before it is read
    struct dj_ostream_console console;  // filled before it is read
    struct dj_ostream_info    info = {0};

    if ( (d_ostream_init_console(&os,
                                 &console,
                                 _channel,
                                 _flags) == 0) ||
         (d_ostream_query(&os,
                          &info) == 0) )
    {
        return -1;
    }

    return ((int)d_ostream_console_backend() * 100) +
           ((info.is_terminal != 0) ? 4 : 0) +
           ((info.has_vt != 0) ? 2 : 0) +
           ((info.is_binary_safe != 0) ? 1 : 0);
}

/*
d_probe_ostream_write
  The stream has no buffer, so its bytes are with the host when it returns.
*/
int
d_probe_ostream_write(
    int _channel,
    int _flags
)
{
    struct dj_ostream         os;       // filled before it is read
    struct dj_ostream_console console;  // filled before it is read

    if (d_ostream_init_console(&os,
                               &console,
                               _channel,
                               _flags) == 0)
    {
        return -1;
    }

    (void)printf("[");

    const int32_t wrote = d_ostream_write(&os,
                                          D_PROBE_OSTREAM_TEXT,
                                          sizeof(D_PROBE_OSTREAM_TEXT) - 1u);
    const int32_t ended = d_ostream_close(&os);

    (void)printf("]");

    if ( (wrote != 0) &&
         (ended != 0) )
    {
        return 0;
    }

    switch (d_ostream_last_errno(&os))
    {
        case ENOSPC: return 1;
        case EBADF:  return 2;
        default:     return 3;
    }
}
