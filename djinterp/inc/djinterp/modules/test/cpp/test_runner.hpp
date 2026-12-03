/*******************************************************************************
* djinterp [cpp][test]                                           test_runner.hpp
*
*   The top-level run facade for DTest - the single object that composes the
* pieces so running a suite is one call.  A DTestRunner owns a test_handler
* (the tree walker + event dispatcher), a test_option_set (the resolved
* configuration), and an option-driven reporter bundle bound to the event
* alphabet (test_event.hpp).  Hand it a tree, call run(), read the verdict.
*
* WHAT IT COMPOSES
* ----------------
*     - test_handler   : walks the tree, fires lifecycle events, tallies.
*     - test_options   : the knobs + per-node routes; the runner resolves each
*                        node against them and routes its line accordingly.
*     - DTestEvent     : the tags the reporter binds to (DOnTestEnd,
*                        DOnModuleStart, DOnSessionStart / DOnSessionEnd).
*   The reporter is "a listener through and through": the runner installs a
* bundle on the handler's dispatcher whose bodies render and route report
* lines.  Because the reporter reads the option set at fire time (not bind
* time), options may be changed up to the moment run() is called.
*
* WHERE OPTIONS MEET EVENTS
* -------------------------
*   For every leaf, the reporter builds a match_context from the node (name /
* type id / status, and tags parsed from a "tags" metadata key when present)
* and calls the free resolve(...).  The resolved verdict decides
* whether the line is shown (the show policy), how it is formatted (the
* possibly route-overridden format template), and which sink(s) it reaches
* (console and/or file, with per-node add/replace routing).  This is the same
* resolution the option subframework defines, applied one node at a time as
* the walk dispatches.
*
* THE CINCH
* ---------
*     // runtime options
*     djinterp::test::run_tests(my_tree);                       // -> exit code
*     djinterp::test::run_tests(my_tree, my_options);
*
*     // or hold a runner for finer control
*     djinterp::test::DTestRunner runner;
*     runner.handler().on<DOnTestFailed>( ... );   // extra listeners
*     auto result = runner.run(my_tree);
*     return runner.exit_code();
*
* WHAT IT REPORTS
* ---------------
*   The event payloads carry the node only (no tree depth), so the built-in
* reporter numbers leaves ordinally and emits one line per leaf plus a closing
* summary.  Hierarchical numbering / depth indentation would need a
* depth-carrying event and are intentionally left to a richer reporter; the
* runner exposes handler() so such a reporter can be bound alongside.  Line
* width is clamped here, by truncation; alignment and word-wrap under
* line_width belong to a richer reporter, which this runner does not build.
*
* PORTABILITY
* -----------
*   The runner is C++11 throughout - it drives the runtime test_option_set and
* the free resolve() the option subframework defines.
*
* HOW TO USE
* ----------
*   Hand a DTestRunner the nodes to run, call run(), and read the DSessionResult
* it returns.
*
* OPTIONS
* -------
*   A test_option_set (test_options.hpp), whose defaults come from
* default_test_options(). set_options replaces it; the reporters it binds follow
* it.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_runner.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REPORTER HELPERS         (status / context / interpolation - internal)
    ----------------------------------------------------------------------
2.  TEST RUNNER              (the facade)
    -------------------------------------
3.  FREE-FUNCTION RUNNERS    (run_tests overloads + schema convenience)
    -------------------------------------------------------------------
*/

#ifndef DJINTERP_TEST_RUNNER_HPP
#define DJINTERP_TEST_RUNNER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // std::size_t
#include <fstream>   // std::ofstream
#include <iostream>  // std::cout
#include <ostream>   // std::ostream
#include <string>    // std::string
#include <utility>   // unused here
#include <vector>    // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp" // framework root
#include "./test_common.hpp"     // test_status
#include "./test_event.hpp"      // alphabet
#include "./test_object.hpp"     // basic_test
#include "./test_options.hpp"    // test_option_set, DTestResolved,
                                 // match_context, resolve
#include "./test_handler.hpp"    // test_handler, DSessionResult,
                                 // session_verdict, DHandlerId
#include "./test_pack.hpp"       // pack_report, pack_enabled (report packaging)
#include "../c/test_suite.h"                     // d_test_suite_color_on


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  REPORTER HELPERS
//==============================================================================

NS_INTERNAL

    // runner_status_of_helper
    //   helper: map a node's numeric status_type onto the framework
    // test_status enum (the same mapping the handler uses).
    D_INLINE
    test_status runner_status_of_helper(
        basic_test::status_type _raw
    )
    {
        switch (_raw)
        {
            case basic_test::status_passed:  return test_status::passed;
            case basic_test::status_failed:  return test_status::failed;
            case basic_test::status_skipped: return test_status::skipped;
            case basic_test::status_pending: return test_status::pending;
            case basic_test::status_error:   return test_status::error;
            default:                         return test_status::pending;
        }
    }

    // runner_status_str_helper
    //   helper: a fixed-width display token for a status.
    D_INLINE
    const char* runner_status_str_helper(
        test_status _status
    )
    {
        switch (_status)
        {
            case test_status::passed:  return "PASS";
            case test_status::failed:  return "FAIL";
            case test_status::skipped: return "SKIP";
            case test_status::pending: return "PEND";
            case test_status::error:   return "ERR ";
        }

        return "?";
    }

    // runner_shown_helper
    //   helper: whether a leaf of the given status is emitted under the show
    // policy (errors count as failures for display).
    D_INLINE
    bool runner_shown_helper(
        DTestShow   _show,
        test_status _status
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
                return ( (_status == test_status::failed) ||
                         (_status == test_status::error) );
            }

            case DTestShow::failures_and_skipped:
            {
                return ( (_status == test_status::failed) ||
                         (_status == test_status::error)  ||
                         (_status == test_status::skipped) );
            }

            case DTestShow::summary_only:
            case DTestShow::silent:
            {
                return false;
            }
        }

        return true;
    }

    // runner_subst_helper
    //   helper: replace every occurrence of _key in _text with _value.
    D_INLINE
    void runner_subst_helper(
        std::string&       _text,
        const char*        _key,
        const std::string& _value
    )
    {
        std::string            key(_key);
        std::string::size_type p = 0;

        if (key.empty())
        {
            return;
        }

        while ((p = _text.find(key, p)) != std::string::npos)
        {
            _text.replace(p, key.size(), _value);
            p += _value.size();
        }

        return;
    }

    // runner_split_tags_helper
    //   helper: split a comma-separated tag string into a vector, trimming
    // surrounding spaces.  Lets a node expose tags through a "tags" metadata
    // entry so tag-matching routes resolve through the event path.
    D_INLINE
    std::vector<std::string> runner_split_tags_helper(
        const std::string& _csv
    )
    {
        std::vector<std::string> out;
        std::string              cur;
        std::size_t              i = 0;

        for (i = 0; i <= _csv.size(); ++i)
        {
            if (i == _csv.size() || _csv[i] == ',')
            {
                // trim
                std::size_t b = 0;
                std::size_t e = cur.size();

                while (b < e && cur[b] == ' ')     { ++b; }
                while (e > b && cur[e - 1] == ' ') { --e; }

                if (e > b)
                {
                    out.push_back(cur.substr(b, e - b));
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
// 2.  TEST RUNNER
//==============================================================================

// DTestRunner
//   class: the top-level run facade.  Owns a test_handler and a
// test_option_set, installs an option-driven reporter on the handler's event
// dispatcher, and runs a tree to a DSessionResult with one call.  Default
// construction yields the framework defaults writing to std::cout; supply a
// test_option_set to
// change behavior.
class DTestRunner
{
public:
    // DTestRunner
    //   constructor: framework-default options, console output, reporter
    // installed.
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
        install_reporters();
    }

    // DTestRunner
    //   constructor: explicit options.
    explicit DTestRunner(
        test_option_set _options
    )
        : m_handler(),
          m_options(static_cast<test_option_set&&>(_options)),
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
        install_reporters();
    }

    ~DTestRunner()
    {
        uninstall_reporters();
    }

    // ---- configuration ----

    // options
    //   returns the runtime option set (mutable / const).
    test_option_set&       options()       D_NOEXCEPT { return m_options; }
    const test_option_set& options() const D_NOEXCEPT { return m_options; }

    // set_options
    //   replaces the option set.
    void set_options(
        test_option_set _options
    )
    {
        m_options = static_cast<test_option_set&&>(_options);

        return;
    }

    // set_console
    //   redirects console-sink output to _os (default std::cout).  An ostream
    // set on the options wins over it.
    void set_console(
        std::ostream& _os
    ) D_NOEXCEPT
    {
        m_console = &_os;

        return;
    }

    // ---- run ----

    // run
    //   walks _nodes, dispatching lifecycle events (the reporter renders and
    // routes each one), and returns the DSessionResult.  _nodes is any
    // iterable of DTestObject-protocol elements; the handler brackets the walk
    // with the session events.
    template<typename Iterable>
    DSessionResult run(
        Iterable& _nodes
    )
    {
        open_file_if_needed();

        // colour, as the options ask and where the console goes
        m_color = d_test_suite_color_on(
            static_cast<int>(color(m_options)),
            (m_console == &std::cout) ? stdout
            : (m_console == &std::cerr) ? stderr
                                        : nullptr,
            report_ostream(m_options));

        m_handler.run(_nodes);

        // the console's bytes reach it: the options' ostream, or the stream
        internal::flush_report(m_options);

        if (m_console != nullptr)
        {
            m_console->flush();
        }

        // flush the streamed file, or pack the buffered report and write it
        finalize_file();

        return m_handler.result();
    }

    // ---- results ----

    // result
    //   the current DSessionResult snapshot.
    DSessionResult result() const D_NOEXCEPT
    {
        return m_handler.result();
    }

    // verdict
    //   the three-way session classification (empty / passed / pending /
    // failed).
    session_verdict verdict() const D_NOEXCEPT
    {
        return m_handler.result().verdict();
    }

    // exit_code
    //   a process exit code: 0 only when at least one leaf was observed and
    // every leaf passed; 1 otherwise.  Mirrors DSessionResult::all_passed,
    // which deliberately does NOT treat a pending (half-implemented) suite as
    // green.
    int exit_code() const D_NOEXCEPT
    {
        return m_handler.result().all_passed() ? 0 : 1;
    }

    // passed / failed / skipped / errors / pending / total
    //   running session counters.
    std::size_t passed()  const D_NOEXCEPT { return m_handler.passed();  }
    std::size_t failed()  const D_NOEXCEPT { return m_handler.failed();  }
    std::size_t skipped() const D_NOEXCEPT { return m_handler.skipped(); }
    std::size_t errors()  const D_NOEXCEPT { return m_handler.errors();  }
    std::size_t pending() const D_NOEXCEPT { return m_handler.pending(); }
    std::size_t total()   const D_NOEXCEPT { return m_handler.total();   }

    // ---- advanced access ----

    // handler
    //   the underlying test_handler, for binding additional listeners (custom
    // events, status-specific hooks, instrumentation) alongside the reporter.
    test_handler&       handler()       D_NOEXCEPT { return m_handler; }
    const test_handler& handler() const D_NOEXCEPT { return m_handler; }

private:
    // ---- reporter installation ----

    // install_reporters
    //   binds the option-driven reporter bundle on the handler's dispatcher:
    // a session-start reset, a per-module header, a per-leaf line, and a
    // closing summary.  Idempotent.
    void install_reporters()
    {
        if (m_installed)
        {
            return;
        }

        // session start: reset the ordinal counter
        m_reporter_ids.push_back(
            m_handler.template on<DOnSessionStart>(
                [this]()
                {
                    this->m_index = 0;
                }));

        // interior node: a header line
        m_reporter_ids.push_back(
            m_handler.template on<DOnModuleStart>(
                [this](const basic_test* _node)
                {
                    this->report_module(_node);
                }));

        // leaf node: one report line (fired once per leaf, after its status
        // event)
        m_reporter_ids.push_back(
            m_handler.template on<DOnTestEnd>(
                [this](const basic_test* _node)
                {
                    this->report_test(_node);
                }));

        // session end: the summary line
        m_reporter_ids.push_back(
            m_handler.template on<DOnSessionEnd>(
                [this](std::size_t _passed,
                       std::size_t _failed)
                {
                    this->report_summary(_passed, _failed);
                }));

        m_installed = true;

        return;
    }

    // uninstall_reporters
    //   unbinds the reporter bundle.
    void uninstall_reporters() D_NOEXCEPT
    {
        std::size_t i = 0;

        for (i = 0; i < m_reporter_ids.size(); ++i)
        {
            m_handler.off(m_reporter_ids[i]);
        }

        m_reporter_ids.clear();
        m_installed = false;

        return;
    }

    // ---- reporter bodies ----

    // report_module
    //   renders an interior-node header using format_module, routed to the
    // base sink(s).  Suppressed under summary-only / silent.
    void report_module(
        const basic_test* _node
    )
    {
        if ( (show(m_options) == DTestShow::summary_only) ||
             (show(m_options) == DTestShow::silent) )
        {
            return;
        }

        std::string line = format_module(m_options);
        internal::runner_subst_helper(line, "{name}",
            _node->metadata().get("name"));

        route(line, sinks(m_options));

        return;
    }

    // report_test
    //   resolves the leaf against the option set and, if the show policy keeps
    // it, renders its line with the resolved format and routes it to the
    // resolved sink(s).
    void report_test(
        const basic_test* _node
    )
    {
        match_context ctx = context_of(_node);
        DTestResolved r   = resolve(m_options, ctx);

        ++m_index;

        if (!internal::runner_shown_helper(r.show, ctx.status))
        {
            return;
        }

        std::string line = render_test(_node, ctx, r);

        route(line, r.sinks);

        return;
    }

    // report_summary
    //   renders the closing summary using format_summary, routed to the base
    // sink(s).  Suppressed under silent.
    void report_summary(
        std::size_t _passed,
        std::size_t _failed
    )
    {
        (void) _passed;
        (void) _failed;

        if (show(m_options) == DTestShow::silent)
        {
            return;
        }

        DSessionResult res = m_handler.result();
        std::string    line = format_summary(m_options);

        internal::runner_subst_helper(line, "{passed}",  to_string(res.passed));
        internal::runner_subst_helper(line, "{failed}",  to_string(res.failed));
        internal::runner_subst_helper(line, "{skipped}",
                                      to_string(res.skipped));
        internal::runner_subst_helper(line, "{errors}",  to_string(res.errors));
        internal::runner_subst_helper(line, "{pending}",
                                      to_string(res.pending));
        internal::runner_subst_helper(line, "{total}",   to_string(res.total));

        route(line, sinks(m_options));

        return;
    }

    // ---- rendering / routing helpers ----

    // context_of
    //   builds the match_context a route predicate resolves against from a
    // node: name / type id / status, plus tags parsed from a "tags" metadata
    // entry when present.
    match_context context_of(
        const basic_test* _node
    ) const
    {
        match_context c;
        c.name    = _node->metadata().get("name");
        c.type_id = _node->type_id();
        c.status  = internal::runner_status_of_helper(_node->status());
        c.tags    = internal::runner_split_tags_helper(
                        _node->metadata().get("tags"));

        return c;
    }

    // render_test
    //   interpolates a leaf's line from the resolved format, then clamps it to
    // the resolved width.  Supported tokens: {index} / {number} (ordinal),
    // {name}, {status}, {message}.  {status} is in its colour when the node
    // resolves to colour and the console shows it.  {duration} / {timing}
    // resolve empty: the walk reports nodes already run, so it has no test's
    // time to give (run_module and run_suite time the tests they run).
    std::string render_test(
        const basic_test*    _node,
        const match_context& _ctx,
        const DTestResolved& _r
    )
    {
        std::string line   = _r.format;
        std::string number = _r.number_tests
                             ? to_string(m_index) : std::string();

        internal::runner_subst_helper(line, "{index}",    to_string(m_index));
        internal::runner_subst_helper(line, "{number}",   number);
        internal::runner_subst_helper(line, "{name}",     _ctx.name);
        internal::runner_subst_helper(line, "{status}",
            paint_status(_ctx.status, _r.color));
        internal::runner_subst_helper(line, "{message}",
            _node->metadata().get("message"));
        internal::runner_subst_helper(line, "{duration}", std::string());
        internal::runner_subst_helper(line, "{timing}",   std::string());

        // bound to the resolved width, by truncation (alignment and
        // word-wrap belong to a richer reporter)
        if ( (_r.line_width > 0) && (line.size() > _r.line_width) )
        {
            line = line.substr(0, _r.line_width);
        }

        return line;
    }

    // paint_status
    //   a status's token, in its colour (the C face's D_TEST_SUITE_SGR_*)
    // when _wanted and the run's console shows colour.
    std::string paint_status(
        test_status _status,
        bool        _wanted
    ) const
    {
        const char* const word = internal::runner_status_str_helper(_status);

        if ( (!_wanted) ||
             (!m_color) )
        {
            return std::string(word);
        }

        return std::string((_status == test_status::passed)
                               ? D_TEST_SUITE_SGR_PASS
                           : ( (_status == test_status::skipped) ||
                               (_status == test_status::pending) )
                               ? D_TEST_SUITE_SGR_SKIP
                               : D_TEST_SUITE_SGR_FAIL) +
               word + D_TEST_SUITE_SGR_RESET;
    }

    // console_line
    //   writes _line and a newline to the console: the options' ostream when
    // one is set, which wins, else the console stream.
    void console_line(
        const std::string& _line
    )
    {
        if (m_options.ostream != nullptr)
        {
            internal::write_report(m_options, nullptr,
                                   _line.data(), _line.size());
            internal::write_report(m_options, nullptr, "\n", 1);
        }
        else if (m_console != nullptr)
        {
            (*m_console) << _line << "\n";
        }

        return;
    }

    // route
    //   writes _line to each destination present in _sinks.
    void route(
        const std::string& _line,
        DTestSink          _sinks
    )
    {
        if (test_sink_has(_sinks, DTestSink::console))
        {
            console_line(_line);
        }

        if ( test_sink_has(_sinks, DTestSink::file) )
        {
            // packing: accumulate for an end-of-run pack; otherwise stream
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

    // open_file_if_needed
    //   prepares the file sink for this run.  With packing on, the report is
    // collected in memory (m_file_buffer) and packed on finalize; otherwise the
    // file at output_path is opened for streaming.  Either path requires a
    // non-empty output_path.
    void open_file_if_needed()
    {
        m_pack_buffering = false;

        // no path: the file sink is inactive either way
        if (output_path(m_options).empty())
        {
            return;
        }

        // packing: collect the file-destined report in memory and pack it on
        // finalize (one codec / archive write), rather than streaming raw
        if (pack_enabled(m_options))
        {
            m_file_buffer.clear();
            m_pack_buffering = true;

            return;
        }

        // not packing: stream straight to the open file (idempotent open)
        if (m_file_open)
        {
            return;
        }

        m_file.open(output_path(m_options).c_str(),
                    std::ios::out | std::ios::trunc);
        m_file_open = m_file.is_open();

        return;
    }

    // finalize_file
    //   ends the run's file output: with packing on, pack the buffered report
    // and write the result to output_path; otherwise flush the streamed file.
    void finalize_file()
    {
        if (m_pack_buffering)
        {
            pack_and_write_file();

            return;
        }

        if (m_file_open)
        {
            m_file.flush();
        }

        return;
    }

    // pack_and_write_file
    //   packs m_file_buffer per the option set and writes the result to
    // output_path (binary).  If packing fails (e.g. the codec / format is not
    // built into this binary), the report is written UNPACKED so it is never
    // lost, with a one-line note on the console sink.
    void pack_and_write_file()
    {
        byte_blob packed;
        status      s = pack_report(m_options, m_file_buffer, packed);

        std::ofstream out(output_path(m_options).c_str(),
                          std::ios::out | std::ios::binary | std::ios::trunc);

        if (!out.is_open())
        {
            return;  // nowhere to write
        }

        if (s == status_ok)
        {
            out.write(packed.data(),
                      static_cast<std::streamsize>(packed.size()));
        }
        else
        {
            // fall back to the raw report rather than losing it
            out.write(m_file_buffer.data(),
                      static_cast<std::streamsize>(m_file_buffer.size()));

            console_line(std::string("[dtest] report packing failed (") +
                         status_message(s) +
                         "); wrote the report unpacked.");
        }

        out.flush();

        return;
    }

    // to_string
    //   helper: std::size_t -> decimal string (C++11-clean).
    static
    std::string to_string(
        std::size_t _n
    )
    {
        if (_n == 0)
        {
            return std::string("0");
        }

        char        buf[24];
        std::size_t i = sizeof(buf);

        while (_n > 0)
        {
            buf[--i] = static_cast<char>('0' + (_n % 10));
            _n /= 10;
        }

        return std::string(buf + i, sizeof(buf) - i);
    }


    test_handler            m_handler;
    test_option_set         m_options;
    std::ostream*           m_console;
    std::ofstream           m_file;
    bool                    m_file_open;
    std::string             m_file_buffer;     // buffered report (packing)
    bool                    m_pack_buffering;  // packing active this run
    std::size_t             m_index;
    std::vector<DHandlerId> m_reporter_ids;
    bool                    m_installed;
    bool                    m_color;      // the console shows colour
};


//==============================================================================
// 3.  FREE-FUNCTION RUNNERS
//==============================================================================

// run_tests
//   function: construct a default runner, run _nodes, return the exit code.
// The one-call entry point.
template<typename Iterable>
D_NODISCARD int run_tests(
    Iterable& _nodes
)
{
    DTestRunner runner;
    runner.run(_nodes);

    return runner.exit_code();
}

// run_tests
//   function: run _nodes under an explicit option set; return the exit code.
template<typename Iterable>
D_NODISCARD int run_tests(
    Iterable&       _nodes,
    test_option_set _options
)
{
    DTestRunner runner(static_cast<test_option_set&&>(_options));
    runner.run(_nodes);

    return runner.exit_code();
}


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_RUNNER_HPP
