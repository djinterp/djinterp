/*******************************************************************************
* djinterp [test]                                                         uart.c
*
* The serial port uart.h declares, as its own unit: what a test program of
* the code that calls it leaves out for its fakes (c_test_fakes_tests), or
* links behind them where the link wraps the calls (c_test_fakes_wrap_tests).
* It sends only once it is set up, counting each send it refuses.
*
*
* requires:  C99   <--> C23
* path:      /tests/djinterp/modules/test/c/fakes/uart.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./uart.h"  // corresponding header

// std
#include <stdio.h>   // vprintf
#include <stdarg.h>  // va_list
#include <stdlib.h>  // exit


// dj_tests_uart_errors
//   variable: the sends the port refused.
int dj_tests_uart_errors = 0;

// dj_internal_tests_uart_baud
//   variable: the port's rate; 0 until it is set up.
static unsigned long dj_internal_tests_uart_baud = 0;

// dj_internal_tests_uart_handler
//   variable: what the port calls with each byte it receives.
static fn_tests_uart_handler dj_internal_tests_uart_handler = NULL;

/*
d_tests_uart_send
  Refused, and counted, until the port is set up.
*/
int
d_tests_uart_send(
    const char* _line,
    size_t      _length
)
{
    if ( (!_line) ||
         (dj_internal_tests_uart_baud == 0u) )
    {
        dj_tests_uart_errors++;

        return -1;
    }

    return (int)_length;
}

/*
d_tests_uart_init
  The port's rate.
*/
void
d_tests_uart_init(
    unsigned long _baud
)
{
    dj_internal_tests_uart_baud = _baud;

    return;
}

/*
d_tests_uart_status
  0 once the port is set up, -1 before.
*/
int
d_tests_uart_status(void)
{
    return (dj_internal_tests_uart_baud != 0u) ? 0 : -1;
}

/*
d_tests_uart_frame_put
  A frame's bytes, sent.
*/
int
d_tests_uart_frame_put(
    const struct dj_tests_uart_frame _frame
)
{
    return d_tests_uart_send((const char*)_frame.data,
                             sizeof(_frame.data));
}

/*
d_tests_uart_on_receive
  A handler of the bytes the port receives; its context is not kept.
*/
void
d_tests_uart_on_receive(
    void (*_handler)(int, void*),
    void* _context
)
{
    (void)_context;
    dj_internal_tests_uart_handler = _handler;

    return;
}

/*
d_tests_uart_set_handler
  The same, by the handler's typedef.
*/
void
d_tests_uart_set_handler(
    fn_tests_uart_handler _handler
)
{
    dj_internal_tests_uart_handler = _handler;

    return;
}

/*
d_tests_uart_read
  Nothing received: no byte read.
*/
size_t
d_tests_uart_read(
    unsigned char _into[],
    size_t        _room
)
{
    (void)_into;
    (void)_room;

    return 0u;
}

/*
d_tests_uart_name
  The port's name.
*/
const char*
d_tests_uart_name(void)
{
    return "uart0";
}

/*
d_tests_uart_printf
  A line made and written.
*/
int
d_tests_uart_printf(
    const char* _format,
    ...
)
{
    va_list args;
    int     written = 0;

    va_start(args, _format);
    written = vprintf(_format,
                      args);
    va_end(args);

    return written;
}

/*
d_tests_uart_halt
  The program ended.
*/
void
d_tests_uart_halt(
    int _code
)
{
    exit(_code);
}
