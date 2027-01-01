/*******************************************************************************
* djinterp [desc]                                           desc_session_tests.h
*
*   desc's tests: the engine (tokens, exact numbers, lexicons, English, the
* grammar, reading and writing), its frontend to parsegen, step 5's parser,
* sums in sentences, its first receiver, a min_stack spoken to in words, and a
* style sheet told its rules in sentences. Every reply the stack writes is read
* back to the term it was written from: what desc can say, it can read.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DESC_SESSION_TESTS_H
#define DJINTERP_TESTS_C_DESC_SESSION_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the engine, under desc's module, each test in the block of the
 *        header it tests.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's data, as desc_gen makes it and the engine reads it: the
 *        feature layout, features by name, forms by rules, live words, the
 *        pack.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_data(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's frontend to parsegen (desc_lr.h): a small grammar's
 *        conflicts found and declared, lines' findings, and English's core
 *        grammar with every conflict of its tables declared.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_lr(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds step 5's parser (desc_glr.c): a session reads with it, or with
 *        the chart reader it replaced, kept as its oracle; the two read alike;
 *        a filler word left out at a cost (DS6 A), never read as a new word
 *        (DS7 A); a category that reads no words, and one that begins with
 *        itself, read by the parser; where nothing reads, the parser's own
 *        message (DS8 A, DS9 C); and a slip said back as it would be written
 *        (L22 A).
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_glr(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds sums in sentences (desc_calc.h, the parser plan's step 6): a sum
 *        read where a number stands, by the parser and the chart reader alike;
 *        its value worked out exactly; said without leaning on which operator
 *        binds first, or in the written style; and read back as itself.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_calc(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds packs (desc_pack.h, the parser plan's step 7): one loaded, read,
 *        held and unloaded; load order; a pack's text held to its spec and
 *        limits; its refusals; stamps and checks; and scoped senses (L21 A).
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_packs(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds verb frames (desc_frames.c, the parser plan's step 8): a verb's
 *        frame= fields, adjunct lines, readings held to frames and why one is
 *        not, a relative clause's verb and its phrases, roles written as frames
 *        mark them, the lookups a session keeps, and the stack's frames.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_frames(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds the word form (desc_elicit.h, the parser plan's step 8): its
 *        questions read and refused, a verb's frames, phrases, roles and forms,
 *        a noun's plural, flags and sense, an adjective's and an adverb's
 *        questions, answers refused, the check, and the line, corpus and review
 *        row it gives.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_elicit(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds logic forms (desc_logic.h; DS99 A, DS101 A): the ways to say a
 *        thing read into one form, and its one sentence; rules; refusals; a
 *        receiver given forms; and a domain's declarations refused and checked.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_logic(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds a min_stack in words (container/stack/min_stack_desc.h): its
 *        commands, questions and descriptions, its refusals and suggestions,
 *        echo, and every reply read back; call it after d_tests_desc.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_min_stack(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds a style sheet told in sentences (tools/dawk/dss_desc.h; DS100 A):
 *        each sentence's rule, its one sentence and its selectors; what is no
 *        rule of a sheet, and why; and words that do not read.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_dss(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DESC_SESSION_TESTS_H
