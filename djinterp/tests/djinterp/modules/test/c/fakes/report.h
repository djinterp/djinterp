/*******************************************************************************
* djinterp [test]                                                       report.h
*
* The code under test of DTest's tests of generated fakes (test_fakes): a
* report that goes out over the serial port uart.h declares.
*
*
* requires:  C99   <--> C23
* path:      /tests/djinterp/modules/test/c/fakes/report.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_TEST_FAKES_REPORT_H
#define DJINTERP_TESTS_C_TEST_FAKES_REPORT_H 1

// std
#include <stddef.h>  // size_t


int d_tests_report_ready(void);

int d_tests_report_frame(int _id);

size_t d_tests_report_name_length(void);

void d_tests_report_listen(void (*_handler)(int, void*), void* _context);

size_t d_tests_report_drain(unsigned char* _into, size_t _room);


#endif  // DJINTERP_TESTS_C_TEST_FAKES_REPORT_H
