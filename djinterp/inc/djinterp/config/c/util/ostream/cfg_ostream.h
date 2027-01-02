/*******************************************************************************
* djinterp [utility]                                               cfg_ostream.h
*
* Configuration for the output stream: which backend writes to the console, and
* the size of the buffers djinterp provides itself.
*   The kernel is otherwise configuration-free.
*
*   targets:  c/util/ostream/ostream_console.h -> D_INTERNAL_OSTREAM_CONSOLE
*             cpp/util/output/output_stream.hpp -> D_CFG_OSTREAM_BUFFER_SIZE
*   requires: cfg_common.h (helpers, D_CFG_TESTING);
*             c/filesys/cfg_file_common.h (the resolved file backend)
*   The template engine's knob, D_CFG_OSTREAM_TEMPLATE_DEPTH, is text's:
* config/c/text/cfg_ostream_template.h.
*
*   The console follows c/filesys unless told otherwise. AUTO takes the backend
* c/filesys resolved - NATIVE on Windows, POSIX on a POSIX system, STDC on
* anything else - so a build that pins D_CFG_FILE_BACKEND pins the console with
* it, and the two cannot disagree by accident. A WebAssembly module whose only
* system is its host takes HOST, the host's own streams. Any other freestanding
* implementation (__STDC_HOSTED__ == 0) has no stdout to follow and resolves to
* NONE: no default console, and d_ostream_init_console reports
* D_OSTREAM_UNSUPPORTED.
*
*   A pinned backend the target cannot supply is a build error, as in c/filesys:
* a silent downgrade ships a binary without the behaviour it was pinned for.
*
* HOW TO USE
* ----------
*   Define a knob before the first header that reads it is included, or on the
* compiler's command line:
* -DD_CFG_OSTREAM_CONSOLE_BACKEND=D_CFG_OSTREAM_CONSOLE_STDC, say. Each is
* checked here, and a value out of range stops the build with its #error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A stream's buffer is the
* caller's wherever the caller gives one (d_ostream_set_buffer).
*
* CONFIGURATION
* -------------
*   The D_CFG_OSTREAM_* knobs, each described where it is defined: the console's
* backend (D_CFG_OSTREAM_CONSOLE_BACKEND, automatic by default, or one of the
* D_CFG_OSTREAM_CONSOLE_* backends), and D_CFG_OSTREAM_BUFFER_SIZE, the bytes of
* a buffer djinterp provides itself, at least 64 (4096).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/util/ostream/cfg_ostream.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Console backend
         1.  D_CFG_OSTREAM_CONSOLE_AUTO
         2.  D_CFG_OSTREAM_CONSOLE_NONE
         3.  D_CFG_OSTREAM_CONSOLE_STDC
         4.  D_CFG_OSTREAM_CONSOLE_POSIX
         5.  D_CFG_OSTREAM_CONSOLE_NATIVE
         6.  D_CFG_OSTREAM_CONSOLE_HOST
         7.  D_CFG_OSTREAM_CONSOLE_BACKEND
    2.  Buffers
         1.  D_CFG_OSTREAM_BUFFER_SIZE
2.  VALIDATION
    ----------
    1.  Literals, ranges and the target
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_OSTREAM_CONSOLE
*/

#ifndef DJINTERP_CONFIG_C_UTIL_OSTREAM_CFG_OSTREAM_H
#define DJINTERP_CONFIG_C_UTIL_OSTREAM_CFG_OSTREAM_H 1

// djinterp
#include "../../../cfg_common.h"            // D_CFG_IS_ON, D_CFG_NORM,
                                            // D_CFG_IS_INT_LITERAL
#include "../../filesys/cfg_file_common.h"  // D_FILE_BACKEND_IS_*,
                                            // D_CFG_FILE_HAS_*
#include "../../../../env/env.h"            // D_ENV_OS_ID,
                                            // D_ENV_IS_OS_WASM_HOST


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Console backend
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_OSTREAM_CONSOLE_AUTO
//   constant: backend selector: follow c/filesys (the default).
#define D_CFG_OSTREAM_CONSOLE_AUTO    0

// 1.1.2
// D_CFG_OSTREAM_CONSOLE_NONE
//   constant: backend selector: no console; d_ostream_init_console refuses.
#define D_CFG_OSTREAM_CONSOLE_NONE    1

// 1.1.3
// D_CFG_OSTREAM_CONSOLE_STDC
//   constant: backend selector: ISO C stdio and nothing else.
#define D_CFG_OSTREAM_CONSOLE_STDC    2

// 1.1.4
// D_CFG_OSTREAM_CONSOLE_POSIX
//   constant: backend selector: stdio for the bytes, isatty for the terminal.
#define D_CFG_OSTREAM_CONSOLE_POSIX   3

// 1.1.5
// D_CFG_OSTREAM_CONSOLE_NATIVE
//   constant: backend selector: the Win32 console API.
#define D_CFG_OSTREAM_CONSOLE_NATIVE  4

// 1.1.6
// D_CFG_OSTREAM_CONSOLE_HOST
//   constant: backend selector: the host's write, in a WebAssembly module
// whose only system is its host.
#define D_CFG_OSTREAM_CONSOLE_HOST    5

// 1.1.7
// D_CFG_OSTREAM_CONSOLE_BACKEND
//   knob: which backend writes to the console; one of the selectors above.
#ifndef D_CFG_OSTREAM_CONSOLE_BACKEND
    #define D_CFG_OSTREAM_CONSOLE_BACKEND D_CFG_OSTREAM_CONSOLE_AUTO
#endif  // D_CFG_OSTREAM_CONSOLE_BACKEND

// 1.2    Buffers
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_OSTREAM_BUFFER_SIZE
//   knob: the bytes of a buffer djinterp provides a transport itself - the C++
// DBufferedOutputStream's default - where the caller does not choose. 4096,
// a page: large enough that a drain costs little per byte, small enough to
// live on a stack. At least 64.
#ifndef D_CFG_OSTREAM_BUFFER_SIZE
    #define D_CFG_OSTREAM_BUFFER_SIZE 4096
#endif  // D_CFG_OSTREAM_BUFFER_SIZE


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals, ranges and the target
//------------------------------------------------------------------------------
#if !D_CFG_IS_INT_LITERAL(D_CFG_OSTREAM_CONSOLE_BACKEND)
    #error "D_CFG_OSTREAM_CONSOLE_BACKEND must name one of its values"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) <                             \
       D_CFG_OSTREAM_CONSOLE_AUTO) ||                                          \
      (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) >                             \
       D_CFG_OSTREAM_CONSOLE_HOST) )
    #error "D_CFG_OSTREAM_CONSOLE_BACKEND must be a console backend selector"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) ==                            \
       D_CFG_OSTREAM_CONSOLE_POSIX) &&                                         \
      (D_CFG_IS_OFF(D_CFG_FILE_HAS_POSIX)) )
    #error "D_CFG_OSTREAM_CONSOLE_BACKEND is POSIX; the target has no POSIX"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) ==                            \
       D_CFG_OSTREAM_CONSOLE_NATIVE) &&                                        \
      (D_CFG_IS_OFF(D_CFG_FILE_HAS_WIN32)) )
    #error "D_CFG_OSTREAM_CONSOLE_BACKEND is NATIVE, which is Win32's"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) ==                            \
       D_CFG_OSTREAM_CONSOLE_HOST) &&                                          \
      (!D_ENV_IS_OS_WASM_HOST(D_ENV_OS_ID)) )
    #error "D_CFG_OSTREAM_CONSOLE_BACKEND is HOST; the target has no wasm host"
#endif

#if ((D_CFG_OSTREAM_BUFFER_SIZE + 0) < 64)
    #error "D_CFG_OSTREAM_BUFFER_SIZE must be a number of bytes, at least 64"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_OSTREAM_CONSOLE
//   resolved: the backend in effect - a D_CFG_OSTREAM_CONSOLE_* selector,
// never AUTO. Do not override it; set D_CFG_OSTREAM_CONSOLE_BACKEND instead.
#if (D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND) != D_CFG_OSTREAM_CONSOLE_AUTO)
    #define D_INTERNAL_OSTREAM_CONSOLE                                         \
        D_CFG_NORM(D_CFG_OSTREAM_CONSOLE_BACKEND)
#elif D_ENV_IS_OS_WASM_HOST(D_ENV_OS_ID)
    #define D_INTERNAL_OSTREAM_CONSOLE D_CFG_OSTREAM_CONSOLE_HOST
#elif ( defined(__STDC_HOSTED__) &&                                            \
        (__STDC_HOSTED__ == 0) )
    #define D_INTERNAL_OSTREAM_CONSOLE D_CFG_OSTREAM_CONSOLE_NONE
#elif ( (D_FILE_BACKEND_IS_NATIVE) &&                                          \
        (D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)) )
    #define D_INTERNAL_OSTREAM_CONSOLE D_CFG_OSTREAM_CONSOLE_NATIVE
#elif ( (D_FILE_BACKEND_IS_STDC) ||                                            \
        (D_CFG_IS_OFF(D_CFG_FILE_HAS_POSIX)) )
    #define D_INTERNAL_OSTREAM_CONSOLE D_CFG_OSTREAM_CONSOLE_STDC
#else
    #define D_INTERNAL_OSTREAM_CONSOLE D_CFG_OSTREAM_CONSOLE_POSIX
#endif


#endif  // DJINTERP_CONFIG_C_UTIL_OSTREAM_CFG_OSTREAM_H
