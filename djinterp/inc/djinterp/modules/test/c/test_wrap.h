/*******************************************************************************
* djinterp [test]                                                    test_wrap.h
*
* DTest's wrappers of the C library's own calls: what a program that links
* them gets, and how its sources tell.
*   A test's clock (test_clock.h) reaches djinterp's own clocks and sleeps
* through dtime's time source (dtime.h, section 10), and through them every
* timer of djinterp's; a test's faults (test_fault.h) reach djinterp's own
* file operations through dio's fault hook (dio.h, section 5). Code that
* calls the C library itself - clock_gettime, time and nanosleep, or open,
* read, write, fopen and their kin - reaches them where its program wraps
* those calls: CMake's dtest_wrap_libc (build/cmake/djinterp/dtest_wrap.cmake)
* links djinterp_c_test_wrap (test_wrap.c, test_wrap_files.c) and has the
* link put a wrapper in front of each call, with GNU ld's or lld's --wrap, on
* an ELF system. A time wrapper asks the calling thread's time source first,
* as dtime's own functions do; a file wrapper asks the thread's fault hook,
* as filesys's operations do, unless one of those is under way on the thread.
* Either hands the call to the C library where nothing is set.
*   The same link wraps the fakes a program's CMake writes of a header's
* functions as their wrappers (dtest_fakes' WRAP, test_fake.h's _WRAP
* forms), standing in front of the real functions, which stay linked.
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
*     dtest_wrap_libc(cache_tests TIME FILES)
*   and in a source that needs the wrap, as a test of code that reads time()
* or calls fopen itself does:
*     #include "djinterp/modules/test/c/test_wrap.h"
*     #if D_TEST_WRAPPED_FILES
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
* and D_TEST_WRAPPED_FILES in one whose link wraps the file calls, as
* dtest_wrap_libc defines them for the program's sources; D_TEST_WRAPPED_FAKES
* in one whose link wraps its written fakes' calls, as dtest_fakes does; each
* is 0 otherwise.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_wrap.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS WRAPPED
    ---------------
    1.  D_TEST_WRAPPED_TIME
    2.  D_TEST_WRAPPED_FILES
    3.  D_TEST_WRAPPED_FAKES
2.  THE LINK'S NAMES
    ----------------
    1.  D_INTERNAL_TEST_REAL
    2.  D_INTERNAL_TEST_WRAPPER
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

// 1.2
// D_TEST_WRAPPED_FILES
//   constant: 1 in a program whose link wraps the C library's file calls
// (dtest_wrap_libc defines it so for the program's sources), else 0.
#ifndef D_TEST_WRAPPED_FILES
    #define D_TEST_WRAPPED_FILES 0
#endif  // D_TEST_WRAPPED_FILES

// 1.3
// D_TEST_WRAPPED_FAKES
//   constant: 1 in a program whose link wraps the calls its written fakes
// stand in front of (dtest_fakes' WRAP defines it so for the program's
// sources, test_fake.h's _WRAP forms), else 0.
#ifndef D_TEST_WRAPPED_FAKES
    #define D_TEST_WRAPPED_FAKES 0
#endif  // D_TEST_WRAPPED_FAKES


//==============================================================================
// 2.  THE LINK'S NAMES
//==============================================================================
// A link that wraps a call gives it two names, reserved ones of the linker's
// own choosing. These two make them, so that no source writes one.

// 2.1
// D_INTERNAL_TEST_REAL
//   macro: the name a link gives the wrapped `_name` itself.
#define D_INTERNAL_TEST_REAL(_name)     __real_##_name

// 2.2
// D_INTERNAL_TEST_WRAPPER
//   macro: the name a link sends the calls to `_name` to.
#define D_INTERNAL_TEST_WRAPPER(_name)  __wrap_##_name


#endif  // DJINTERP_C_TEST_WRAP_H
