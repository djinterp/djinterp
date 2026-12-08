/*******************************************************************************
* djinterp [cpp][test]                                          test_session.hpp
*
* The test session: the top-level run-time context for running tests.
*   A session owns a test tree, keeps options for the whole run, counts the
* tests by status (passed, failed, skipped, pending and in error), and can be
* paused and resumed.
*
*   What it does now. The session ties the framework's running parts
* together: it owns a tree, drives a handler, keeps a timer and counters, and
* gives the verdict at the end; run(DTestHandler&) is its main entry. Still
* stubs: saving and loading (to binary or text), dispatching in parallel, and
* attaching reporters beyond the handler's own listeners.
*
*   Composing suites, removed. compose and compose_and_run grafted several
* module subtrees under one new root with the tree's combine_subtrees(). The
* reworked test_tree.hpp no longer has that factory (its overlay and graft
* surface went), so the helpers went too rather than dangle. To build a suite
* of several modules, fill session.tree() directly, with a builder or with
* factories per module added through the tree's add_root and append_child. A
* graft helper can come back, most naturally as a free function beside the
* DTestTree aliases in test_defaults.hpp, once its shape is settled.
*
*   The session's state. A session moves through a line of states: idle, then
* running, then paused and running in turn, then finished. The state is a
* plain enum; a move from the wrong state does nothing.
*
*   The counters. The session keeps a DTestTally keyed by the status event tags,
* used only as types (DOnTestPassed, DOnTestFailed, DOnTestSkipped,
* DOnTestError, and the session's own DPendingKey). When run(DTestHandler&)
* returns, every counter holds the latest run's count, synced from the
* handler's DSessionResult. A caller who wants events counted in the tally
* binds test_counter_event.hpp's handlers.
*
*   The timer. The session owns a DTestTimer of wall-clock time: it starts on
* run(), stops on pause(), starts again on resume(), and stops on finish().
*
*   C++17 or later, as nary_tree.hpp, which this header reaches, is; below it
* this header is empty.
*
* HOW TO USE
* ----------
*     const DSessionVerdict verdict = session.run(handler);
*     const auto            passed  = session.passed().value();
*
*   A session owns a tree and runs it through a handler; its tally and timer
* hold the run's counts and wall-clock time.
*
* OPTIONS
* -------
*   The session carries a DTestOptionSet for the whole run; test elements may
* read their defaults (most failures, verbosity, handler) from it.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_session.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.04.12
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SESSION'S STATE
    -------------------
    1.  DSessionState
2.  THE SESSION
    -----------
    1.  DTestSession
*/

#ifndef DJINTERP_TEST_SESSION_HPP
#define DJINTERP_TEST_SESSION_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but
// cpp/container/tree/nary/nary_tree.hpp, which it reaches, needs C++17. Every
// level compiles first; a port down waits until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>   // unused here
#include <cstddef>  // std::size_t
#include <utility>  // unused here
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./test_common.hpp"          // DTestStatus
#include "./test_tree.hpp"            // DTestTree
#include "./test_counter.hpp"         // DTestCounter, DTestTally
#include "./test_handler.hpp"         // DSessionResult, DTestHandler
#include "./test_timer.hpp"           // DTestTimer
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE SESSION'S STATE
//==============================================================================


// 1.1    DSessionState
//------------------------------------------------------------------------------
// DSessionState
//   enum: where a test session is in its life.
enum class DSessionState
{
    idle     = 0,
    running  = 1,
    paused   = 2,
    finished = 3
};


//==============================================================================
// 2.  THE SESSION
//==============================================================================


// 2.1    DTestSession
//------------------------------------------------------------------------------
// DTestSession
//   class: the top-level run-time context for running tests: it owns the test
// tree, the status counters, the timer and the options for the whole run.
// Element is the test object, and Underlying the n-ary tree that holds them.
//
//     DTestSession<DBasicTest, my_tree<DBasicTest>> session;
//     DDefaultTestHandler                           handler;
//
//     // fill session.tree() (with a builder, or a factory per module), then
//     // run it through the handler
//     const DSessionVerdict verdict = session.run(handler);
//     const auto            passed  = session.passed().value();
template<typename Element,
         typename Underlying>
class DTestSession
{
public:
    using element_type    = Element;
    using underlying_type = Underlying;
    using tree_type       = DTestTree<Element, Underlying>;
    using counter_type    = DTestCounter<re_std::int64_t>;
    using tally_type      = DTestTally<re_std::int64_t>;
    using timer_type      = DTestTimer<>;
    using size_type       = std::size_t;

private:
    // the integer the counters store, for the casts from DSessionResult's
    // std::size_t counts; after counter_type, which it is made from
    using counter_value_type = typename counter_type::value_type;

public:
    // DPendingKey
    //   struct: the key the tally keeps the pending count under; the other
    // four keys are the lifecycle event tags, used only as types.
    struct DPendingKey
    {
        /**
         * @brief Gives the key's name, for reports.
         *
         * @return "pending".
         */
        static
        const char* name() noexcept
        {
            return "pending";
        }
    };

    // 2.1.1
    // Construction

    /**
     * @brief Makes an idle session with an empty tree; its five status
     *        counters are tracked, each at zero and held at or above it.
     *
     * @warning Allocates.
     *
     * The counters are tracked here so the const accessors always find them.
     * They count tests, one at a time, whatever the knobs say.
     */
    DTestSession()
        : m_tree(),
          m_state(DSessionState::idle),
          m_tally(m_session_options()),
          m_timer()
    {
        (void)m_tally.template track<DOnTestPassed>();
        (void)m_tally.template track<DOnTestFailed>();
        (void)m_tally.template track<DOnTestSkipped>();
        (void)m_tally.template track<DPendingKey>();
        (void)m_tally.template track<DOnTestError>();
    }

    // 2.1.2
    // State

    /**
     * @brief Gives the session's state.
     *
     * @return the state.
     */
    DSessionState state() const noexcept
    {
        return m_state;
    }

    /**
     * @brief Says whether the session is idle.
     *
     * @return `true` when it is.
     */
    bool is_idle() const noexcept
    {
        return (m_state == DSessionState::idle);
    }

    /**
     * @brief Says whether the session is running.
     *
     * @return `true` when it is.
     */
    bool is_running() const noexcept
    {
        return (m_state == DSessionState::running);
    }

    /**
     * @brief Says whether the session is paused.
     *
     * @return `true` when it is.
     */
    bool is_paused() const noexcept
    {
        return (m_state == DSessionState::paused);
    }

    /**
     * @brief Says whether the session is finished.
     *
     * @return `true` when it is.
     */
    bool is_finished() const noexcept
    {
        return (m_state == DSessionState::finished);
    }

    // 2.1.3
    // Its life

    /**
     * @brief Moves an idle session to running, and starts the timer.
     *
     * @post A session that was not idle is unchanged.
     *
     * The state-only run, for a caller who walks the tree itself.
     */
    void run()
    {
        // only an idle session starts
        if (m_state != DSessionState::idle)
        {
            return;
        }

        m_state = DSessionState::running;
        m_timer.start();

        return;
    }

    /**
     * @brief Runs the session's tree through `_handler`: idle to running to
     *        finished, timed, with the counters synced from the handler's
     *        result.
     *
     * @param[in,out] _handler  the handler that walks the tree; not owned. Its
     *                          listeners (a printer, a logger) must already
     *                          be attached for any output.
     * @post A session that was not idle is unchanged.
     * @return the run's verdict, as `_handler.result().verdict()` once the
     *         walk is done; for a session that was not idle, the verdict of
     *         its counters as they stand.
     *
     * The handler fires its own session start and end events and the events of
     * each node as it walks. This is the entry to run a session and get its
     * verdict.
     */
    DSessionVerdict run(
        DTestHandler& _handler
    )
    {
        // only an idle session runs
        if (m_state != DSessionState::idle)
        {
            return m_current_verdict();
        }

        m_state = DSessionState::running;
        m_timer.start();

        // DTestHandler::run brackets its own walk with start_session and
        // end_session and resets its DSessionResult first, so this call always
        // ends with a fresh result
        _handler.run(m_tree.underlying());

        // the counters report the latest run's counts
        m_sync_counters_from(_handler.result());

        m_state = DSessionState::finished;
        m_timer.stop();

        return m_current_verdict();
    }

    /**
     * @brief Replaces the session's tree with `_tree`, then runs it as
     *        run(_handler) does.
     *
     * @param[in,out] _handler  the handler that walks the tree; not owned.
     * @param[in,out] _tree     the tree; moved from.
     * @post A session that was not idle is unchanged, and `_tree` too.
     * @return the run's verdict.
     *
     * For a caller who built a tree on its own and wants the session to run
     * it without moving it into the session by hand.
     */
    DSessionVerdict run(
        DTestHandler& _handler,
        tree_type&&   _tree
    )
    {
        // only an idle session runs
        if (m_state != DSessionState::idle)
        {
            return m_current_verdict();
        }

        m_tree = static_cast<tree_type&&>(_tree);

        return run(_handler);
    }

    /**
     * @brief Moves a running session to paused, and stops the timer.
     *
     * @post A session that was not running is unchanged.
     */
    void pause()
    {
        // only a running session pauses
        if (m_state != DSessionState::running)
        {
            return;
        }

        m_state = DSessionState::paused;
        m_timer.stop();

        return;
    }

    /**
     * @brief Moves a paused session to running, and starts the timer again.
     *
     * @post A session that was not paused is unchanged.
     */
    void resume()
    {
        // only a paused session resumes
        if (m_state != DSessionState::paused)
        {
            return;
        }

        m_state = DSessionState::running;
        m_timer.start();

        return;
    }

    /**
     * @brief Moves a running or paused session to finished, and stops the
     *        timer.
     *
     * @post An idle or finished session is unchanged.
     */
    void finish()
    {
        // only a running or paused session finishes
        if ( (m_state != DSessionState::running) &&
             (m_state != DSessionState::paused) )
        {
            return;
        }

        m_state = DSessionState::finished;
        m_timer.stop();

        return;
    }

    /**
     * @brief Returns the session to idle: the tree is emptied, and every
     *        counter and the timer reset.
     */
    void reset()
    {
        m_state = DSessionState::idle;
        m_tree.clear();
        m_tally.reset();
        m_timer.reset();

        return;
    }

    // 2.1.4
    // The tree

    /**
     * @brief Gives the session's tree.
     *
     * @return the tree.
     */
    tree_type& tree() noexcept
    {
        return m_tree;
    }

    /**
     * @brief Gives the session's tree, read-only.
     *
     * @return the tree.
     */
    const tree_type& tree() const noexcept
    {
        return m_tree;
    }

    // 2.1.5
    // Counters

    /**
     * @brief Gives the count of tests passed.
     *
     * @return the counter.
     */
    counter_type& passed() noexcept
    {
        return m_status<DOnTestPassed>();
    }

    /**
     * @brief Gives the count of tests passed, read-only.
     *
     * @return the counter.
     */
    const counter_type& passed() const noexcept
    {
        return m_status<DOnTestPassed>();
    }

    /**
     * @brief Gives the count of tests failed.
     *
     * @return the counter.
     */
    counter_type& failed() noexcept
    {
        return m_status<DOnTestFailed>();
    }

    /**
     * @brief Gives the count of tests failed, read-only.
     *
     * @return the counter.
     */
    const counter_type& failed() const noexcept
    {
        return m_status<DOnTestFailed>();
    }

    /**
     * @brief Gives the count of tests skipped.
     *
     * @return the counter.
     */
    counter_type& skipped() noexcept
    {
        return m_status<DOnTestSkipped>();
    }

    /**
     * @brief Gives the count of tests skipped, read-only.
     *
     * @return the counter.
     */
    const counter_type& skipped() const noexcept
    {
        return m_status<DOnTestSkipped>();
    }

    /**
     * @brief Gives the count of tests pending.
     *
     * @return the counter.
     */
    counter_type& pending() noexcept
    {
        return m_status<DPendingKey>();
    }

    /**
     * @brief Gives the count of tests pending, read-only.
     *
     * @return the counter.
     */
    const counter_type& pending() const noexcept
    {
        return m_status<DPendingKey>();
    }

    /**
     * @brief Gives the count of tests in error.
     *
     * @return the counter.
     */
    counter_type& errors() noexcept
    {
        return m_status<DOnTestError>();
    }

    /**
     * @brief Gives the count of tests in error, read-only.
     *
     * @return the counter.
     */
    const counter_type& errors() const noexcept
    {
        return m_status<DOnTestError>();
    }

    /**
     * @brief Gives the session's tally: the five status counters, and any
     *        other event a caller tracks in it.
     *
     * @return the tally.
     */
    tally_type& tally() noexcept
    {
        return m_tally;
    }

    /**
     * @brief Gives the session's tally, read-only.
     *
     * @return the tally.
     */
    const tally_type& tally() const noexcept
    {
        return m_tally;
    }

    /**
     * @brief Gives the sum of the five status counts.
     *
     * @return the sum.
     */
    re_std::int64_t total() const noexcept
    {
        return passed().value()  +
               failed().value()  +
               skipped().value() +
               pending().value() +
               errors().value();
    }

    // 2.1.6
    // The timer

    /**
     * @brief Gives the session's timer.
     *
     * @return the timer.
     */
    timer_type& timer() noexcept
    {
        return m_timer;
    }

    /**
     * @brief Gives the session's timer, read-only.
     *
     * @return the timer.
     */
    const timer_type& timer() const noexcept
    {
        return m_timer;
    }

    /**
     * @brief Gives the time the session has run.
     *
     * @return the elapsed time.
     */
    typename timer_type::duration_type elapsed() const
    {
        return m_timer.elapsed();
    }

    // 2.1.7
    // Saving and loading, stubbed

    /**
     * @brief Saves the session; a stub for serializing it, for now doing
     *        nothing.
     */
    void save() const
    {
        return;
    }

    /**
     * @brief Loads the session; a stub for reading it back, for now doing
     *        nothing.
     */
    void load()
    {
        return;
    }

private:
    // 2.1.8
    // The counters' setup, sync and verdict

    /**
     * @brief Gives the options the status counters start from: a step of one
     *        and a floor at zero, as they count tests and a count cannot go
     *        below it.
     *
     * @return the options.
     */
    static
    typename tally_type::options_type m_session_options() noexcept
    {
        typename tally_type::options_type options{};

        options.step      = 1;
        options.has_floor = true;

        return options;
    }

    /**
     * @brief Gives the status counter kept under `Key`; the constructor
     *        tracked all five, so it is always there.
     *
     * @return the counter.
     */
    template<typename Key>
    counter_type& m_status() noexcept
    {
        return *m_tally.template find<Key>();
    }

    /**
     * @brief Gives the status counter kept under `Key`, read-only.
     *
     * @return the counter.
     */
    template<typename Key>
    const counter_type& m_status() const noexcept
    {
        return *m_tally.template find<Key>();
    }

    /**
     * @brief Copies the counts by status from a DSessionResult into the
     *        session's counters: each is reset to its start, then raised to
     *        the result's count.
     *
     * @param[in] _r  the handler's result.
     */
    void m_sync_counters_from(
        const DSessionResult& _r
    )
    {
        m_tally.reset();

        // each status the result counted
        if (_r.passed > 0)
        {
            (void)passed().increment(
                static_cast<counter_value_type>(_r.passed));
        }

        if (_r.failed > 0)
        {
            (void)failed().increment(
                static_cast<counter_value_type>(_r.failed));
        }

        if (_r.skipped > 0)
        {
            (void)skipped().increment(
                static_cast<counter_value_type>(_r.skipped));
        }

        if (_r.pending > 0)
        {
            (void)pending().increment(
                static_cast<counter_value_type>(_r.pending));
        }

        if (_r.errors > 0)
        {
            (void)errors().increment(
                static_cast<counter_value_type>(_r.errors));
        }

        return;
    }

    /**
     * @brief Gives a verdict from the session's own counters, deciding in
     *        DSessionResult::verdict()'s order.
     *
     * @return empty when nothing was counted; failed when anything failed or
     *         is in error; pending when nothing failed but work is
     *         unfinished; passed otherwise.
     */
    DSessionVerdict m_current_verdict() const D_NOEXCEPT
    {
        const auto p  = passed().value();
        const auto f  = failed().value();
        const auto s  = skipped().value();
        const auto pn = pending().value();
        const auto e  = errors().value();

        const auto t = p + f + s + pn + e;

        // nothing counted
        if (t == 0)
        {
            return DSessionVerdict::empty;
        }

        // anything failed or in error
        if ( (f > 0) ||
             (e > 0) )
        {
            return DSessionVerdict::failed;
        }

        // work unfinished
        if (pn > 0)
        {
            return DSessionVerdict::pending;
        }

        return DSessionVerdict::passed;
    }

    tree_type     m_tree;   // the tests
    DSessionState m_state;  // where the session is in its life
    tally_type    m_tally;  // the status counters, and any a caller adds
    timer_type    m_timer;  // wall-clock time run
};


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TEST_SESSION_HPP
