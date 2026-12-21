/*******************************************************************************
* djinterp [wasm]                                                         wasm.h
*
*   The wasm module: what djinterp's C needs where it is built as a
* WebAssembly module. It says whether the build is one (by env's names,
* never the compiler's), marks the functions a module exports, names the
* interface's form, and declares the exports every module shares: memory a
* host can write a line into, the form, and a console over a program's own
* line handler.
*   A module is recognised by env: D_ENV_ARCH_TYPE_WASM for any WebAssembly
* build, and D_ENV_OS_FLAG_WASM_HOST for one whose only system is its host
* (wasm32-unknown-unknown, on the small C library). Under WASI or
* Emscripten a module has that system instead, and the host's console is
* not declared.
*   The console's nouns are bytes for now: a configuration text in, a status
* out; a line in, a reply out. What a line, a reply and a status are is to
* be agreed with the interpreter, before either side freezes them.
*
*   targets:  every program built as a module
*   requires: djinterp.h (env), host.h for the host's imports
*
* HOW TO USE
* ----------
*   Mark a function a module exports, and give the console a handler: the
* console asks for it at its first call, or a program sets it itself.
*
*     D_WASM_EXPORT(hc_run) int hc_run(int _steps);
*
*     static const struct dj_wasm_console console = { my_open, my_line, &me };
*
*     const struct dj_wasm_console*
*     d_wasm_console_start(void) { return &console; }
*
*   A host then calls d_console_open(config, size) once, and
* d_console_line(line, size) for each line, reading the reply's
* d_console_reply_size() bytes at the address returned, as
* build/wasm/js/load.mjs does.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A program's own handler
* decides what a line does.
*
* CONFIGURATION
* -------------
*   cfg_wasm.h's knobs (D_CFG_WASM_*). This header has none of its own.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/wasm/c/wasm.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_H
#define DJINTERP_C_WASM_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root


// D_WASM_HAS_HOST
//   macro: 1 where the build is a module whose only system is its host
// (env's D_ENV_OS_FLAG_WASM_HOST); 0 elsewhere.
#if ( defined(D_ENV_OS_FLAG_WASM_HOST)  &&                                     \
      defined(D_ENV_OS_ID)              &&                                     \
      (D_ENV_OS_ID == D_ENV_OS_FLAG_WASM_HOST) )
    #define D_WASM_HAS_HOST 1
#else
    #define D_WASM_HAS_HOST 0
#endif

// D_WASM_IS_MODULE
//   macro: 1 where the build is any WebAssembly module (env's
// D_ENV_ARCH_TYPE_WASM, or a host's module); 0 elsewhere.
#if ( ( defined(D_ENV_ARCH_TYPE_WASM) &&                                       \
        (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_WASM) ) ||                         \
      (D_WASM_HAS_HOST) )
    #define D_WASM_IS_MODULE 1
#else
    #define D_WASM_IS_MODULE 0
#endif

// D_WASM_EXPORT
//   macro: exports the function declared after it from a module, under
// _name; nothing in a native build.
#if D_WASM_IS_MODULE
    #define D_WASM_EXPORT(_name) __attribute__((export_name(#_name)))
#else
    #define D_WASM_EXPORT(_name)
#endif

// D_WASM_FORM
//   constant: the interface's name and the day it was fixed. A loader reads
// it (d_wasm_form) to know what it is talking to; there is no version.
#define D_WASM_FORM "djinterp-wasm/2026-11-18"

#if D_WASM_HAS_HOST

D_EXTERN_C_BEGIN

// fn_wasm_console_open
//   type: a program's start of a session, from its configuration text (_size
// bytes, not ended by a NUL); returns 0, or a status of its own.
typedef int (*fn_wasm_console_open)(void*       _context,
                                    const char* _config,
                                    size_t      _size);

// fn_wasm_console_line
//   type: a program's answer to one line (_size bytes, not ended by a NUL):
// its reply's address, held until the next call, with its length in
// *_reply_size; NULL for none.
typedef const char* (*fn_wasm_console_line)(void*       _context,
                                            const char* _line,
                                            size_t      _size,
                                            size_t*     _reply_size);

// dj_wasm_console
//   type: the handler the console's exports call, and its context.
struct dj_wasm_console
{
    fn_wasm_console_open open;
    fn_wasm_console_line line;
    void*                context;
};

/**
 * @brief Sets the console's handler.
 *
 * @param[in] _console  the handler, held by its address; `NULL` takes it
 *                      away.
 */
void
d_wasm_console_set(
    const struct dj_wasm_console* _console
);

/**
 * @brief The program's handler, asked for at the console's first call when
 *        none is set.
 *
 * @return the program's handler; `NULL`, from console.c's weak definition,
 *         for a program with no console.
 *
 * A program defines it to return its own.
 */
const struct dj_wasm_console*
d_wasm_console_start(void);

// the exports every module shares (console.c)
/**
 * @brief Allocates a block for the host to write into, as malloc does.
 *
 * @param[in] _size  the block's size in bytes.
 * @return the block, or `NULL` when there is no room.
 */
void*
d_wasm_alloc(
    size_t _size
);

/**
 * @brief Frees a block d_wasm_alloc gave, as free does.
 *
 * @param[in] _block  the block; may be `NULL`.
 */
void
d_wasm_free(
    void* _block
);

/**
 * @brief The interface's name and date, for a loader to read.
 *
 * @return D_WASM_FORM.
 */
const char*
d_wasm_form(void);

/**
 * @brief Starts a console session through the handler's open.
 *
 * @param[in] _config  the session's configuration text, not ended by a NUL.
 * @param[in] _size    its length in bytes.
 * @return the handler's open's result; -1, with errno ENOSYS, when there is
 *         no handler or it has no open.
 */
int
d_console_open(
    const char* _config,
    size_t      _size
);

/**
 * @brief Answers one line through the handler's line.
 *
 * @param[in] _line  the line, not ended by a NUL.
 * @param[in] _size  its length in bytes.
 * @return the reply, held until the next call, its length then given by
 *         d_console_reply_size; `NULL`, with a reply size of 0, when there is
 *         no handler or it answers none.
 */
const char*
d_console_line(
    const char* _line,
    size_t      _size
);

/**
 * @brief The length of the last reply d_console_line gave.
 *
 * @return its length in bytes; 0 when it gave none.
 */
size_t
d_console_reply_size(void);

D_EXTERN_C_END

#endif  // D_WASM_HAS_HOST


#endif  // DJINTERP_C_WASM_H
