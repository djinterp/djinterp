/*******************************************************************************
* djinterp [test]                                                test_runner.hpp
*
* DTestRunner, DTest's run facade: running a suite is one call.
*   A DTestRunner owns a DTestHandler (the tree walker and event dispatcher), a
* DTestOptionSet (the resolved configuration), and reporters driven by the
* options, bound to the event alphabet (test_event.hpp). Hand it a tree, call
* run(), and read the verdict.
*
*   What it joins. The DTestHandler walks the tree, fires the lifecycle events
* and counts. The options hold the knobs and the routes for nodes; the runner
* resolves each node against them and routes its line so. The events
* (DOnTestEnd, DOnModuleStart, DOnSessionStart and DOnSessionEnd) are what the
* reporter binds to. The reporter is a listener through and through: the
* runner installs, on the handler's dispatcher, listeners whose bodies render
* and route report lines. As the reporter reads the options when an event
* fires, not when it is bound, the options may change up to the moment run()
* is called.
*
*   Where options meet events. For every leaf, the reporter builds a
* DMatchContext from the node (its name, type id and status, and the tags of a
* "tags" metadata key when there is one) and calls the free resolve(). What it
* resolves to decides whether the line shows (the show policy), how it is
* formatted (the format, which a route may override), and which sinks it
* reaches (the console, the file, or both, a route adding or replacing). It is
* the resolution the option subframework defines, applied one node at a time
* as the walk dispatches.
*
*   What it reports. An event carries only its node, not the node's depth, so
* the built-in reporter numbers leaves in order and writes a line for each
* leaf and a closing summary. Numbering by level and indenting by depth would
* need an event that carries the depth, and are left to a richer reporter;
* handler() lets one be bound beside this one. A line is held to its width
* here by cutting it; aligning and wrapping under line_width belong to a
* richer reporter, which this runner does not build.
*
*   C++11 or later; below it this header is empty. It drives the run-time
* DTestOptionSet and the option subframework's free resolve().
*
* HOW TO USE
* ----------
*     const int code = djinterp::test::run_tests(my_tree);
*
*     djinterp::test::DTestRunner runner;
*
*     runner.handler().on<DOnTestFailed>(on_failed);
*     runner.run(my_tree);
*
*     return runner.exit_code();
*
*   run_tests runs a tree to an exit code, with the default options or the
* options given; a runner held lets a caller bind more listeners first. Hand
* a DTestRunner the nodes to run, call run(), and read the DSessionResult it
* returns.
*
* OPTIONS
* -------
*   A DTestOptionSet (test_options.hpp), whose defaults come from
* default_test_options(). set_options replaces it; the reporters it binds follow
* it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_runner.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORTER'S HELPERS
    ----------------------
    1.  runner_status_of_helper
    2.  runner_status_str_helper
    3.  runner_shown_helper
    4.  runner_subst_helper
    5.  runner_split_tags_helper
2.  THE RUNNER
    ----------
    1.  DTestRunner
3.  RUNNING IN ONE CALL
    -------------------
    1.  run_tests
*/

#ifndef DJINTERP_TEST_RUNNER_HPP
#define DJINTERP_TEST_RUNNER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // std::size_t
#include <cstdio>    // stdout, stderr
#include <fstream>   // std::ofstream
#include <iostream>  // std::cout
#include <ostream>   // std::ostream
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../cpp/event/event_handler.hpp"  // DHandlerId
#include "../../../cpp/util/compress/compress.hpp"  // byte_blob, DPackStatus
#include "./test_common.hpp"          // DTestStatus
#include "./test_event.hpp"           // the lifecycle tags
#include "./test_object.hpp"          // DBasicTest
#include "./test_options.hpp"         // DTestOptionSet, resolve
#include "./test_handler.hpp"         // DTestHandler, DSessionResult
#include "./test_pack.hpp"            // pack_report, pack_enabled
#include "../c/test_suite.h"          // d_test_suite_color_on


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE REPORTER'S HELPERS
//==============================================================================

// 1.1    runner_status_of_helper
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Gives the DTestStatus of a node's numeric status code, as the
     *        handler maps it.
     *
     * @param[in] _raw  the status code.
     * @return the status, a code from 5 to 9 being xfail to unresolved by
     *         its number; pending for a code out of range.
     */
    D_INLINE
    DTestStatus
    runner_status_of_helper(
        DBasicTest::status_type _raw
    )
    {
        switch (_raw)
        {
            case DBasicTest::status_passed:
                return DTestStatus::passed;
            case DBasicTest::status_failed:
                return DTestStatus::failed;
            case DBasicTest::status_skipped:
                return DTestStatus::skipped;
            case DBasicTest::status_pending:
                return DTestStatus::pending;
            case DBasicTest::status_error:
                return DTestStatus::error;
            default:
                break;
        }

        // a code past error is the DTestStatus of its number, xfail to
        // unresolved, as the tree counts it; past those, pending
        return ( (static_cast<int>(_raw) >=
                  static_cast<int>(DTestStatus::xfail))      &&
                 (static_cast<int>(_raw) <=
                  static_cast<int>(DTestStatus::unresolved)) )
                   ? static_cast<DTestStatus>(static_cast<int>(_raw))
                   : DTestStatus::pending;
    }

// 1.2    runner_status_str_helper
//------------------------------------------------------------------------------

    /**
     * @brief Gives a status's word for display: four characters wide for the
     *        five a tree's nodes hold, and an outcome's own word, as the C
     *        face prints it, for the five a run gives.
     *
     * @param[in] _status  the status.
     * @return "PASS", "FAIL", "SKIP", "PEND" or "ERR ", or "XFAIL", "XPASS",
     *         "FLAKY", "QUARANTINED" or "UNRESOLVED"; "?" for a value out of
     *         range.
     */
    D_INLINE
    const char*
    runner_status_str_helper(
        DTestStatus _status
    )
    {
        switch (_status)
        {
            case DTestStatus::passed:
                return "PASS";
            case DTestStatus::failed:
                return "FAIL";
            case DTestStatus::skipped:
                return "SKIP";
            case DTestStatus::pending:
                return "PEND";
            case DTestStatus::error:
                return "ERR ";
            case DTestStatus::xfail:
                return "XFAIL";
            case DTestStatus::xpass:
                return "XPASS";
            case DTestStatus::flaky:
                return "FLAKY";
            case DTestStatus::quarantined:
                return "QUARANTINED";
            case DTestStatus::unresolved:
                return "UNRESOLVED";
        }

        return "?";
    }

// 1.3    runner_shown_helper
//------------------------------------------------------------------------------

    /**
     * @brief Says whether a leaf of status `_status` is written under the show
     *        policy `_show`; an error shows as a failure does, and an xfail, a
     *        quarantined or an unresolved leaf as a skip does.
     *
     * @param[in] _show    the show policy.
     * @param[in] _status  the leaf's status.
     * @return `true` when it is written.
     */
    D_INLINE
    bool
    runner_shown_helper(
        DTestShow   _show,
        DTestStatus _status
    )
    {
        switch (_show)
        {
            case DTestShow::all:
            {
                return true;
            }

            case DTestShow::failures_only:
            {
                return ( (_status == DTestStatus::failed) ||
                         (_status == DTestStatus::error) );
            }

            case DTestShow::failures_and_skipped:
            {
                return ( (_status == DTestStatus::failed)  ||
                         (_status == DTestStatus::error)   ||
                         (test_status_skips(_status)) );
            }

            case DTestShow::summary_only:
            case DTestShow::silent:
            {
                return false;
            }
        }

        return true;
    }

// 1.4    runner_subst_helper
//------------------------------------------------------------------------------

    /**
     * @brief Replaces every `_key` in `_text` with `_value`.
     *
     * @param[in,out] _text   the text.
     * @param[in]     _key    the token to replace; an empty one replaces
     *                        nothing.
     * @param[in]     _value  what replaces it.
     */
    D_INLINE
    void
    runner_subst_helper(
        std::string&       _text,
        const char*        _key,
        const std::string& _value
    )
    {
        const std::string key(_key);

        // an empty key would match everywhere
        if (key.empty())
        {
            return;
        }

        std::string::size_type p = 0;

        // each occurrence, from after the last replacement
        while ((p = _text.find(key,
                               p)) != std::string::npos)
        {
            _text.replace(p,
                          key.size(),
                          _value);
            p += _value.size();
        }

        return;
    }

// 1.5    runner_split_tags_helper
//------------------------------------------------------------------------------

    /**
     * @brief Splits a string of tags separated by commas, trimming spaces
     *        around each.
     *
     * @param[in] _csv  the tags.
     * @return the tags, without empty ones.
     *
     * It lets a node give its tags through a "tags" metadata entry, so routes
     * that match tags resolve on the event path.
     */
    D_INLINE
    std::vector<std::string>
    runner_split_tags_helper(
        const std::string& _csv
    )
    {
        std::vector<std::string> out;
        std::string              cur;

        // each character, and one past the end to close the last tag
        for (std::size_t i = 0; i <= _csv.size(); ++i)
        {
            // a comma, or the end, closes a tag
            if ( (i == _csv.size()) ||
                 (_csv[i] == ',') )
            {
                std::size_t b = 0;
                std::size_t e = cur.size();

                // trim the spaces before and after
                while ( (b < e) &&
                        (cur[b] == ' ') )
                {
                    ++b;
                }

                while ( (e > b) &&
                        (cur[e - 1] == ' ') )
                {
                    --e;
                }

                // keep a tag with something in it
                if (e > b)
                {
                    out.push_back(cur.substr(b,
                                             e - b));
                }

                cur.clear();
            }
            else
            {
                cur.push_back(_csv[i]);
            }
        }

        return out;
    }

NS_END  // internal


//==============================================================================
// 2.  THE RUNNER
//==============================================================================

// 2.1    DTestRunner
//------------------------------------------------------------------------------
// DTestRunner
//   class: the run facade. It owns a DTestHandler and a DTestOptionSet,
// installs a reporter driven by the options on the handler's dispatcher, and
// runs a tree to a DSessionResult in one call. Made by default, it has the
// framework's defaults and writes to std::cout; a DTestOptionSet given changes
// that.
class DTestRunner
{
public:
    // 2.1.1
    // Construction

    /**
     * @brief Makes a runner with the framework's default options, writing to
     *        std::cout, its reporter installed.
     *
     * @warning Allocates.
     */
    DTestRunner()
        : m_handler(),
          m_options(default_test_options()),
          m_console(&std::cout),
          m_file(),
          m_file_open(false),
          m_file_buffer(),
          m_pack_buffering(false),
          m_index(0),
          m_reporter_ids(),
          m_installed(false),
          m_color(false)
    {
        m_install_reporters();
    }

    /**
     * @brief Makes a runner with the options `_options`, writing to std::cout,
     *        its reporter installed.
     *
     * @warning Allocates.
     *
     * @param[in] _options  the options; moved in.
     */
    explicit
    DTestRunner(
        DTestOptionSet _options
    )
        : m_handler(),
          m_options(static_cast<DTestOptionSet&&>(_options)),
          m_console(&std::cout),
          m_file(),
          m_file_open(false),
          m_file_buffer(),
          m_pack_buffering(false),
          m_index(0),
          m_reporter_ids(),
          m_installed(false),
          m_color(false)
    {
        m_install_reporters();
    }

    /**
     * @brief Unbinds the reporter.
     */
    ~DTestRunner()
    {
        m_uninstall_reporters();
    }

    // 2.1.2
    // Configuration

    /**
     * @brief Gives the run-time options.
     *
     * @return the options.
     */
    DTestOptionSet& options() D_NOEXCEPT
    {
        return m_options;
    }

    /**
     * @brief Gives the run-time options, read-only.
     *
     * @return the options.
     */
    const DTestOptionSet& options() const D_NOEXCEPT
    {
        return m_options;
    }

    /**
     * @brief Replaces the options.
     *
     * @param[in] _options  the options; moved in.
     */
    void set_options(
        DTestOptionSet _options
    )
    {
        m_options = static_cast<DTestOptionSet&&>(_options);

        return;
    }

    /**
     * @brief Sends the console sink's output to `_os` (std::cout by
     *        default); an ostream set on the options wins over it.
     *
     * @param[in] _os  the stream; it must outlive the runner's runs.
     */
    void set_console(
        std::ostream& _os
    ) D_NOEXCEPT
    {
        m_console = &_os;

        return;
    }

    // 2.1.3
    // Running

    /**
     * @brief Walks `_nodes`, dispatching the lifecycle events (the reporter
     *        renders and routes each), and gives the result.
     *
     * @param[in] _nodes  any range of elements keeping the DTestObject
     *                    protocol; the handler brackets the walk with the
     *                    session's events.
     * @return the session's result.
     */
    template<typename Iterable>
    DSessionResult run(
        Iterable& _nodes
    )
    {
        m_open_file_if_needed();

        // colour, as the options ask and where the console goes
        m_color = d_test_suite_color_on(static_cast<int>(color(m_options)),
                                        (m_console == &std::cout) ? stdout
                                        : (m_console == &std::cerr) ? stderr
                                                                    : nullptr,
                                        report_ostream(m_options));

        m_handler.run(_nodes);

        // the console's bytes reach it: the options' ostream, or the stream
        internal::flush_report(m_options);

        // the console stream, when there is one
        if (m_console != nullptr)
        {
            m_console->flush();
        }

        // flush the streamed file, or pack the buffered report and write it
        m_finalize_file();

        return m_handler.result();
    }

    // 2.1.4
    // Results

    /**
     * @brief Gives the session's result as it stands.
     *
     * @return the result.
     */
    DSessionResult result() const D_NOEXCEPT
    {
        return m_handler.result();
    }

    /**
     * @brief Gives the session's verdict.
     *
     * @return empty, passed, pending or failed.
     */
    DSessionVerdict verdict() const D_NOEXCEPT
    {
        return m_handler.result().verdict();
    }

    /**
     * @brief Gives a process exit code for the run.
     *
     * @return 0 when at least one leaf was seen and every leaf passed; 1
     *         otherwise.
     *
     * It follows DSessionResult::all_passed, which does not count a pending
     * (half-written) suite as green, on purpose.
     */
    int exit_code() const D_NOEXCEPT
    {
        return m_handler.result().all_passed() ? 0 : 1;
    }

    /**
     * @brief Gives the count passed so far.
     *
     * @return the count.
     */
    std::size_t passed() const D_NOEXCEPT
    {
        return m_handler.passed();
    }

    /**
     * @brief Gives the count failed so far.
     *
     * @return the count.
     */
    std::size_t failed() const D_NOEXCEPT
    {
        return m_handler.failed();
    }

    /**
     * @brief Gives the count skipped so far.
     *
     * @return the count.
     */
    std::size_t skipped() const D_NOEXCEPT
    {
        return m_handler.skipped();
    }

    /**
     * @brief Gives the count in error so far.
     *
     * @return the count.
     */
    std::size_t errors() const D_NOEXCEPT
    {
        return m_handler.errors();
    }

    /**
     * @brief Gives the count pending so far.
     *
     * @return the count.
     */
    std::size_t pending() const D_NOEXCEPT
    {
        return m_handler.pending();
    }

    /**
     * @brief Gives the count of every node seen.
     *
     * @return the count.
     */
    std::size_t total() const D_NOEXCEPT
    {
        return m_handler.total();
    }

    // 2.1.5
    // The handler

    /**
     * @brief Gives the handler, to bind more listeners (events of a user's
     *        own, hooks on a status, instrumentation) beside the reporter.
     *
     * @return the handler.
     */
    DTestHandler& handler() D_NOEXCEPT
    {
        return m_handler;
    }

    /**
     * @brief Gives the handler, read-only.
     *
     * @return the handler.
     */
    const DTestHandler& handler() const D_NOEXCEPT
    {
        return m_handler;
    }

private:
    // 2.1.6
    // Installing the reporter

    /**
     * @brief Binds the reporter on the handler's dispatcher: a reset at the
     *        session's start, a header for each module, a line for each leaf,
     *        and a closing summary.
     *
     * @warning Allocates.
     *
     * A second call does nothing.
     */
    void m_install_reporters()
    {
        // installed already
        if (m_installed)
        {
            return;
        }

        // the session's start: the leaves count from 0 again
        m_reporter_ids.push_back(
            m_handler.template on<DOnSessionStart>(
                [this]()
                {
                    this->m_index = 0;
                }));

        // an interior node: a header line
        m_reporter_ids.push_back(
            m_handler.template on<DOnModuleStart>(
                [this](const DBasicTest* _node)
                {
                    this->m_report_module(_node);
                }));

        // a leaf: one line, fired once a leaf, after its status's event
        m_reporter_ids.push_back(
            m_handler.template on<DOnTestEnd>(
                [this](const DBasicTest* _node)
                {
                    this->m_report_test(_node);
                }));

        // the session's end: the summary line
        m_reporter_ids.push_back(
            m_handler.template on<DOnSessionEnd>(
                [this](std::size_t _passed,
                       std::size_t _failed)
                {
                    this->m_report_summary(_passed,
                                           _failed);
                }));

        m_installed = true;

        return;
    }

    /**
     * @brief Unbinds the reporter.
     */
    void m_uninstall_reporters() D_NOEXCEPT
    {
        // every listener the install bound
        for (std::size_t i = 0; i < m_reporter_ids.size(); ++i)
        {
            m_handler.off(m_reporter_ids[i]);
        }

        m_reporter_ids.clear();
        m_installed = false;

        return;
    }

    // 2.1.7
    // The reporter's bodies

    /**
     * @brief Writes an interior node's header with format_module, to the
     *        base sinks; summary_only and silent write none.
     *
     * @param[in] _node  the node.
     */
    void m_report_module(
        const DBasicTest* _node
    )
    {
        // no headers under summary_only or silent
        if ( (show(m_options) == DTestShow::summary_only) ||
             (show(m_options) == DTestShow::silent) )
        {
            return;
        }

        std::string line = format_module(m_options);

        internal::runner_subst_helper(line,
                                      "{name}",
                                      _node->metadata().get("name"));

        m_route(line,
                sinks(m_options));

        return;
    }

    /**
     * @brief Resolves a leaf against the options and, when the show policy
     *        keeps it, writes its line in the resolved format to the resolved
     *        sinks.
     *
     * @param[in] _node  the leaf.
     */
    void m_report_test(
        const DBasicTest* _node
    )
    {
        const DMatchContext ctx = m_context_of(_node);
        const DTestResolved r   = resolve(m_options,
                                          ctx);

        ++m_index;

        // the show policy hides it
        if (!internal::runner_shown_helper(r.show,
                                           ctx.status))
        {
            return;
        }

        const std::string line = m_render_test(_node,
                                               ctx,
                                               r);

        m_route(line,
                r.sinks);

        return;
    }

    /**
     * @brief Writes the closing summary with format_summary, to the base
     *        sinks; silent writes none.
     *
     * @param[in] _passed  the count passed, from the event; unused, as the
     *                     handler's result has every count.
     * @param[in] _failed  the count failed, from the event; unused.
     */
    void m_report_summary(
        std::size_t _passed,
        std::size_t _failed
    )
    {
        (void) _passed;
        (void) _failed;

        // no summary under silent
        if (show(m_options) == DTestShow::silent)
        {
            return;
        }

        const DSessionResult res  = m_handler.result();
        std::string          line = format_summary(m_options);

        internal::runner_subst_helper(line,
                                      "{passed}",
                                      m_to_string(res.passed));
        internal::runner_subst_helper(line,
                                      "{failed}",
                                      m_to_string(res.failed));
        internal::runner_subst_helper(line,
                                      "{skipped}",
                                      m_to_string(res.skipped));
        internal::runner_subst_helper(line,
                                      "{errors}",
                                      m_to_string(res.errors));
        internal::runner_subst_helper(line,
                                      "{pending}",
                                      m_to_string(res.pending));
        internal::runner_subst_helper(line,
                                      "{total}",
                                      m_to_string(res.total));

        m_route(line,
                sinks(m_options));

        return;
    }

    // 2.1.8
    // Rendering and routing

    /**
     * @brief Builds the DMatchContext a route's predicate resolves against,
     *        from a node.
     *
     * @param[in] _node  the node.
     * @return its name, type id and status, and the tags of its "tags"
     *         metadata entry, when it has one.
     */
    DMatchContext m_context_of(
        const DBasicTest* _node
    ) const
    {
        DMatchContext c;

        c.name    = _node->metadata().get("name");
        c.type_id = _node->type_id();
        c.status  = internal::runner_status_of_helper(_node->status());
        c.tags    = internal::runner_split_tags_helper(
                        _node->metadata().get("tags"));

        return c;
    }

    /**
     * @brief Fills a leaf's line from the resolved format, then holds it to
     *        the resolved width.
     *
     * @param[in] _node  the leaf.
     * @param[in] _ctx   its context.
     * @param[in] _r     what it resolved to.
     * @return the line.
     *
     * The tokens are {index} and {number} (its place in order), {name},
     * {status} and {message}. {status} is in its colour when the node
     * resolves to colour and the console shows it. {duration} and {timing}
     * resolve empty: the walk reports nodes already run, so it has no test's
     * time to give (run_module and run_suite time the tests they run).
     */
    std::string m_render_test(
        const DBasicTest*    _node,
        const DMatchContext& _ctx,
        const DTestResolved& _r
    )
    {
        std::string       line   = _r.format;
        const std::string number = _r.number_tests
                                   ? m_to_string(m_index) : std::string();

        internal::runner_subst_helper(line,
                                      "{index}",
                                      m_to_string(m_index));
        internal::runner_subst_helper(line,
                                      "{number}",
                                      number);
        internal::runner_subst_helper(line,
                                      "{name}",
                                      _ctx.name);
        internal::runner_subst_helper(line,
                                      "{status}",
                                      m_paint_status(_ctx.status,
                                                     _r.color));
        internal::runner_subst_helper(line,
                                      "{message}",
                                      _node->metadata().get("message"));
        internal::runner_subst_helper(line,
                                      "{duration}",
                                      std::string());
        internal::runner_subst_helper(line,
                                      "{timing}",
                                      std::string());

        // held to the resolved width by cutting it (aligning and wrapping
        // belong to a richer reporter)
        if ( (_r.line_width > 0) &&
             (line.size() > _r.line_width) )
        {
            line = line.substr(0,
                               _r.line_width);
        }

        return line;
    }

    /**
     * @brief Gives a status's word, in its colour (the C face's
     *        D_TEST_SUITE_SGR_*) when `_wanted` and the run's console shows
     *        colour: a pass green; a skip of any kind, a pending test, and an
     *        unexpected or a flaky pass yellow, as the C face paints them;
     *        a failure, an error and the rest red.
     *
     * @param[in] _status  the status.
     * @param[in] _wanted  whether the node resolved to colour.
     * @return the word.
     */
    std::string m_paint_status(
        DTestStatus _status,
        bool        _wanted
    ) const
    {
        const char* const word = internal::runner_status_str_helper(_status);

        // plain, unless both want colour
        if ( (!_wanted) ||
             (!m_color) )
        {
            return std::string(word);
        }

        return std::string((_status == DTestStatus::passed)
                               ? D_TEST_SUITE_SGR_PASS
                           : ( (test_status_skips(_status))       ||
                               (_status == DTestStatus::pending)  ||
                               (_status == DTestStatus::xpass)    ||
                               (_status == DTestStatus::flaky) )
                               ? D_TEST_SUITE_SGR_SKIP
                               : D_TEST_SUITE_SGR_FAIL) +
               word + D_TEST_SUITE_SGR_RESET;
    }

    /**
     * @brief Writes `_line` and a newline to the console: the options'
     *        ostream when one is set, which wins, and the console stream
     *        otherwise.
     *
     * @param[in] _line  the line.
     */
    void m_console_line(
        const std::string& _line
    )
    {
        // the options' ostream, or the console stream
        if (m_options.ostream != nullptr)
        {
            internal::write_report(m_options,
                                   nullptr,
                                   _line.data(),
                                   _line.size());
            internal::write_report(m_options,
                                   nullptr,
                                   "\n",
                                   1);
        }
        else if (m_console != nullptr)
        {
            (*m_console) << _line << "\n";
        }

        return;
    }

    /**
     * @brief Writes `_line` to each sink in `_sinks`.
     *
     * @param[in] _line   the line.
     * @param[in] _sinks  the sinks.
     */
    void m_route(
        const std::string& _line,
        DTestSink          _sinks
    )
    {
        // the console
        if (test_sink_has(_sinks,
                          DTestSink::console))
        {
            m_console_line(_line);
        }

        // the file
        if (test_sink_has(_sinks,
                          DTestSink::file))
        {
            // packing: gather for a pack at the end; otherwise stream
            if (m_pack_buffering)
            {
                m_file_buffer += _line;
                m_file_buffer += '\n';
            }
            else if (m_file_open)
            {
                m_file << _line << "\n";
            }
        }

        return;
    }

    // 2.1.9
    // The file

    /**
     * @brief Readies the file sink for a run.
     *
     * @warning Allocates; opens a file.
     *
     * With packing on, the report is gathered in m_file_buffer and packed when
     * the run ends; otherwise the file at output_path is opened to stream to.
     * Either needs an output_path.
     */
    void m_open_file_if_needed()
    {
        m_pack_buffering = false;

        // no path: the file sink is idle either way
        if (output_path(m_options).empty())
        {
            return;
        }

        // packing: gather the file's report in memory and pack it at the end
        // (one codec or archive write), rather than streaming it raw
        if (pack_enabled(m_options))
        {
            m_file_buffer.clear();
            m_pack_buffering = true;

            return;
        }

        // not packing: stream to the file, opened once
        if (m_file_open)
        {
            return;
        }

        m_file.open(output_path(m_options).c_str(),
                    std::ios::out | std::ios::trunc);
        m_file_open = m_file.is_open();

        return;
    }

    /**
     * @brief Ends the run's file output: with packing on, packs the gathered
     *        report and writes it to output_path; otherwise flushes the
     *        streamed file.
     *
     * @warning Allocates when packing.
     */
    void m_finalize_file()
    {
        // packing: pack and write
        if (m_pack_buffering)
        {
            m_pack_and_write_file();

            return;
        }

        // streaming: flush
        if (m_file_open)
        {
            m_file.flush();
        }

        return;
    }

    /**
     * @brief Packs m_file_buffer as the options say and writes the result to
     *        output_path, in binary.
     *
     * @warning Allocates; writes a file.
     *
     * If packing fails (the codec or the format is not built into this
     * binary, say), the report is written unpacked so it is never lost, with a
     * line saying so on the console sink.
     */
    void m_pack_and_write_file()
    {
        byte_blob         packed;  // filled by pack_report
        const DPackStatus s = pack_report(m_options,
                                          m_file_buffer,
                                          packed);

        std::ofstream out(output_path(m_options).c_str(),
                          std::ios::out | std::ios::binary | std::ios::trunc);

        // nowhere to write
        if (!out.is_open())
        {
            return;
        }

        // the packed bytes, or the raw report rather than none
        if (s == status_ok)
        {
            out.write(packed.data(),
                      static_cast<std::streamsize>(packed.size()));
        }
        else
        {
            out.write(m_file_buffer.data(),
                      static_cast<std::streamsize>(m_file_buffer.size()));

            m_console_line(std::string("[dtest] report packing failed (") +
                           status_message(s) +
                           "); wrote the report unpacked.");
        }

        out.flush();

        return;
    }

    /**
     * @brief Gives `_n` in decimal, as C++11 allows without std::to_string's
     *        locale.
     *
     * @param[in] _n  the number.
     * @return its digits.
     */
    static
    std::string m_to_string(
        std::size_t _n
    )
    {
        // 0 has a digit of its own
        if (_n == 0)
        {
            return std::string("0");
        }

        char        buf[24];  // filled from its end, digit by digit
        std::size_t i = sizeof(buf);

        // the digits, from the last
        while (_n > 0)
        {
            buf[--i] = static_cast<char>('0' + (_n % 10));
            _n /= 10;
        }

        return std::string(buf + i,
                           sizeof(buf) - i);
    }

    DTestHandler            m_handler;         // the walk and the dispatch
    DTestOptionSet          m_options;         // the run-time options
    std::ostream*           m_console;         // the console stream
    std::ofstream           m_file;            // the file, when streaming
    bool                    m_file_open;       // whether m_file is open
    std::string             m_file_buffer;     // the report, when packing
    bool                    m_pack_buffering;  // packing this run
    std::size_t             m_index;           // the leaves so far
    std::vector<DHandlerId> m_reporter_ids;    // the reporter's listeners
    bool                    m_installed;       // whether they are bound
    bool                    m_color;           // the console shows colour
};


//==============================================================================
// 3.  RUNNING IN ONE CALL
//==============================================================================

// 3.1    run_tests
//------------------------------------------------------------------------------

/**
 * @brief Runs `_nodes` with a default runner: the one-call entry.
 *
 * @param[in] _nodes  the nodes.
 * @return the run's exit code.
 */
template<typename Iterable>
D_NODISCARD
int
run_tests(
    Iterable& _nodes
)
{
    DTestRunner runner{};

    runner.run(_nodes);

    return runner.exit_code();
}

/**
 * @brief Runs `_nodes` with the options `_options`.
 *
 * @param[in] _nodes    the nodes.
 * @param[in] _options  the options; moved in.
 * @return the run's exit code.
 */
template<typename Iterable>
D_NODISCARD
int
run_tests(
    Iterable&      _nodes,
    DTestOptionSet _options
)
{
    DTestRunner runner(static_cast<DTestOptionSet&&>(_options));

    runner.run(_nodes);

    return runner.exit_code();
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_RUNNER_HPP
