/*******************************************************************************
* djinterp [test.output]                                           test_report.h
*
* The data model of a DTest run as it is reported, for C.
*   The C face of test_report.hpp. A run is a sequence of modules, a module a
* sequence of unit tests, and a unit test a sequence of assertions (checks).
* Nothing here evaluates anything: a runner fills a report and hands it to a
* renderer, and every figure a rendered report shows (each module's counts of
* assertions and of unit tests, the totals, the pass rates) is derived here,
* so that every face that reads a report shows the same numbers.
*
*       struct dj_test_report        = { title, subtitle, author,
*                                        description, notes; <modules> }
*       struct dj_test_report_module = { name, description; <units> }
*       struct dj_test_report_unit   = { name, description; <checks>;
*                                        verdict; elapsed_ns }
*       struct dj_test_report_check  = { description, status; the
*                                        assertion's detail; counts; said }
*
*   A unit's verdict is failed when any of its checks failed or errored,
* unless a caller pinned it; a module's and a report's fold their parts'
* verdicts, passing over an empty one.
*
*   Text is held in struct dj_string, so it keeps its length and may hold a
* NUL, as the C++ face's std::string does. A field that was never set has no
* buffer: d_test_report_text reads any of them as a C string, "" for none. To
* set one from bytes that may hold a NUL, assign it with dstring.h's
* d_string_assign_buffer.
*
*   OWNERSHIP AND ADDRESSES. Each struct owns what it holds, and its _free
* releases it all; a zero-filled struct is an empty one. A pointer returned
* into a unit's checks, a module's units or a report's modules stays good
* until the next call that adds to the same array, as a reference into the
* C++ face's std::vector does. A failed allocation fails the call that
* needed it and leaves the struct as it was.
*
*   FILE NAMES. d_test_report_file_name folds {module}, {index}, {title},
* {date}, {time} and {ext} into a pattern. It reads the pattern once, so text
* a placeholder brings in is never read as a placeholder in turn; the C++
* face does the same.
*
* HOW TO USE
* ----------
*     struct dj_test_report         report = { 0 };
*     struct dj_test_report_module* m      = NULL;
*
*     d_string_assign_cstr(&report.title, "nightly");
*     m = d_test_report_add_module(&report, "parse", "the parser");
*     d_test_report_module_add_result_unit(m, "empty input", true);
*     exit_code = d_test_report_exit_code(&report);
*     d_test_report_free(&report);
*
* OPTIONS
* -------
*   The pattern a runner passes to d_test_report_file_name.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VERDICT
    -----------
2.  TEXT
    ----
3.  THE CHECK
    ---------
4.  THE UNIT
    --------
5.  THE MODULE
    ----------
6.  THE REPORT
    ----------
7.  PASS RATES
    ----------
8.  FILE NAMES
    ----------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../../../../c/dstring.h"   // dj_string
#include "../test_common.h"          // dj_test_status, dj_test_int
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE VERDICT
//==============================================================================

// dj_test_report_verdict
//   enum: the conclusion of a unit, a module or a whole report, value for
// value the C++ face's DReportVerdict. Held as an int32_t. `empty` is
// "nothing observed"; the rest follow the order a session decides in: any
// failure or error is failed, else any unfinished work is pending, else
// passed.
enum dj_test_report_verdict
{
    D_TEST_REPORT_EMPTY   = 0,  // nothing observed
    D_TEST_REPORT_PASSED  = 1,  // all passed
    D_TEST_REPORT_FAILED  = 2,  // something failed or errored
    D_TEST_REPORT_PENDING = 3   // nothing failed, but something is unfinished
};

/**
 * @brief Gives a verdict's word for a line of status.
 *
 * @param[in] _verdict  the verdict.
 * @return "PASS", "FAIL", "PENDING" or "EMPTY", the last for any value that
 *         is no verdict too: pending and empty both read as no pass, so a
 *         banner never claims success for an unfinished run.
 */
const char*
d_test_report_verdict_word(
    int32_t _verdict
);

/**
 * @brief Says whether a verdict is a clean pass.
 *
 * @param[in] _verdict  the verdict.
 * @return `true` when it is D_TEST_REPORT_PASSED.
 */
bool
d_test_report_verdict_is_pass(
    int32_t _verdict
);

/**
 * @brief Folds counts of each status into a verdict, in the canonical order:
 *        empty, then failed, then pending, then passed.
 *
 * @param[in] _passed   how many passed.
 * @param[in] _failed   how many failed.
 * @param[in] _skipped  how many were skipped.
 * @param[in] _pending  how many are pending.
 * @param[in] _errors   how many errored.
 * @return D_TEST_REPORT_EMPTY when all are zero; D_TEST_REPORT_FAILED when
 *         any failed or errored; else D_TEST_REPORT_PENDING when any is
 *         pending; else D_TEST_REPORT_PASSED (skips alone pass).
 */
int32_t
d_test_report_verdict_from_counts(
    size_t _passed,
    size_t _failed,
    size_t _skipped,
    size_t _pending,
    size_t _errors
);


//==============================================================================
// 2.  TEXT
//==============================================================================

/**
 * @brief Reads one of the report's texts as a C string.
 *
 * @param[in] _text  the text; may be `NULL`.
 * @return its characters, NUL-terminated; "" when `_text` is `NULL` or was
 *         never set.
 */
const char*
d_test_report_text(
    const struct dj_string* _text
);


//==============================================================================
// 3.  THE CHECK
//==============================================================================

// dj_test_report_check
//   struct: one assertion of a unit test, the rendered report's "[PASS] ...
// succeeded" line: a description paired with the status it resolved to, and,
// for the report's table of assertions, the expression asserted with the
// values expected and found. A row may stand for a whole test function
// (`counted`), with how many checks it made and how many failed, and what it
// said: each failed check as "FAIL file:line: text", a skip's reason, its
// notes.
struct dj_test_report_check
{
    struct dj_string  description;    // what it checked
    dj_test_status    status;         // what it resolved to
    struct dj_string  expression;     // the expression asserted (ASSERTION)
    struct dj_string  expected;       // the value expected, as text
    struct dj_string  actual;         // the value found, as text
    bool              counted;        // whether its checks were counted
    size_t            count;          // how many it made
    size_t            count_failed;   // how many of those failed
    struct dj_string* said;           // what it said, in order
    size_t            said_count;     // how many lines it said
    size_t            said_capacity;  // the room for them
    bool              timed;          // whether it was timed
    double            elapsed_ns;     // its time, in nanoseconds
    bool              not_run;        // whether the run stopped before it,
                                      // which leaves it pending: NOT RUN
};

/**
 * @brief Makes an empty, pending check.
 *
 * @param[out] _check  the check; nothing is done when it is `NULL`.
 * @post It holds no text, and its status is D_TEST_STATUS_PENDING.
 */
void
d_test_report_check_init(
    struct dj_test_report_check* _check
);

/**
 * @brief Makes a check with a description and the status it resolved to.
 *
 * @warning Allocates.
 *
 * @param[out] _check        the check.
 * @param[in]  _description  what it checked; `NULL` for none.
 * @param[in]  _status       what it resolved to.
 * @return `false` when `_check` is `NULL` or memory could not be had; the
 *         check is then empty and pending.
 */
bool
d_test_report_check_init_with(
    struct dj_test_report_check* _check,
    const char*                  _description,
    dj_test_status               _status
);

/**
 * @brief Makes a check that also carries its assertion's detail: the
 *        expression asserted and the values expected and found, as text.
 *
 * @warning Allocates.
 *
 * @param[out] _check        the check.
 * @param[in]  _description  what it checked; `NULL` for none.
 * @param[in]  _status       what it resolved to.
 * @param[in]  _expression   the expression asserted; `NULL` for none.
 * @param[in]  _expected     the value expected; `NULL` for none.
 * @param[in]  _actual       the value found; `NULL` for none.
 * @return `false` when `_check` is `NULL` or memory could not be had; the
 *         check is then empty and pending.
 */
bool
d_test_report_check_init_detail(
    struct dj_test_report_check* _check,
    const char*                  _description,
    dj_test_status               _status,
    const char*                  _expression,
    const char*                  _expected,
    const char*                  _actual
);

/**
 * @brief Adds a line to what a check said, as text that may hold a NUL.
 *
 * @warning Allocates.
 *
 * @param[in,out] _check   the check.
 * @param[in]     _text    the line's bytes; may be `NULL` when `_length` is 0.
 * @param[in]     _length  how many bytes.
 * @return `false` when `_check` is `NULL`, `_text` is `NULL` with a length,
 *         or memory could not be had; the check is then as it was.
 */
bool
d_test_report_check_say_n(
    struct dj_test_report_check* _check,
    const char*                  _text,
    size_t                       _length
);

/**
 * @brief Adds a line to what a check said.
 *
 * @warning Allocates.
 *
 * @param[in,out] _check  the check.
 * @param[in]     _text   the line, NUL-terminated.
 * @return `false` when either is `NULL` or memory could not be had; the
 *         check is then as it was.
 */
bool
d_test_report_check_say(
    struct dj_test_report_check* _check,
    const char*                  _text
);

/**
 * @brief Says whether a check resolved to passed.
 *
 * @param[in] _check  the check.
 * @return `true` when its status is D_TEST_STATUS_PASSED; `false` for `NULL`.
 */
bool
d_test_report_check_passed(
    const struct dj_test_report_check* _check
);

/**
 * @brief Gives how many checks a row stands for: its counted ones, or itself.
 *
 * @param[in] _check  the check.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_check_checks_made(
    const struct dj_test_report_check* _check
);

/**
 * @brief Gives how many of a row's checks passed. An uncounted row that is
 *        skipped or pending is made but neither passed nor failed.
 *
 * @param[in] _check  the check.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_check_checks_passed(
    const struct dj_test_report_check* _check
);

/**
 * @brief Gives how many of a row's checks failed; failed takes in errored.
 *
 * @param[in] _check  the check.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_check_checks_failed(
    const struct dj_test_report_check* _check
);

/**
 * @brief Releases what a check holds.
 *
 * @param[in,out] _check  the check; may be `NULL`.
 * @post It is empty and pending, as d_test_report_check_init leaves it.
 */
void
d_test_report_check_free(
    struct dj_test_report_check* _check
);


//==============================================================================
// 4.  THE UNIT
//==============================================================================

// dj_test_report_unit
//   struct: one unit test: a named group of checks, with its own verdict and
// its time on the wall clock, if it was timed. The verdict is derived from
// the checks each time one is added (failed when any failed or errored)
// until a caller pins it with d_test_report_unit_set_verdict. A runner whose
// tests are themselves leaves models each as a unit of one check.
struct dj_test_report_unit
{
    struct dj_string             name;            // its name
    struct dj_string             description;     // its descriptor, if any
    struct dj_test_report_check* checks;          // its checks, in order
    size_t                       check_count;     // how many
    size_t                       check_capacity;  // the room for them
    int32_t                      verdict;         // derived, or pinned
    dj_test_int                  elapsed_ns;      // its time, in nanoseconds
    bool                         pinned;          // whether the verdict was
                                                  // pinned
};

/**
 * @brief Makes an empty, unnamed unit.
 *
 * @param[out] _unit  the unit; nothing is done when it is `NULL`.
 */
void
d_test_report_unit_init(
    struct dj_test_report_unit* _unit
);

/**
 * @brief Makes a named, empty unit, with a descriptor (a spec block's, say)
 *        rendered as the test card's line of description.
 *
 * @warning Allocates.
 *
 * @param[out] _unit         the unit.
 * @param[in]  _name         its name; `NULL` for none.
 * @param[in]  _description  its descriptor; `NULL` for none.
 * @return `false` when `_unit` is `NULL` or memory could not be had; the
 *         unit is then empty.
 */
bool
d_test_report_unit_init_named(
    struct dj_test_report_unit* _unit,
    const char*                 _name,
    const char*                 _description
);

/**
 * @brief Adds a check with a description and a status.
 *
 * @warning Allocates.
 *
 * @param[in,out] _unit         the unit.
 * @param[in]     _description  what it checked; `NULL` for none.
 * @param[in]     _status       what it resolved to.
 * @return the stored check, good until the unit next grows; `NULL` when
 *         `_unit` is `NULL` or memory could not be had, the unit then as it
 *         was.
 * @post Unless the verdict was pinned, it is derived again from the checks.
 */
struct dj_test_report_check*
d_test_report_unit_add_check(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    dj_test_status              _status
);

/**
 * @brief Adds a check carrying its assertion's detail.
 *
 * @warning Allocates.
 *
 * @param[in,out] _unit         the unit.
 * @param[in]     _description  what it checked; `NULL` for none.
 * @param[in]     _status       what it resolved to.
 * @param[in]     _expression   the expression asserted; `NULL` for none.
 * @param[in]     _expected     the value expected; `NULL` for none.
 * @param[in]     _actual       the value found; `NULL` for none.
 * @return the stored check; `NULL` when `_unit` is `NULL` or memory could not
 *         be had, the unit then as it was.
 * @post Unless the verdict was pinned, it is derived again from the checks.
 */
struct dj_test_report_check*
d_test_report_unit_add_check_detail(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    dj_test_status              _status,
    const char*                 _expression,
    const char*                 _expected,
    const char*                 _actual
);

/**
 * @brief Adds a check built whole, such as a counted row, taking what it
 *        holds.
 *
 * @warning Allocates.
 *
 * @param[in,out] _unit   the unit.
 * @param[in,out] _check  the check; on success it is left empty and pending,
 *                        its texts now the unit's.
 * @return the stored check; `NULL` when either is `NULL` or memory could not
 *         be had, both then as they were.
 * @post Unless the verdict was pinned, it is derived again from the checks.
 */
struct dj_test_report_check*
d_test_report_unit_take_check(
    struct dj_test_report_unit*  _unit,
    struct dj_test_report_check* _check
);

/**
 * @brief Adds a check that passed or failed as `_ok` says: the natural call
 *        for a runner that records a boolean leaf.
 *
 * @warning Allocates.
 *
 * @param[in,out] _unit         the unit.
 * @param[in]     _description  what it checked; `NULL` for none.
 * @param[in]     _ok           whether it passed.
 * @return the stored check; `NULL` as d_test_report_unit_add_check.
 */
struct dj_test_report_check*
d_test_report_unit_add_result(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    bool                        _ok
);

/**
 * @brief Adds a check that passed or failed as `_ok` says, with its
 *        assertion's detail. The expression doubles as its description, so
 *        a live console line reads it, and the values fill the report's
 *        EXPECTED and ACTUAL columns.
 *
 * @warning Allocates.
 *
 * @param[in,out] _unit        the unit.
 * @param[in]     _expression  the expression asserted; `NULL` for none.
 * @param[in]     _expected    the value expected; `NULL` for none.
 * @param[in]     _actual      the value found; `NULL` for none.
 * @param[in]     _ok          whether it passed.
 * @return the stored check; `NULL` as d_test_report_unit_add_check.
 */
struct dj_test_report_check*
d_test_report_unit_add_result_detail(
    struct dj_test_report_unit* _unit,
    const char*                 _expression,
    const char*                 _expected,
    const char*                 _actual,
    bool                        _ok
);

/**
 * @brief Pins a unit's verdict, so later checks no longer derive it: for a
 *        unit whose conclusion is decided by something other than its
 *        recorded checks.
 *
 * @param[in,out] _unit     the unit; nothing is done when it is `NULL`.
 * @param[in]     _verdict  the verdict.
 */
void
d_test_report_unit_set_verdict(
    struct dj_test_report_unit* _unit,
    int32_t                     _verdict
);

/**
 * @brief Says whether a unit's verdict is a clean pass.
 *
 * @param[in] _unit  the unit.
 * @return `true` when it is; `false` for `NULL`.
 */
bool
d_test_report_unit_passed(
    const struct dj_test_report_unit* _unit
);

/**
 * @brief Gives a unit's count of assertions: a counted row adds the checks it
 *        counted, any other row one.
 *
 * @param[in] _unit  the unit.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_unit_total_checks(
    const struct dj_test_report_unit* _unit
);

/**
 * @brief Gives how many of a unit's assertions passed.
 *
 * @param[in] _unit  the unit.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_unit_passed_checks(
    const struct dj_test_report_unit* _unit
);

/**
 * @brief Gives how many of a unit's assertions failed or errored.
 *
 * @param[in] _unit  the unit.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_unit_failed_checks(
    const struct dj_test_report_unit* _unit
);

/**
 * @brief Releases what a unit holds, its checks with it.
 *
 * @param[in,out] _unit  the unit; may be `NULL`.
 * @post It is empty, as d_test_report_unit_init leaves it.
 */
void
d_test_report_unit_free(
    struct dj_test_report_unit* _unit
);


//==============================================================================
// 5.  THE MODULE
//==============================================================================

// dj_test_report_module
//   struct: one module: a named, described group of unit tests. It derives
// the tally of unit tests (over the units' verdicts) and that of assertions
// (over every check of every unit), so a renderer reads "X/Y unit tests" and
// "X/Y assertions" straight off it.
struct dj_test_report_module
{
    struct dj_string            name;           // its name
    struct dj_string            description;    // its description
    struct dj_test_report_unit* units;          // its unit tests, in order
    size_t                      unit_count;     // how many
    size_t                      unit_capacity;  // the room for them
};

/**
 * @brief Makes an empty, unnamed module.
 *
 * @param[out] _module  the module; nothing is done when it is `NULL`.
 */
void
d_test_report_module_init(
    struct dj_test_report_module* _module
);

/**
 * @brief Makes a named, described, empty module.
 *
 * @warning Allocates.
 *
 * @param[out] _module       the module.
 * @param[in]  _name         its name; `NULL` for none.
 * @param[in]  _description  its description; `NULL` for none.
 * @return `false` when `_module` is `NULL` or memory could not be had; the
 *         module is then empty.
 */
bool
d_test_report_module_init_named(
    struct dj_test_report_module* _module,
    const char*                   _name,
    const char*                   _description
);

/**
 * @brief Adds a new, named unit to fill.
 *
 * @warning Allocates.
 *
 * @param[in,out] _module       the module.
 * @param[in]     _name         the unit's name; `NULL` for none.
 * @param[in]     _description  its descriptor; `NULL` for none.
 * @return the stored unit, good until the module next grows; `NULL` when
 *         `_module` is `NULL` or memory could not be had, the module then as
 *         it was.
 */
struct dj_test_report_unit*
d_test_report_module_add_unit(
    struct dj_test_report_module* _module,
    const char*                   _name,
    const char*                   _description
);

/**
 * @brief Adds a unit built whole, taking what it holds.
 *
 * @warning Allocates.
 *
 * @param[in,out] _module  the module.
 * @param[in,out] _unit    the unit; on success it is left empty.
 * @return the stored unit; `NULL` when either is `NULL` or memory could not
 *         be had, both then as they were.
 */
struct dj_test_report_unit*
d_test_report_module_take_unit(
    struct dj_test_report_module* _module,
    struct dj_test_report_unit*   _unit
);

/**
 * @brief Adds a unit named `_name` of one check, of the same name, that
 *        passed or failed as `_ok` says: the natural shape for a runner whose
 *        tests are leaves.
 *
 * @warning Allocates.
 *
 * @param[in,out] _module  the module.
 * @param[in]     _name    the unit's name, and its check's; `NULL` for none.
 * @param[in]     _ok      whether it passed.
 * @return the stored unit; `NULL` when `_module` is `NULL` or memory could
 *         not be had, the module then as it was.
 */
struct dj_test_report_unit*
d_test_report_module_add_result_unit(
    struct dj_test_report_module* _module,
    const char*                   _name,
    bool                          _ok
);

/**
 * @brief Gives how many unit tests a module has.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_total_units(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives how many of a module's unit tests passed.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_passed_units(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives how many of a module's unit tests did not pass: those that
 *        failed, and those neither passed nor empty.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_failed_units(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives a module's count of assertions, over every check.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_total_checks(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives how many of a module's assertions passed.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_passed_checks(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives how many of a module's assertions failed or errored.
 *
 * @param[in] _module  the module.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_module_failed_checks(
    const struct dj_test_report_module* _module
);

/**
 * @brief Gives a module's conclusion, folded over its units' verdicts; an
 *        empty unit is passed over.
 *
 * @param[in] _module  the module.
 * @return the verdict; D_TEST_REPORT_EMPTY for `NULL`.
 */
int32_t
d_test_report_module_verdict(
    const struct dj_test_report_module* _module
);

/**
 * @brief Says whether a module's verdict is a clean pass.
 *
 * @param[in] _module  the module.
 * @return `true` when it is; `false` for `NULL`.
 */
bool
d_test_report_module_passed(
    const struct dj_test_report_module* _module
);

/**
 * @brief Releases what a module holds, its units with it.
 *
 * @param[in,out] _module  the module; may be `NULL`.
 * @post It is empty, as d_test_report_module_init leaves it.
 */
void
d_test_report_module_free(
    struct dj_test_report_module* _module
);


//==============================================================================
// 6.  THE REPORT
//==============================================================================

// dj_test_report
//   struct: the whole run as it is reported: the document's metadata, the
// modules in order, and a block of notes in free form (the "implementation
// notes & recommendations" section). Its tallies roll each module's figures
// up across the run; its verdict folds the modules' verdicts. Set its texts
// with dstring.h's d_string_assign_cstr or d_string_assign_buffer.
struct dj_test_report
{
    struct dj_string              title;            // the document's title
    struct dj_string              subtitle;         // its subtitle
    struct dj_string              author;           // its author
    struct dj_string              description;      // the run's description
    struct dj_string              notes;            // notes in free form
    struct dj_test_report_module* modules;          // the modules, in order
    size_t                        module_count;     // how many
    size_t                        module_capacity;  // the room for them
};

/**
 * @brief Makes an empty, untitled report.
 *
 * @param[out] _report  the report; nothing is done when it is `NULL`.
 */
void
d_test_report_init(
    struct dj_test_report* _report
);

/**
 * @brief Adds a new module with a name and a description, to fill.
 *
 * @warning Allocates.
 *
 * @param[in,out] _report       the report.
 * @param[in]     _name         the module's name; `NULL` for none.
 * @param[in]     _description  its description; `NULL` for none.
 * @return the stored module, good until the report next grows; `NULL` when
 *         `_report` is `NULL` or memory could not be had, the report then as
 *         it was.
 */
struct dj_test_report_module*
d_test_report_add_module(
    struct dj_test_report* _report,
    const char*            _name,
    const char*            _description
);

/**
 * @brief Adds a module built whole, taking what it holds.
 *
 * @warning Allocates.
 *
 * @param[in,out] _report  the report.
 * @param[in,out] _module  the module; on success it is left empty.
 * @return the stored module; `NULL` when either is `NULL` or memory could not
 *         be had, both then as they were.
 */
struct dj_test_report_module*
d_test_report_take_module(
    struct dj_test_report*        _report,
    struct dj_test_report_module* _module
);

/**
 * @brief Gives how many modules a run has.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_total_modules(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's modules passed.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_passed_modules(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's modules did not pass; an empty module is
 *        among them, as the C++ face counts it.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_failed_modules(
    const struct dj_test_report* _report
);

/**
 * @brief Gives a run's count of unit tests, across modules.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_total_units(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's unit tests passed.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_passed_units(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's unit tests did not pass.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_failed_units(
    const struct dj_test_report* _report
);

/**
 * @brief Gives a run's count of assertions, across modules.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_total_checks(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's assertions passed.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_passed_checks(
    const struct dj_test_report* _report
);

/**
 * @brief Gives how many of a run's assertions failed or errored.
 *
 * @param[in] _report  the report.
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_report_failed_checks(
    const struct dj_test_report* _report
);

/**
 * @brief Gives a run's conclusion, folded over its modules' verdicts; an
 *        empty module is passed over.
 *
 * @param[in] _report  the report.
 * @return the verdict; D_TEST_REPORT_EMPTY for `NULL`.
 */
int32_t
d_test_report_verdict(
    const struct dj_test_report* _report
);

/**
 * @brief Says whether a run is clean: its verdict is a pass.
 *
 * @param[in] _report  the report.
 * @return `true` when it is; `false` for `NULL`.
 */
bool
d_test_report_passed(
    const struct dj_test_report* _report
);

/**
 * @brief Gives the process's conventional result for a test executable.
 *
 * @param[in] _report  the report.
 * @return 0 when the run passed, 1 otherwise, `NULL` included.
 */
int
d_test_report_exit_code(
    const struct dj_test_report* _report
);

/**
 * @brief Releases what a report holds, its modules with it.
 *
 * @param[in,out] _report  the report; may be `NULL`.
 * @post It is empty, as d_test_report_init leaves it.
 */
void
d_test_report_free(
    struct dj_test_report* _report
);


//==============================================================================
// 7.  PASS RATES
//==============================================================================

/**
 * @brief Appends `_passed` of `_total` as a percentage, "NN.NN%", to two
 *        places, as the rendered summaries show it.
 *
 * @warning Allocates.
 *
 * @param[in]     _passed  how many passed.
 * @param[in]     _total   how many in all.
 * @param[in,out] _out     the string to append to.
 * @return `false` when `_out` is `NULL` or memory could not be had. A total
 *         of zero gives "0.00%", never a division by zero.
 */
bool
d_test_report_pass_rate(
    size_t            _passed,
    size_t            _total,
    struct dj_string* _out
);

/**
 * @brief Appends the fraction "passed/total", such as "80/93".
 *
 * @warning Allocates.
 *
 * @param[in]     _passed  how many passed.
 * @param[in]     _total   how many in all.
 * @param[in,out] _out     the string to append to.
 * @return `false` when `_out` is `NULL` or memory could not be had.
 */
bool
d_test_report_ratio(
    size_t            _passed,
    size_t            _total,
    struct dj_string* _out
);


//==============================================================================
// 8.  FILE NAMES
//==============================================================================

/**
 * @brief Appends a file name's pattern lowered into a concrete name, the
 *        run's facts folded in, {date} and {time} from the local clock now.
 *
 * @warning Allocates.
 *
 * @param[in]     _pattern  the pattern; `NULL` or "" for "{module}.{ext}".
 * @param[in]     _module   the module's name, for {module}; `NULL` for "".
 * @param[in]     _index    the module's place, for {index}.
 * @param[in]     _title    the report's title, for {title}; `NULL` for "".
 * @param[in]     _ext      the document's extension without its dot, for
 *                          {ext}; `NULL` for "".
 * @param[in,out] _out      the string to append to.
 * @return `false` when `_out` is `NULL` or memory could not be had.
 *
 * The placeholders are:
 *
 *     {module}  the module's name     (cleaned for the file system)
 *     {index}   the module's place    (decimal, from zero)
 *     {title}   the report's title    (cleaned; empty if unset)
 *     {date}    the run's date        (YYYYMMDD, local clock; empty when
 *                                      the clock cannot be read)
 *     {time}    the run's time        (HHMMSS, likewise)
 *     {ext}     the document's extension (such as "pdf"), without its dot
 *
 * Cleaning replaces each character hostile to a file name (path separators,
 * wildcards, reserved punctuation, control characters, whitespace) with '_'.
 * The pattern's literal parts, with any folder the caller puts first, are
 * kept as they are. The pattern is read once: text a placeholder brings in is
 * not read again.
 */
bool
d_test_report_file_name(
    const char*       _pattern,
    const char*       _module,
    size_t            _index,
    const char*       _title,
    const char*       _ext,
    struct dj_string* _out
);

/**
 * @brief As d_test_report_file_name, with {date} and {time} given: for a
 *        caller that names a whole run's files at one moment, and for tests.
 *
 * @warning Allocates.
 *
 * @param[in]     _pattern  the pattern; `NULL` or "" for "{module}.{ext}".
 * @param[in]     _module   the module's name; `NULL` for "".
 * @param[in]     _index    the module's place.
 * @param[in]     _title    the report's title; `NULL` for "".
 * @param[in]     _ext      the extension, without its dot; `NULL` for "".
 * @param[in]     _date     the text for {date}, as it is; `NULL` for "".
 * @param[in]     _time     the text for {time}, as it is; `NULL` for "".
 * @param[in,out] _out      the string to append to.
 * @return `false` when `_out` is `NULL` or memory could not be had.
 */
bool
d_test_report_file_name_at(
    const char*       _pattern,
    const char*       _module,
    size_t            _index,
    const char*       _title,
    const char*       _ext,
    const char*       _date,
    const char*       _time,
    struct dj_string* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_H
