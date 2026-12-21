/*******************************************************************************
* djinterp [test.output]                                   test_report_content.h
*
* What the report's content keys render, for C.
*   The C face of test_report_content.hpp: the content half of the report's
* layout-driven render. A report's layout term (test_layout.h) carries only
* structure and names its content by key; this header binds those keys to
* calls on a struct dj_doc_renderer over the report's model, and is the one
* place in the C render path that knows what a check looks like. A parity
* block of the C++ suite holds it to the C++, byte for byte through each
* renderer.
*
*   The keys are positional and stable:
*
*     run.summary         the whole run's figures
*     module.<m>.summary  one module's figures
*     unit.<m>.<u>        one unit's table of assertions
*
* test_layout.h makes the same keys when it folds the report, so the two
* halves agree by construction. A key not bound is a graceful hole, not a
* failure: d_test_report_resolve_content says it found nothing.
*
*   A unit's assertions go through the renderer's table protocol, so one
* emission serves monospace, Markdown, the markup dialects and PDF. Each
* result cell carries a `style` hint (`verdict.pass` and the rest) that a PDF
* or HTML dialect turns into a coloured verdict and a plain one drops.
*
*   Nothing here allocates but the hint bags each emitter fills and frees;
* the keys and the figures are written into the caller's buffers.
*
* HOW TO USE
* ----------
*   test_layout.h binds its body keys to d_test_report_resolve_content; the
* page design (test_report_document.h) calls the emitters directly.
*
*     char key[D_TEST_REPORT_KEY_CAPACITY];
*     bool found = false;
*     d_test_report_resolve_content(&report,
*                                   d_test_report_key_unit(0, 1, key),
*                                   &renderer,
*                                   &found);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report_content.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KEYS
    --------
    1.  D_TEST_REPORT_KEY_CAPACITY
    2.  d_test_report_key_run_summary
    3.  d_test_report_key_module_summary
    4.  d_test_report_key_unit
2.  FORMATTING
    ----------
    1.  d_test_report_status_text
    2.  d_test_report_status_style
    3.  D_TEST_REPORT_TALLY_CAPACITY
    4.  d_test_report_tally_text
3.  THE EMITTERS
    ------------
4.  BINDING
    -------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_CONTENT_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_CONTENT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"                          // framework root
#include "../../../../c/util/document/document_renderer.h"  // dj_doc_renderer
#include "../test_common.h"                                 // dj_test_status
#include "./test_report.h"                                  // dj_test_report


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE KEYS
//==============================================================================

// 1.1    D_TEST_REPORT_KEY_CAPACITY
//------------------------------------------------------------------------------
// D_TEST_REPORT_KEY_CAPACITY
//   macro: the bytes a buffer for any key needs, its terminator counted:
// "unit." and two places of 20 digits each, a dot, and room to spare.
#define D_TEST_REPORT_KEY_CAPACITY 64

// 1.2    d_test_report_key_run_summary
//------------------------------------------------------------------------------
/**
 * @brief Gives the key naming the whole run's figures.
 *
 * @return "run.summary", which lasts the program.
 */
const char*
d_test_report_key_run_summary(
    void
);

// 1.3    d_test_report_key_module_summary
//------------------------------------------------------------------------------
/**
 * @brief Writes the key naming module `_m`'s figures.
 *
 * @param[in]  _m       the module's place.
 * @param[out] _buffer  at least D_TEST_REPORT_KEY_CAPACITY bytes.
 * @return `_buffer`, holding "module.<m>.summary"; `NULL` when `_buffer` is.
 */
char*
d_test_report_key_module_summary(
    size_t _m,
    char*  _buffer
);

// 1.4    d_test_report_key_unit
//------------------------------------------------------------------------------
/**
 * @brief Writes the key naming unit `_u` of module `_m`: its table of
 *        assertions.
 *
 * @param[in]  _m       the module's place.
 * @param[in]  _u       the unit's place in it.
 * @param[out] _buffer  at least D_TEST_REPORT_KEY_CAPACITY bytes.
 * @return `_buffer`, holding "unit.<m>.<u>"; `NULL` when `_buffer` is.
 */
char*
d_test_report_key_unit(
    size_t _m,
    size_t _u,
    char*  _buffer
);


//==============================================================================
// 2.  FORMATTING
//==============================================================================

// 2.1    d_test_report_status_text
//------------------------------------------------------------------------------
/**
 * @brief Gives a check's status as a short column token.
 *
 * @param[in] _status  the status.
 * @return "PASS", "FAIL", "SKIP", "....." for pending, or "ERROR"; "?" for
 *         none of them.
 */
const char*
d_test_report_status_text(
    dj_test_status _status
);

// 2.2    d_test_report_status_style
//------------------------------------------------------------------------------
/**
 * @brief Gives the style's name a status carries, for a dialect with a
 *        registry of styles (the canvas's registered styles, HTML's class);
 *        a dialect without one ignores it.
 *
 * @param[in] _status  the status.
 * @return "verdict.pass" and the rest; "" for none of them.
 */
const char*
d_test_report_status_style(
    dj_test_status _status
);

// 2.3    D_TEST_REPORT_TALLY_CAPACITY
//------------------------------------------------------------------------------
// D_TEST_REPORT_TALLY_CAPACITY
//   macro: the bytes a buffer for any tally needs, its terminator counted.
#define D_TEST_REPORT_TALLY_CAPACITY 48

// 2.4    d_test_report_tally_text
//------------------------------------------------------------------------------
/**
 * @brief Writes "passed / total", the figure every summary repeats.
 *
 * @param[in]  _passed  how many passed.
 * @param[in]  _total   how many in all.
 * @param[out] _buffer  at least D_TEST_REPORT_TALLY_CAPACITY bytes.
 * @return `_buffer`; `NULL` when `_buffer` is.
 */
char*
d_test_report_tally_text(
    size_t _passed,
    size_t _total,
    char*  _buffer
);


//==============================================================================
// 3.  THE EMITTERS
//==============================================================================

/**
 * @brief Emits one unit's assertions as a table: RESULT, #, ASSERTION,
 *        EXPECTED, ACTUAL, after the unit's description as a paragraph when
 *        it has one.
 *
 * @warning Allocates.
 *
 * @param[in] _unit      the unit.
 * @param[in] _renderer  the renderer.
 * @return `false` when a pointer is `NULL`, memory could not be had, or a
 *         call failed; the emission stops there.
 *
 * A check with no expression shows its description in the ASSERTION column,
 * so a bare pass or fail degrades cleanly and one that records values fills
 * the value columns in.
 */
bool
d_test_report_emit_unit_table(
    const struct dj_test_report_unit* _unit,
    const struct dj_doc_renderer*     _renderer
);

/**
 * @brief Emits one module's figures as labelled values, after its
 *        description as a paragraph when it has one.
 *
 * @warning Allocates.
 *
 * @param[in] _module    the module.
 * @param[in] _renderer  the renderer.
 * @return as d_test_report_emit_unit_table.
 */
bool
d_test_report_emit_module_summary(
    const struct dj_test_report_module* _module,
    const struct dj_doc_renderer*       _renderer
);

/**
 * @brief Emits the whole run's figures: its description, how many modules,
 *        the assertions' tally and the verdict, then its notes.
 *
 * @warning Allocates.
 *
 * @param[in] _report    the report.
 * @param[in] _renderer  the renderer.
 * @return as d_test_report_emit_unit_table.
 */
bool
d_test_report_emit_run_summary(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
);


//==============================================================================
// 4.  BINDING
//==============================================================================

/**
 * @brief Says whether `_report` binds `_key` at all, without rendering
 *        anything.
 *
 * @param[in] _report  the report.
 * @param[in] _key     the key.
 * @return `true` when it binds it; `false` when it does not, or a pointer is
 *         `NULL`.
 */
bool
d_test_report_binds_content(
    const struct dj_test_report* _report,
    const char*                  _key
);

/**
 * @brief Emits the content `_key` names, against `_report`.
 *
 * @warning Allocates.
 *
 * @param[in]  _report    the report.
 * @param[in]  _key       the key.
 * @param[in]  _renderer  the renderer.
 * @param[out] _found     set to whether the key was bound; may be `NULL`.
 * @return `false` when a pointer but `_found` is `NULL` or the emission
 *         failed; an unknown key emits nothing, sets `_found` to `false`
 *         and gives `true`, which the interpreter makes a graceful hole.
 */
bool
d_test_report_resolve_content(
    const struct dj_test_report*  _report,
    const char*                   _key,
    const struct dj_doc_renderer* _renderer,
    bool*                         _found
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_CONTENT_H
