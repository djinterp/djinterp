/*******************************************************************************
* djinterp [cpp][test]                                         test_deadlock.hpp
*
* Finding deadlocks, and watchdogs for timeouts, for DTest's threads.
*   It gives two mechanisms that complement each other. A deadlock watchdog:
* a guard on a timer that fails fast. Arm it with a timeout, and if disarm is
* not called by the deadline it fires its callback (by default, it records a
* violation and raises a stop flag); it suits any join, lock or wait on a
* condition variable that must never block for ever. A lock order tracker:
* it records the order each thread takes its locks in (kept by the lock's
* id), builds a graph of that order, and finds the cycles that point to AB-BA
* deadlocks. Each acquire checks for the edge back, and analyze, called once
* the test is done, searches the whole graph for longer cycles.
*
*   Both make a DDeadlockReport that to_test_object turns into a DBasicTest
* for DTest's tree.
*
*   Use with care. A watchdog that fires does not abort the program by
* default: it records the event and asks the system under test to stop,
* through an atomic flag the system cooperates with. A fatal mode calls
* std::abort when a deadlock is found, but it is not the default, as tests
* should fail gracefully.
*
*   It needs C++11. Below it come degenerate stubs on one thread: the
* watchdog never fires, and the tracker does nothing.
*
* HOW TO USE
* ----------
*   Arm a DDeadlockWatchdog (or a DScopedDeadlockWatchdog) around a wait that
* must end; record lock order with a DLockOrderTracker to find cycles.
*
* OPTIONS
* -------
*   The watchdog's timeout, on-fire callback and whether firing is fatal; set on
* the watchdog.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_deadlock.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE WATCHDOG
    ------------
3.  THE LOCK ORDER TRACKER
    ----------------------
4.  THE SCOPED WATCHDOG
    -------------------
5.  THE FACTORY
    -----------
6.  BELOW C++11
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_DEADLOCK_HPP
#define DJINTERP_TEST_SYNC_TEST_DEADLOCK_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <atomic>      // std::atomic
    #include <chrono>      // std::chrono::steady_clock
    #include <cstdlib>     // std::abort
    #include <functional>  // std::function
    #include <memory>      // std::unique_ptr
    #include <mutex>       // std::mutex, std::unique_lock
    #include <thread>      // std::thread
    #include <utility>     // std::move
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"       // framework root
#include "../../../../cpp/sync/condvar.hpp"  // DPortableCondvar
#include "../../../../cpp/sync/lock_policy.hpp"  // DExclusiveLockPolicy
#include "../test_common.hpp"                // DTestTypeId
#include "../test_object.hpp"                // DBasicTest


NS_DJINTERP
NS_TEST


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// the foundation's primitives this module waits with, named in this
// namespace
using djinterp::DPortableCondvar;
using djinterp::DExclusiveLockPolicy;


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// DDeadlockEventKind
//   enum: what kind of deadlock event was recorded.
enum class DDeadlockEventKind
{
    timeout       = 0,  // a watchdog fired
    cycle         = 1,  // a cycle in the order of locks was found
    abandoned     = 2,  // a join timed out
    user_reported = 3   // the caller reported it
};

// DDeadlockEvent
//   struct: one occurrence to do with a deadlock, recorded.
struct DDeadlockEvent
{
    /**
     * @brief Makes an event the caller reported, now, of no thread or lock.
     */
    DDeadlockEvent()
        : kind(DDeadlockEventKind::user_reported),
          description(),
          when(std::chrono::steady_clock::now()),
          thread_id(0),
          lock_id_a(0),
          lock_id_b(0)
    {}

    DDeadlockEventKind                    kind;         // what it was
    std::string                           description;  // what was said
    std::chrono::steady_clock::time_point when;         // when it was
    std::size_t                           thread_id;    // the thread's id
    std::size_t                           lock_id_a;    // a lock's id
    std::size_t                           lock_id_b;    // the other's
};

// DDeadlockReport
//   struct: what a DDeadlockWatchdog or a DLockOrderTracker found.
struct DDeadlockReport
{
    /**
     * @brief Makes a report of nothing found.
     */
    DDeadlockReport()
        : fired(false),
          timeout_count(0),
          cycle_count(0),
          events(),
          configured_timeout(std::chrono::nanoseconds(0))
    {}

    /**
     * @brief Says whether no deadlock was found.
     *
     * @return `true` when none was.
     */
    bool ok() const D_NOEXCEPT
    {
        return ( (!fired) &&
                 (timeout_count == 0) &&
                 (cycle_count == 0) );
    }

    /**
     * @brief Gives how many events were recorded.
     *
     * @return the count.
     */
    std::size_t event_count() const D_NOEXCEPT
    {
        return events.size();
    }

    /**
     * @brief Turns the report into a DBasicTest, which passes when no
     *        deadlock was found.
     *
     * @warning Allocates.
     *
     * @param[in] _kind  the test's kind; 0 by default.
     * @param[in] _name  its name; "deadlock_test" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _kind = 0,
        const char* _name = "deadlock_test"
    ) const
    {
        DBasicTest test(_kind,
                        ok());

        test.metadata().set("name",
                            _name);

        return test;
    }

    bool                        fired;               // whether any was found
    std::size_t                 timeout_count;       // the timeouts
    std::size_t                 cycle_count;         // the cycles
    std::vector<DDeadlockEvent> events;              // each event
    std::chrono::nanoseconds    configured_timeout;  // the watchdog's
};


//==============================================================================
// 2.  THE WATCHDOG
//==============================================================================

// DDeadlockWatchdog
//   class: a timer of one shot that fires unless disarmed in time. arm makes a
// watching thread, which waits out the timeout and then checks whether it
// was disarmed; if not, it records a timeout, raises the stop flag, and calls
// the callback, if there is one.
//
//     DDeadlockWatchdog wd;
//     wd.set_timeout(std::chrono::seconds(5));
//     wd.set_description("waiting for lock acquisition");
//     wd.arm();
//     // ... what must finish within 5 s ...
//     wd.disarm();
//     auto report = wd.report();
//     suite.add_root(report.to_test_object(0, "lock acquisition"));
//
//   A watchdog may be used again: arm it after disarm to start a new count;
// each firing is added to its report.
class DDeadlockWatchdog
{
public:
    using duration_type    = std::chrono::nanoseconds;
    using on_fire_callback = std::function<void()>;

    /**
     * @brief Makes a disarmed watchdog of 30 seconds, with no callback, that
     *        does not abort.
     */
    DDeadlockWatchdog()
        : m_timeout(std::chrono::seconds(30)),
          m_description(),
          m_on_fire(),
          m_fatal_on_fire(false),
          m_armed(),
          m_disarmed(),
          m_stop_requested(),
          m_fired(),
          m_mutex(),
          m_cv(),
          m_report(),
          m_watcher()
    {
        m_armed.store(false);
        m_disarmed.store(false);
        m_stop_requested.store(false);
        m_fired.store(false);

        m_report.configured_timeout = m_timeout;

        return;
    }

    /**
     * @brief Disarms the watchdog, when armed, and joins its thread: a best
     *        effort at cleaning up.
     */
    ~DDeadlockWatchdog()
    {
        // still armed
        if (m_armed.load())
        {
            disarm();
        }

        return;
    }

    DDeadlockWatchdog(
        const DDeadlockWatchdog&
    ) D_DELETE;
    DDeadlockWatchdog& operator=(
        const DDeadlockWatchdog&
    ) D_DELETE;

    /**
     * @brief Sets the deadline. Set it before arm: a change while armed waits
     *        for the next arming.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout.
     */
    template<typename Rep,
             typename Period>
    void set_timeout(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        m_timeout = std::chrono::duration_cast<duration_type>(_timeout);

        m_report.configured_timeout = m_timeout;

        return;
    }

    /**
     * @brief Sets the description, readable by people, of the events this
     *        watchdog records.
     *
     * @warning Allocates.
     *
     * @param[in] _description  the description.
     */
    void set_description(
        std::string _description
    )
    {
        m_description = std::move(_description);

        return;
    }

    /**
     * @brief Sets what runs, on the watching thread, when the watchdog
     *        fires.
     *
     * @warning Allocates.
     *
     * @param[in] _callback  the callback.
     */
    void set_on_fire(
        on_fire_callback _callback
    )
    {
        m_on_fire = std::move(_callback);

        return;
    }

    /**
     * @brief Sets whether firing calls std::abort; by default it does not, so
     *        the test fails gracefully.
     *
     * @param[in] _fatal  whether it aborts.
     */
    void set_fatal_on_fire(
        bool _fatal
    ) D_NOEXCEPT
    {
        m_fatal_on_fire = _fatal;

        return;
    }

    /**
     * @brief Starts the watchdog: a watching thread that fires after the
     *        timeout unless disarm comes first. It does nothing when already
     *        armed.
     */
    void arm()
    {
        // already armed
        if (m_armed.load())
        {
            return;
        }

        m_disarmed.store(false);
        m_armed.store(true);

        m_watcher = std::thread(&DDeadlockWatchdog::m_watcher_loop,
                                this);

        return;
    }

    /**
     * @brief Cancels the watchdog: a watching thread still waiting wakes and
     *        leaves without firing. It joins the thread before returning.
     */
    void disarm()
    {
        // not armed
        if (!m_armed.load())
        {
            return;
        }

        // disarmed under the lock, and the watcher woken
        {
            std::unique_lock<std::mutex> lock(m_mutex);

            m_disarmed.store(true);

            m_cv.notify_all();
        }

        // the watcher is there to join
        if (m_watcher.joinable())
        {
            m_watcher.join();
        }

        m_armed.store(false);

        return;
    }

    /**
     * @brief Says whether the watchdog is counting down.
     *
     * @return `true` when it is.
     */
    bool armed() const D_NOEXCEPT
    {
        return m_armed.load();
    }

    /**
     * @brief Says whether the watchdog has fired since it was made, or since
     *        reset; safe from any thread, while armed too.
     *
     * @return `true` when it has; once it is, the report the firing wrote
     *         may be read on the calling thread.
     */
    bool fired() const D_NOEXCEPT
    {
        return m_fired.load(std::memory_order_acquire);
    }

    /**
     * @brief Says whether the watchdog has asked the system under test to
     *        stop; threads under test should poll it and leave of their own
     *        accord.
     *
     * @return `true` when it has.
     */
    bool stop_requested() const D_NOEXCEPT
    {
        return m_stop_requested.load();
    }

    /**
     * @brief Gives the report gathered; safe after disarm, and, while
     *        armed, once fired is `true`: the watcher writes nothing after
     *        it fires.
     *
     * @return the report.
     */
    const DDeadlockReport& report() const D_NOEXCEPT
    {
        return m_report;
    }

    /**
     * @brief Clears the report and the stop flag. It does nothing while
     *        armed.
     */
    void reset()
    {
        // still armed
        if (m_armed.load())
        {
            return;
        }

        m_report                    = DDeadlockReport();
        m_report.configured_timeout = m_timeout;

        m_stop_requested.store(false);
        m_fired.store(false);

        return;
    }

private:
    /**
     * @brief Runs on the watching thread: waits until disarmed or until the
     *        timeout; on the timeout it records a firing, raises the stop
     *        flag, calls the callback and, when fatal, aborts.
     *
     * @warning Allocates.
     *
     * The lock is let go before the callback, so a callback that disarms or
     * queries the watchdog does not deadlock.
     */
    void m_watcher_loop()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        const bool                   disarmed_in_time =
            m_cv.wait_for(lock,
                          m_timeout,
                          [this]()
                          {
                              return m_disarmed.load();
                          });
        DDeadlockEvent               event{};

        // disarmed in time: leave quietly
        if (disarmed_in_time)
        {
            return;
        }

        event.kind        = DDeadlockEventKind::timeout;
        event.description = m_description.empty()
                                ? std::string("watchdog timeout")
                                : m_description;
        event.when        = std::chrono::steady_clock::now();

        m_report.events.push_back(std::move(event));
        m_report.timeout_count += 1;
        m_report.fired          = true;

        // the report is written: fired publishes it to other threads
        m_fired.store(true,
                      std::memory_order_release);
        m_stop_requested.store(true);

        lock.unlock();

        // the callback, when there is one
        if (m_on_fire)
        {
            m_on_fire();
        }

        // a fatal watchdog aborts
        if (m_fatal_on_fire)
        {
            std::abort();
        }

        return;
    }

    duration_type     m_timeout;         // the deadline
    std::string       m_description;     // what its events say
    on_fire_callback  m_on_fire;         // what runs when it fires
    bool              m_fatal_on_fire;   // whether firing aborts
    std::atomic<bool> m_armed;           // whether it counts down
    std::atomic<bool> m_disarmed;        // raised to stop the count
    std::atomic<bool> m_stop_requested;  // raised when it fired
    std::atomic<bool> m_fired;           // raised once the report is written
    std::mutex        m_mutex;           // guards the wait
    DPortableCondvar<DExclusiveLockPolicy> m_cv;  // the watcher waits here
    DDeadlockReport   m_report;          // what it found
    std::thread       m_watcher;         // the watching thread
};


//==============================================================================
// 3.  THE LOCK ORDER TRACKER
//==============================================================================

// DLockOrderTracker
//   class: records the order each thread takes its locks in, and finds the
// cycles in the graph of that order across threads. When a thread takes lock
// A and then lock B (still holding A), an edge A -> B joins the graph; when
// the edge back, B -> A, is there too (added by another thread), a possible
// AB-BA deadlock is reported.
//
//     DLockOrderTracker tracker;
//     // ... in each thread, around each lock taken:
//     tracker.on_acquire(thread_id, lock_id_a);
//     // ... the critical section ...
//     tracker.on_acquire(thread_id, lock_id_b);
//     // ... the critical section ...
//     tracker.on_release(thread_id, lock_id_b);
//     tracker.on_release(thread_id, lock_id_a);
//
//     auto report = tracker.analyze();
//     if (!report.ok()) { /* a deadlock is possible */ }
class DLockOrderTracker
{
public:
    using lock_id_type   = std::size_t;
    using thread_id_type = std::size_t;

    /**
     * @brief Makes a tracker with nothing recorded.
     */
    DLockOrderTracker()
        : m_mutex(),
          m_thread_stacks(),
          m_edges(),
          m_report()
    {}

    DLockOrderTracker(
        const DLockOrderTracker&
    ) D_DELETE;
    DLockOrderTracker& operator=(
        const DLockOrderTracker&
    ) D_DELETE;

    /**
     * @brief Records that `_thread` took `_lock`: an edge from each lock it
     *        holds to `_lock` and, where the edge back is there already, a
     *        cycle at once.
     *
     * @warning Allocates.
     *
     * @param[in] _thread  the thread.
     * @param[in] _lock    the lock.
     */
    void on_acquire(
        thread_id_type _thread,
        lock_id_type   _lock
    )
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        DThreadStack* const         stack = m_ensure_stack_unlocked(_thread);

        // each lock it holds, an edge to this one
        for (std::size_t i = 0; i < stack->held.size(); ++i)
        {
            const lock_id_type held = stack->held[i];

            m_add_edge_unlocked(held,
                                _lock);

            // the edge back is there: a cycle at once
            if (m_has_edge_unlocked(_lock,
                                    held))
            {
                m_record_cycle_unlocked("AB-BA cycle: edge in both directions",
                                        _thread,
                                        held,
                                        _lock);
            }
        }

        stack->held.push_back(_lock);

        return;
    }

    /**
     * @brief Records that `_thread` let go of `_lock`, taking it from the
     *        locks the thread holds. No edge is taken away: the graph only
     *        grows.
     *
     * @param[in] _thread  the thread.
     * @param[in] _lock    the lock.
     */
    void on_release(
        thread_id_type _thread,
        lock_id_type   _lock
    )
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        DThreadStack* const         stack = m_find_stack_unlocked(_thread);

        // the thread took nothing
        if (stack == nullptr)
        {
            return;
        }

        // the lock, from the most recent back
        for (std::size_t i = stack->held.size(); i > 0; --i)
        {
            // found: taken away
            if (stack->held[i - 1] == _lock)
            {
                stack->held.erase(stack->held.begin() +
                                  static_cast<std::ptrdiff_t>(i - 1));

                break;
            }
        }

        return;
    }

    /**
     * @brief Searches the whole graph for cycles, and reports. Cycles that
     *        on_acquire found stay; this finds longer ones too.
     *
     * @warning Allocates.
     *
     * @return the report, updated.
     */
    DDeadlockReport analyze()
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        std::vector<lock_id_type>   nodes{};

        // each lock an edge touches, once
        for (std::size_t i = 0; i < m_edges.size(); ++i)
        {
            m_push_unique_unlocked(nodes,
                                   m_edges[i].from);
            m_push_unique_unlocked(nodes,
                                   m_edges[i].to);
        }

        // each node's colour in the search: 0 white, 1 grey (on the path),
        // 2 black (done)
        std::vector<int> color(nodes.size(),
                               0);

        // a search from each node not yet reached
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            std::vector<lock_id_type> path{};

            // reached already, or no cycle from it
            if ( (color[i] != 0) ||
                 (!m_dfs_cycle_unlocked(i,
                                        nodes,
                                        color,
                                        path)) )
            {
                continue;
            }

            m_record_cycle_unlocked("graph cycle detected during analysis",
                                    0,
                                    path.empty() ? 0 : path.front(),
                                    path.empty() ? 0 : path.back());
        }

        return m_report;
    }

    /**
     * @brief Gives the latest report, without analysing again.
     *
     * @return the report.
     */
    const DDeadlockReport& report() const D_NOEXCEPT
    {
        return m_report;
    }

    /**
     * @brief Gives how many distinct edges of order were recorded.
     *
     * @return the count.
     */
    std::size_t edge_count() const
    {
        std::lock_guard<std::mutex> guard(m_mutex);

        return m_edges.size();
    }

    /**
     * @brief Clears every edge, every thread's locks and the report.
     */
    void reset()
    {
        std::lock_guard<std::mutex> guard(m_mutex);

        m_thread_stacks.clear();
        m_edges.clear();

        m_report = DDeadlockReport();

        return;
    }

private:
    // DThreadStack
    //   struct: the locks one thread holds, in the order it took them.
    struct DThreadStack
    {
        thread_id_type            id;    // the thread
        std::vector<lock_id_type> held;  // its locks
    };

    // DEdge
    //   struct: one edge of order: a lock taken while holding another.
    struct DEdge
    {
        lock_id_type from;  // the lock held
        lock_id_type to;    // the lock taken
    };

    // the helpers below run with m_mutex held by the caller

    /**
     * @brief Gives `_thread`'s stack of locks.
     *
     * @param[in] _thread  the thread.
     * @return the stack; null when the thread has none.
     */
    DThreadStack* m_find_stack_unlocked(
        thread_id_type _thread
    )
    {
        // each thread's stack
        for (std::size_t i = 0; i < m_thread_stacks.size(); ++i)
        {
            if (m_thread_stacks[i].id == _thread)
            {
                return &m_thread_stacks[i];
            }
        }

        return nullptr;
    }

    /**
     * @brief Gives `_thread`'s stack of locks, making an empty one when it
     *        has none.
     *
     * @warning Allocates.
     *
     * @param[in] _thread  the thread.
     * @return the stack.
     */
    DThreadStack* m_ensure_stack_unlocked(
        thread_id_type _thread
    )
    {
        DThreadStack* const existing = m_find_stack_unlocked(_thread);
        DThreadStack        fresh{};

        // it has one
        if (existing != nullptr)
        {
            return existing;
        }

        fresh.id = _thread;

        m_thread_stacks.push_back(std::move(fresh));

        return &m_thread_stacks.back();
    }

    /**
     * @brief Says whether the edge `_from` -> `_to` was recorded.
     *
     * @param[in] _from  the lock held.
     * @param[in] _to    the lock taken.
     * @return `true` when it was.
     */
    bool m_has_edge_unlocked(
        lock_id_type _from,
        lock_id_type _to
    ) const
    {
        // each edge
        for (std::size_t i = 0; i < m_edges.size(); ++i)
        {
            if ( (m_edges[i].from == _from) &&
                 (m_edges[i].to == _to) )
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Records the edge `_from` -> `_to`, once.
     *
     * @warning Allocates.
     *
     * @param[in] _from  the lock held.
     * @param[in] _to    the lock taken.
     */
    void m_add_edge_unlocked(
        lock_id_type _from,
        lock_id_type _to
    )
    {
        DEdge edge{};

        // recorded already
        if (m_has_edge_unlocked(_from,
                                _to))
        {
            return;
        }

        edge.from = _from;
        edge.to   = _to;

        m_edges.push_back(edge);

        return;
    }

    /**
     * @brief Records a cycle in the report.
     *
     * @warning Allocates.
     *
     * @param[in] _description  what to say of it.
     * @param[in] _thread       the thread that closed it, or 0.
     * @param[in] _lock_a       a lock in it.
     * @param[in] _lock_b       another.
     */
    void m_record_cycle_unlocked(
        const char*    _description,
        thread_id_type _thread,
        lock_id_type   _lock_a,
        lock_id_type   _lock_b
    )
    {
        DDeadlockEvent event{};

        event.kind        = DDeadlockEventKind::cycle;
        event.description = std::string(_description);
        event.when        = std::chrono::steady_clock::now();
        event.thread_id   = _thread;
        event.lock_id_a   = _lock_a;
        event.lock_id_b   = _lock_b;

        m_report.events.push_back(std::move(event));
        m_report.cycle_count += 1;
        m_report.fired        = true;

        return;
    }

    /**
     * @brief Adds `_id` to `_nodes`, once.
     *
     * @warning Allocates.
     *
     * @param[in,out] _nodes  the nodes.
     * @param[in]     _id     the lock.
     */
    static
    void m_push_unique_unlocked(
        std::vector<lock_id_type>& _nodes,
        lock_id_type               _id
    )
    {
        // there already
        for (std::size_t i = 0; i < _nodes.size(); ++i)
        {
            if (_nodes[i] == _id)
            {
                return;
            }
        }

        _nodes.push_back(_id);

        return;
    }

    /**
     * @brief Gives `_id`'s place in `_nodes`.
     *
     * @param[in] _nodes  the nodes.
     * @param[in] _id     the lock.
     * @return its place; the count of nodes when it is not there.
     */
    static
    std::size_t m_index_of_unlocked(
        const std::vector<lock_id_type>& _nodes,
        lock_id_type                     _id
    )
    {
        // each node
        for (std::size_t i = 0; i < _nodes.size(); ++i)
        {
            if (_nodes[i] == _id)
            {
                return i;
            }
        }

        return _nodes.size();
    }

    /**
     * @brief Searches depth first from node `_node_index` for a cycle.
     *
     * @warning Allocates.
     *
     * @param[in]     _node_index  where to search from.
     * @param[in]     _nodes       the nodes.
     * @param[in,out] _color       each node's colour: 0 white, 1 grey, 2
     *                             black.
     * @param[in,out] _path        the path so far; on a cycle, it ends with
     *                             the node that closes it.
     * @return `true` when a cycle was found.
     */
    bool m_dfs_cycle_unlocked(
        std::size_t                      _node_index,
        const std::vector<lock_id_type>& _nodes,
        std::vector<int>&                _color,
        std::vector<lock_id_type>&       _path
    )
    {
        const lock_id_type from = _nodes[_node_index];

        _color[_node_index] = 1;
        _path.push_back(from);

        // each edge out of the node
        for (std::size_t i = 0; i < m_edges.size(); ++i)
        {
            // not out of this node
            if (m_edges[i].from != from)
            {
                continue;
            }

            const std::size_t to_index = m_index_of_unlocked(_nodes,
                                                             m_edges[i].to);

            // an edge back to a grey node: a cycle
            if ( (to_index < _nodes.size()) &&
                 (_color[to_index] == 1) )
            {
                _path.push_back(_nodes[to_index]);

                return true;
            }

            // a white node: search on from it
            if ( (to_index < _nodes.size()) &&
                 (_color[to_index] == 0) &&
                 (m_dfs_cycle_unlocked(to_index,
                                       _nodes,
                                       _color,
                                       _path)) )
            {
                return true;
            }
        }

        _color[_node_index] = 2;
        _path.pop_back();

        return false;
    }

    mutable std::mutex        m_mutex;          // guards the rest
    std::vector<DThreadStack> m_thread_stacks;  // each thread's locks
    std::vector<DEdge>        m_edges;          // the graph of order
    DDeadlockReport           m_report;         // what was found
};


//==============================================================================
// 4.  THE SCOPED WATCHDOG
//==============================================================================

// DScopedDeadlockWatchdog
//   class: arms a DDeadlockWatchdog when made and disarms it when destroyed
// (RAII), to guard a critical region:
//
//     {
//         DScopedDeadlockWatchdog guard(wd, std::chrono::seconds(2));
//         // ... what must finish in 2 s ...
//     }  // wd disarmed
class DScopedDeadlockWatchdog
{
public:
    /**
     * @brief Sets `_wd`'s timeout and arms it.
     *
     * @tparam        Rep       the duration's representation.
     * @tparam        Period    its period.
     * @param[in,out] _wd       the watchdog; it must outlive the guard.
     * @param[in]     _timeout  the timeout.
     */
    template<typename Rep,
             typename Period>
    DScopedDeadlockWatchdog(
        DDeadlockWatchdog&                        _wd,
        const std::chrono::duration<Rep, Period>& _timeout
    )
        : m_wd(_wd)
    {
        m_wd.set_timeout(_timeout);
        m_wd.arm();

        return;
    }

    /**
     * @brief Disarms the watchdog.
     */
    ~DScopedDeadlockWatchdog()
    {
        m_wd.disarm();

        return;
    }

    DScopedDeadlockWatchdog(
        const DScopedDeadlockWatchdog&
    ) D_DELETE;
    DScopedDeadlockWatchdog& operator=(
        const DScopedDeadlockWatchdog&
    ) D_DELETE;

private:
    DDeadlockWatchdog& m_wd;  // the watchdog it arms
};


//==============================================================================
// 5.  THE FACTORY
//==============================================================================

/**
 * @brief Makes a DDeadlockWatchdog with its timeout and description set, not
 *        yet armed.
 *
 * @warning Allocates.
 *
 * @tparam    Rep           the duration's representation.
 * @tparam    Period        its period.
 * @param[in] _timeout      the timeout.
 * @param[in] _description  the description; none by default.
 * @return the watchdog, owned.
 *
 * It gives an owning pointer: a watchdog owns a thread, a mutex and a
 * condition variable, so it can be neither copied nor moved, and a factory
 * that gave one by value could never compile.
 */
template<typename Rep,
         typename Period>
D_INLINE
std::unique_ptr<DDeadlockWatchdog>
make_deadlock_watchdog(
    const std::chrono::duration<Rep, Period>& _timeout,
    std::string                               _description = std::string()
)
{
    std::unique_ptr<DDeadlockWatchdog> wd(new DDeadlockWatchdog());

    wd->set_timeout(_timeout);
    wd->set_description(std::move(_description));

    return wd;
}


#else  // !D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 6.  BELOW C++11
//==============================================================================
//   degenerate stubs, on one thread: the watchdog never fires, and the
// tracker does nothing.

// DDeadlockEventKind
//   enum: what kind of deadlock event was recorded.
enum DDeadlockEventKind
{
    DEADLOCK_EVENT_TIMEOUT       = 0,  // a watchdog fired
    DEADLOCK_EVENT_CYCLE         = 1,  // a cycle was found
    DEADLOCK_EVENT_ABANDONED     = 2,  // a join timed out
    DEADLOCK_EVENT_USER_REPORTED = 3   // the caller reported it
};

// DDeadlockEvent
//   struct: one occurrence to do with a deadlock, recorded.
struct DDeadlockEvent
{
    /**
     * @brief Makes an event the caller reported, of no thread or lock.
     */
    DDeadlockEvent()
        : kind(DEADLOCK_EVENT_USER_REPORTED),
          description(""),
          thread_id(0),
          lock_id_a(0),
          lock_id_b(0)
    {}

    DDeadlockEventKind kind;         // what it was
    const char*        description;  // what was said
    std::size_t        thread_id;    // the thread's id
    std::size_t        lock_id_a;    // a lock's id
    std::size_t        lock_id_b;    // the other's
};

// DDeadlockReport
//   struct: what was found: nothing, below C++11.
struct DDeadlockReport
{
    /**
     * @brief Makes a report of nothing found.
     */
    DDeadlockReport()
        : fired(false),
          timeout_count(0),
          cycle_count(0)
    {}

    /**
     * @brief Says whether no deadlock was found.
     *
     * @return `true` when none was.
     */
    bool ok() const
    {
        return !fired;
    }

    /**
     * @brief Turns the report into a DBasicTest.
     *
     * @param[in] _kind  the test's kind; 0 by default.
     * @param[in] _name  its name; "deadlock_test" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _kind = 0,
        const char* _name = "deadlock_test"
    ) const
    {
        DBasicTest test(_kind,
                        ok());

        test.metadata().set("name",
                            _name);

        return test;
    }

    bool        fired;          // whether any was found
    std::size_t timeout_count;  // the timeouts
    std::size_t cycle_count;    // the cycles
};

// DDeadlockWatchdog
//   class: the watchdog, which never fires on one thread.
class DDeadlockWatchdog
{
public:
    /**
     * @brief Makes a watchdog.
     */
    DDeadlockWatchdog()
        : m_report()
    {}

    /**
     * @brief Does nothing.
     */
    void arm()
    {
        return;
    }

    /**
     * @brief Does nothing.
     */
    void disarm()
    {
        return;
    }

    /**
     * @brief Says it never fired.
     *
     * @return `false`.
     */
    bool fired() const
    {
        return false;
    }

    /**
     * @brief Says it never asked for a stop.
     *
     * @return `false`.
     */
    bool stop_requested() const
    {
        return false;
    }

    /**
     * @brief Gives the empty report.
     *
     * @return the report.
     */
    const DDeadlockReport& report() const
    {
        return m_report;
    }

private:
    DDeadlockReport m_report;  // always empty
};

// DLockOrderTracker
//   class: the tracker, which records nothing on one thread.
class DLockOrderTracker
{
public:
    typedef std::size_t lock_id_type;
    typedef std::size_t thread_id_type;

    /**
     * @brief Makes a tracker.
     */
    DLockOrderTracker()
        : m_report()
    {}

    /**
     * @brief Does nothing.
     */
    void on_acquire(
        thread_id_type,
        lock_id_type
    )
    {
        return;
    }

    /**
     * @brief Does nothing.
     */
    void on_release(
        thread_id_type,
        lock_id_type
    )
    {
        return;
    }

    /**
     * @brief Gives the empty report.
     *
     * @return the report.
     */
    DDeadlockReport analyze()
    {
        return m_report;
    }

    /**
     * @brief Gives the empty report.
     *
     * @return the report.
     */
    const DDeadlockReport& report() const
    {
        return m_report;
    }

private:
    DDeadlockReport m_report;  // always empty
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_SYNC_TEST_DEADLOCK_HPP
