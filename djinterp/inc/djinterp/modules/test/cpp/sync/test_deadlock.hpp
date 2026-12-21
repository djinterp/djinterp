/*******************************************************************************
* djinterp [test.sync]                                         test_deadlock.hpp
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
*   THE C BENEATH. The watchdog and the tracker are the C's
* (c/sync/test_deadlock.h): its watching thread, its graph of order and its
* searches. The C++ adds what C cannot say: a std::function to call on firing,
* descriptions of any length, reports of std::string, std::vector and
* std::chrono, and exceptions where the C returns false (std::system_error
* when a thread or a mutex could not be had, std::bad_alloc when memory could
* not). So code that uses them links djinterp_c_test_sync.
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
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_deadlock.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.21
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
    #include <atomic>        // std::atomic
    #include <chrono>        // std::chrono::steady_clock
    #include <exception>     // std::terminate
    #include <functional>    // std::function
    #include <memory>        // std::unique_ptr
    #include <mutex>         // std::mutex, std::lock_guard
    #include <new>           // std::bad_alloc
    #include <system_error>  // std::system_error
    #include <utility>       // std::move
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"       // framework root
#include "../../../../c/util/timer/timer.h"  // d_clock_ns
#include "../../c/sync/test_deadlock.h"      // the C watchdog and tracker
#include "../test_common.hpp"                // DTestTypeId
#include "../test_object.hpp"                // DBasicTest


NS_DJINTERP
NS_TEST

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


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
        return ( (!fired)              &&
                 (timeout_count == 0)  &&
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

NS_INTERNAL

    /**
     * @brief Gives a moment of d_clock_ns on the steady clock: now, less how
     *        long ago it was, as the two clocks need not share an epoch.
     *
     * @param[in] _when_ns  the moment, on d_clock_ns.
     * @return the moment, on std::chrono::steady_clock.
     */
    D_INLINE
    std::chrono::steady_clock::time_point
    deadlock_when(
        uint64_t _when_ns
    )
    {
        const uint64_t now = d_clock_ns();
        const uint64_t age = (now > _when_ns) ? (now - _when_ns)
                                              : 0u;

        return ( std::chrono::steady_clock::now() -
                 std::chrono::duration_cast<
                     std::chrono::steady_clock::duration>(
                         std::chrono::nanoseconds(age)) );
    }

    /**
     * @brief Gives a C event as a C++ one.
     *
     * @warning Allocates.
     *
     * @param[in] _event  the C event.
     * @return the event.
     */
    D_INLINE
    DDeadlockEvent
    deadlock_event(
        const struct dj_test_deadlock_event& _event
    )
    {
        DDeadlockEvent event{};

        event.kind        = static_cast<DDeadlockEventKind>(_event.kind);
        event.description = std::string(_event.note);
        event.when        = deadlock_when(_event.when_ns);
        event.thread_id   = _event.thread_id;
        event.lock_id_a   = _event.lock_a;
        event.lock_id_b   = _event.lock_b;

        return event;
    }

    /**
     * @brief Throws what std::mutex and std::thread throw when the system
     *        cannot give one.
     */
    [[noreturn]] D_INLINE
    void
    deadlock_no_resource()
    {
        throw std::system_error(
            std::make_error_code(std::errc::resource_unavailable_try_again));
    }

NS_END  // internal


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
     *
     * @throw std::system_error when its mutex or gate could not be had.
     */
    DDeadlockWatchdog()
        : m_timeout(std::chrono::seconds(30)),
          m_description(),
          m_fire_description(),
          m_on_fire(),
          m_fatal_on_fire(false),
          m_watchdog(),
          m_report(),
          m_published()
    {
        m_published.store(false);
        m_report.configured_timeout = m_timeout;

        // its mutex or its gate could not be made
        if (!d_test_watchdog_init(&m_watchdog))
        {
            internal::deadlock_no_resource();
        }

        m_watchdog.on_fire         = &DDeadlockWatchdog::m_fired_c;
        m_watchdog.on_fire_context = this;

        return;
    }

    /**
     * @brief Disarms the watchdog, when armed, joins its thread, and gives
     *        back what the C holds.
     */
    ~DDeadlockWatchdog()
    {
        d_test_watchdog_destroy(&m_watchdog);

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
     *        watchdog records; it takes effect at the next arming.
     *
     * @warning Allocates.
     *
     * @param[in] _description  the description, of any length.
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
     *        fires; an exception it throws ends the program, as one leaving
     *        a std::thread does.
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
     * @brief Sets whether firing calls std::abort, after the callback; by
     *        default it does not, so the test fails gracefully; it takes
     *        effect at the next arming.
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
     * @brief Starts the watchdog: the C's watching thread, which fires after
     *        the timeout unless disarm comes first. It does nothing when
     *        already armed.
     *
     * @warning Allocates.
     *
     * @throw std::system_error when the thread could not be had.
     */
    void arm()
    {
        const duration_type::rep count = m_timeout.count();

        // already armed
        if (armed())
        {
            return;
        }

        m_fire_description         = m_description;
        m_watchdog.timeout_ns      = (count > 0) ? static_cast<uint64_t>(count)
                                                 : 0u;
        m_watchdog.fatal_on_fire   = m_fatal_on_fire;
        d_test_watchdog_set_description(&m_watchdog,
                                        m_description.c_str());

        // the thread could not be had
        if (!d_test_watchdog_arm(&m_watchdog))
        {
            internal::deadlock_no_resource();
        }

        return;
    }

    /**
     * @brief Cancels the watchdog: a watching thread still waiting wakes and
     *        leaves without firing. It joins the thread before returning.
     */
    void disarm()
    {
        d_test_watchdog_disarm(&m_watchdog);

        return;
    }

    /**
     * @brief Says whether the watchdog is counting down.
     *
     * @return `true` when it is.
     */
    bool armed() const D_NOEXCEPT
    {
        return d_test_watchdog_armed(&m_watchdog);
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
        return m_published.load(std::memory_order_acquire);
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
        return d_test_watchdog_stop_requested(&m_watchdog);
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
        if (armed())
        {
            return;
        }

        d_test_watchdog_reset(&m_watchdog);
        m_report                    = DDeadlockReport();
        m_report.configured_timeout = m_timeout;
        m_published.store(false);

        return;
    }

private:
    /**
     * @brief Runs on the C's watching thread when it fires, after it counted
     *        the timeout and raised the stop flag: records the firing in the
     *        C++ report with the whole description, publishes it, and calls
     *        the callback; the C aborts after, when fatal.
     *
     * @warning Allocates.
     *
     * @param[in] _context  the watchdog.
     */
    static void m_fired_c(
        void* _context
    )
    {
        DDeadlockWatchdog* const self =
            static_cast<DDeadlockWatchdog*>(_context);

        // nothing may leave through the C's frames
        try
        {
            DDeadlockEvent event{};

            event.kind        = DDeadlockEventKind::timeout;
            event.description = self->m_fire_description.empty()
                                    ? std::string("watchdog timeout")
                                    : self->m_fire_description;
            event.when        = std::chrono::steady_clock::now();
            self->m_report.events.push_back(std::move(event));
            self->m_report.timeout_count += 1;
            self->m_report.fired          = true;

            // the report is written: fired publishes it to other threads
            self->m_published.store(true,
                                    std::memory_order_release);

            // the callback, when there is one
            if (self->m_on_fire)
            {
                self->m_on_fire();
            }
        }
        catch (...)
        {
            std::terminate();
        }

        return;
    }

    duration_type           m_timeout;           // the deadline
    std::string             m_description;       // what its events say
    std::string             m_fire_description;  // said at the last arming
    on_fire_callback        m_on_fire;           // what runs when it fires
    bool                    m_fatal_on_fire;     // whether firing aborts
    struct dj_test_watchdog m_watchdog;          // the C beneath
    DDeadlockReport         m_report;            // what it found
    std::atomic<bool>       m_published;         // the report is written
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
     *
     * @throw std::system_error when the C's mutex could not be had.
     */
    DLockOrderTracker()
        : m_mutex(),
          m_tracker(),
          m_report()
    {
        // its mutex could not be made
        if (!d_test_lock_tracker_init(&m_tracker))
        {
            internal::deadlock_no_resource();
        }

        return;
    }

    /**
     * @brief Gives back what the C holds; no thread may be reporting.
     */
    ~DLockOrderTracker()
    {
        d_test_lock_tracker_destroy(&m_tracker);

        return;
    }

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
     * @throw std::bad_alloc when memory could not be had; the tracker then
     *        misses this lock.
     */
    void on_acquire(
        thread_id_type _thread,
        lock_id_type   _lock
    )
    {
        std::lock_guard<std::mutex> guard(m_mutex);

        // memory could not be had
        if (!d_test_lock_tracker_on_acquire(&m_tracker,
                                            _thread,
                                            _lock))
        {
            throw std::bad_alloc();
        }

        m_sync_unlocked();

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

        d_test_lock_tracker_on_release(&m_tracker,
                                       _thread,
                                       _lock);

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

        (void)d_test_lock_tracker_analyze(&m_tracker);
        m_sync_unlocked();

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

        return d_test_lock_tracker_edge_count(&m_tracker);
    }

    /**
     * @brief Clears every edge, every thread's locks and the report.
     */
    void reset()
    {
        std::lock_guard<std::mutex> guard(m_mutex);

        d_test_lock_tracker_reset(&m_tracker);
        m_report = DDeadlockReport();

        return;
    }

private:
    /**
     * @brief Brings the C++ report up to the C's: the events it lacks, and
     *        the counts; m_mutex is held, so no C call runs meanwhile.
     *
     * @warning Allocates.
     */
    void m_sync_unlocked()
    {
        const struct dj_test_deadlock_report* const found =
            d_test_lock_tracker_report(&m_tracker);

        // each event the C++ report lacks
        for (std::size_t i = m_report.events.size();
             i < found->event_count;
             ++i)
        {
            m_report.events.push_back(
                internal::deadlock_event(found->events[i]));
        }

        m_report.fired         = found->fired;
        m_report.timeout_count = found->timeout_count;
        m_report.cycle_count   = found->cycle_count;

        return;
    }

    mutable std::mutex                  m_mutex;    // each C call runs in it
    mutable struct dj_test_lock_tracker m_tracker;  // the C beneath
    DDeadlockReport                     m_report;   // the C's, in C++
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
