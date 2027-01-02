/*******************************************************************************
* djinterp [test]                                                         uart.h
*
* A serial port's functions, as a header declares them: what
* scripts/dtest/dtest_fakes.py writes fakes of for DTest's tests of it
* (test_fakes_tests.c), one of each kind it fakes or leaves out: values and
* voids, a structure by value, a function pointer's parameter written out and
* by its typedef, an array, a string's result; a variadic function, one the
* header defines and one that does not return, left out; and a variable,
* which is no function; C's linkage in C++, as a C header gives it. uart.c
* is the port itself.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/modules/test/c/fakes/uart.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_TEST_FAKES_UART_H
#define DJINTERP_TESTS_C_TEST_FAKES_UART_H 1

// std
#include <stddef.h>  // size_t


// D_TESTS_UART_NORETURN
//   macro: a function that does not return, as each level writes it: C++11's
// and C23's attribute, C11's keyword, else GCC's and Clang's attribute or
// MSVC's, else nothing.
#if ( ( defined(__cplusplus) && (__cplusplus >= 201103L) ) ||                 \
      ( defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L) ) )
    #define D_TESTS_UART_NORETURN  [[noreturn]]
#elif ( !defined(__cplusplus) && defined(__STDC_VERSION__) &&                \
        (__STDC_VERSION__ >= 201112L) )
    #define D_TESTS_UART_NORETURN  _Noreturn
#elif ( defined(__GNUC__) || defined(__clang__) )
    #define D_TESTS_UART_NORETURN  __attribute__((noreturn))
#elif defined(_MSC_VER)
    #define D_TESTS_UART_NORETURN  __declspec(noreturn)
#else
    #define D_TESTS_UART_NORETURN
#endif  // D_TESTS_UART_NORETURN

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// dj_tests_uart_frame
//   struct: a frame the port sends whole.
struct dj_tests_uart_frame
{
    int           id;
    unsigned char data[8];
};

// fn_tests_uart_handler
//   function type: what the port calls with each byte it receives.
typedef void (*fn_tests_uart_handler)(int, void*);

// dj_tests_uart_errors
//   variable: the errors the port has had.
extern int dj_tests_uart_errors;

int d_tests_uart_send(const char* _line, size_t _length);

void d_tests_uart_init(unsigned long _baud);

int d_tests_uart_status(void);

int d_tests_uart_frame_put(const struct dj_tests_uart_frame _frame);

void d_tests_uart_on_receive(void (*_handler)(int, void*), void* _context);

void d_tests_uart_set_handler(fn_tests_uart_handler _handler);

size_t d_tests_uart_read(unsigned char _into[], size_t _room);

const char* d_tests_uart_name(void);

int d_tests_uart_printf(const char* _format, ...);

D_TESTS_UART_NORETURN void d_tests_uart_halt(int _code);

static inline int
d_tests_uart_ready(void)
{
    return (d_tests_uart_status() == 0);
}

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TESTS_C_TEST_FAKES_UART_H
