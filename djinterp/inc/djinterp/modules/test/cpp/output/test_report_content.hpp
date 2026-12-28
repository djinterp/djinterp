/*******************************************************************************
* djinterp [test.output]                                 test_report_content.hpp
*
* What the report's content keys render.
*   The content half of the report's layout-driven render: what a body_ref leaf
* named by the report's layout term resolves to. The term (test_layout.hpp)
* carries only structure (a cover, a toc, a section for each module and each
* unit) and names its content by key. This header binds those keys to render
* actions that drive a DDocumentRenderer, and is the one place in the render
* path that knows what a DReportCheck looks like.
*
*   Why a header of its own. Everything here is plain DDocumentRenderer calls
* over the report's model: no expression term, no cofree, no interpreter. So it
* compiles and is tested on its own, which the structural half is not, and it
* is where all of DTest's detail lives, so it is what a maintainer edits.
* Splitting the two on that line keeps the part one edits cheap to verify.
*
*   What replaced what. test_render.hpp bound each {token} a report_layout
* literal of each format could name to a projection over the current focus,
* and walked the report four levels deep, writing those literals into a sink;
* test_render_pdf.hpp did the same walk again over a list of styled ops. Both
* walks are gone: the walk is now the interpreter's one fold over the term,
* and the literals of each format are gone too, as a renderer decides the
* realisation, so nothing is left to vary by format. The projections lived on,
* as the bodies of the actions below; they were always the useful half.
*
*   The keys are positional and stable:
*
*     run.summary         the whole run's figures
*     module.<m>.summary  one module's figures
*     unit.<m>.<u>        one unit's table of assertions
*
* test_layout.hpp makes the same keys when it folds the report, so the two
* halves agree by construction, not by convention. A key not bound is a
* graceful hole (the interpreter's contract), not a crash, so a term naming
* content this header does not give still renders.
*
*   The tables of assertions go through DDocumentRenderer's table protocol, so
* one emission serves monospace, Markdown, XML, HTML and PDF. The `style` hint
* each result cell carries is what a PDF or HTML dialect turns into a coloured
* verdict; a plain one drops it. This one emission replaced both the table of
* monospace blocks and the ruled one painted by hand. Its floor is
* DDocumentRenderer's, C++11, and it does not depend on the expression or
* interpreter layers.
*
* HOW TO USE
* ----------
*   Nothing to call directly: test_layout.hpp binds its body keys to the render
* actions here.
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_report_content.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KEYS
    --------
2.  FORMATTING
    ----------
3.  THE EMITTERS
    ------------
4.  BINDING
    -------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_CONTENT_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_CONTENT_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/document/templates/document_renderer.hpp"  // DDocumentRenderer
#include "../../../../cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "./test_report.hpp"             // DTestReport
#include "../test_common.hpp"            // DTestStatus


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE KEYS
//==============================================================================

/**
 * @brief Gives the key naming the whole run's figures.
 *
 * @warning Allocates.
 *
 * @return "run.summary".
 */
D_NODISCARD inline
std::string
content_key_run_summary()
{
    return std::string("run.summary");
}

/**
 * @brief Gives the key naming module `_m`'s figures.
 *
 * @warning Allocates.
 *
 * @param[in] _m  the module's place.
 * @return "module.<m>.summary".
 */
D_NODISCARD inline
std::string
content_key_module_summary(
    std::size_t _m
)
{
    return std::string("module.") + std::to_string(_m) + ".summary";
}

/**
 * @brief Gives the key naming unit `_u` of module `_m`: its table of
 *        assertions.
 *
 * @warning Allocates.
 *
 * @param[in] _m  the module's place.
 * @param[in] _u  the unit's place in it.
 * @return "unit.<m>.<u>".
 */
D_NODISCARD inline
std::string
content_key_unit(
    std::size_t _m,
    std::size_t _u
)
{
    return std::string("unit.") + std::to_string(_m) + "." +
           std::to_string(_u);
}


//==============================================================================
// 2.  FORMATTING
//==============================================================================

/**
 * @brief Gives a check's status as a short column token.
 *
 * @param[in] _status  the status.
 * @return "PASS", "FAIL", "SKIP", "....." for pending, or "ERROR", or an
 *         outcome's word as the C face prints it ("XFAIL", "XPASS", "FLAKY",
 *         "QUARANTINED", "UNRESOLVED"); "?" for none of them.
 */
D_NODISCARD inline
const char*
status_text(
    DTestStatus _status
) D_NOEXCEPT
{
    switch (_status)
    {
        case DTestStatus::passed:
        {
            return "PASS";
        }

        case DTestStatus::failed:
        {
            return "FAIL";
        }

        case DTestStatus::skipped:
        {
            return "SKIP";
        }

        case DTestStatus::pending:
        {
            return ".....";
        }

        case DTestStatus::error:
        {
            return "ERROR";
        }

        case DTestStatus::xfail:
        {
            return "XFAIL";
        }

        case DTestStatus::xpass:
        {
            return "XPASS";
        }

        case DTestStatus::flaky:
        {
            return "FLAKY";
        }

        case DTestStatus::quarantined:
        {
            return "QUARANTINED";
        }

        case DTestStatus::unresolved:
        {
            return "UNRESOLVED";
        }
    }

    return "?";
}

/**
 * @brief Gives the style's name a status carries, for a dialect with a
 *        registry of styles (PDF's register_style, HTML's class); a dialect
 *        without one ignores it, which is the whole of the hints' contract.
 *
 * @param[in] _status  the status.
 * @return "verdict.pass" and the rest; an xfail, an xpass, a flaky, a
 *         quarantined and an unresolved check wear a skip's, as the C face's
 *         console paints them; "" for none of them.
 */
D_NODISCARD inline
const char*
status_style(
    DTestStatus _status
) D_NOEXCEPT
{
    switch (_status)
    {
        case DTestStatus::passed:
        {
            return "verdict.pass";
        }

        case DTestStatus::failed:
        {
            return "verdict.fail";
        }

        case DTestStatus::skipped:
        case DTestStatus::xfail:
        case DTestStatus::xpass:
        case DTestStatus::flaky:
        case DTestStatus::quarantined:
        case DTestStatus::unresolved:
        {
            return "verdict.skip";
        }

        case DTestStatus::pending:
        {
            return "verdict.pend";
        }

        case DTestStatus::error:
        {
            return "verdict.error";
        }
    }

    return "";
}

/**
 * @brief Gives "passed / total", the figure every summary repeats.
 *
 * @warning Allocates.
 *
 * @param[in] _passed  how many passed.
 * @param[in] _total   how many in all.
 * @return the figure.
 */
D_NODISCARD inline
std::string
tally_text(
    std::size_t _passed,
    std::size_t _total
)
{
    return std::to_string(_passed) + " / " + std::to_string(_total);
}


//==============================================================================
// 3.  THE EMITTERS
//==============================================================================

/**
 * @brief Emits one unit's assertions as a table: RESULT, #, ASSERTION,
 *        EXPECTED, ACTUAL.
 *
 * @warning Allocates.
 *
 * @param[in]     _unit      the unit.
 * @param[in,out] _renderer  the renderer.
 *
 * A check with no expression shows its description in the ASSERTION column and
 * leaves the value columns blank, so a bare pass or fail leaf degrades cleanly
 * and one that records values fills them in. The table goes through the
 * renderer's table protocol, so the same calls become aligned monospace, a
 * GFM pipe table, an XML table, real HTML, or a PDF block; nothing here is of
 * one format.
 */
inline
void
emit_unit_table(
    const DReportUnit& _unit,
    DDocumentRenderer& _renderer
)
{
    DDocAttributes centre{};
    DDocAttributes right{};

    centre.set(doc_attr_align,
               std::string("center"));
    right.set(doc_attr_align,
              std::string("right"));

    // a unit's descriptor is prose above its assertions; the fold gives the
    // unit no node beside it for that, so it rides here
    if (!_unit.description.empty())
    {
        _renderer.paragraph(_unit.description,
                            DDocAttributes());
    }

    _renderer.begin_table(DDocAttributes());

    _renderer.table_column(std::string("RESULT"),
                           centre);
    _renderer.table_column(std::string("#"),
                           right);
    _renderer.table_column(std::string("ASSERTION"),
                           DDocAttributes());
    _renderer.table_column(std::string("EXPECTED"),
                           DDocAttributes());
    _renderer.table_column(std::string("ACTUAL"),
                           DDocAttributes());

    // a row for each check
    for (std::size_t i = 0; i < _unit.checks.size(); ++i)
    {
        const DReportCheck& check = _unit.checks[i];
        DDocAttributes      result_attrs{};

        // the status chip carries its style's name; a plain dialect drops it
        result_attrs.set(doc_attr_style,
                         std::string(status_style(check.status)));
        result_attrs.set(doc_attr_align,
                         std::string("center"));

        _renderer.begin_row(DDocAttributes());

        _renderer.cell(std::string(status_text(check.status)),
                       result_attrs);
        _renderer.cell(std::to_string(i + std::size_t(1)),
                       right);

        // an assertion with no expression recorded shows its description
        _renderer.cell(check.expression.empty() ? check.description
                                                : check.expression,
                       DDocAttributes());

        _renderer.cell(check.expected,
                       DDocAttributes());
        _renderer.cell(check.actual,
                       DDocAttributes());

        _renderer.end_row();
    }

    _renderer.end_table();

    return;
}

/**
 * @brief Emits one module's figures as labelled values.
 *
 * @warning Allocates.
 *
 * @param[in]     _module    the module.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
emit_module_summary(
    const DReportModule& _module,
    DDocumentRenderer&   _renderer
)
{
    // a module's description is prose above its figures, when it has one
    if (!_module.description.empty())
    {
        _renderer.paragraph(_module.description,
                            DDocAttributes());
    }

    _renderer.key_value(
        std::string("Tests"),
        std::to_string(_module.units.size()),
        DDocAttributes());

    _renderer.key_value(
        std::string("Assertions"),
        tally_text(static_cast<std::size_t>(_module.passed_checks()),
                   static_cast<std::size_t>(_module.total_checks())),
        DDocAttributes());

    return;
}

/**
 * @brief Emits the whole run's figures: what the console's tally and the
 *        document always had to agree on, now emitted once.
 *
 * @warning Allocates.
 *
 * @param[in]     _report    the report.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
emit_run_summary(
    const DTestReport& _report,
    DDocumentRenderer& _renderer
)
{
    const std::size_t total  =
        static_cast<std::size_t>(_report.total_checks());
    const std::size_t passed =
        static_cast<std::size_t>(_report.passed_checks());
    DDocAttributes    verdict_attrs{};

    // the run's description, when it has one
    if (!_report.description.empty())
    {
        _renderer.paragraph(_report.description,
                            DDocAttributes());
    }

    _renderer.key_value(std::string("Modules"),
                        std::to_string(_report.modules.size()),
                        DDocAttributes());

    _renderer.key_value(std::string("Assertions"),
                        tally_text(passed,
                                   total),
                        DDocAttributes());

    // the overall verdict wears the same styles as a check's chip
    verdict_attrs.set(
        doc_attr_style,
        std::string((passed == total) ? status_style(DTestStatus::passed)
                                      : status_style(DTestStatus::failed)));

    _renderer.key_value(
        std::string("Verdict"),
        std::string((passed == total) ? "PASSED" : "FAILED"),
        verdict_attrs);

    // the run's notes, when it has any
    if (!_report.notes.empty())
    {
        _renderer.paragraph(_report.notes,
                            DDocAttributes());
    }

    return;
}


//==============================================================================
// 4.  BINDING
//==============================================================================

/**
 * @brief Says whether `_report` binds `_key` at all: the cheap predicate the
 *        resolver asks before it commits to an emission, so being bound is
 *        decided without rendering anything.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report.
 * @param[in] _key     the key.
 * @return `true` when it binds it.
 */
D_NODISCARD inline
bool
report_binds_content(
    const DTestReport& _report,
    const std::string& _key
)
{
    // the whole run's figures
    if (_key == content_key_run_summary())
    {
        return true;
    }

    // a module's figures, or one of its units
    for (std::size_t m = 0; m < _report.modules.size(); ++m)
    {
        // the module's figures
        if (_key == content_key_module_summary(m))
        {
            return true;
        }

        // each of its units
        for (std::size_t u = 0; u < _report.modules[m].units.size(); ++u)
        {
            if (_key == content_key_unit(m,
                                         u))
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief Emits the content `_key` names, against `_report`.
 *
 * @warning Allocates.
 *
 * @param[in]     _report    the report.
 * @param[in]     _key       the key.
 * @param[in,out] _renderer  the renderer.
 * @return `true` when the key was bound; an unknown key emits nothing and
 *         gives `false`, which the interpreter makes a graceful hole.
 *
 * It is the whole body of the content resolver test_layout.hpp hands the
 * interpreter, kept a plain function, not a closure, so it can be called, and
 * tested, without the interpreter.
 */
D_NODISCARD inline
bool
resolve_report_content(
    const DTestReport& _report,
    const std::string& _key,
    DDocumentRenderer& _renderer
)
{
    // the whole run's figures
    if (_key == content_key_run_summary())
    {
        emit_run_summary(_report,
                         _renderer);

        return true;
    }

    // a module's or a unit's key is positional: the model walked and compared
    for (std::size_t m = 0; m < _report.modules.size(); ++m)
    {
        // the module's figures
        if (_key == content_key_module_summary(m))
        {
            emit_module_summary(_report.modules[m],
                                _renderer);

            return true;
        }

        // each of its units
        for (std::size_t u = 0; u < _report.modules[m].units.size(); ++u)
        {
            if (_key == content_key_unit(m,
                                         u))
            {
                emit_unit_table(_report.modules[m].units[u],
                                _renderer);

                return true;
            }
        }
    }

    return false;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_CONTENT_HPP
