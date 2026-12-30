/*******************************************************************************
* djinterp [test.output]                                  test_report_runner.hpp
*
* The report's front end for a runner.
*   A DReportBuilder gathers a run into a DTestReport (test_report.hpp) while
* it prints the familiar live console output, then, at finish, renders the
* documents the options ask for (test_report_pdf.hpp for PDF) and returns the
* process's exit code. It is what a hand-written *_tests_runner.cpp drives in
* place of a pass and fail loop of its own: open a module, run named boolean
* tests, finish.
*
*   What it replaced. The standalone runners each carried their own counters,
* their own printf of "[PASS]/[FAIL] name" lines and their own "passed: X
* failed: Y" tally. DReportBuilder folds all of that into one object that also
* gathers the structured report the PDF (and any later emitter) needs, so the
* console and the document come from one source and never disagree.
*
*   The live console and the document. As each test runs, its line of result
* is printed at once, so the run shows as it goes, as the old runners' did.
* Each module's box of results, the summary across modules and the overall
* assessment are printed by finish, which then writes the documents. The
* console's layout mirrors the report's sample, so the text and PDF faces
* read alike.
*
*   PDF. finish renders through test_report_pdf.hpp's
* render_report_pdf_bytes_table: the banded, ruled face, composed through
* test_report_document.hpp and a DDocumentRenderer backed by a canvas.
*
*   Packaged output, opted into. The `archive` and `compress` modes of `pack`
* are wired for the PDF path, but only when the caller defines
* D_TEST_REPORT_ENABLE_ARCHIVE before including this header. Then finish
* renders every document (one for whole_run, one a module for per_module)
* and, when `pack` is `archive`, bundles them into one container
* (`archive_format`, such as sevenzip for .7z, tuned by `archive_opts`)
* written to the `output_file` path, through DDocumentBundle and
* write_to_disk. When `pack` is `compress`, each document is written where it
* would have gone, compressed with `compressor` (tuned by `compress_opts`)
* and named with the codec's suffix: report.pdf becomes report.pdf.gz. Whether
* a container's entries are stored or compressed is `archive_opts.store_only`,
* and the build's defaults for all of it are cfg_test_options.h's. Left
* undefined (the default), packaging is inert and the builder has no
* dependency on archives: a runner that is console only, or writes one PDF,
* pays nothing for it. test_packaging.hpp (emit_report_to_disk,
* emit_report_to_buffer) is the fuller route, with a naming policy, both modes
* and a sink; prefer it for new work.
*
*   test_printer.hpp holds the report's console presets and its
* configure_report_printer helper; a caller that wants a console driven by
* DTestPrinter (in place of the builder's own) sets one up with that helper
* and walks a module's units.
*
*   Its floor is C++17 for now (the floor's note below says why); the
* builder's core (the console and the report's gathering) is C++11, and the
* PDF rides the C++17 gate. It depends on no third party.
*
*   Its C face. test_report_runner.h's struct dj_test_report_builder is the
* same builder for C, over C's report model (test_report.h): the same calls
* and the same console, character for character, which a parity block of
* this header's suite holds the two to. Its console reads C's suite options
* (where it goes, its colour, its unit of time); the documents are this
* face's alone for now.
*
* HOW TO USE
* ----------
*     DReportBuilder rb(default_test_options());
*
*     // open a module, run named boolean tests
*     return rb.finish();
*
*   run_named_tests runs a list of named bool() tests in one call.
*
* OPTIONS
* -------
*   The builder owns a DTestOptionSet (default_test_options()). Set `document`
* to test_doc_type::pdf to have finish write a PDF; tune `split` (whole_run or
* per_module), `show` and `output_file` through the option set, as
* test_options.hpp documents them, and the report's metadata (title,
* subtitle, author) through set_title and its kin. Each file's name comes
* from a pattern of the builder's own (set_file_name_pattern, folded through
* test_report.hpp's expand_report_file_name), not from an option, as
* test_options.hpp has no slot for it. With the default `text` document no
* file is written and the run is console only, so a runner opts into PDF
* explicitly.
*
* CONFIGURATION
* -------------
*   D_TEST_REPORT_ENABLE_ARCHIVE compiles the packaged output's paths in;
* D_TEST_REPORT_RULE_COLS sets the console rule's width (80). No D_CFG_* knob
* reaches this header.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_report_runner.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BUILDER
    -----------
    1.  Making and configuring
    2.  Recording
    3.  Finishing
    4.  The console
    5.  The documents
    6.  Helpers
2.  RUNNING A TABLE OF TESTS
    ------------------------
3.  D_CHECK_EQ
    ----------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_RUNNER_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_RUNNER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the buffer.hpp it reaches
// needs C++17. Every level compiles first; a port down waits until something
// needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, stdout, std::fopen, std::snprintf
#include <sstream>  // std::ostringstream
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/document/document_bundle.hpp"  // DDocumentBundle
#include "./test_packaging.hpp"          // to_output_config
#include "../test_common.hpp"            // DTestStatus
#include "../test_options.hpp"           // DTestOptionSet, its accessors
#include "../../c/test_suite.h"          // d_test_suite_color_on
#include "./test_report.hpp"             // DTestReport, its tallies
#include "./test_report_pdf.hpp"         // render_report_pdf_bytes_table


// packaging is opted into: D_TEST_REPORT_ENABLE_ARCHIVE, defined before this
// header, brings in the archive facade and has finish honour `pack`,
// `archive_format` and `archive_opts`. Left undefined, the builder compiles
// with no dependency on the archive backend.
#if defined(D_TEST_REPORT_ENABLE_ARCHIVE) && D_ENV_LANG_IS_CPP17_OR_HIGHER
    #include "../../../../cpp/util/archive/archive.hpp"  // the archive facade
#endif

NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE BUILDER
//==============================================================================

// D_TEST_REPORT_RULE_COLS
//   macro: the console rule's width, in columns.
#ifndef D_TEST_REPORT_RULE_COLS
    #define D_TEST_REPORT_RULE_COLS 80
#endif  // D_TEST_REPORT_RULE_COLS

// DTestPredicateFn
//   type: a boolean unit test the builder runs: a predicate of no arguments,
// true on a pass. It matches the existing runners' tests.
typedef bool (*DTestPredicateFn)();

// DReportBuilder
//   class: gathers a run into a DTestReport while it prints the live console
// report, then renders the documents the options ask for at finish.
//
//     DReportBuilder rb;
//     rb.set_title("djinterp Framework Test Suite");
//     rb.options().set<DTestOption::document>(test_doc_type::pdf);
//
//     rb.module("DTestObject", "Unified test object");
//     rb.run("default ctor is pending", &tests_default_ctor);
//     rb.run("evaluate sets status",     &tests_evaluate);
//
//     return rb.finish();  // the summary, the PDF, the exit code
class DReportBuilder
{
public:
    using size_type = std::size_t;

    // 1.1    Making and configuring
    //--------------------------------------------------------------------------
    /**
     * @brief Makes a builder with the framework's default options, the
     *        console on, and output to stdout, or to the options' ostream
     *        once one is set.
     *
     * @warning Allocates.
     */
    DReportBuilder()
        : m_report(),
          m_opts(default_test_options()),
          m_module_index(0),
          m_have_module(false),
          m_console(true),
          m_file(stdout),
          m_file_name_pattern(),
          m_color(false)
    {}

    /**
     * @brief Makes a builder seeded with the caller's option set.
     *
     * @warning Allocates.
     *
     * @param[in] _opts  the options, moved in.
     */
    explicit
    DReportBuilder(
        DTestOptionSet _opts
    )
        : m_report(),
          m_opts(static_cast<DTestOptionSet&&>(_opts)),
          m_module_index(0),
          m_have_module(false),
          m_console(true),
          m_file(stdout),
          m_file_name_pattern(),
          m_color(false)
    {}

    /**
     * @brief Gives the option set, so a runner can set the document, the
     *        split, the parts or the naming before finishing.
     *
     * @return the options.
     */
    DTestOptionSet& options() D_NOEXCEPT
    {
        return m_opts;
    }

    /**
     * @brief Gives the option set.
     *
     * @return the options.
     */
    const DTestOptionSet& options() const D_NOEXCEPT
    {
        return m_opts;
    }

    /**
     * @brief Gives the report as it gathers, to fill by hand.
     *
     * @return the report.
     */
    DTestReport& report() D_NOEXCEPT
    {
        return m_report;
    }

    /**
     * @brief Gives the report as it gathers.
     *
     * @return the report.
     */
    const DTestReport& report() const D_NOEXCEPT
    {
        return m_report;
    }

    /**
     * @brief Sets the report's title.
     *
     * @warning Allocates.
     *
     * @param[in] _title  the title.
     */
    void set_title(
        const std::string& _title
    )
    {
        m_report.title = _title;

        return;
    }

    /**
     * @brief Sets the report's subtitle.
     *
     * @warning Allocates.
     *
     * @param[in] _subtitle  the subtitle.
     */
    void set_subtitle(
        const std::string& _subtitle
    )
    {
        m_report.subtitle = _subtitle;

        return;
    }

    /**
     * @brief Sets the report's author.
     *
     * @warning Allocates.
     *
     * @param[in] _author  the author.
     */
    void set_author(
        const std::string& _author
    )
    {
        m_report.author = _author;

        return;
    }

    /**
     * @brief Sets the run's description.
     *
     * @warning Allocates.
     *
     * @param[in] _description  the description.
     */
    void set_description(
        const std::string& _description
    )
    {
        m_report.description = _description;

        return;
    }

    /**
     * @brief Sets the report's notes.
     *
     * @warning Allocates.
     *
     * @param[in] _notes  the notes.
     */
    void set_notes(
        const std::string& _notes
    )
    {
        m_report.notes = _notes;

        return;
    }

    /**
     * @brief Turns the console on or off.
     *
     * @param[in] _on  whether it is on.
     */
    void set_console(
        bool _on
    ) D_NOEXCEPT
    {
        m_console = _on;

        return;
    }

    /**
     * @brief Sends the console to `_file`, unless the options set an ostream,
     *        which wins.
     *
     * @param[in] _file  the file.
     */
    void set_file(
        std::FILE* _file
    ) D_NOEXCEPT
    {
        m_file = _file;

        return;
    }

    /**
     * @brief Chooses the PDF document and, when given, its path: the one call
     *        a runner makes to have a PDF beside its console output.
     *
     * @warning Allocates.
     *
     * @param[in] _output_file  the path; none by default.
     * @return this builder, to chain.
     *
     * It and the setters below each set one knob through the option set's
     * keyed set<>, which every level has.
     */
    DReportBuilder& use_pdf(
        const std::string& _output_file = std::string()
    )
    {
        set_document(test_doc_type::pdf);

        // a path was given
        if (!_output_file.empty())
        {
            set_output_file(_output_file);
        }

        return *this;
    }

    /**
     * @brief Sets the document to write.
     *
     * @param[in] _document  the document.
     */
    void set_document(
        test_doc_type _document
    )
    {
        m_opts.set<DTestOption::document>(_document);

        return;
    }

    /**
     * @brief Sets the document's path.
     *
     * @warning Allocates.
     *
     * @param[in] _output_file  the path.
     */
    void set_output_file(
        const std::string& _output_file
    )
    {
        m_opts.set<DTestOption::output_file>(_output_file);

        return;
    }

    /**
     * @brief Chooses whole_run (one document for the whole report) or
     *        per_module (one a module): test_options.hpp's `split`.
     *
     * @param[in] _split  the split.
     */
    void set_split(
        DTestOutputSplit _split
    )
    {
        m_opts.set<DTestOption::split>(_split);

        return;
    }

    /**
     * @brief Sets how much the console shows.
     *
     * @param[in] _show  the level.
     */
    void set_show(
        DTestShow _show
    )
    {
        m_opts.set<DTestOption::show>(_show);

        return;
    }

    /**
     * @brief Sets the pattern each document's file is named by, folded
     *        through test_report.hpp's expand_report_file_name when the
     *        documents are written ({module}, {index}, {title}, {date},
     *        {time}, {ext}).
     *
     * @warning Allocates.
     *
     * @param[in] _pattern  the pattern; an empty one falls back to
     *                      "{module}.{ext}".
     *
     * It is the builder's own, not an option's slot: test_options.hpp has no
     * slot for it.
     */
    void set_file_name_pattern(
        const std::string& _pattern
    )
    {
        m_file_name_pattern = _pattern;

        return;
    }

    // 1.2    Recording
    //--------------------------------------------------------------------------
    /**
     * @brief Opens a new module, prints its banner, and makes it the module
     *        later calls record into.
     *
     * @warning Allocates.
     *
     * @param[in] _name         its name.
     * @param[in] _description  its description; none by default.
     * @return the stored module, good until the next call.
     */
    DReportModule& module(
        const std::string& _name,
        const std::string& _description = std::string()
    )
    {
        m_report.modules.push_back(DReportModule(_name,
                                                 _description));

        m_module_index = m_report.modules.size() - 1;
        m_have_module  = true;

        // the options may have changed since the last module
        m_refresh_color();

        m_emit_module_banner(_name,
                             _description);

        return m_report.modules[m_module_index];
    }

    /**
     * @brief Runs a boolean unit test, records it as a unit of one check in
     *        the current module, and prints its line at once.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the test's name.
     * @param[in] _fn    the test; none counts as a failure.
     * @return whether it passed.
     * @post A module is open: a default one, when none was.
     */
    bool run(
        const std::string& _name,
        DTestPredicateFn   _fn
    )
    {
        m_ensure_module();

        const bool ok = (_fn != nullptr) ? _fn() : false;

        m_report.modules[m_module_index].add_result_unit(_name,
                                                         ok);

        m_emit_unit_line(_name,
                         ok);

        return ok;
    }

    /**
     * @brief Records a unit whose result is already known, and prints its
     *        line: run's counterpart without a predicate.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the unit's name.
     * @param[in] _ok    whether it passed.
     * @post A module is open: a default one, when none was.
     */
    void unit(
        const std::string& _name,
        bool               _ok
    )
    {
        m_ensure_module();

        m_report.modules[m_module_index].add_result_unit(_name,
                                                         _ok);

        m_emit_unit_line(_name,
                         _ok);

        return;
    }

    /**
     * @brief Opens a unit of several assertions in the current module and
     *        prints its band; check and close_unit follow. For rich tests
     *        that report several assertions under one name.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the unit's name.
     * @post A module is open: a default one, when none was.
     */
    void open_unit(
        const std::string& _name
    )
    {
        m_ensure_module();

        m_report.modules[m_module_index].units.push_back(DReportUnit(_name));

        // the band, when the console is on
        if (m_console)
        {
            m_emit(std::string("  --- Testing ") + _name + " ---\n");
        }

        return;
    }

    /**
     * @brief Opens a unit that also carries a descriptor (a spec block's
     *        "descriptor", say), rendered as the test card's line of
     *        description; check and close_unit follow.
     *
     * @warning Allocates.
     *
     * @param[in] _name         the unit's name.
     * @param[in] _description  its descriptor.
     * @post A module is open: a default one, when none was.
     */
    void open_unit(
        const std::string& _name,
        const std::string& _description
    )
    {
        m_ensure_module();

        m_report.modules[m_module_index].units.push_back(
            DReportUnit(_name,
                        _description));

        // the band, when the console is on
        if (m_console)
        {
            m_emit(std::string("  --- Testing ") + _name + " ---\n");
        }

        return;
    }

    /**
     * @brief Records an assertion with its expression and the expected and
     *        actual values, which fill the PDF table's EXPECTED and ACTUAL
     *        columns. Prefer D_CHECK_EQ, which takes all three from one
     *        comparison.
     *
     * @warning Allocates.
     *
     * @param[in] _expression  the expression asserted.
     * @param[in] _expected    the value expected, as text.
     * @param[in] _actual      the value found, as text.
     * @param[in] _ok          whether it passed.
     *
     * Nothing happens when no unit is open.
     */
    void check(
        const std::string& _expression,
        const std::string& _expected,
        const std::string& _actual,
        bool               _ok
    )
    {
        // no unit is open
        if ( (!m_have_module) ||
             (m_report.modules[m_module_index].units.empty()) )
        {
            return;
        }

        DReportUnit& unit = m_report.modules[m_module_index].units.back();

        unit.add_result(_expression,
                        _expected,
                        _actual,
                        _ok);

        // its line, when the console is on
        if (m_console)
        {
            m_emit(std::string("    ") + m_symbol(_ok) + " " + _expression +
                   "  (expected " + _expected + ", got " + _actual + ")\n");
        }

        return;
    }

    /**
     * @brief Records a result with a name (a spec test's "name", say) and a
     *        descriptor in prose (its "descriptor"), with no expected or
     *        actual value. The PDF table renders such a row in the form of a
     *        test: RESULT, #, TEST (the name), DESCRIPTION.
     *
     * @warning Allocates.
     *
     * @param[in] _expression   the test's name.
     * @param[in] _description  its descriptor.
     * @param[in] _ok           whether it passed.
     *
     * Nothing happens when no unit is open.
     */
    void check(
        const std::string& _expression,
        const std::string& _description,
        bool               _ok
    )
    {
        // no unit is open
        if ( (!m_have_module) ||
             (m_report.modules[m_module_index].units.empty()) )
        {
            return;
        }

        DReportUnit& unit = m_report.modules[m_module_index].units.back();

        unit.add_check(_description,
                       _ok ? DTestStatus::passed : DTestStatus::failed,
                       _expression,
                       std::string(),
                       std::string());

        // its line, when the console is on
        if (m_console)
        {
            m_emit(std::string("    ") + m_symbol(_ok) + " " + _expression +
                   "  " + _description + "\n");
        }

        return;
    }

    /**
     * @brief Records a row built whole, as run_module builds one for each
     *        test: a named test (`_row.expression` its name,
     *        `_row.description` its descriptor) whose checks were counted
     *        (DReportCheck's counted fields), and that passed, failed or was
     *        skipped. Its console line gives the count, and what the test
     *        said follows, a line each.
     *
     * @warning Allocates.
     *
     * @param[in] _row  the row.
     *
     * Nothing happens when no unit is open.
     */
    void check(
        const DReportCheck& _row
    )
    {
        // no unit is open
        if ( (!m_have_module) ||
             (m_report.modules[m_module_index].units.empty()) )
        {
            return;
        }

        m_report.modules[m_module_index].units.back().add_check(_row);

        // its lines, when the console is on
        if (m_console)
        {
            m_emit(m_row_line(_row));

            // what it said, a line each
            for (std::size_t i = 0; i < _row.said.size(); ++i)
            {
                m_emit(std::string("          ") + _row.said[i] + "\n");
            }
        }

        return;
    }

    /**
     * @brief Prints the current unit's closing line of verdict.
     *
     * @warning Allocates.
     *
     * Nothing happens when no unit is open.
     */
    void close_unit()
    {
        // no unit is open, or the console is off
        if ( (!m_have_module)                                  ||
             (m_report.modules[m_module_index].units.empty())  ||
             (!m_console) )
        {
            return;
        }

        const DReportUnit& unit = m_report.modules[m_module_index].units.back();
        bool               reached = unit.checks.empty();

        // reached when any of its rows ran
        for (std::size_t i = 0; i < unit.checks.size(); ++i)
        {
            reached = ( (reached) ||
                        (!unit.checks[i].not_run) );
        }

        // the run stopped before all of it
        if (!reached)
        {
            m_emit(std::string("    ") +
                   m_paint("[NOT RUN]",
                           false,
                           true) +
                   " " + unit.name + " unit test not run\n");
        }
        else
        {
            m_emit(std::string("    ") + m_symbol(unit.passed()) + " " +
                   unit.name + " unit test " +
                   (unit.passed() ? "passed" : "failed") + "\n");
        }

        return;
    }

    // 1.3    Finishing
    //--------------------------------------------------------------------------
    /**
     * @brief Prints each module's box of results, the summary across modules
     *        and the overall assessment, then writes the documents the
     *        options ask for and a last tally of passes and failures.
     *
     * @warning Allocates.
     *
     * @return the process's exit code: 0 when the whole run passed.
     */
    int finish()
    {
        m_refresh_color();

        // each module's box of results
        for (std::size_t i = 0; i < m_report.modules.size(); ++i)
        {
            m_emit_module_results(m_report.modules[i]);
        }

        // the summary across modules, and the assessment
        m_emit_comprehensive();
        m_emit_assessment();

        // the documents (the PDF rides the C++17 gate)
        m_emit_document();

        // the last tally (unit tests across the run), with the tests a stop
        // left and the tests' time when there are any
        if (m_console)
        {
            std::size_t not_run = 0;
            bool        timed   = false;
            double      elapsed = 0.0;

            m_figures(m_report.modules,
                      not_run,
                      timed,
                      elapsed);

            std::string line = std::string("\npassed: ") +
                               m_size_str(m_report.passed_units()) +
                               "   failed: " +
                               m_size_str(m_report.failed_units());

            // a stop left tests not run
            if (not_run != 0)
            {
                line += "   not run: " + m_size_str(not_run);
            }

            // the tests were timed
            if (timed)
            {
                line += "   time: " + m_time_text(elapsed);
            }

            m_emit(line + "\n");
        }

        // an ostream's buffered bytes reach it before the run returns
        internal::flush_report(m_opts);

        return m_report.exit_code();
    }

private:
    // 1.4    The console
    //--------------------------------------------------------------------------
    /**
     * @brief Prints the heavy banner that opens a module's section of the
     *        console.
     *
     * @warning Allocates.
     *
     * @param[in] _name         the module's name.
     * @param[in] _description  its description, if any.
     */
    void m_emit_module_banner(
        const std::string& _name,
        const std::string& _description
    )
    {
        // the console is off
        if (!m_console)
        {
            return;
        }

        m_emit("\n");
        m_emit(m_rule('=') + "\n");
        m_emit(std::string("TESTING MODULE: ") + _name + "\n");
        m_emit(m_rule('=') + "\n");

        // its description, when it has one
        if (!_description.empty())
        {
            m_emit(std::string("description: ") + _description + "\n");
            m_emit(m_rule('=') + "\n");
        }

        m_emit("\n");

        return;
    }

    /**
     * @brief Prints a unit test's live line of result.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the unit's name.
     * @param[in] _ok    whether it passed.
     */
    void m_emit_unit_line(
        const std::string& _name,
        bool               _ok
    )
    {
        // the console is off
        if (!m_console)
        {
            return;
        }

        m_emit(std::string("  ") + m_symbol(_ok) + " " + _name + "\n");

        return;
    }

    /**
     * @brief Gives a counted row's console line: its tag, its name, its
     *        descriptor, and its count and time when it ran.
     *
     * @warning Allocates.
     *
     * @param[in] _row  the row.
     * @return the line, ended.
     */
    std::string m_row_line(
        const DReportCheck& _row
    ) const
    {
        std::string line = std::string("    ") +
                           m_status_symbol(_row.status,
                                           _row.not_run) +
                           " " + _row.expression;

        // its descriptor, when it has one
        if (!_row.description.empty())
        {
            line += "  ";
            line += _row.description;
        }

        // a row not run has no checks and no time to give
        if ( (_row.counted) &&
             (!_row.not_run) )
        {
            line += "  (" + m_count_text(_row);

            // its time, when it was timed
            if (_row.timed)
            {
                line += ", " + m_time_text(_row.elapsed_ns);
            }

            line += ")";
        }

        return line + "\n";
    }

    /**
     * @brief Prints a module's box of results: its assertions, its unit
     *        tests, its time and its status.
     *
     * @warning Allocates.
     *
     * @param[in] _module  the module.
     */
    void m_emit_module_results(
        const DReportModule& _module
    )
    {
        // the console is off
        if (!m_console)
        {
            return;
        }

        const std::size_t checks_passed = _module.passed_checks();
        const std::size_t checks_total  = _module.total_checks();
        const std::size_t units_passed  = _module.passed_units();
        const std::size_t units_total   = _module.total_units();
        const bool        ok            = _module.passed();
        std::size_t       not_run       = 0;
        bool              timed         = false;
        double            elapsed       = 0.0;

        // the module alone, as m_figures takes a list
        const std::vector<DReportModule> one(1,
                                             _module);

        m_figures(one,
                  not_run,
                  timed,
                  elapsed);

        m_emit("\n");
        m_emit(m_rule('-') + "\n");
        m_emit(std::string("MODULE RESULTS: ") + _module.name + "\n");
        m_emit(m_rule('-') + "\n");
        m_emit(std::string("Assertions: ") +
               report_ratio(checks_passed,
                            checks_total) +
               " passed (" +
               report_pass_rate(checks_passed,
                                checks_total) +
               ")\n");
        m_emit(std::string("Unit Tests: ") +
               report_ratio(units_passed,
                            units_total) +
               " passed (" +
               report_pass_rate(units_passed,
                                units_total) +
               ")\n");

        // its time, when it was timed
        if (timed)
        {
            m_emit(std::string("Time: ") + m_time_text(elapsed) + "\n");
        }

        m_emit(std::string("Status: ") + m_symbol(ok) + " " + _module.name +
               " MODULE " + (ok ? "PASSED" : "FAILED") + "\n");
        m_emit(m_rule('-') + "\n");

        return;
    }

    /**
     * @brief Prints the summary across modules: of modules, of assertions
     *        and of unit tests.
     *
     * @warning Allocates.
     */
    void m_emit_comprehensive()
    {
        // the console is off
        if (!m_console)
        {
            return;
        }

        const std::size_t modules_total  = m_report.total_modules();
        const std::size_t modules_passed = m_report.passed_modules();
        const std::size_t checks_total   = m_report.total_checks();
        const std::size_t checks_passed  = m_report.passed_checks();
        const std::size_t checks_failed  = m_report.failed_checks();
        const std::size_t units_total    = m_report.total_units();
        const std::size_t units_passed   = m_report.passed_units();
        const std::size_t units_failed   = m_report.failed_units();

        m_emit("\n");
        m_emit(m_rule('=') + "\n");
        m_emit("COMPREHENSIVE TEST RESULTS\n");
        m_emit(m_rule('=') + "\n");

        m_emit("MODULE SUMMARY:\n");
        m_emit("  Modules Tested: " + m_size_str(modules_total) + "\n");
        m_emit("  Modules Passed: " + m_size_str(modules_passed) + "\n");
        m_emit("  Module Success Rate: " +
               report_pass_rate(modules_passed,
                                modules_total) +
               "\n\n");

        m_emit("ASSERTION SUMMARY:\n");
        m_emit("  Total Assertions: " + m_size_str(checks_total) + "\n");
        m_emit("  Assertions Passed: " + m_size_str(checks_passed) + "\n");
        m_emit("  Assertions Failed: " + m_size_str(checks_failed) + "\n");
        m_emit("  Assertion Success Rate: " +
               report_pass_rate(checks_passed,
                                checks_total) +
               "\n\n");

        m_emit("UNIT TEST SUMMARY:\n");
        m_emit("  Total Unit Tests: " + m_size_str(units_total) + "\n");
        m_emit("  Unit Tests Passed: " + m_size_str(units_passed) + "\n");
        m_emit("  Unit Tests Failed: " + m_size_str(units_failed) + "\n");
        m_emit("  Unit Test Success Rate: " +
               report_pass_rate(units_passed,
                                units_total) +
               "\n");
        m_emit(m_rule('=') + "\n");

        return;
    }

    /**
     * @brief Prints the overall conclusion: pass or fail, and the tests a
     *        stop left.
     *
     * @warning Allocates.
     */
    void m_emit_assessment()
    {
        // the console is off
        if (!m_console)
        {
            return;
        }

        std::size_t not_run = 0;
        bool        timed   = false;
        double      elapsed = 0.0;

        m_figures(m_report.modules,
                  not_run,
                  timed,
                  elapsed);

        m_emit("\n");
        m_emit(m_rule('=') + "\n");
        m_emit("OVERALL ASSESSMENT:\n");

        // the run passed
        if (m_report.passed())
        {
            m_emit("  " + m_symbol(true) + " ALL TESTS PASSED\n");
        }
        else
        {
            m_emit("  " + m_symbol(false) +
                   " SOME TESTS FAILED - ATTENTION REQUIRED\n");
            m_emit("  " + m_symbol(false) +
                   " Review failed tests before proceeding\n");
        }

        // a stop left tests not run
        if (not_run != 0)
        {
            m_emit("  " + m_symbol(false) + " Stopped early: " +
                   m_size_str(not_run) +
                   ((not_run == 1) ? " test" : " tests") + " not run\n");
        }

        m_emit(m_rule('=') + "\n");

        return;
    }

    // 1.5    The documents
    //--------------------------------------------------------------------------
    /**
     * @brief Writes the documents the options ask for, and names each on the
     *        console. The PDF is compiled only on the C++17 gate; below it
     *        the run stays console only.
     *
     * @warning Allocates.
     */
    void m_emit_document()
    {
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
        // no PDF was asked for
        if (document(m_opts) != test_doc_type::pdf)
        {
            return;
        }

        const std::vector<std::string> files = m_write_pdf_report();

        // the console is off
        if (!m_console)
        {
            return;
        }

        // each file written
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            m_emit(std::string("\nwrote report: ") + files[i] + "\n");
        }

        // nothing was written, and the console is not silent
        if ( (files.empty()) &&
             (show(m_opts) != DTestShow::silent) )
        {
            m_emit("\n(report document was not written)\n");
        }
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

        return;
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    // DPendingDoc
    //   struct: one rendered document waiting to be written: its bytes, and
    // the name it takes as a loose file or, packaged, as an entry.
    struct DPendingDoc
    {
        std::string name;   // its file's or entry's name
        std::string bytes;  // its bytes
    };

    /**
     * @brief Renders the documents the `split` asks for: one for each module,
     *        or one for the whole run.
     *
     * @warning Allocates.
     *
     * @return the documents, named.
     */
    std::vector<DPendingDoc> m_render_documents() const
    {
        std::vector<DPendingDoc> docs{};

        // one for each module
        if (split(m_opts) == DTestOutputSplit::per_module)
        {
            // each module, as a report of its own with the run's cover
            for (std::size_t i = 0; i < m_report.modules.size(); ++i)
            {
                DTestReport one{};
                DPendingDoc doc{};

                one.title    = m_report.title;
                one.subtitle = m_report.subtitle;
                one.author   = m_report.author;
                one.modules.push_back(m_report.modules[i]);

                doc.bytes = render_report_pdf_bytes_table(one);
                doc.name  = expand_report_file_name(m_file_name_pattern,
                                                    m_report.modules[i].name,
                                                    i,
                                                    m_report.title,
                                                    "pdf");

                docs.push_back(static_cast<DPendingDoc&&>(doc));
            }

            return docs;
        }

        DPendingDoc doc{};

        doc.bytes = render_report_pdf_bytes_table(m_report);
        doc.name  = output_path(m_opts);

        // no path was set: the pattern names it
        if (doc.name.empty())
        {
            doc.name = expand_report_file_name(m_file_name_pattern,
                                               std::string("report"),
                                               0,
                                               m_report.title,
                                               "pdf");
        }

        docs.push_back(static_cast<DPendingDoc&&>(doc));

        return docs;
    }

    /**
     * @brief Renders the report as PDF and writes it, as `split` asks (one
     *        document for the whole run, or one a module) and, when
     *        packaging is compiled in, as `pack` asks.
     *
     * @warning Allocates.
     *
     * @return the paths written; empty when nothing was (every path was
     *         empty, the archive's writer was unavailable, or every file
     *         failed to open).
     *
     * The split and the pack together (test_options.hpp's DTestOutputSplit):
     *
     *     whole_run  + none      one loose PDF (output_file, or "report")
     *     per_module + none      N loose PDFs ({module}.pdf each)
     *     whole_run  + compress  one compressed PDF (its name and the suffix)
     *     per_module + compress  N compressed PDFs (each name and the suffix)
     *     whole_run  + archive   one PDF in one container, named by
     *                            output_file
     *     per_module + archive   N PDFs in one container, named by
     *                            output_file
     *
     * With packaging not compiled in, `pack` is inert and the bytes are
     * written loose.
     */
    std::vector<std::string> m_write_pdf_report()
    {
        const std::vector<DPendingDoc> docs = m_render_documents();
        std::vector<std::string>       written{};

        // nothing to write: a run split by module with no module; a
        // container of nothing is no report, and none is named
        if (docs.empty())
        {
            return written;
        }

#if defined(D_TEST_REPORT_ENABLE_ARCHIVE)
        // packaged into one container
        if (pack(m_opts) == DTestOutputPack::archive)
        {
            return m_write_archived_report(docs);
        }

        // each compressed, on its own
        if (pack(m_opts) == DTestOutputPack::compress)
        {
            return m_write_compressed_report(docs);
        }
#endif  // D_TEST_REPORT_ENABLE_ARCHIVE

        // loose, the default: a file a document
        for (std::size_t i = 0; i < docs.size(); ++i)
        {
            // listed once it is on disk
            if (m_write_bytes_to_file(docs[i].name,
                                      docs[i].bytes))
            {
                written.push_back(docs[i].name);
            }
        }

        return written;
    }

    /**
     * @brief Writes `_bytes` to the file at `_path`, as they are.
     *
     * @param[in] _path   the path.
     * @param[in] _bytes  the bytes.
     * @return `false`, having written nothing, on an empty path or a file
     *         that would not open; `false` too on a short write.
     */
    static
    bool m_write_bytes_to_file(
        const std::string& _path,
        const std::string& _bytes
    )
    {
        std::FILE* file = nullptr;

        // no path
        if (_path.empty())
        {
            return false;
        }

#if D_ENV_COMPILER_MSVC_FAMILY
        // the Microsoft runtime deprecates fopen (an error under /sdl)
        if (::fopen_s(&file,
                      _path.c_str(),
                      "wb") != 0)
        {
            file = nullptr;
        }
#else
        file = std::fopen(_path.c_str(),
                          "wb");
#endif

        // it would not open
        if (file == nullptr)
        {
            return false;
        }

        const std::size_t n = std::fwrite(_bytes.data(),
                                          1,
                                          _bytes.size(),
                                          file);

        std::fclose(file);

        return (n == _bytes.size());
    }

#if defined(D_TEST_REPORT_ENABLE_ARCHIVE)

    // DRecordingSink
    //   class: a disk sink that lists each path it wrote, so a run that stops
    // part way still reports the files it left.
    class DRecordingSink : public ::djinterp::DOutputSink
    {
    public:
        /**
         * @brief Makes a sink that lists what it writes in `_written`.
         *
         * @param[in,out] _written  the list; it must outlive the sink.
         */
        explicit
        DRecordingSink(
            std::vector<std::string>& _written
        )
            : m_written(_written),
              m_disk(::djinterp::DDiskOutputSink::path_fn())
        {}

        /**
         * @brief Writes through the disk sink, listing the path when it
         *        succeeded.
         *
         * @warning Allocates.
         *
         * @param[in] _name   the path.
         * @param[in] _bytes  the bytes.
         * @return whether it was written.
         */
        bool write_item(
            const std::string&           _name,
            const ::djinterp::DByteBlob& _bytes
        ) override
        {
            const bool ok = m_disk.write_item(_name,
                                              _bytes);

            // listed only once it is on disk
            if (ok)
            {
                m_written.push_back(_name);
            }

            return ok;
        }

    private:
        std::vector<std::string>&    m_written;  // the list
        ::djinterp::DDiskOutputSink m_disk;     // the sink written through
    };

    /**
     * @brief Bundles every rendered document into one container (the format
     *        of `archive_format`, tuned by `archive_opts`) and writes it to
     *        the `output_file` path, or to "report" and the format's
     *        extension when that is empty.
     *
     * @warning Allocates.
     *
     * @param[in] _docs  the documents.
     * @return the container's path, alone; empty when the format's writer is
     *         not built here, the container was not made, or the file was
     *         not written.
     *
     * Each document keeps its name (its last component alone) as its entry.
     * It all happens in memory (DByteBlob is std::string, and the facade
     * builds the container as one), as the builder writes bytes as they are.
     * DDocumentBundle's add takes an explicit name, so this runner's naming
     * by pattern (module, index, title) survives; test_packaging.hpp's
     * bundle_report would derive every name again from one base name and the
     * format's extension, folding the documents of each module onto one name.
     */
    std::vector<std::string> m_write_archived_report(
        const std::vector<DPendingDoc>& _docs
    )
    {
        std::vector<std::string>    written{};
        ::djinterp::DDocumentBundle bundle{};
        const std::string           chosen = output_path(m_opts);
        std::string                 path{};

        // each document, under its name
        for (std::size_t i = 0; i < _docs.size(); ++i)
        {
            const ::djinterp::DByteBlob bytes = _docs[i].bytes;

            bundle.add(m_base_name_of(_docs[i].name),
                       std::string(),
                       [bytes]() -> ::djinterp::DByteBlob
                       {
                           return bytes;
                       });
        }

        ::djinterp::DOutputConfig cfg =
            to_output_config(pack(m_opts),
                             compressor(m_opts),
                             archive_format(m_opts));

        // the container's tuning, which the facade's call once took itself
        cfg.archive_opts = archive_opts(m_opts);

        // each entry keeps its name: without a policy, a bundle of several
        // documents has its index appended (report.pdf_0)
        cfg.naming = &m_kept_name;

        // an explicit output_file wins; else the container keeps the name the
        // config gives it, "report" and the format's extension
        const bool ok = ::djinterp::write_to_disk(
            bundle,
            cfg,
            [&path, chosen](const std::string& _file) -> std::string
            {
                path = chosen.empty() ? _file : chosen;

                return path;
            });

        // listed once it is on disk
        if (ok)
        {
            written.push_back(path);
        }

        return written;
    }

    /**
     * @brief Compresses each rendered document on its own with `compressor`,
     *        tuned by `compress_opts`, and writes each where its loose file
     *        would have gone, with the codec's suffix (`store` adds none).
     *
     * @warning Allocates.
     *
     * @param[in] _docs  the documents.
     * @return the paths written, in order; empty when the codec is not built
     *         here, compression failed, or the first file was not written. A
     *         run that stops part way gives the paths written before it
     *         stopped.
     *
     * Rendering and compressing happen in memory, through DDocumentBundle
     * and write, as m_write_archived_report's do.
     */
    std::vector<std::string> m_write_compressed_report(
        const std::vector<DPendingDoc>& _docs
    )
    {
        std::vector<std::string>    written{};
        ::djinterp::DDocumentBundle bundle{};
        DRecordingSink              sink(written);

        // each document under its own path, which the sink writes as it is
        for (std::size_t i = 0; i < _docs.size(); ++i)
        {
            const ::djinterp::DByteBlob bytes = _docs[i].bytes;

            bundle.add(_docs[i].name,
                       std::string(),
                       [bytes]() -> ::djinterp::DByteBlob
                       {
                           return bytes;
                       });
        }

        ::djinterp::DOutputConfig cfg =
            to_output_config(pack(m_opts),
                             compressor(m_opts),
                             archive_format(m_opts));

        cfg.compress_opts = compress_opts(m_opts);
        cfg.naming        = &m_kept_name;

        // a failure stops the run; what was written before it stays listed
        (void)::djinterp::write(bundle,
                                cfg,
                                sink);

        return written;
    }

    /**
     * @brief The naming policy for a document the runner has already named:
     *        its name and extension as they are, whatever its index.
     *
     * @warning Allocates.
     *
     * @param[in] _name   the name.
     * @param[in] _ext    the extension.
     * @param[in] _index  its place; unused.
     * @param[in] _total  how many there are; unused.
     * @return the name and the extension.
     */
    static
    std::string m_kept_name(
        const std::string& _name,
        const std::string& _ext,
        std::size_t        _index,
        std::size_t        _total
    )
    {
        (void)_index;
        (void)_total;

        return _name + _ext;
    }

    /**
     * @brief Gives the last component of `_path` (split at '/' or '\\'), so
     *        an entry's name never carries a directory.
     *
     * @warning Allocates.
     *
     * @param[in] _path  the path.
     * @return the component.
     */
    static
    std::string m_base_name_of(
        const std::string& _path
    )
    {
        const std::string::size_type slash = _path.find_last_of("/\\");

        return (slash == std::string::npos) ? _path
                                            : _path.substr(slash + 1);
    }

#endif  // D_TEST_REPORT_ENABLE_ARCHIVE

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // 1.6    Helpers
    //--------------------------------------------------------------------------
    /**
     * @brief Opens a default module when none is open, so run and unit work
     *        without a call to module first.
     *
     * @warning Allocates.
     */
    void m_ensure_module()
    {
        // no module is open
        if (!m_have_module)
        {
            module("tests",
                   std::string());
        }

        return;
    }

    /**
     * @brief Writes `_text` to the console when it is on: to the options'
     *        ostream when one is set, which wins, else to the file.
     *
     * @param[in] _text  the text.
     */
    void m_emit(
        const std::string& _text
    ) const
    {
        // the console is on
        if (m_console)
        {
            internal::write_report(m_opts,
                                   m_file,
                                   _text.data(),
                                   _text.size());
        }

        return;
    }

    /**
     * @brief Gives the console's tag for a row's status, in its colour when
     *        the report has colour.
     *
     * @warning Allocates.
     *
     * @param[in] _status   the status.
     * @param[in] _not_run  whether the run stopped before the row.
     * @return [PASS], [FAIL] (failed or errored), [SKIP], [NOT RUN] for a
     *         row the run stopped before, or [....] while pending; [XFAIL],
     *         [XPASS], [FLAKY], [QUARANTINED] and [UNRESOLVED] in a skip's
     *         colour, as the C face paints them, an unexpected or a flaky
     *         pass among them.
     */
    std::string m_status_symbol(
        DTestStatus _status,
        bool        _not_run
    ) const
    {
        // the run stopped before it
        if (_not_run)
        {
            return m_paint("[NOT RUN]",
                           false,
                           true);
        }

        switch (_status)
        {
            case DTestStatus::passed:
            {
                return m_paint("[PASS]",
                               true,
                               false);
            }

            case DTestStatus::skipped:
            {
                return m_paint("[SKIP]",
                               false,
                               true);
            }

            case DTestStatus::xpass:
            {
                return m_paint("[XPASS]",
                               false,
                               true);
            }

            case DTestStatus::flaky:
            {
                return m_paint("[FLAKY]",
                               false,
                               true);
            }

            case DTestStatus::xfail:
            {
                return m_paint("[XFAIL]",
                               false,
                               true);
            }

            case DTestStatus::quarantined:
            {
                return m_paint("[QUARANTINED]",
                               false,
                               true);
            }

            case DTestStatus::unresolved:
            {
                return m_paint("[UNRESOLVED]",
                               false,
                               true);
            }

            case DTestStatus::pending:
            {
                return "[....]";
            }

            default:
            {
                return m_paint("[FAIL]",
                               false,
                               false);
            }
        }
    }

    /**
     * @brief Gives a tag in its colour (C's D_TEST_SUITE_SGR_*) when the
     *        report has colour: green for a pass, yellow for a skip or a row
     *        not run, red for the rest.
     *
     * @warning Allocates.
     *
     * @param[in] _tag   the tag.
     * @param[in] _pass  whether it is a pass.
     * @param[in] _skip  whether it is a skip, or not run.
     * @return the tag, painted or not.
     */
    std::string m_paint(
        const char* _tag,
        bool        _pass,
        bool        _skip
    ) const
    {
        // the report has no colour
        if (!m_color)
        {
            return std::string(_tag);
        }

        return std::string(_pass ? D_TEST_SUITE_SGR_PASS
                           : _skip ? D_TEST_SUITE_SGR_SKIP
                                   : D_TEST_SUITE_SGR_FAIL) +
               _tag + D_TEST_SUITE_SGR_RESET;
    }

    /**
     * @brief Gives a time as both faces print it, in the options' unit.
     *
     * @warning Allocates.
     *
     * @param[in] _ns  the time, in nanoseconds.
     * @return the text.
     */
    std::string m_time_text(
        double _ns
    ) const
    {
        char text[48]{};

        (void)d_test_suite_format_time(_ns,
                                       static_cast<int>(time_unit(m_opts)),
                                       text,
                                       sizeof(text));

        return std::string(text);
    }

    /**
     * @brief Adds up, across `_modules`, the rows a stop left, whether any
     *        row was timed, and the rows' time.
     *
     * @param[in]     _modules  the modules.
     * @param[in,out] _not_run  the rows not run, added to.
     * @param[in,out] _timed    whether any was timed, or'd into.
     * @param[in,out] _elapsed  the rows' time in nanoseconds, added to.
     */
    static
    void m_figures(
        const std::vector<DReportModule>& _modules,
        std::size_t&                      _not_run,
        bool&                             _timed,
        double&                           _elapsed
    )
    {
        // each module
        for (std::size_t m = 0; m < _modules.size(); ++m)
        {
            // each of its units
            for (std::size_t u = 0; u < _modules[m].units.size(); ++u)
            {
                const std::vector<DReportCheck>& rows =
                    _modules[m].units[u].checks;

                // each of its rows
                for (std::size_t r = 0; r < rows.size(); ++r)
                {
                    _not_run += (rows[r].not_run) ? 1u : 0u;
                    _timed    = ( (_timed) ||
                                  (rows[r].timed) );
                    _elapsed += rows[r].elapsed_ns;
                }
            }
        }

        return;
    }

    /**
     * @brief Settles whether the report has colour, by the options' colour
     *        and where the console report goes (d_test_suite_color_on).
     */
    void m_refresh_color()
    {
        std::FILE* const to = ( (report_console(m_opts) != nullptr) &&
                                (m_file == stdout) ) ? report_console(m_opts)
                                                     : m_file;

        m_color = d_test_suite_color_on(static_cast<int>(color(m_opts)),
                                        to,
                                        report_ostream(m_opts));

        return;
    }

    /**
     * @brief Gives a counted row's checks for its console line: "1 check",
     *        "12 checks", "12 checks, 2 failed".
     *
     * @warning Allocates.
     *
     * @param[in] _row  the row.
     * @return the text.
     */
    static
    std::string m_count_text(
        const DReportCheck& _row
    )
    {
        std::string text = m_size_str(_row.count) +
                           ((_row.count == 1) ? " check" : " checks");

        // some failed
        if (_row.count_failed != 0)
        {
            text += ", " + m_size_str(_row.count_failed) + " failed";
        }

        return text;
    }

    /**
     * @brief Gives the bracketed label of a pass or a fail, in its colour
     *        when the report has colour.
     *
     * @warning Allocates.
     *
     * @param[in] _ok  whether it passed.
     * @return [PASS] or [FAIL].
     */
    std::string m_symbol(
        bool _ok
    ) const
    {
        return m_paint(_ok ? "[PASS]" : "[FAIL]",
                       _ok,
                       false);
    }

    /**
     * @brief Gives a horizontal rule: D_TEST_REPORT_RULE_COLS copies of `_c`.
     *
     * @warning Allocates.
     *
     * @param[in] _c  the character.
     * @return the rule.
     */
    static
    std::string m_rule(
        char _c
    )
    {
        return std::string(static_cast<std::size_t>(D_TEST_REPORT_RULE_COLS),
                           _c);
    }

    /**
     * @brief Gives a size in decimal.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the size.
     * @return the text.
     */
    static
    std::string m_size_str(
        std::size_t _value
    )
    {
        char buf[32]{};

        std::snprintf(buf,
                      sizeof(buf),
                      "%zu",
                      _value);

        return std::string(buf);
    }

    DTestReport    m_report;             // the report, as it gathers
    DTestOptionSet m_opts;               // the options
    size_type      m_module_index;       // the current module's place
    bool           m_have_module;        // whether a module is open
    bool           m_console;            // whether the console is on
    std::FILE*     m_file;               // where the console goes
    std::string    m_file_name_pattern;  // what names each document's file
    bool           m_color;              // whether the report has colour
};


//==============================================================================
// 2.  RUNNING A TABLE OF TESTS
//==============================================================================

/**
 * @brief Runs a table of named predicates as the units of one module,
 *        printing the live console report and (as the options say) the
 *        document: the short path for a runner that only has a table of
 *        tests.
 *
 * @warning Allocates.
 *
 * @param[in] _module       the module's name.
 * @param[in] _description  its description, which may be empty.
 * @param[in] _names        the tests' names, `_count` of them.
 * @param[in] _fns          the matching predicates, `_count` of them.
 * @param[in] _count        how many tests.
 * @param[in] _opts         the options (the document, the split, the naming).
 * @return the process's exit code: 0 when every test passed.
 */
D_INLINE
int
run_named_tests(
    const std::string&      _module,
    const std::string&      _description,
    const std::string*      _names,
    const DTestPredicateFn* _fns,
    std::size_t             _count,
    DTestOptionSet          _opts
)
{
    DReportBuilder rb(static_cast<DTestOptionSet&&>(_opts));

    rb.module(_module,
              _description);

    // each test
    for (std::size_t i = 0; i < _count; ++i)
    {
        rb.run(_names[i],
               _fns[i]);
    }

    return rb.finish();
}


//==============================================================================
// 3.  D_CHECK_EQ
//==============================================================================

// report_detail
//   namespace: what D_CHECK_EQ renders its values with.
namespace report_detail
{

    /**
     * @brief Gives a string as it is, for the EXPECTED and ACTUAL columns.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return the text.
     */
    inline
    std::string
    to_report_string(
        const std::string& _value
    )
    {
        return _value;
    }

    /**
     * @brief Gives a C string as it is; a null one is empty.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return the text.
     */
    inline
    std::string
    to_report_string(
        const char* _value
    )
    {
        return std::string((_value != nullptr) ? _value : "");
    }

    /**
     * @brief Gives a bool as "true" or "false".
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value.
     * @return the text.
     */
    inline
    std::string
    to_report_string(
        bool _value
    )
    {
        return _value ? "true" : "false";
    }

    /**
     * @brief Gives any other value as operator<< writes it to a stream.
     *
     * @warning Allocates.
     *
     * @tparam    T       the value's type.
     * @param[in] _value  the value.
     * @return the text.
     */
    template<typename T>
    inline
    std::string
    to_report_string(
        const T& _value
    )
    {
        std::ostringstream os{};

        os << _value;

        return os.str();
    }

}  // namespace report_detail

NS_END  // test
NS_END  // djinterp

// D_CHECK_EQ
//   macro: records "_expr == _expected" against the DReportBuilder `_rb`: the
// expression as text is the ASSERTION cell, to_report_string(_expected) the
// EXPECTED cell, to_report_string(_expr) the ACTUAL cell, and it passes when
// the actual equals the expected. Each operand is evaluated once.
//
//     DReportBuilder rb;
//     rb.module("Suite");
//     rb.open_unit("Case");
//     D_CHECK_EQ(rb, tokens.size(), 4u);
//     rb.close_unit();
#define D_CHECK_EQ(_rb, _expr, _expected)                                      \
    do                                                                         \
    {                                                                          \
        const auto _dj_actual_val   = (_expr);                                 \
        const auto _dj_expected_val = (_expected);                             \
                                                                               \
        (_rb).check(                                                           \
            #_expr,                                                            \
            ::djinterp::test::report_detail::to_report_string(                 \
                _dj_expected_val),                                             \
            ::djinterp::test::report_detail::to_report_string(                 \
                _dj_actual_val),                                               \
            (_dj_actual_val == _dj_expected_val));                             \
    }                                                                          \
    while (false)

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_RUNNER_HPP
