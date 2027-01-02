/*******************************************************************************
* djinterp [test.output]                                         test_report.hpp
*
* The data model of a DTest run as it is reported.
*   Where DTestTree and DTestSession model running (a forest of nodes a
* handler walks), this header models the result as it is reported: a flat
* aggregate, ready to render, in the shape of the output document. A run is a
* sequence of modules, a module a sequence of unit tests, and a unit test a
* sequence of assertions (checks). Nothing here evaluates anything; a runner
* builds a report (or walks a tree into one) and hands it to a renderer
* (DTestPrinter for text, test_report_pdf.hpp for PDF).
*
*   Why a model of its own. The tree of nodes is anonymous and ordered by
* rank; it is the wrong shape to drive a report (no module's description, no
* roll-up of a unit's assertions, no tally across modules). Rather than load
* the tree with presentation, the report is its own small vocabulary that any
* producer can fill and any renderer read: the same separation the rest of
* the framework keeps between a value (the tree) and its rendered face (the
* printer).
*
*   The shape mirrors the rendered document:
*
*       DTestReport   = { title / subtitle / author / description ;
*                         <modules> ; notes }
*       DReportModule = { name ; description ; <units> }
*       DReportUnit   = { name ; <checks> ; verdict ; elapsed }
*       DReportCheck  = { description ; status }
*
* A check is one line of assertion ("[PASS] ... succeeded"). A unit's verdict
* is failed when any of its checks failed or errored (or it was marked
* failed), so a unit of one check is the natural model for a runner whose
* tests are themselves the leaves.
*
*   Tallies. Every figure in the rendered report is derived here, not in the
* renderer: each module's counts of assertions and of unit tests, the totals
* across modules, and the pass rates. So the text and PDF faces agree
* exactly: they read the same numbers.
*
*   File names. expand_report_file_name folds a small vocabulary of
* placeholders ({module}, {index}, {date}, {time}, {title}, {ext}) into a
* concrete file name, cleaning what it substitutes so a module's name is safe
* on disk. It is the mechanism behind DReportBuilder's pattern for file names
* (test_report_runner.hpp) and the per_module split.
*
*   Its floor is C++11. It depends on no third party, and needs <ctime> only
* for {date} and {time}.
*
* HOW TO USE
* ----------
*   A runner builds a DTestReport (modules, units, checks) and hands it to a
* renderer; expand_report_file_name names the files.
*
* OPTIONS
* -------
*   The file_name_pattern a runner passes to expand_report_file_name.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_report.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.26
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VERDICT
    -----------
2.  THE CHECK
    ---------
3.  THE UNIT
    --------
4.  THE MODULE
    ----------
5.  THE REPORT
    ----------
6.  PASS RATES
    ----------
7.  FILE NAMES
    ----------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <ctime>    // std::time_t, std::time, std::tm, std::strftime
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../test_common.hpp"            // DTestStatus
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE VERDICT
//==============================================================================

// DReportVerdict
//   enum: the conclusion of a unit, a module or a whole report. `empty` is
// "nothing observed"; the rest follow the order the session decides in: any
// failure or error is `failed`, else any unfinished work is `pending`, else
// `passed`.
enum class DReportVerdict
{
    empty   = 0,  // nothing observed
    passed  = 1,  // all passed
    failed  = 2,  // something failed or errored
    pending = 3   // nothing failed, but something is unfinished
};

/**
 * @brief Gives a verdict's word for a line of status.
 *
 * @param[in] _verdict  the verdict.
 * @return "PASS", "FAIL", "PENDING" or "EMPTY": `pending` and `empty` both
 *         read as no pass, so a banner never claims success for an unfinished
 *         run.
 */
D_NODISCARD D_INLINE
const char*
report_verdict_word(
    DReportVerdict _verdict
) D_NOEXCEPT
{
    switch (_verdict)
    {
        case DReportVerdict::passed:
        {
            return "PASS";
        }

        case DReportVerdict::failed:
        {
            return "FAIL";
        }

        case DReportVerdict::pending:
        {
            return "PENDING";
        }

        default:
        {
            return "EMPTY";
        }
    }
}

/**
 * @brief Says whether `_verdict` is a clean pass.
 *
 * @param[in] _verdict  the verdict.
 * @return `true` when it is `passed`.
 */
D_NODISCARD D_INLINE
bool
report_verdict_is_pass(
    DReportVerdict _verdict
) D_NOEXCEPT
{
    return (_verdict == DReportVerdict::passed);
}

NS_INTERNAL

    /**
     * @brief Folds counts of each status into a verdict, in the canonical
     *        order: empty, then failed, then pending, then passed.
     *
     * @param[in] _passed   how many passed.
     * @param[in] _failed   how many failed.
     * @param[in] _skipped  how many were skipped.
     * @param[in] _pending  how many are pending.
     * @param[in] _errors   how many errored.
     * @return the verdict.
     */
    D_NODISCARD D_INLINE
    DReportVerdict
    verdict_from_counts_helper(
        std::size_t _passed,
        std::size_t _failed,
        std::size_t _skipped,
        std::size_t _pending,
        std::size_t _errors
    ) D_NOEXCEPT
    {
        const std::size_t total =
            _passed + _failed + _skipped + _pending + _errors;

        // nothing observed
        if (total == 0)
        {
            return DReportVerdict::empty;
        }

        // any failure or error
        if ( (_failed > 0) ||
             (_errors > 0) )
        {
            return DReportVerdict::failed;
        }

        // any unfinished work
        if (_pending > 0)
        {
            return DReportVerdict::pending;
        }

        return DReportVerdict::passed;
    }

NS_END  // internal


//==============================================================================
// 2.  THE CHECK
//==============================================================================

// DReportCheck
//   struct: one assertion of a unit test: a description that reads well,
// paired with the status it resolved to. It is the rendered report's
// "[PASS] ... succeeded" line.
struct DReportCheck
{
    /**
     * @brief Makes an empty, pending check.
     */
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

    /**
     * @brief Makes a check with a description and the status it resolved to.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what it checked.
     * @param[in] _status       what it resolved to.
     */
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

    /**
     * @brief Makes a check that also carries its assertion's detail: the
     *        expression asserted and the expected and actual values, as text.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what it checked.
     * @param[in] _status       what it resolved to.
     * @param[in] _expression   the expression asserted.
     * @param[in] _expected     the value expected, as text.
     * @param[in] _actual       the value found, as text.
     */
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

    /**
     * @brief Says whether this check resolved to passed, or to xpass or
     *        flaky, which count as passed.
     *
     * @return `true` when it did.
     */
    D_NODISCARD
    bool passed() const D_NOEXCEPT
    {
        return test_status_passes(status);
    }

    /**
     * @brief Gives how many checks the row stands for: its counted ones, or
     *        itself.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t checks_made() const D_NOEXCEPT
    {
        return counted ? count : std::size_t(1);
    }

    /**
     * @brief Gives how many of the row's checks passed. An uncounted row
     *        that is skipped or pending is made but neither passed nor failed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t checks_passed() const D_NOEXCEPT
    {
        // a counted row: the ones that did not fail
        if (counted)
        {
            return (count >= count_failed) ? (count - count_failed) : 0;
        }

        return (test_status_passes(status)) ? std::size_t(1) : 0;
    }

    /**
     * @brief Gives how many of the row's checks failed; failed takes in
     *        errored.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t checks_failed() const D_NOEXCEPT
    {
        // a counted row: the ones it counted as failed
        if (counted)
        {
            return count_failed;
        }

        return ( (status == DTestStatus::failed) ||
                 (status == DTestStatus::error) ) ? std::size_t(1) : 0;
    }

    std::string description;  // what it checked
    DTestStatus status;       // what it resolved to

    // the assertion's detail, for the report's table of assertions (RESULT,
    // #, ASSERTION, EXPECTED, ACTUAL). A check may carry only a description
    // (a bare pass or fail leaf); when it also records these, the report
    // shows them in columns. Empty by default, so a check without them
    // renders as it always did.
    std::string expression;  // the expression asserted (ASSERTION)
    std::string expected;    // the value expected, as text (EXPECTED)
    std::string actual;      // the value found, as text (ACTUAL)

    // counted checks, for a row that stands for a whole test function, as
    // run_module's rows do (test_defaults.hpp). A row whose checks were not
    // counted is one check, of its own status; every constructor makes one.
    bool                     counted;       // whether its checks were counted
    std::size_t              count;         // how many it made
    std::size_t              count_failed;  // how many of those failed
    std::vector<std::string> said;          // what it said, in order: each
                                            // failed check as "FAIL
                                            // file:line: text", a skip's
                                            // reason, its notes

    // a row's run, for a run that was timed or stopped early
    bool                     timed;       // whether it was timed
    double                   elapsed_ns;  // its time, in nanoseconds
    bool                     not_run;     // whether the run stopped before
                                          // it, which leaves it pending and
                                          // reads NOT RUN
};


//==============================================================================
// 3.  THE UNIT
//==============================================================================

// DReportUnit
//   struct: one unit test: a named group of checks, with the unit's own
// verdict and its time on the wall clock, if it was timed. The verdict is
// derived from the checks (failed when any check failed or errored) until a
// caller pins it with set_verdict; a runner whose tests are themselves leaves
// models each as a unit of one check.
struct DReportUnit
{
    /**
     * @brief Makes an empty, unnamed unit.
     */
    DReportUnit()
        : name(),
          description(),
          checks(),
          verdict(DReportVerdict::empty),
          elapsed_ns(0),
          m_verdict_explicit(false)
    {}

    /**
     * @brief Makes a named, empty unit.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name.
     */
    explicit
    DReportUnit(
        std::string _name
    )
        : name(static_cast<std::string&&>(_name)),
          description(),
          checks(),
          verdict(DReportVerdict::empty),
          elapsed_ns(0),
          m_verdict_explicit(false)
    {}

    /**
     * @brief Makes a named unit that carries a descriptor (a spec block's
     *        "descriptor", say), rendered as the test card's line of
     *        description.
     *
     * @warning Allocates.
     *
     * @param[in] _name         its name.
     * @param[in] _description  its descriptor.
     */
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

    /**
     * @brief Adds a check.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what it checked.
     * @param[in] _status       what it resolved to.
     * @post Unless the verdict was pinned, it is derived again from the
     *       checks.
     */
    void add_check(
        std::string _description,
        DTestStatus _status
    )
    {
        checks.push_back(
            DReportCheck(static_cast<std::string&&>(_description),
                         _status));

        // the verdict follows the checks unless it was pinned
        if (!m_verdict_explicit)
        {
            verdict = m_derive_verdict();
        }

        return;
    }

    /**
     * @brief Adds a check built whole, such as a counted row.
     *
     * @warning Allocates.
     *
     * @param[in] _check  the check.
     * @post Unless the verdict was pinned, it is derived again from the
     *       checks.
     */
    void add_check(
        DReportCheck _check
    )
    {
        checks.push_back(static_cast<DReportCheck&&>(_check));

        // the verdict follows the checks unless it was pinned
        if (!m_verdict_explicit)
        {
            verdict = m_derive_verdict();
        }

        return;
    }

    /**
     * @brief Adds a check carrying its assertion's detail: the expression
     *        asserted and the expected and actual values, as text.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what it checked.
     * @param[in] _status       what it resolved to.
     * @param[in] _expression   the expression asserted.
     * @param[in] _expected     the value expected, as text.
     * @param[in] _actual       the value found, as text.
     * @post Unless the verdict was pinned, it is derived again from the
     *       checks.
     */
    void add_check(
        std::string _description,
        DTestStatus _status,
        std::string _expression,
        std::string _expected,
        std::string _actual
    )
    {
        checks.push_back(
            DReportCheck(static_cast<std::string&&>(_description),
                         _status,
                         static_cast<std::string&&>(_expression),
                         static_cast<std::string&&>(_expected),
                         static_cast<std::string&&>(_actual)));

        // the verdict follows the checks unless it was pinned
        if (!m_verdict_explicit)
        {
            verdict = m_derive_verdict();
        }

        return;
    }

    /**
     * @brief Adds a check that passed or failed as `_ok` says: the natural
     *        call for a runner that records a boolean leaf.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what it checked.
     * @param[in] _ok           whether it passed.
     */
    void add_result(
        std::string _description,
        bool        _ok
    )
    {
        add_check(static_cast<std::string&&>(_description),
                  _ok ? DTestStatus::passed : DTestStatus::failed);

        return;
    }

    /**
     * @brief Adds a check that passed or failed as `_ok` says, with its
     *        assertion's detail. The expression doubles as the check's
     *        description (so the live console line reads it), and the
     *        expected and actual values fill the report's EXPECTED and
     *        ACTUAL columns.
     *
     * @warning Allocates.
     *
     * @param[in] _expression  the expression asserted.
     * @param[in] _expected    the value expected, as text.
     * @param[in] _actual      the value found, as text.
     * @param[in] _ok          whether it passed.
     */
    void add_result(
        std::string _expression,
        std::string _expected,
        std::string _actual,
        bool        _ok
    )
    {
        std::string text = _expression;

        add_check(static_cast<std::string&&>(text),
                  _ok ? DTestStatus::passed : DTestStatus::failed,
                  static_cast<std::string&&>(_expression),
                  static_cast<std::string&&>(_expected),
                  static_cast<std::string&&>(_actual));

        return;
    }

    /**
     * @brief Pins the unit's verdict, so later checks no longer derive it:
     *        for a unit whose conclusion is decided by something other than
     *        its recorded checks.
     *
     * @param[in] _verdict  the verdict.
     */
    void set_verdict(
        DReportVerdict _verdict
    ) D_NOEXCEPT
    {
        verdict            = _verdict;
        m_verdict_explicit = true;

        return;
    }

    /**
     * @brief Says whether the unit's verdict is a clean pass.
     *
     * @return `true` when it is.
     */
    D_NODISCARD
    bool passed() const D_NOEXCEPT
    {
        return report_verdict_is_pass(verdict);
    }

    /**
     * @brief Gives the unit's count of assertions: a counted row adds the
     *        checks it counted, any other row one (DReportCheck's
     *        checks_made), so a unit whose rows are all uncounted tallies a
     *        check a row.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_checks() const D_NOEXCEPT
    {
        std::size_t n = 0;

        // each row's share
        for (std::size_t i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_made();
        }

        return n;
    }

    /**
     * @brief Gives how many of the unit's assertions passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_checks() const
    {
        std::size_t n = 0;

        // each row's share
        for (std::size_t i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_passed();
        }

        return n;
    }

    /**
     * @brief Gives how many of the unit's assertions failed or errored (the
     *        two terminal states that are not a pass).
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_checks() const
    {
        std::size_t n = 0;

        // each row's share
        for (std::size_t i = 0; i < checks.size(); ++i)
        {
            n += checks[i].checks_failed();
        }

        return n;
    }

private:
    /**
     * @brief Folds the unit's checks into a verdict: an empty unit is
     *        `empty`; otherwise the canonical order applies over the checks'
     *        statuses.
     *
     * @return the verdict.
     */
    D_NODISCARD
    DReportVerdict m_derive_verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t skipped_n = 0;
        std::size_t pending_n = 0;
        std::size_t errors_n  = 0;

        // each check, counted by its status
        for (std::size_t i = 0; i < checks.size(); ++i)
        {
            switch (checks[i].status)
            {
                case DTestStatus::passed:
                case DTestStatus::xpass:
                case DTestStatus::flaky:
                {
                    ++passed_n;

                    break;
                }

                case DTestStatus::failed:
                {
                    ++failed_n;

                    break;
                }

                case DTestStatus::skipped:
                case DTestStatus::xfail:
                case DTestStatus::quarantined:
                case DTestStatus::unresolved:
                {
                    ++skipped_n;

                    break;
                }

                case DTestStatus::pending:
                {
                    ++pending_n;

                    break;
                }

                default:
                {
                    ++errors_n;

                    break;
                }
            }
        }

        return internal::verdict_from_counts_helper(passed_n,
                                                    failed_n,
                                                    skipped_n,
                                                    pending_n,
                                                    errors_n);
    }

public:
    std::string               name;         // its name
    std::string               description;  // its descriptor, if any
    std::vector<DReportCheck> checks;       // its checks, in order
    DReportVerdict            verdict;      // derived, or pinned
    re_std::int64_t           elapsed_ns;   // its time, in nanoseconds

private:
    bool m_verdict_explicit;  // whether set_verdict pinned the verdict
};


//==============================================================================
// 4.  THE MODULE
//==============================================================================

// DReportModule
//   struct: one module: a named, described group of unit tests. It derives
// both the tally of unit tests (over the units' verdicts) and that of
// assertions (over every check of every unit), so a renderer reads "X/Y unit
// tests" and "X/Y assertions" straight off the module.
struct DReportModule
{
    /**
     * @brief Makes an empty, unnamed module.
     */
    DReportModule()
        : name(),
          description(),
          units()
    {}

    /**
     * @brief Makes a named, described module.
     *
     * @warning Allocates.
     *
     * @param[in] _name         its name.
     * @param[in] _description  its description.
     */
    DReportModule(
        std::string _name,
        std::string _description
    )
        : name(static_cast<std::string&&>(_name)),
          description(static_cast<std::string&&>(_description)),
          units()
    {}

    /**
     * @brief Adds `_unit`.
     *
     * @warning Allocates.
     *
     * @param[in] _unit  the unit, moved in.
     * @return the stored unit, so the caller may go on adding checks to it.
     */
    DReportUnit& add_unit(
        DReportUnit _unit
    )
    {
        units.push_back(static_cast<DReportUnit&&>(_unit));

        return units.back();
    }

    /**
     * @brief Adds a unit named `_name` of one check that passed or failed as
     *        `_ok` says: the natural shape for a runner whose tests are
     *        leaves.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the unit's name, and its check's.
     * @param[in] _ok    whether it passed.
     * @return the stored unit.
     */
    DReportUnit& add_result_unit(
        const std::string& _name,
        bool               _ok
    )
    {
        DReportUnit unit{_name};

        unit.add_result(_name,
                        _ok);

        units.push_back(static_cast<DReportUnit&&>(unit));

        return units.back();
    }

    /**
     * @brief Gives how many unit tests the module has.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_units() const D_NOEXCEPT
    {
        return units.size();
    }

    /**
     * @brief Gives how many of its unit tests passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_units() const
    {
        std::size_t n = 0;

        // each unit that passed
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            if (units[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    /**
     * @brief Gives how many of its unit tests did not pass: those that
     *        failed, and those neither passed nor empty.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_units() const
    {
        std::size_t n = 0;

        // each unit that failed, or that is neither passed nor empty
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            if ( (units[i].verdict == DReportVerdict::failed) ||
                 ( (!units[i].passed()) &&
                   (units[i].verdict != DReportVerdict::empty) ) )
            {
                ++n;
            }
        }

        return n;
    }

    /**
     * @brief Gives the module's count of assertions, over every check.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_checks() const
    {
        std::size_t n = 0;

        // each unit's share
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            n += units[i].total_checks();
        }

        return n;
    }

    /**
     * @brief Gives how many of the module's assertions passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_checks() const
    {
        std::size_t n = 0;

        // each unit's share
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            n += units[i].passed_checks();
        }

        return n;
    }

    /**
     * @brief Gives how many of the module's assertions failed or errored.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_checks() const
    {
        std::size_t n = 0;

        // each unit's share
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            n += units[i].failed_checks();
        }

        return n;
    }

    /**
     * @brief Gives the module's conclusion, folded over its units' verdicts;
     *        an empty unit is ignored.
     *
     * @return the verdict.
     */
    D_NODISCARD
    DReportVerdict verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t pending_n = 0;

        // each unit, counted by its verdict
        for (std::size_t i = 0; i < units.size(); ++i)
        {
            switch (units[i].verdict)
            {
                case DReportVerdict::passed:
                {
                    ++passed_n;

                    break;
                }

                case DReportVerdict::failed:
                {
                    ++failed_n;

                    break;
                }

                case DReportVerdict::pending:
                {
                    ++pending_n;

                    break;
                }

                // an empty unit is ignored
                default:
                {
                    break;
                }
            }
        }

        return internal::verdict_from_counts_helper(passed_n,
                                                    failed_n,
                                                    0,
                                                    pending_n,
                                                    0);
    }

    /**
     * @brief Says whether the module's verdict is a clean pass.
     *
     * @return `true` when it is.
     */
    D_NODISCARD
    bool passed() const
    {
        return report_verdict_is_pass(verdict());
    }

    std::string              name;         // its name
    std::string              description;  // its description
    std::vector<DReportUnit> units;        // its unit tests, in order
};


//==============================================================================
// 5.  THE REPORT
//==============================================================================

// DTestReport
//   struct: the whole run as it is reported: the document's metadata, the
// modules in order, and a block of notes in free form (the "implementation
// notes & recommendations" section). Its tallies roll each module's figures
// up across the run for the summary of the whole; its verdict folds the
// modules' verdicts.
struct DTestReport
{
    /**
     * @brief Makes an empty, untitled report.
     */
    DTestReport()
        : title(),
          subtitle(),
          author(),
          description(),
          notes(),
          modules()
    {}

    /**
     * @brief Adds `_module`.
     *
     * @warning Allocates.
     *
     * @param[in] _module  the module, moved in.
     * @return the stored module.
     */
    DReportModule& add_module(
        DReportModule _module
    )
    {
        modules.push_back(static_cast<DReportModule&&>(_module));

        return modules.back();
    }

    /**
     * @brief Adds a new module with a name and description, to fill.
     *
     * @warning Allocates.
     *
     * @param[in] _name         its name.
     * @param[in] _description  its description; none by default.
     * @return the stored module.
     */
    DReportModule& module(
        const std::string& _name,
        const std::string& _description = std::string()
    )
    {
        return add_module(DReportModule(_name,
                                        _description));
    }

    /**
     * @brief Gives how many modules the run has.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_modules() const D_NOEXCEPT
    {
        return modules.size();
    }

    /**
     * @brief Gives how many of its modules passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_modules() const
    {
        std::size_t n = 0;

        // each module that passed
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            if (modules[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    /**
     * @brief Gives how many of its modules did not pass.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_modules() const
    {
        std::size_t n = 0;

        // each module that did not pass
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            if (!modules[i].passed())
            {
                ++n;
            }
        }

        return n;
    }

    /**
     * @brief Gives the run's count of unit tests, across modules.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_units() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].total_units();
        }

        return n;
    }

    /**
     * @brief Gives how many of the run's unit tests passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_units() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].passed_units();
        }

        return n;
    }

    /**
     * @brief Gives how many of the run's unit tests did not pass.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_units() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].failed_units();
        }

        return n;
    }

    /**
     * @brief Gives the run's count of assertions, across modules.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t total_checks() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].total_checks();
        }

        return n;
    }

    /**
     * @brief Gives how many of the run's assertions passed.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t passed_checks() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].passed_checks();
        }

        return n;
    }

    /**
     * @brief Gives how many of the run's assertions failed or errored.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t failed_checks() const
    {
        std::size_t n = 0;

        // each module's share
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            n += modules[i].failed_checks();
        }

        return n;
    }

    /**
     * @brief Gives the run's conclusion, folded over its modules' verdicts;
     *        an empty module is ignored.
     *
     * @return the verdict.
     */
    D_NODISCARD
    DReportVerdict verdict() const
    {
        std::size_t passed_n  = 0;
        std::size_t failed_n  = 0;
        std::size_t pending_n = 0;

        // each module, counted by its verdict
        for (std::size_t i = 0; i < modules.size(); ++i)
        {
            switch (modules[i].verdict())
            {
                case DReportVerdict::passed:
                {
                    ++passed_n;

                    break;
                }

                case DReportVerdict::failed:
                {
                    ++failed_n;

                    break;
                }

                case DReportVerdict::pending:
                {
                    ++pending_n;

                    break;
                }

                // an empty module is ignored
                default:
                {
                    break;
                }
            }
        }

        return internal::verdict_from_counts_helper(passed_n,
                                                    failed_n,
                                                    0,
                                                    pending_n,
                                                    0);
    }

    /**
     * @brief Says whether the run is clean: every module passed.
     *
     * @return `true` when it is.
     */
    D_NODISCARD
    bool passed() const
    {
        return report_verdict_is_pass(verdict());
    }

    /**
     * @brief Gives the process's conventional result for a test executable.
     *
     * @return 0 when the run passed, 1 otherwise.
     */
    D_NODISCARD
    int exit_code() const
    {
        return passed() ? 0 : 1;
    }

    std::string                title;        // the document's title
    std::string                subtitle;     // its subtitle
    std::string                author;       // its author
    std::string                description;  // the run's description
    std::string                notes;        // notes in free form
    std::vector<DReportModule> modules;      // the modules, in order
};


//==============================================================================
// 6.  PASS RATES
//==============================================================================

/**
 * @brief Gives `_passed` of `_total` as a percentage, "NN.NN%", to two
 *        places, as the rendered summaries show it.
 *
 * @warning Allocates.
 *
 * @param[in] _passed  how many passed.
 * @param[in] _total   how many in all.
 * @return the percentage; a total of zero gives "0.00%", never a division by
 *         zero. Any counts give it whole, with its decimals and its sign, as
 *         C's d_test_report_pass_rate does.
 */
D_NODISCARD D_INLINE
std::string
report_pass_rate(
    std::size_t _passed,
    std::size_t _total
)
{
    // room for any size_t's percentage, so a rate is never cut short
    char buf[48]{};

    // nothing to divide by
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

/**
 * @brief Gives the fraction "passed/total" (such as "80/93").
 *
 * @warning Allocates.
 *
 * @param[in] _passed  how many passed.
 * @param[in] _total   how many in all.
 * @return the fraction.
 */
D_NODISCARD D_INLINE
std::string
report_ratio(
    std::size_t _passed,
    std::size_t _total
)
{
    char buf[48]{};

    std::snprintf(buf,
                  sizeof(buf),
                  "%zu/%zu",
                  _passed,
                  _total);

    return std::string(buf);
}


//==============================================================================
// 7.  FILE NAMES
//==============================================================================

NS_INTERNAL

    /**
     * @brief Gives `_raw` with each character hostile to a file name (path
     *        separators, wildcards, reserved punctuation, control characters,
     *        whitespace) replaced by '_', so the result is always one usable
     *        component of a path.
     *
     * @warning Allocates.
     *
     * @param[in] _raw  the text.
     * @return the cleaned text, of the same length.
     */
    D_NODISCARD D_INLINE
    std::string
    sanitize_file_component_helper(
        const std::string& _raw
    )
    {
        std::string out{};

        out.reserve(_raw.size());

        // each character, kept or replaced
        for (std::size_t i = 0; i < _raw.size(); ++i)
        {
            const char c       = _raw[i];
            const bool hostile = ( (c == '/')   ||
                                   (c == '\\')  ||
                                   (c == ':')   ||
                                   (c == '*')   ||
                                   (c == '?')   ||
                                   (c == '"')   ||
                                   (c == '<')   ||
                                   (c == '>')   ||
                                   (c == '|')   ||
                                   (c == ' ')   ||
                                   (c == '\t')  ||
                                   (static_cast<unsigned char>(c) < 0x20) );

            out.push_back(hostile ? '_' : c);
        }

        return out;
    }

    /**
     * @brief Fills `_date` (YYYYMMDD) and `_time` (HHMMSS) from the local
     *        wall clock, for the {date} and {time} placeholders.
     *
     * @warning Allocates.
     *
     * @param[out] _date  the date; empty when local time is unavailable.
     * @param[out] _time  the time; empty when local time is unavailable.
     */
    D_INLINE
    void
    report_timestamp_helper(
        std::string& _date,
        std::string& _time
    )
    {
        const std::time_t now = std::time(nullptr);
        std::tm           tmv{};
        char              dbuf[16]{};
        char              tbuf[16]{};

        _date.clear();
        _time.clear();

#if defined(_WIN32) || defined(_MSC_VER)
        // local time is unavailable
        if (::localtime_s(&tmv,
                          &now) != 0)
        {
            return;
        }
#else
        // local time is unavailable
        if (::localtime_r(&now,
                          &tmv) == nullptr)
        {
            return;
        }
#endif

        // the date
        if (std::strftime(dbuf,
                          sizeof(dbuf),
                          "%Y%m%d",
                          &tmv) > 0)
        {
            _date = dbuf;
        }

        // the time
        if (std::strftime(tbuf,
                          sizeof(tbuf),
                          "%H%M%S",
                          &tmv) > 0)
        {
            _time = tbuf;
        }

        return;
    }

    /**
     * @brief Gives `_s` with each `_token` in it replaced by `_value`, once:
     *        a value that holds `_token` is not scanned again.
     *
     * @warning Allocates.
     *
     * @param[in] _s      the text.
     * @param[in] _token  what to replace.
     * @param[in] _value  what to put in its place.
     * @return the rewritten text; `_s` itself when `_token` is empty.
     */
    D_NODISCARD D_INLINE
    std::string
    replace_all_helper(
        const std::string& _s,
        const std::string& _token,
        const std::string& _value
    )
    {
        std::string out{};
        std::size_t pos  = 0;
        std::size_t next = 0;

        // nothing to find
        if (_token.empty())
        {
            return _s;
        }

        // each place the token is, from `pos` on
        while ((next = _s.find(_token,
                               pos)) != std::string::npos)
        {
            out.append(_s,
                       pos,
                       next - pos);
            out.append(_value);

            pos = next + _token.size();
        }

        out.append(_s,
                   pos,
                   _s.size() - pos);

        return out;
    }

NS_END  // internal

/**
 * @brief Lowers a file name's pattern into a concrete path, folding in the
 *        run's facts.
 *
 * @warning Allocates.
 *
 * @param[in] _pattern  the pattern, which may be empty.
 * @param[in] _module   the module's name, for {module}.
 * @param[in] _index    the module's place, for {index}.
 * @param[in] _title    the report's title, for {title}.
 * @param[in] _ext      the document's extension, without its dot.
 * @return the expanded file name.
 *
 * The placeholders are:
 *
 *     {module}  the module's name     (cleaned for the file system)
 *     {index}   the module's place    (decimal, from zero)
 *     {title}   the report's title    (cleaned; empty if unset)
 *     {date}    the run's date        (YYYYMMDD, local clock)
 *     {time}    the run's time        (HHMMSS, local clock)
 *     {ext}     the document's extension (such as "pdf"), without its dot
 *
 * An empty pattern falls back to "{module}.{ext}", so a caller that sets no
 * pattern still gets a sensible file for each module. The module's name and
 * the title are cleaned; the pattern's literal parts (with any directory the
 * caller puts first) are kept as they are. The pattern is read once, so text
 * a placeholder brings in (a module named "{ext}", say) is not read as a
 * placeholder in turn. C's d_test_report_file_name does the same.
 */
D_NODISCARD D_INLINE
std::string
expand_report_file_name(
    const std::string& _pattern,
    const std::string& _module,
    std::size_t        _index,
    const std::string& _title,
    const std::string& _ext
)
{
    const std::string pattern = _pattern.empty()
                                    ? std::string("{module}.{ext}")
                                    : _pattern;
    const std::string module  =
        internal::sanitize_file_component_helper(_module);
    const std::string title   =
        internal::sanitize_file_component_helper(_title);
    std::string       out{};
    std::string       date{};
    std::string       time_of_day{};
    char              ibuf[32]{};
    std::size_t       i = 0;

    internal::report_timestamp_helper(date,
                                      time_of_day);

    std::snprintf(ibuf,
                  sizeof(ibuf),
                  "%zu",
                  _index);

    const std::string  index(ibuf);
    const char* const  tokens[6] = { "{module}",
                                     "{title}",
                                     "{index}",
                                     "{date}",
                                     "{time}",
                                     "{ext}" };
    const std::string* values[6] = { &module,
                                     &title,
                                     &index,
                                     &date,
                                     &time_of_day,
                                     &_ext };

    // the pattern, once: a placeholder's text is not read again
    while (i < pattern.size())
    {
        bool found = false;

        // a placeholder at this place
        for (std::size_t k = 0; k < 6; ++k)
        {
            const std::size_t length = std::char_traits<char>::length(
                                           tokens[k]);

            // this one
            if (pattern.compare(i,
                                length,
                                tokens[k]) == 0)
            {
                out.append(*values[k]);
                i     += length;
                found  = true;

                break;
            }
        }

        // a literal character
        if (!found)
        {
            out.push_back(pattern[i]);
            ++i;
        }
    }

    return out;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_HPP
