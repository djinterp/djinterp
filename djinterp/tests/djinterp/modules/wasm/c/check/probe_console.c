/*******************************************************************************
* djinterp [wasm]                                                probe_console.c
*
* A program with a console, for module.sh: its handler, found at the
* console's first call, keeps the configuration it is opened with (and
* refuses "bad" with 7), and answers a line with the configuration, the line
* and a count of lines, as "CONFIG|LINE|N"; "none" gets no reply. The export
* d_probe_console_getenv reads an environment variable through d_wasm_getenv
* into a buffer of the size given, and answers its result times 1,000 and the
* length.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_console.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy
#include <djinterp/modules/wasm/c/host.h>  // d_wasm_getenv
#include <djinterp/modules/wasm/c/wasm.h>  // the console


struct dj_probe_console
{
    char   config[64];
    size_t config_size;
    char   reply[256];
    int    lines;
};

/**
 * @brief The probe's open: keeps its configuration, as much as fits.
 *
 * @param[in,out] _context  the probe's state.
 * @param[in]     _config   the configuration text.
 * @param[in]     _size     its length in bytes.
 * @return 0; 7 for the configuration "bad".
 */
static
int
d_probe_console_open(
    void*       _context,
    const char* _config,
    size_t      _size
)
{
    struct dj_probe_console* me = (struct dj_probe_console*)_context;

    if ( (_size == 3u) &&
         (memcmp(_config,
                 "bad",
                 3u) == 0) )
    {
        return 7;
    }

    me->config_size = (_size < sizeof(me->config)) ? _size
                                                   : sizeof(me->config) - 1u;
    memcpy(me->config,
           _config,
           me->config_size);
    me->lines = 0;

    return 0;
}

/**
 * @brief The probe's answer to a line: the configuration, the line and the
 *        lines answered so far.
 *
 * @param[in,out] _context     the probe's state.
 * @param[in]     _line        the line.
 * @param[in]     _size        its length in bytes.
 * @param[out]    _reply_size  receives the reply's length.
 * @return the reply; `NULL` for the line "none".
 */
static
const char*
d_probe_console_line(
    void*       _context,
    const char* _line,
    size_t      _size,
    size_t*     _reply_size
)
{
    struct dj_probe_console* me = (struct dj_probe_console*)_context;

    if ( (_size == 4u) &&
         (memcmp(_line,
                 "none",
                 4u) == 0) )
    {
        return NULL;
    }

    ++me->lines;

    const int n = snprintf(me->reply, sizeof(me->reply), "%.*s|%.*s|%d",
                           (int)me->config_size, me->config, (int)_size,
                           _line, me->lines);

    *_reply_size = (n < 0) ? 0u
                 : ((size_t)n >= sizeof(me->reply)) ? sizeof(me->reply) - 1u
                                                    : (size_t)n;

    return me->reply;
}

static struct dj_probe_console      g_me      = { { 0 }, 0u, { 0 }, 0 };
static const struct dj_wasm_console g_console = {
    d_probe_console_open, d_probe_console_line, &g_me
};

const struct dj_wasm_console*
d_wasm_console_start(void)
{
    return &g_console;
}

D_WASM_EXPORT(d_probe_console_getenv) int32_t
d_probe_console_getenv(const char* _name,
                       int32_t _name_size,
                       int32_t _size)
{
    char   name[64];
    char   value[64];
    size_t length = 0u;

    memcpy(name,
           _name,
           (size_t)_name_size);
    name[_name_size] = '\0';

    const int32_t result = d_wasm_getenv(NULL, name,
                                         (_size > 0) ? value : NULL,
                                         (size_t)_size, &length);

    return result * 1000 + (int32_t)length;
}
