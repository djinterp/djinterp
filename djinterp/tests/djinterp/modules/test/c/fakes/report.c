/*******************************************************************************
* djinterp [test]                                                       report.c
*
* The report report.h declares: each part a call of the serial port's.
*
*
* requires:  C99   <--> C23
* path:      /tests/djinterp/modules/test/c/fakes/report.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./report.h"  // corresponding header

// std
#include <string.h>  // memset, strlen
// tests
#include "./uart.h"  // d_tests_uart_*


/*
d_tests_report_ready
  "ready" sent once the port is up: what the send returned, else -1.
*/
int
d_tests_report_ready(void)
{
    if (d_tests_uart_status() != 0)
    {
        return -1;
    }

    return d_tests_uart_send("ready",
                             5u);
}

/*
d_tests_report_frame
  A frame of the id, its bytes counting up, put.
*/
int
d_tests_report_frame(
    int _id
)
{
    struct dj_tests_uart_frame frame;

    memset(&frame,
           0,
           sizeof(frame));
    frame.id = _id;

    for (size_t i = 0u; i < sizeof(frame.data); i++)
    {
        frame.data[i] = (unsigned char)i;
    }

    return d_tests_uart_frame_put(frame);
}

/*
d_tests_report_name_length
  The port's name's length.
*/
size_t
d_tests_report_name_length(void)
{
    const char* const name = d_tests_uart_name();

    return (name) ? strlen(name) : 0u;
}

/*
d_tests_report_listen
  The handler, given the port.
*/
void
d_tests_report_listen(
    void (*_handler)(int, void*),
    void* _context
)
{
    d_tests_uart_on_receive(_handler,
                            _context);

    return;
}

/*
d_tests_report_drain
  What the port received, read.
*/
size_t
d_tests_report_drain(
    unsigned char* _into,
    size_t         _room
)
{
    return d_tests_uart_read(_into,
                             _room);
}
