/*******************************************************************************
* djinterp [wasm]                                                      console.c
*
* The exports every module shares, where its only system is its host: memory
* a host writes a line into, the interface's form, and the console, which
* hands each call to the program's own handler. Elsewhere this unit is
* empty.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/console.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/wasm/c/wasm.h"  // corresponding header

#if D_WASM_HAS_HOST

// std
#include <errno.h>   // errno, ENOSYS
#include <stdlib.h>  // malloc, free


// the program's handler, and the last reply's length
static const struct dj_wasm_console* g_console    = NULL;
static size_t                        g_reply_size = 0u;

/*
d_wasm_console_set
  Sets the handler and forgets the last reply's length.
*/
void
d_wasm_console_set(
    const struct dj_wasm_console* _console
)
{
    g_console    = _console;
    g_reply_size = 0u;

    return;
}

/*
d_wasm_console_start
  Weak: none, unless the program defines its own.
*/
__attribute__((weak))
const struct dj_wasm_console*
d_wasm_console_start(void)
{
    return NULL;
}

/**
 * @brief The console's handler: the one set, or the program's, asked for
 *        once.
 *
 * @return the handler, or `NULL` when there is none.
 */
static
const struct dj_wasm_console*
d_internal_wasm_console(void)
{
    static int asked = 0;

    if ( (g_console == NULL) &&
         (!asked) )
    {
        asked     = 1;
        g_console = d_wasm_console_start();
    }

    return g_console;
}

/*
d_wasm_alloc
  malloc, exported.
*/
D_WASM_EXPORT(d_wasm_alloc)
void*
d_wasm_alloc(
    size_t _size
)
{
    return malloc(_size);
}

/*
d_wasm_free
  free, exported.
*/
D_WASM_EXPORT(d_wasm_free)
void
d_wasm_free(
    void* _block
)
{
    free(_block);

    return;
}

/*
d_wasm_form
  D_WASM_FORM, exported.
*/
D_WASM_EXPORT(d_wasm_form)
const char*
d_wasm_form(void)
{
    return D_WASM_FORM;
}

/*
d_console_open
  -1, with ENOSYS, when there is no handler or it has no open; else the
handler's open, with its context.
*/
D_WASM_EXPORT(d_console_open)
int
d_console_open(
    const char* _config,
    size_t      _size
)
{
    const struct dj_wasm_console* console = d_internal_wasm_console();

    if ( (console == NULL) ||
         (console->open == NULL) )
    {
        errno = ENOSYS;

        return -1;
    }

    return console->open(console->context,
                         _config,
                         _size);
}

/*
d_console_line
  NULL, with a reply size of 0, when there is no handler or it answers none;
else the handler's line, with its context, its reply's length kept for
d_console_reply_size.
*/
D_WASM_EXPORT(d_console_line)
const char*
d_console_line(
    const char* _line,
    size_t      _size
)
{
    const struct dj_wasm_console* console = d_internal_wasm_console();
    const char*                   reply   = NULL;
    size_t                        size    = 0u;

    if ( (console != NULL) &&
         (console->line != NULL) )
    {
        reply = console->line(console->context,
                              _line,
                              _size,
                              &size);
    }

    g_reply_size = (reply != NULL) ? size : 0u;

    return reply;
}

/*
d_console_reply_size
  The length kept by the last d_console_line.
*/
D_WASM_EXPORT(d_console_reply_size)
size_t
d_console_reply_size(void)
{
    return g_reply_size;
}

#else

// a unit with no declaration is not C
typedef int d_wasm_console_unused;


#endif  // D_WASM_HAS_HOST
