/*******************************************************************************
* djinterp [test]                                                    test_wrap.h
*
* DTest's wrappers of the C library's own calls: what a program that links
* them gets, and how its sources tell.
*   A test's clock (test_clock.h) reaches djinterp's own clocks and sleeps
* through dtime's time source (dtime.h, section 10), and through them every
* timer of djinterp's. Code that calls the C library itself - clock_gettime,
* time, nanosleep and their kin - reaches it where its program wraps those
* calls: CMake's dtest_wrap_libc (build/cmake/djinterp/dtest_wrap.cmake)
* links djinterp_c_test_wrap (test_wrap.c) and has the link put a wrapper in
* front of each call, with GNU ld's or lld's --wrap, on an ELF system. Each
* wrapper asks the calling thread's time source first, as dtime's own
* functions do, and hands the call to the C library where none is set.
*   A wrap reaches the calls the program's own objects and static libraries
* make; the C library's calls inside itself, and a shared library's, stay the
* platform's, as do C++'s std::chrono clocks. Off ELF nothing is wrapped, and
* the helper says so and leaves the program as it is.
*
* HOW TO USE
* ----------
*   In the program's CMake, after the target:
*     add_executable(cache_tests cache_tests.c)
*     target_link_libraries(cache_tests PRIVATE djinterp_c_test_main)
*     dtest_wrap_libc(cache_tests TIME)
*   and in a source that needs the wrap, as a test of code that reads time()
* itself does:
*     #include "djinterp/modules/test/c/test_wrap.h"
*     #if D_TEST_WRAPPED_TIME
*         ...
*     #endif
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What is wrapped is
* the link's, as dtest_wrap_libc chooses.
*
* CONFIGURATION
* -------------
*   D_TEST_WRAPPED_TIME is 1 in a program whose link wraps the time calls,
* as dtest_wrap_libc defines it for the program's sources, and 0 otherwise.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_wrap.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS WRAPPED
    ---------------
    1.  D_TEST_WRAPPED_TIME
*/

#ifndef DJINTERP_C_TEST_WRAP_H
#define DJINTERP_C_TEST_WRAP_H 1


//==============================================================================
// 1.  WHAT IS WRAPPED
//==============================================================================

// 1.1
// D_TEST_WRAPPED_TIME
//   constant: 1 in a program whose link wraps the C library's time calls
// (dtest_wrap_libc defines it so for the program's sources), else 0.
#ifndef D_TEST_WRAPPED_TIME
    #define D_TEST_WRAPPED_TIME 0
#endif  // D_TEST_WRAPPED_TIME


#endif  // DJINTERP_C_TEST_WRAP_H
