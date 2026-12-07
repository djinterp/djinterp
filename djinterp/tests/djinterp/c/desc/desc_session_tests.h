/*******************************************************************************
* djinterp [c][desc]                                        desc_session_tests.h
*
*   desc's tests: the engine (tokens, exact numbers, lexicons, English, the
* grammar, reading and writing), its frontend to parsegen, step 5's parser,
* and its first receiver, a min_stack spoken to in words. Every reply the
* stack writes is read back to the term it was written from: what desc can
* say, it can read.
*
*
* path:      /tests/djinterp/c/desc/desc_session_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.06
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DESC_SESSION_TESTS_H
#define DJINTERP_TESTS_C_DESC_SESSION_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/*
d_tests_desc
  section: the engine, under desc's module, each test in the block of the
header it tests.
*/
void d_tests_desc(
    struct dj_test_suite* _suite
);

/*
d_tests_desc_data
  section: desc's data, as gen_desc.py makes it and the engine reads it:
the feature layout, features by name, forms by rules, live words, the pack.
*/
void d_tests_desc_data(
    struct dj_test_suite* _suite
);

/*
d_tests_desc_lr
  section: desc's frontend to parsegen (desc_lr.h): a small grammar's
conflicts found and declared, lines' findings, and English's core grammar
with every conflict of its tables declared.
*/
void d_tests_desc_lr(
    struct dj_test_suite* _suite
);

/*
d_tests_desc_glr
  section: step 5's parser (desc_glr.c): a session reads with it, or with
the chart reader it replaced, kept as its oracle; the two read alike; a
filler word left out at a cost (DS6 A), never read as a new word (DS7 A);
a category that reads no words, and one that begins with itself, read by
the parser; where nothing reads, the parser's own message (DS8 A, DS9 C);
and a slip said back as it would be written (L22 A).
*/
void d_tests_desc_glr(
    struct dj_test_suite* _suite
);

/*
d_tests_desc_min_stack
  section: a min_stack in words (container/stack/min_stack_desc.h): its
commands, questions and descriptions, its refusals and suggestions, echo,
and every reply read back; call it after d_tests_desc.
*/
void d_tests_desc_min_stack(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DESC_SESSION_TESTS_H
