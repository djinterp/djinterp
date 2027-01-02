/*******************************************************************************
* djinterp [test]                                               test_handler.hpp
*
* DTestHandler, the root of a DTest session.
*   It joins a typed DEventDispatcher (from the C++ event subsystem) with the
* session's counts and a tree walker, as one facade every observation of a
* test's life goes through. Built-in lifecycle events and events a user
* declares are bound and dispatched the same way, so output sinks,
* instrumentation and ad hoc assertions all bind to the dispatcher alike.
*
*   What it owns. A DTestHandler owns a DEventDispatcher and the session's
* counts (passed, failed, skipped, errors, pending and total). It owns no tree
* and no options: a tree is passed by reference to run(), and options are
* looked up outside. It may hold a pointer to a DTestPrinter it does not own:
* set_printer() installs, on its own dispatcher, listeners that drive the
* printer, and clearing it unbinds them. The printer is a listener through
* and through; this header gives the one-line wiring.
*
*   Nodes come evaluated. A node carries its result: its status stands, written
* by whatever evaluated the test (a builder, a check in line, a factory of
* subtrees) before the walk. The handler reads each node's status and fires
* the matching events; it reaches into no side table to make that status.
* The old set_callable_table() wiring is gone: deferred work is composed
* where tests are written, and its verdict written on the node.
*
*   The events. The built-in tags are declared in test_event.hpp, in
* djinterp::test; this header includes it and names the tags in full. A user
* declares an event of their own anywhere with event.hpp's `D_EVENT(type,
* "name", ...)` or `D_EVENT_EMPTY(type, "name")`. There is no registration
* step, as the type is the registration: the handler binds and fires the
* user's events with the same on<E>() and fire<E>() as the built-ins.
*
*   Handlers give a verdict. A handler is a callable taking the event's payload
* and returning `void` (always a pass) or a `verdict`; it changes no
* event_context, and the dispatcher's bind() checks it at compile time.
* fire<E>() gives the dispatcher's DDispatchResult (a count and a final
* verdict); the facade's methods that count give only its `invoked`.
*
*   C++11 or later; below it this header is empty. Every gate on the language
* goes through env.h and env_cpp_features.h (D_ENV_LANG_IS_CPP11_OR_HIGHER,
* D_ENV_CPP_FEATURE_LANG_VARIADIC_TEMPLATES and the rest). Handlers are
* constrained by concepts when D_ENV_CPP_FEATURE_LANG_CONCEPTS is set; on an
* older toolchain the same calls compile through the event subsystem's
* static_assert.
*
* HOW TO USE
* ----------
*     DTestPrinter printer(...);
*     DTestHandler handler;
*
*     handler.set_printer(&printer);
*     handler.run(my_tree);
*     handler.clear_printer();
*
*   set_printer() installs the lifecycle listeners, run() walks and
* dispatches, and clear_printer() unbinds them (the destructor does too).
* Bind observers with on<Event>() before the run and read the DSessionResult
* after. An event of your own:
*
*     D_EVENT_EMPTY(on_unreachable_path,
*                   "app.unreachable_path");
*
*     handler.on<on_unreachable_path>([]() D_NOEXCEPT
*     {
*         std::fputs("this should not happen\n",
*                    stderr);
*     });
*
*     handler.fire<on_unreachable_path>();
*
*   D_TEST_ON(handler, Event, lambda) binds a listener, D_TEST_FIRE(handler,
* Event, ...) dispatches at once, and D_TEST_QUEUE(handler, Event, ...)
* queues for later.
*
* OPTIONS
* -------
*   A printer (set_printer) and the handlers bound to its dispatcher.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_handler.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A SESSION'S RESULT
    ------------------
    1.  DSessionVerdict
    2.  DSessionResult
2.  THE HANDLER
    -----------
    1.  DTestHandler
3.  SHORTHAND MACROS
    ----------------
    1.  D_TEST_ON
    2.  D_TEST_FIRE
    3.  D_TEST_QUEUE
*/

#ifndef DJINTERP_TEST_HANDLER_HPP
#define DJINTERP_TEST_HANDLER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <utility>  // std::forward
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                // framework root
#include "../../../cpp/event/event_handler.hpp"     // DHandlerId
#include "../../../cpp/event/event_dispatcher.hpp"  // DEventDispatcher
#include "./test_common.hpp"                        // DTestStatus
#include "./test_event.hpp"                         // the lifecycle tags
#include "./test_object.hpp"                        // DBasicTest


NS_DJINTERP
NS_TEST

// forward declarations
// DTestPrinter: the printer, defined in test_printer.hpp. The handler holds
// only a pointer to one, which it does not own, so declaring it keeps the
// printer's includes out of every unit that uses DTestHandler.
class DTestPrinter;


//==============================================================================
// 1.  A SESSION'S RESULT
//==============================================================================

// 1.1    DSessionVerdict
//------------------------------------------------------------------------------
// DSessionVerdict
//   enum: how a session came out, as DSessionResult::verdict() says. It tells
// tests not yet written (pending) from tests that failed (failed), so a
// report can give an unfinished suite a truthful status line.
enum class DSessionVerdict
{
    // no leaf was seen: a suite with no leaves is empty, not passing
    empty,

    // every leaf seen passed; nothing failed, is in error, or is pending
    passed,

    // nothing failed or is in error, but a leaf is pending (an assertion not
    // yet written); not `failed`, as nothing broke: the suite is incomplete,
    // not wrong
    pending,

    // a leaf failed or is in error; errors count here, not in a state of their
    // own, as either means the suite does not pass
    failed
};

// 1.2    DSessionResult
//------------------------------------------------------------------------------
// DSessionResult
//   struct: the session's counts as DTestHandler keeps them. result() gives
// it, for a consumer that would rather pull a report than subscribe to
// events.
struct DSessionResult
{
    /**
     * @brief Makes a result with every count at zero.
     */
    D_CONSTEXPR
    DSessionResult() D_NOEXCEPT
        : passed(0),
          failed(0),
          skipped(0),
          errors(0),
          pending(0),
          total(0)
    {}

    /**
     * @brief Says whether the session passed: some node was seen, and every
     *        node seen passed.
     *
     * @return `true` when total is above zero and equals passed.
     *
     * Pending is not a pass. An unfinished suite answers `false` here, so a
     * caller using the boolean (for an exit code, say) cannot ship green CI on
     * a suite half ported. A caller who wants three answers (passed, pending,
     * failed) uses verdict().
     */
    D_CONSTEXPR
    bool all_passed() const D_NOEXCEPT
    {
        return ( (total > 0) &&
                 (passed == total) );
    }

    /**
     * @brief Says whether any node failed.
     *
     * @return `true` when a node failed or is in error.
     */
    D_CONSTEXPR
    bool any_failed() const D_NOEXCEPT
    {
        return ( (failed > 0) ||
                 (errors > 0) );
    }

    /**
     * @brief Gives the session's verdict, as DSessionVerdict describes.
     *
     * @return empty when no node was seen; failed when any failed or is in
     *         error; pending when nothing failed but work is left; passed
     *         otherwise.
     *
     * A real failure outranks any number of pending nodes; passed is kept for
     * a session where every leaf passed and at least one was seen.
     */
    D_CONSTEXPR
    DSessionVerdict verdict() const D_NOEXCEPT
    {
        return ( (total == 0)
            ?  DSessionVerdict::empty
            :  ( ( (failed > 0) ||
                   (errors > 0) )
                 ?  DSessionVerdict::failed
                 :  ( (pending > 0)
                      ?  DSessionVerdict::pending
                      :  DSessionVerdict::passed ) ) );
    }

    std::size_t passed;   // nodes passed
    std::size_t failed;   // nodes failed
    std::size_t skipped;  // nodes skipped
    std::size_t errors;   // nodes in error
    std::size_t pending;  // nodes pending
    std::size_t total;    // every node seen
};


//==============================================================================
// 2.  THE HANDLER
//==============================================================================

// 2.1    DTestHandler
//------------------------------------------------------------------------------
// DTestHandler
//   class: the root of a DTest session. It owns one DEventDispatcher and the
// session's counts, and is a thin typed facade to bind listeners, fire
// built-in events or a user's, walk a tree of elements keeping the
// DTestObject protocol, and, with a printer attached by set_printer, install
// the listeners that drive the printer from the dispatches.
class DTestHandler
{
public:
    // 3.1.1
    // Construction

    /**
     * @brief Makes a handler with no listeners, no printer, and every count at
     *        zero.
     */
    DTestHandler()
        : m_printer(nullptr),
          m_printer_listener_ids(),
          m_events(),
          m_result(),
          m_sink()
    {}

    /**
     * @brief Unbinds any printer listeners still attached.
     *
     * The dispatcher's own destruction would tear them down anyway, but
     * unbinding them here keeps the bookkeeping plain in the destruction
     * order. It is virtual, as DTestHandler is made to be derived from
     * (test_defaults.hpp's DDefaultTestHandler adds listeners), so deleting
     * through a base pointer must reach the derived destructor.
     */
    virtual
    ~DTestHandler()
    {
        clear_printer();
    }

    // 3.1.2
    // Listeners

    /**
     * @brief Binds `_fn` as a listener for Event on the handler's dispatcher.
     *
     * @warning Allocates.
     *
     * @param[in] _fn  the listener; forwarded.
     * @return the listener's id, to enable, disable or unbind it later.
     */
    template<typename Event,
             typename Callable>
    DHandlerId on(
        Callable&& _fn
    )
    {
        return m_events.bind<Event>(
            std::forward<Callable>(_fn));
    }

    /**
     * @brief Removes the listener `_id`.
     *
     * @param[in] _id  the listener's id.
     * @return `true` when it was found and removed.
     */
    bool off(
        DHandlerId _id
    )
    {
        return m_events.unbind(_id);
    }

    /**
     * @brief Enables the listener `_id` again.
     *
     * @param[in] _id  the listener's id.
     * @return what the dispatcher's enable gives: `true` when it was found.
     */
    bool enable(
        DHandlerId _id
    )
    {
        return m_events.enable(_id);
    }

    /**
     * @brief Suspends the listener `_id` without removing it: dispatch skips
     *        it, but it stays bound.
     *
     * @param[in] _id  the listener's id.
     * @return what the dispatcher's disable gives: `true` when it was found.
     */
    bool disable(
        DHandlerId _id
    )
    {
        return m_events.disable(_id);
    }

    // 3.1.3
    // Dispatch

    /**
     * @brief Dispatches Event at once to every enabled listener.
     *
     * @param[in] _args  the payload; forwarded.
     * @return how many listeners were called: the `invoked` of the
     *         dispatcher's DDispatchResult.
     */
    template<typename Event,
             typename... Args>
    std::size_t fire(
        Args&&... _args
    )
    {
        return m_events.fire<Event>(
            std::forward<Args>(_args)...).m_invoked;
    }

    /**
     * @brief Queues Event to dispatch later.
     *
     * @warning Allocates.
     *
     * @param[in] _args  the payload, copied when queued.
     */
    template<typename Event,
             typename... Args>
    void queue(
        Args&&... _args
    )
    {
        m_events.queue<Event>(
            std::forward<Args>(_args)...);

        return;
    }

    /**
     * @brief Dispatches up to `_max_events` queued events.
     *
     * @param[in] _max_events  the most to dispatch.
     * @return how many were dispatched.
     */
    std::size_t process(
        std::size_t _max_events
    )
    {
        return m_events.process(_max_events);
    }

    /**
     * @brief Dispatches every queued event.
     *
     * @return how many were dispatched.
     */
    std::size_t process_all()
    {
        return m_events.process_all();
    }

    /**
     * @brief Says whether any listener is bound for Event: a cheap probe, to
     *        skip building a costly payload at a fire site.
     *
     * @return `true` when one is.
     */
    template<typename Event>
    bool has_listeners_for() const
    {
        return m_events.has_handlers_for<Event>();
    }

    // 3.1.4
    // The printer
    //   the printer is a listener through and through. set_printer wires it for
    // the user: it stores a pointer to the printer, which it does not own, and
    // binds listeners on the handler's dispatcher that forward to the
    // printer's lifecycle methods; clear_printer() unbinds them. A derived
    // handler (test_defaults.hpp's DDefaultTestHandler) may add listeners,
    // for events tagged with a value and filtered by threshold, say, by
    // overriding install_printer_listeners().

    /**
     * @brief Attaches `_printer`, replacing any printer attached before.
     *
     * @warning Allocates.
     *
     * @param[in] _printer  the printer, not owned; nullptr detaches, as
     *                      clear_printer() does.
     * @post The old printer's listeners are unbound before the new ones are
     *       installed.
     */
    void set_printer(
        DTestPrinter* _printer
    )
    {
        clear_printer();

        // nullptr only detaches
        if (_printer == nullptr)
        {
            return;
        }

        m_printer = _printer;
        install_printer_listeners();

        return;
    }

    /**
     * @brief Unbinds the printer's listeners and forgets the printer; a second
     *        call does nothing.
     */
    void clear_printer() D_NOEXCEPT
    {
        // nothing attached
        if (m_printer == nullptr)
        {
            return;
        }

        uninstall_printer_listeners();
        m_printer = nullptr;

        return;
    }

    /**
     * @brief Gives the attached printer.
     *
     * @return the printer, or nullptr when none is attached.
     */
    D_CONSTEXPR_CPP14
    DTestPrinter* printer() const D_NOEXCEPT
    {
        return m_printer;
    }

    // 3.1.5
    // The session's life

    /**
     * @brief Resets the counts and fires DOnSessionStart.
     *
     * Calling it inside a session is harmless; resetting the counts is what
     * matters.
     */
    void start_session()
    {
        m_result = DSessionResult();
        m_events.fire<DOnSessionStart>();

        return;
    }

    /**
     * @brief Fires DOnSessionEnd with the counts passed and failed.
     *
     * @post The counts stay; reset_counters() clears them.
     */
    void end_session()
    {
        m_events.fire<DOnSessionEnd>(
            m_result.passed,
            m_result.failed);

        return;
    }

    // 3.1.6
    // The walk

    /**
     * @brief Walks `_nodes`, firing each node's lifecycle events and counting
     *        it, between start_session and end_session.
     *
     * @param[in] _nodes  a range whose begin() and end() give elements keeping
     *                    the DTestObject protocol (status() and type_id()).
     *
     * Each node's status stands: the walk fires events and counts, it does not
     * evaluate.
     */
    template<typename Iterable>
    void run(
        Iterable& _nodes
    )
    {
        start_session();

        // every node, in the range's order
        for (auto& node : _nodes)
        {
            m_visit_node(node);
        }

        end_session();

        return;
    }

    // 3.1.7
    // The counts

    /**
     * @brief Counts a status seen elsewhere, firing no event: for an adapter
     *        bringing evaluation that does not go through events into the
     *        handler's books.
     *
     * @param[in] _status  the status.
     */
    void record(
        DTestStatus _status
    ) D_NOEXCEPT
    {
        m_increment_for(_status);

        return;
    }

    /**
     * @brief Sets every count to zero; listeners and queued events are left
     *        alone.
     */
    void reset_counters() D_NOEXCEPT
    {
        m_result = DSessionResult();

        return;
    }

    /**
     * @brief Gives the counts as they stand.
     *
     * @return a copy of them.
     */
    D_CONSTEXPR_CPP14
    DSessionResult result() const D_NOEXCEPT
    {
        return m_result;
    }

    /**
     * @brief Gives the count passed so far.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t passed() const D_NOEXCEPT
    {
        return m_result.passed;
    }

    /**
     * @brief Gives the count failed so far.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t failed() const D_NOEXCEPT
    {
        return m_result.failed;
    }

    /**
     * @brief Gives the count skipped so far.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t skipped() const D_NOEXCEPT
    {
        return m_result.skipped;
    }

    /**
     * @brief Gives the count in error so far.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t errors() const D_NOEXCEPT
    {
        return m_result.errors;
    }

    /**
     * @brief Gives the count pending so far.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t pending() const D_NOEXCEPT
    {
        return m_result.pending;
    }

    /**
     * @brief Gives the count of every node seen, whatever its status.
     *
     * @return the count.
     */
    D_CONSTEXPR_CPP14
    std::size_t total() const D_NOEXCEPT
    {
        return m_result.total;
    }

    // 3.1.8
    // The dispatcher

    /**
     * @brief Gives the dispatcher, for use beyond the facade (its tables,
     *        binding in batches, looking into its queue).
     *
     * @return the dispatcher.
     */
    DEventDispatcher& events() D_NOEXCEPT
    {
        return m_events;
    }

    /**
     * @brief Gives the dispatcher, read-only.
     *
     * @return the dispatcher.
     */
    const DEventDispatcher& events() const D_NOEXCEPT
    {
        return m_events;
    }

    // 3.1.9
    // The assertion sink

    /**
     * @brief Gives the session's assertion sink: the vector push_assertion
     *        appends to, which a caller may walk or clear.
     *
     * @return the sink.
     */
    std::vector<DBasicTest>& sink() D_NOEXCEPT
    {
        return m_sink;
    }

    /**
     * @brief Gives the session's assertion sink, read-only.
     *
     * @return the sink.
     */
    const std::vector<DBasicTest>& sink() const D_NOEXCEPT
    {
        return m_sink;
    }

    /**
     * @brief Appends `_node` to the sink, leaving the counts alone.
     *
     * @warning Allocates.
     *
     * @param[in] _node  the node; copied.
     *
     * test_defaults.hpp's record_assertion, record_status and run_unit_test
     * call it; a recorder of a user's own may too, to drop a leaf into the
     * report without touching the counts.
     */
    void push_assertion(
        const DBasicTest& _node
    )
    {
        m_sink.push_back(_node);

        return;
    }

    /**
     * @brief Empties the sink; the counts stay, and reset_counters() zeroes
     *        them.
     */
    void clear_sink() D_NOEXCEPT
    {
        m_sink.clear();

        return;
    }

protected:
    // 3.1.10
    // Installing the printer's listeners

    /**
     * @brief Binds the listeners that drive the printer from lifecycle
     *        events; set_printer() calls it once m_printer is stored.
     *
     * @post Each id bound is appended to m_printer_listener_ids, so
     *       uninstall_printer_listeners() can unbind it.
     *
     * The base does nothing: this header only declares DTestPrinter, to stay
     * light, so it cannot write listeners that call the printer's methods. A
     * derived handler that includes test_printer.hpp (test_defaults.hpp's
     * DDefaultTestHandler) overrides it to install the lifecycle listeners
     * and any listeners tagged with a value.
     */
    virtual
    void install_printer_listeners()
    {
        return;
    }

    /**
     * @brief Unbinds every listener in m_printer_listener_ids and empties it.
     *
     * A derived handler that overrides install_printer_listeners() need not
     * override this: every binding goes through the one vector, whichever
     * class added it.
     */
    void uninstall_printer_listeners() D_NOEXCEPT
    {
        // every listener the printer's install bound
        for (DHandlerId id : m_printer_listener_ids)
        {
            m_events.unbind(id);
        }

        m_printer_listener_ids.clear();

        return;
    }

    // protected, not private, so a derived handler adding listeners can read
    // the pointer as it builds them, with no virtual call on the hot path
    DTestPrinter*           m_printer;               // not owned; may be null
    std::vector<DHandlerId> m_printer_listener_ids;  // the printer's listeners

private:
    // 3.1.11
    // Visiting a node

    /**
     * @brief Fires a node's lifecycle events and counts it.
     *
     * @param[in] _node  the node; its status stands.
     *
     * An interior node gives module start and module end; a leaf gives test
     * start, its status's event, and test end. The status was written by
     * whatever evaluated the test before the walk: the handler reads it, fires
     * the matching event and counts it, evaluating nothing, so a walk sees a
     * const node.
     */
    void m_visit_node(
        const DBasicTest& _node
    )
    {
        const DBasicTest* obj_ptr = &_node;
        const bool        is_leaf = m_node_is_leaf(_node);

        // the entry event: a leaf's or an interior node's
        if (is_leaf)
        {
            m_fire_if_listened<DOnTestStart>(obj_ptr);
        }
        else
        {
            m_fire_if_listened<DOnModuleStart>(obj_ptr);
        }

        // a leaf's status event, its count, then the end event
        if (is_leaf)
        {
            m_dispatch_status_event(obj_ptr,
                                    m_to_test_status(_node.status()));
            m_increment_for(m_to_test_status(_node.status()));

            m_fire_if_listened<DOnTestEnd>(obj_ptr);
        }
        else
        {
            m_fire_if_listened<DOnModuleEnd>(obj_ptr);
        }

        return;
    }

    /**
     * @brief Gives the DTestStatus of a DBasicTest's numeric status code.
     *
     * @param[in] _raw  the status code (re_std::uint8_t by default).
     * @return the status, a code from 5 to 9 being xfail to unresolved by
     *         its number; pending for a code out of range.
     */
    static
    DTestStatus m_to_test_status(
        typename DBasicTest::status_type _raw
    ) D_NOEXCEPT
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

    /**
     * @brief Fires the event of `_status`, when a listener is bound for it: an
     *        xpass and a flaky node a pass's, an xfail, a quarantined and an
     *        unresolved one a skip's, as the C face tells them.
     *
     * @param[in] _obj     the node.
     * @param[in] _status  its status; pending fires nothing.
     */
    void m_dispatch_status_event(
        const DBasicTest* _obj,
        DTestStatus       _status
    )
    {
        switch (_status)
        {
            case DTestStatus::passed:
            case DTestStatus::xpass:
            case DTestStatus::flaky:
                m_fire_if_listened<DOnTestPassed>(_obj);
                break;

            case DTestStatus::failed:
                m_fire_if_listened<DOnTestFailed>(_obj);
                break;

            case DTestStatus::skipped:
            case DTestStatus::xfail:
            case DTestStatus::quarantined:
            case DTestStatus::unresolved:
                m_fire_if_listened<DOnTestSkipped>(_obj);
                break;

            case DTestStatus::error:
                m_fire_if_listened<DOnTestError>(
                    _obj,
                    static_cast<const char*>(nullptr));
                break;

            case DTestStatus::pending:
                // no event: pending is not where a test ends
                break;
        }

        return;
    }

    /**
     * @brief Fires Event, skipping the payload and the call when no listener
     *        is bound for it.
     *
     * @param[in] _args  the payload; forwarded.
     */
    template<typename Event,
             typename... Args>
    void m_fire_if_listened(
        Args&&... _args
    )
    {
        // only when someone listens
        if (m_events.has_handlers_for<Event>())
        {
            m_events.fire<Event>(
                std::forward<Args>(_args)...);
        }

        return;
    }

    /**
     * @brief Counts a status seen, and the total: an xpass and a flaky node
     *        among the passed, an xfail, a quarantined and an unresolved one
     *        among the skipped.
     *
     * @param[in] _status  the status.
     */
    void m_increment_for(
        DTestStatus _status
    ) D_NOEXCEPT
    {
        switch (_status)
        {
            case DTestStatus::passed:
            case DTestStatus::xpass:
            case DTestStatus::flaky:
                ++m_result.passed;
                break;

            case DTestStatus::failed:
                ++m_result.failed;
                break;

            case DTestStatus::skipped:
            case DTestStatus::xfail:
            case DTestStatus::quarantined:
            case DTestStatus::unresolved:
                ++m_result.skipped;
                break;

            case DTestStatus::error:
                ++m_result.errors;
                break;

            case DTestStatus::pending:
                ++m_result.pending;
                break;
        }

        ++m_result.total;

        return;
    }

    /**
     * @brief Says whether `_node` is a leaf (an assertion, or a wrapped test
     *        function) in test_defaults.hpp's kinds; the interior kinds
     *        (test, test_block, module) are not.
     *
     * @param[in] _node  the node.
     * @return `true` when its type id is at most 1.
     *
     * The leaf kinds are the two of lowest rank: test_kind_assert (0) and
     * test_kind_test_fn (1); higher ids are interior (test, block, module).
     * Asking by rank saves a lookup at every visit, and keeps the walk free of
     * test_defaults.hpp's kinds. A derived handler, or another walker with
     * richer kinds, may override it (it is virtual) to ask a kind set, with
     * test_kind.hpp's is_leaf(kinds, id).
     */
    virtual
    bool m_node_is_leaf(
        const DBasicTest& _node
    ) const D_NOEXCEPT
    {
        return ( _node.type_id() <= DTestTypeId{1} );
    }

    DEventDispatcher        m_events;  // every listener and queued event
    DSessionResult          m_result;  // the session's counts
    std::vector<DBasicTest> m_sink;    // the assertions recorded
};


//==============================================================================
// 3.  SHORTHAND MACROS
//==============================================================================

// 3.1    D_TEST_ON
//------------------------------------------------------------------------------
// D_TEST_ON
//   macro: binds a listener: `_handler.on<Event>(_lambda)`, shorter at the
// call site.
#define D_TEST_ON(_handler, Event, _lambda)                                  \
    (_handler).template on<Event>(_lambda)

D_ENV_PP_VARIADIC_QUIET_BEGIN

// 3.2    D_TEST_FIRE
//------------------------------------------------------------------------------
// D_TEST_FIRE
//   macro: dispatches at once: `_handler.fire<Event>(...)`.
#define D_TEST_FIRE(_handler, Event, ...)                                    \
    (_handler).template fire<Event>(__VA_ARGS__)

// 3.3    D_TEST_QUEUE
//------------------------------------------------------------------------------
// D_TEST_QUEUE
//   macro: queues for later: `_handler.queue<Event>(...)`.
#define D_TEST_QUEUE(_handler, Event, ...)                                   \
    (_handler).template queue<Event>(__VA_ARGS__)
D_ENV_PP_VARIADIC_QUIET_END

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_HANDLER_HPP
