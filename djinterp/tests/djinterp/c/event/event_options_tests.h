/*******************************************************************************
* djinterp [event]                                         event_options_tests.h
*
*   Event's djin and its setting, in DTest's C face: event_options.h's
* functions, each as its header documents it. It has one section, its entry
* point, and the runner in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_options_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_EVENT_OPTIONS_TESTS_H
#define DJINTERP_TESTS_C_EVENT_OPTIONS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds event's djin to a suite: event, under its module, a test for
 *        the djin and one for each setting.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_event_options(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_EVENT_OPTIONS_TESTS_H
