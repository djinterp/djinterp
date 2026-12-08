/*******************************************************************************
* djinterp [cpp][test]                                           test_report.hpp
*
*   The presentation-side data model for a DTest run.  Where DTestTree /
* DTestSession model execution (a forest of evaluable nodes walked by a
* handler), this header models the result as it is reported: a flat,
* render-ready aggregate that mirrors the shape of the output document -
* a run is a sequence of modules, a module is a sequence of unit tests,
* and a unit test is a sequence of assertions (checks).  Nothing here
* evaluates anything; a report is built by a runner (or by walking a tree)
* and then handed to a renderer (DTestPrinter for text, test_pdf_report
* for PDF).
*
* WHY A SEPARATE MODEL
* --------------------
*   The execution tree is anonymous and rank-ordered; it is the wrong shape
* to drive a report (no module description, no per-unit assertion roll-up,
* no cross-module comprehensive tally).  Rather than overload the tree with
* presentation concerns, the report model is its own small vocabulary that
* any producer can populate and any renderer can consume.  This is the same
* separation the rest of the framework keeps between a value (the tree) and
* its rendered face (the printer).
*
* THE SHAPE (mirrors the rendered document)
* -----------------------------------------
*       DTestReport   = { title / subtitle / author / description ;
*                         <modules> ; notes }
*       DReportModule = { name ; description ; <units> }
*       DReportUnit   = { name ; <checks> ; verdict ; elapsed }
*       DReportCheck  = { description ; status }
*   A check is one assertion line ("[PASS] ... succeeded").  A unit's verdict
* is failed iff any of its checks failed or errored (or it was explicitly
* marked failed), so a unit with a single check is the natural model for a
* runner whose tests are themselves the leaves.
*
* TALLIES
* -------
*   Every figure in the rendered report is derived here, not in the renderer:
* per-module assertion and unit-test counts, the cross-module comprehensive
* totals, and the pass-rate strings.  This keeps the text and PDF faces in
* perfect agreement - they read the same numbers.
*
* FILE NAMING
* -----------
*   expand_report_file_name folds a small placeholder vocabulary ({module},
* {index}, {date}, {time}, {title}, {ext}) into a concrete output filename,
* sanitizing the substituted components so a module name is safe on disk.
* This is the mechanism behind the file_name_pattern option in
* test_options.hpp and the document_per_module layout.
*
* PORTABILITY
* -----------
*   C++11 minimum.  No third-party dependency; only <ctime> for the {date} /
* {time} placeholders.
*
* HOW TO USE
* ----------
*   A runner builds a DTestReport - modules, units, checks - and hands it to a
* renderer; expand_report_file_name names the files.
*
* OPTIONS
* -------
*   The file_name_pattern a runner passes to expand_report_file_name.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/output/test_report.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.26
*                                                            revised: 2026.12.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REPORT VERDICT
    --------------
2.  REPORT CHECK        (one assertion)
    -----------------------------------
3.  REPORT UNIT         (one unit test)
    -----------------------------------
4.  REPORT MODULE       (one module)
    --------------------------------
5.  TEST REPORT         (the whole run)
    -----------------------------------
6.  PASS-RATE HELPERS
    -----------------
7.  FILE-NAME EXPANSION
    -------------------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER: this
                                  // header's floor

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <ctime>    // std::time_t, std::time, std::tm, std::strftime
#include <string>   // std::string
#include <utility>  // unused here
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root
#include "../test_common.hpp"   // DTestStatus
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  REPORT VERDICT
//==============================================================================

// DReportVerdict
//   enum: the overall conclusion of a unit, module, or whole report.
// `empty` is "nothing observed"; the rest follow the same decision order
// the session uses - any failure or error is `failed`, otherwise any
// unfinished work is `pending`, otherwise `passed`.
enum class DReportVerdict
{
    empty   = 0,
    passed  = 1,
    failed  = 2,
    pending = 3
};

// report_verdict_word
//   function: the uppercase PASS / FAIL word for a verdict, suited to a
// status line.  `pending` and `empty` both read as a non-pass so a banner
// never claims success on an unfinished run.
D_NODISCARD D_INLINE const char* report_verdict_word(
    DReportVerdict _v
) D_NOEXCEPT
{
    switch (_v)
    {
        case DReportVerdict::passed:  { return "PASS"; }
        case DReportVerdict::failed:  { return "FAIL"; }
        case DReportVerdict::pending: { return "PENDING"; }
        default:                      { return "EMPTY"; }
    }
}

// report_verdict_is_pass
//   function: true iff _v is the clean-pass verdict.
D_NODISCARD D_INLINE bool report_verdict_is_pass(
    DReportVerdict _v
) D_NOEXCEPT
{
    return (_v == DReportVerdict::passed);
}


NS_INTERNAL

    // verdict_from_counts_helper
    //   helper: fold per-status counts into a DReportVerdict using the
    // canonical order (empty -> failed -> pending -> passed).
    D_NODISCARD D_INLINE DReportVerdict verdict_from_counts_helper(
        std::size_t _passed,
        std::size_t _failed,
        std::size_t _skipped,
        std::size_t _pending,
        std::size_t _errors
    ) D_NOEXCEPT
    {
        const std::size_t total =
            _passed + _failed + _skipped + _pending + _errors;

        if (total == 0)
        {
            return DReportVerdict::empty;
        }

        if ( (_failed > 0) ||
             (_errors > 0) )
        {
            return DReportVerdict::failed;
        }

        if (_pending > 0)
        {
            return DReportVerdict::pending;
        }

        return DReportVerdict::passed;
    }

NS_END  // internal


//==============================================================================
// 2.  REPORT CHECK
//==============================================================================

// DReportCheck
//   struct: one assertion within a unit test - a human-readable
// description paired with the status it resolved to.  This is the
// "[PASS] ... succeeded" line of the rendered report.
struct DReportCheck
{
    std::string description;
    DTestStatus status;

    // Assertion detail, for the per-assertion report table (RESULT / # /
    // ASSERTION / EXPECTED / ACTUAL).  A check may carry only a description
    // (a bare pass/fail leaf); when it also records the asserted expression
    // and the expected / actual values, the report shows them column-wise.
    // Empty by default, so existing checks render exactly as before.
    std::string expression;   // the asserted expression   (ASSERTION column)
    std::string expected;     // rendered expected value    (EXPECTED column)
    std::string actual;       // rendered actual value      (ACTUAL column)

    // Counted checks, for a row that stands for a whole test function, as
    // run_module's rows do (test_defaults.hpp): whether its checks were
    // counted, how many it made, how many of those failed, and what it said,
    // in order (each failed check as "FAIL file:line: text", a skip's reason,
    // its notes). A row whose checks were not counted is one check, of its own
    // status; every constructor makes one.
    bool                     counted;
    std::size_t              count;
    std::size_t              count_failed;
    std::vector<std::string> said;

    // A row's run, for a run that was timed or stopped early: whether it was
    // timed and its time in nanoseconds, and whether the run stopped before
    // it, which leaves it pending and reads NOT RUN.
    bool                     timed;
    double                   elapsed_ns;
    bool                     not_run;

    // DReportCheck
    //   constructor: an empty, pending check.
    DReportCheck()
        : description(),
          status(DTestStatus::pending),
          expression(),
          expected(),
          actual(),
          counted(false),
          count(0),
          count_failed(0),
          said(),
          timed(false),
          elapsed_ns(0.0),
          not_run(false)
    {}

    // DReportCheck
    //   constructor: a check with a description and resolved status.
    DReportCheck(
        std::string _description,
        DTestStatus _status
    )
        : description(static_cast<std::string&&>(_description)),
          status(_status),
          expression(),
          expected(),
          actual(),
          counted(false),
          count(0),
          count_failed(0),
          said(),
          timed(false),
          elapsed_ns(0.0),
          not_run(false)
    {}

    // DReportCheck
    //   constructor: a check that also carries per-assertion detail - the
    // asserted expression and its expected / actual rendered values.
    DReportCheck(
        std::string _description,
        DTestStatus _status,
        std::string _expression,
        std::string _expected,
        std::string _actual
    )
        : description(static_cast<std::string&&>(_description)),
          status(_status),
          expression(static_cast<std::string&&>(_expression)),
          expected(static_cast<std::string&&>(_expected)),
          actual(static_cast<std::string&&>(_actual)),
          counted(false),
          count(0),
          count_failed(0),
          said(),
          timed(false),
          elapsed_ns(0.0),
          not_run(false)
    {}

    // passed
    //   true iff this check resolved to passed.
    D_NODISCARD bool passed() const D_NOEXCEPT
    {
        return (status == DTestStatus::passed);
    }

    // checks_made / checks_passed / checks_failed
    //   how many checks the row stands for: its counted ones, or itself. An
    // uncounted row that is skipped or pending is made but neither passed nor
    // failed; failed takes in errored.
    D_NODISCARD std::size_t checks_made() const D_NOEXCEPT
    {
        return counted ? count : std::size_t(1);
    }

    D_NODISCARD std::size_t checks_passed() const D_NOEXCEPT
    {
        if (counted)
        {
            return (count >= count_failed) ? (count - count_failed) : 0;
        }

        return (status == DTestStatus::passed) ? std::size_t(1) : 0;
    }

    D_NODISCARD std::size_t checks_failed() const D_NOEXCEPT
    {
        if (counted)
        {
            return count_failed;
        }

        return ( (status == DTestStatus::failed) ||
                 (status == DTestStatus::error) ) ? std::size_t(1) : 0;
    }
};


//==============================================================================
// 3.  REPORT UNIT
//==============================================================================

// DReportUnit
//   struct: one unit test - a named group of checks plus the unit's own
// verdict and an optional wall-clock duration.  The verdict is DERIVED
// from the checks (failed iff any check failed or errored) until a caller
// sets it explicitly with set_verdict(); a runner whose tests are
// themselves leaves models each as a unit carrying a single check.
struct DReportUnit
{
    std::string               name;
    std::string               description;
    std::vector<DReportCheck> checks;
    DReportVerdict            verdict;
    re_std::int64_t              elapsed_ns;

    // DReportUnit
    //   constructor: an empty, pending unit.
    DReportUnit()
        : name(),
          description(),
          checks(),
          verdict(DReportVerdict::empty),
          elapsed_ns(0),
          m_verdict_explicit(false)
    {}

    // DReportUnit
    //   constructor: a named, empty unit.
    explicit DReportUnit(
        std::string _name
    )
        : name(static_cast<std::string&&>(_name)),
          description(),
          checks(),
          verdict(DReportVerdict::empty),
          elapsed_ns(0),
          m_verdict_explicit(false)
    {}

    // DReportUnit
    //   constructor: a named unit carrying a descriptor (e.g. a spec block's
    // "descriptor"), rendered as the test card's description line.
    DReportUnit(
        std::string _name,
        std::string _description
    )
        : name(static_cast<std::string&&>(_name)),
          description(static_cast<std::string&&>(_description)),
          checks(),
          verdict(DReportVerdict::empty),
          elapsed_ns(0),
          m_verdict_explicit(false)
    {}

    // add_check
    //   appends a check and, unless the verdict was pinned explicitly,
    // re-derives the unit verdict from the accumulated checks.
    void add_check(
        std::string _description,
        DTestStatus _status
    )
    {
        checks.push_back(
            DReportCheck(static_cast<std::string&&>(_description), _status));

        if (!m_verdict_explicit)
        {
            verdict = derive_verdict();
        }

        return;
    }

    // add_check (whole row)
    //   appends a check built whole, such as a counted row, re-deriving the
    // unit verdict unless it was pinned explicitly.
    void add_check(
        DReportCheck _check
    )
    {
        checks.push_back(static_cast<DReportCheck&&>(_check));

        if (!m_verdict_explicit)
        {
            verdict = derive_verdict();
        }

        return;
    }

    // add_result
    //   convenience: appends a check whose status is `passed` or `failed`
    // per _ok.  The natural call for a runner recording a boolean leaf.
    void add_result(
        std::string _description,
        bool        _ok
    )
    {
        add_check(
            static_cast<std::string&&>(_description),
            _ok ? DTestStatus::passed : DTestStatus::failed);

        return;
    }

    // add_check
    //   overload: appends a check carrying per-assertion detail (the asserted
    // expression and its expected / actual rendered values), re-deriving the
    // unit verdict unless it was pinned explicitly.
    void add_check(
        std::string _description,
        DTestStatus _status,
        std::string _expression,
        std::string _expected,
        std::string _actual
    )
    {
        checks.push_back(DReportCheck(
            static_cast<std::string&&>(_description),
            _status,
            static_cast<std::string&&>(_expression),
            static_cast<std::string&&>(_expected),
            static_cast<std::string&&>(_actual)));

        if (!m_verdict_explicit)
        {
            verdict = derive_verdict();
        }

        return;
    }

    // add_result
    //   overload: appends a `passed`/`failed` check with per-assertion detail.
    // The asserted expression doubles as the check's description (so the live
    // console line reads it), and the expected / actual values populate the
    // report's EXPECTED / ACTUAL columns.
    void add_result(
        std::string _expression,
        std::string _expected,
        std::string _actual,
        bool        _ok
    )
    {
        std::string _desc = _expression;

        add_check(
            static_cast<std::string&&>(_desc),
            _ok ? DTestStatus::passed : DTestStatus::failed,
            static_cast<std::string&&>(_expression),
            static_cast<std::string&&>(_expected),
            static_cast<std::string&&>(_actual));

        return;
    }

    // set_verdict
    //   pins the unit verdict explicitly, so later add_check calls no
    // longer re-derive it.  Use when the unit's conclusion is decided by
    // something other than its recorded checks.
    void set_verdict(
        DReportVerdict _v
    ) D_NOEXCEPT
    {
        verdict            = _v;
        m_verdict_explicit = true;

        return;
    }

    // passed
    //   true iff the unit verdict is a clean pass.
    D_NODISCARD bool passed() const D_NOEXCEPT
    {
        return report_verdict_is_pass(verdict);
    }

    // total_checks / passed_checks / failed_checks
    //   the per-unit assertion tally: a counted row adds the checks it
    // counted, any other row one (DReportCheck's checks_made and kin), so a
    // unit whose rows are all uncounted tallies a check a row.  failed_checks
    // counts both failed and errored checks (the two non-pass terminal
    // states).
    D_NODISCARD std::size_t total_checks() const D_NOEXCEPT
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_made();
        }

        return n;
    }

    D_NODISCARD std::size_t passed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_passed();
        }

        return n;
    }

    D_NODISCARD std::size_t failed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_failed();
        }

        return n;
    }

private:
    // derive_verdict
    //   folds the unit's checks into a verdict.  An empty unit is `empty`;
    // otherwise the canonical order applies over the checks' statuses.
    D_NODISCARD DReportVerdict derive_verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t skipped_n = 0;
        std::size_t pending_n = 0;
        std::size_t errors_n  = 0;
        std::size_t i         = 0;

        for (i = 0; i < checks.size(); ++i)
        {
            switch (checks[i].status)
            {
                case DTestStatus::passed:  { ++passed_n;  break; }
                case DTestStatus::failed:  { ++failed_n;  break; }
                case DTestStatus::skipped: { ++skipped_n; break; }
                case DTestStatus::pending: { ++pending_n; break; }
                default:                   { ++errors_n;  break; }
            }
        }

        return internal::verdict_from_counts_helper(
            passed_n, failed_n, skipped_n, pending_n, errors_n);
    }

    bool m_verdict_explicit;
};


//==============================================================================
// 4.  REPORT MODULE
//==============================================================================

// DReportModule
//   struct: one module - a named, described group of unit tests.  Carries
// the unit list and derives both the unit-test tally (over unit verdicts)
// and the assertion tally (over every check in every unit), so a renderer
// reads "X/Y unit tests" and "X/Y assertions" straight off the module.
struct DReportModule
{
    std::string              name;
    std::string              description;
    std::vector<DReportUnit> units;

    // DReportModule
    //   constructor: an empty, unnamed module.
    DReportModule()
        : name(),
          description(),
          units()
    {}

    // DReportModule
    //   constructor: a named, described module.
    DReportModule(
        std::string _name,
        std::string _description
    )
        : name(static_cast<std::string&&>(_name)),
          description(static_cast<std::string&&>(_description)),
          units()
    {}

    // add_unit
    //   appends _unit (move) and returns a reference to the stored copy
    // so the caller may keep adding checks to it.
    DReportUnit& add_unit(
        DReportUnit _unit
    )
    {
        units.push_back(static_cast<DReportUnit&&>(_unit));

        return units.back();
    }

    // add_result_unit
    //   convenience: appends a unit named _name carrying a single check
    // whose status is `passed`/`failed` per _ok - the natural shape for a
    // runner whose tests are leaves.  Returns the stored unit.
    DReportUnit& add_result_unit(
        const std::string& _name,
        bool               _ok
    )
    {
        DReportUnit u(_name);
        u.add_result(_name, _ok);

        units.push_back(static_cast<DReportUnit&&>(u));

        return units.back();
    }

    // -----------------------------------------------------------------
    //  unit-test tally (over unit verdicts)
    // -----------------------------------------------------------------

    D_NODISCARD std::size_t total_units() const D_NOEXCEPT
    {
        return units.size();
    }

    D_NODISCARD std::size_t passed_units() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < units.size(); ++i)
        {
            if (units[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    D_NODISCARD std::size_t failed_units() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < units.size(); ++i)
        {
            if ( (units[i].verdict == DReportVerdict::failed) ||
                 (!units[i].passed() &&
                  (units[i].verdict != DReportVerdict::empty)) )
            {
                ++n;
            }
        }

        return n;
    }

    // -----------------------------------------------------------------
    //  assertion tally (over every check)
    // -----------------------------------------------------------------

    D_NODISCARD std::size_t total_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < units.size(); ++i)
        {
            n += units[i].total_checks();
        }

        return n;
    }

    D_NODISCARD std::size_t passed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < units.size(); ++i)
        {
            n += units[i].passed_checks();
        }

        return n;
    }

    D_NODISCARD std::size_t failed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < units.size(); ++i)
        {
            n += units[i].failed_checks();
        }

        return n;
    }

    // -----------------------------------------------------------------
    //  verdict
    // -----------------------------------------------------------------

    // verdict
    //   the module conclusion, folded over its unit verdicts.
    D_NODISCARD DReportVerdict verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t pending_n = 0;
        std::size_t i         = 0;

        for (i = 0; i < units.size(); ++i)
        {
            switch (units[i].verdict)
            {
                case DReportVerdict::passed:  { ++passed_n;  break; }
                case DReportVerdict::failed:  { ++failed_n;  break; }
                case DReportVerdict::pending: { ++pending_n; break; }
                default:                      { break; }  // empty: ignored
            }
        }

        return internal::verdict_from_counts_helper(
            passed_n, failed_n, 0, pending_n, 0);
    }

    // passed
    //   true iff the module verdict is a clean pass.
    D_NODISCARD bool passed() const
    {
        return report_verdict_is_pass(verdict());
    }
};


//==============================================================================
// 5.  TEST REPORT
//==============================================================================

// DTestReport
//   struct: the whole run as it is reported - document metadata, the
// ordered module list, and an optional free-form notes block (the
// "implementation notes & recommendations" section).  Aggregate tallies
// roll the per-module figures up across the run for the comprehensive
// summary; the report verdict folds the module verdicts.
struct DTestReport
{
    std::string title;
    std::string subtitle;
    std::string author;
    std::string description;
    std::string notes;

    std::vector<DReportModule> modules;

    // DTestReport
    //   constructor: an empty, untitled report.
    DTestReport()
        : title(),
          subtitle(),
          author(),
          description(),
          notes(),
          modules()
    {}

    // add_module
    //   appends _module (move) and returns a reference to the stored copy.
    DReportModule& add_module(
        DReportModule _module
    )
    {
        modules.push_back(static_cast<DReportModule&&>(_module));

        return modules.back();
    }

    // module
    //   convenience: appends a fresh module with the given name and
    // description, returning it for population.
    DReportModule& module(
        const std::string& _name,
        const std::string& _description = std::string()
    )
    {
        return add_module(DReportModule(_name, _description));
    }

    // -----------------------------------------------------------------
    //  module tally
    // -----------------------------------------------------------------

    D_NODISCARD std::size_t total_modules() const D_NOEXCEPT
    {
        return modules.size();
    }

    D_NODISCARD std::size_t passed_modules() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            if (modules[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    D_NODISCARD std::size_t failed_modules() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            if (!modules[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    // -----------------------------------------------------------------
    //  cross-module unit-test tally
    // -----------------------------------------------------------------

    D_NODISCARD std::size_t total_units() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].total_units();
        }

        return n;
    }

    D_NODISCARD std::size_t passed_units() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].passed_units();
        }

        return n;
    }

    D_NODISCARD std::size_t failed_units() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].failed_units();
        }

        return n;
    }

    // -----------------------------------------------------------------
    //  cross-module assertion tally
    // -----------------------------------------------------------------

    D_NODISCARD std::size_t total_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].total_checks();
        }

        return n;
    }

    D_NODISCARD std::size_t passed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].passed_checks();
        }

        return n;
    }

    D_NODISCARD std::size_t failed_checks() const
    {
        std::size_t n = 0;
        std::size_t i = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            n += modules[i].failed_checks();
        }

        return n;
    }

    // -----------------------------------------------------------------
    //  verdict
    // -----------------------------------------------------------------

    // verdict
    //   the run conclusion, folded over the module verdicts.
    D_NODISCARD DReportVerdict verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t pending_n = 0;
        std::size_t i         = 0;

        for (i = 0; i < modules.size(); ++i)
        {
            switch (modules[i].verdict())
            {
                case DReportVerdict::passed:  { ++passed_n;  break; }
                case DReportVerdict::failed:  { ++failed_n;  break; }
                case DReportVerdict::pending: { ++pending_n; break; }
                default:                      { break; }
            }
        }

        return internal::verdict_from_counts_helper(
            passed_n, failed_n, 0, pending_n, 0);
    }

    // passed
    //   true iff every module passed (a clean run).
    D_NODISCARD bool passed() const
    {
        return report_verdict_is_pass(verdict());
    }

    // exit_code
    //   0 when the run passed, 1 otherwise - the conventional process
    // result for a test executable.
    D_NODISCARD int exit_code() const
    {
        return passed() ? 0 : 1;
    }
};


//==============================================================================
// 6.  PASS-RATE HELPERS
//==============================================================================

// report_pass_rate
//   function: the percentage string "NN.NN%" for _passed of _total, with
// a zero total reported as "0.00%" (never a divide-by-zero).  Two decimal
// places, matching the rendered summaries.
D_NODISCARD D_INLINE std::string report_pass_rate(
    std::size_t _passed,
    std::size_t _total
)
{
    char buf[16];

    if (_total == 0)
    {
        return std::string("0.00%");
    }

    std::snprintf(buf,
                  sizeof(buf),
                  "%.2f%%",
                  (static_cast<double>(_passed) /
                   static_cast<double>(_total)) * 100.0);

    return std::string(buf);
}

// report_ratio
//   function: the "passed/total" fraction string (e.g. "80/93").
D_NODISCARD D_INLINE std::string report_ratio(
    std::size_t _passed,
    std::size_t _total
)
{
    char buf[48];

    std::snprintf(buf,
                  sizeof(buf),
                  "%zu/%zu",
                  _passed,
                  _total);

    return std::string(buf);
}


//==============================================================================
// 7.  FILE-NAME EXPANSION
//==============================================================================

NS_INTERNAL

    // sanitize_file_component_helper
    //   helper: returns _raw with every character that is hostile to a
    // filename (path separators, wildcards, reserved punctuation, control
    // characters, whitespace) replaced by '_'.  A leading/trailing run is
    // left in place save for trimming surrounding spaces, so the result is
    // always a usable single path component.
    D_NODISCARD D_INLINE std::string sanitize_file_component_helper(
        const std::string& _raw
    )
    {
        std::string out;
        std::size_t i = 0;

        out.reserve(_raw.size());

        for (i = 0; i < _raw.size(); ++i)
        {
            const char c = _raw[i];

            const bool hostile =
                ( (c == '/')  || (c == '\\') || (c == ':') ||
                  (c == '*')  || (c == '?')  || (c == '"') ||
                  (c == '<')  || (c == '>')  || (c == '|') ||
                  (c == ' ')  || (c == '\t') ||
                  (static_cast<unsigned char>(c) < 0x20) );

            out.push_back(hostile ? '_' : c);
        }

        return out;
    }

    // report_timestamp_helper
    //   helper: fills _date (YYYYMMDD) and _time (HHMMSS) from the local
    // wall clock.  Used by the {date} / {time} filename placeholders.  On a
    // platform where localtime is unavailable both come back empty.
    D_INLINE
    void report_timestamp_helper(
        std::string& _date,
        std::string& _time
    )
    {
        std::time_t now = std::time(nullptr);
        std::tm     tmv;
        char        dbuf[16];
        char        tbuf[16];

        _date.clear();
        _time.clear();

#if defined(_WIN32) || defined(_MSC_VER)
        if (::localtime_s(&tmv, &now) != 0)
        {
            return;
        }
#else
        if (::localtime_r(&now, &tmv) == nullptr)
        {
            return;
        }
#endif

        if (std::strftime(dbuf, sizeof(dbuf), "%Y%m%d", &tmv) > 0)
        {
            _date = dbuf;
        }

        if (std::strftime(tbuf, sizeof(tbuf), "%H%M%S", &tmv) > 0)
        {
            _time = tbuf;
        }

        return;
    }

    // replace_all_helper
    //   helper: replaces every occurrence of _token in _s with _value,
    // returning the rewritten string.  Non-recursive (a value containing
    // _token is not re-scanned).
    D_NODISCARD D_INLINE std::string replace_all_helper(
        const std::string& _s,
        const std::string& _token,
        const std::string& _value
    )
    {
        if (_token.empty())
        {
            return _s;
        }

        std::string out;
        std::size_t pos  = 0;
        std::size_t next = 0;

        while ((next = _s.find(_token, pos)) != std::string::npos)
        {
            out.append(_s, pos, next - pos);
            out.append(_value);
            pos = next + _token.size();
        }

        out.append(_s, pos, _s.size() - pos);

        return out;
    }

NS_END  // internal


// expand_report_file_name
//   function: lowers a filename PATTERN into a concrete path by folding in
// the run's facts.  The placeholder vocabulary is:
//
//     {module}  the module name        (sanitized for the filesystem)
//     {index}   the module's position  (decimal, zero-based)
//     {title}   the report title       (sanitized; empty if unset)
//     {date}    the run date           (YYYYMMDD, local clock)
//     {time}    the run time           (HHMMSS, local clock)
//     {ext}     the document extension  (e.g. "pdf"), no dot
//
//   An empty pattern falls back to "{module}.{ext}" so a caller that sets
// no pattern still gets a sensible per-module filename.  The module and
// title substitutions are sanitized; the literal portions of the pattern
// (including any directory prefix the caller supplies) are emitted as-is.
//
// Parameter(s):
//   _pattern: the filename pattern, possibly empty.
//   _module:  the module name to substitute for {module}.
//   _index:   the module index to substitute for {index}.
//   _title:   the report title to substitute for {title}.
//   _ext:     the document extension (without a leading dot).
// Return:
//   the expanded filename.
D_NODISCARD D_INLINE std::string expand_report_file_name(
    const std::string& _pattern,
    const std::string& _module,
    std::size_t        _index,
    const std::string& _title,
    const std::string& _ext
)
{
    std::string pattern = _pattern.empty()
                              ? std::string("{module}.{ext}")
                              : _pattern;

    std::string date;
    std::string time;
    char        ibuf[32];

    internal::report_timestamp_helper(date, time);

    std::snprintf(ibuf, sizeof(ibuf), "%zu", _index);

    std::string out = pattern;

    out = internal::replace_all_helper(
        out, "{module}",
        internal::sanitize_file_component_helper(_module));
    out = internal::replace_all_helper(
        out, "{title}",
        internal::sanitize_file_component_helper(_title));
    out = internal::replace_all_helper(out, "{index}", std::string(ibuf));
    out = internal::replace_all_helper(out, "{date}",  date);
    out = internal::replace_all_helper(out, "{time}",  time);
    out = internal::replace_all_helper(out, "{ext}",   _ext);

    return out;
}


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP
