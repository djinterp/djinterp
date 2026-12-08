/*******************************************************************************
* djinterp [cpp][test]                                        test_invariant.hpp
*
* Watching invariants under concurrency, for DTest's threads.
*   An invariant is a predicate that should hold at every instant of a
* program's run that can be seen. This module makes a thread in the
* background that polls the predicate at a rate one sets, and counts the
* violations.
*
*   It gives two models that complement each other. A polled invariant: a
* thread in the background evaluates a predicate the caller gives, at a fixed
* pace, and records each false result with its time; best for an invariant
* that may be false for a moment and come true again. A guard: a narrower
* form for "the value never falls" or "the value stays in its bounds", very
* common assertions about atomic counters, sequence numbers and version
* stamps; it has no thread in the background, and wraps the value's access.
*
*   The monitor runs beside the system under test for the test's length:
* start makes the watching thread, and stop joins it; the report it gathered
* then turns into a DBasicTest for the test tree.
*
*   It needs C++11.
*
* HOW TO USE
* ----------
*   Give a DInvariantMonitor a predicate and a poll interval, run the code under
* test, and read its report; DMonotonicGuard and DBoundedGuard check common
* invariants at each step.
*
* OPTIONS
* -------
*   The predicate, the poll interval, a detail provider and the most violations
* recorded, each set on the monitor.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_invariant.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE POLLING MONITOR
    -------------------
3.  THE MONOTONIC GUARD
    -------------------
4.  THE BOUNDED GUARD
    -----------------
5.  THE SCOPE
    ---------
6.  THE FACTORY
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_INVARIANT_HPP
#define DJINTERP_TEST_SYNC_TEST_INVARIANT_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the closed_interval.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <atomic>      // std::atomic, std::memory_order_acquire
    #include <chrono>      // std::chrono::milliseconds
    #include <functional>  // std::function
    #include <mutex>       // std::mutex, std::lock_guard
    #include <thread>      // std::thread, std::this_thread::sleep_for
    #include <vector>      // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../../../cpp/sync/atomic.hpp"  // DAtomicSize
#include "../test_common.hpp"               // DTestTypeId
#include "../test_object.hpp"               // DBasicTest
#include "./test_thread.hpp"                // DTestThread
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TEST


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// the foundation's counter this module counts with, named in this namespace
using djinterp::DAtomicSize;


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// DInvariantViolation
//   struct: one failure of an invariant, recorded.
struct DInvariantViolation
{
    using time_point = DTestThread::time_point;

    /**
     * @brief Makes an empty violation.
     */
    DInvariantViolation()
        : observed_at(),
          detail()
    {}

    /**
     * @brief Makes a violation seen at `_at`.
     *
     * @warning Allocates.
     *
     * @param[in] _at      when it was seen.
     * @param[in] _detail  what the detail provider said of it.
     */
    DInvariantViolation(
        time_point  _at,
        std::string _detail
    )
        : observed_at(_at),
          detail(static_cast<std::string&&>(_detail))
    {}

    time_point  observed_at;  // when it was seen
    std::string detail;       // what was said of it
};

// DInvariantReport
//   struct: what a run of monitoring gathered.
struct DInvariantReport
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of no checks.
     */
    DInvariantReport()
        : checks_performed(0),
          violation_count(0),
          violations()
    {}

    /**
     * @brief Says whether the invariant never failed.
     *
     * @return `true` when it never did.
     */
    bool success() const D_NOEXCEPT
    {
        return (violation_count == 0);
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "invariant" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "invariant"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "invariant held throughout monitored "
                                     "period"
                                   : "invariant violation(s) observed");

        return test;
    }

    size_type                        checks_performed;  // the checks made
    size_type                        violation_count;   // those that failed
    std::vector<DInvariantViolation> violations;        // the first of them,
                                                        // recorded
};


//==============================================================================
// 2.  THE POLLING MONITOR
//==============================================================================

// DInvariantMonitor
//   class: makes a thread in the background that polls a predicate at a
// fixed pace, and records each false result. Stop the monitor yourself; the
// report is there afterwards.
//
//     DThreadsafeArray<int, ...> arr;
//     DInvariantMonitor mon([&arr]() {
//         auto snap = arr.snapshot();
//         // the size never passes the capacity
//         return snap.size() <= snap.capacity();
//     });
//     mon.set_poll_interval(std::chrono::microseconds(100));
//
//     mon.start();
//     // ... run the workload ...
//     mon.stop();
//
//     if (!mon.report().success()) { /* fail the test */ }
class DInvariantMonitor
{
public:
    using clock_type    = DTestThread::clock_type;
    using time_point    = DTestThread::time_point;
    using duration_type = DTestThread::duration_type;
    using predicate_fn  = std::function<bool()>;
    using detail_fn     = std::function<std::string()>;

    /**
     * @brief Makes a monitor with no predicate, polling each millisecond and
     *        recording 64 violations at most.
     */
    DInvariantMonitor()
        : m_predicate(),
          m_detail(),
          m_poll_interval(std::chrono::milliseconds(1)),
          m_max_violations_recorded(64),
          m_thread(),
          m_stop_flag(false),
          m_running(false),
          m_report(),
          m_report_mutex()
    {}

    /**
     * @brief Makes a monitor of `_predicate`, polling each millisecond and
     *        recording 64 violations at most.
     *
     * @param[in] _predicate  the predicate, moved in.
     */
    explicit
    DInvariantMonitor(
        predicate_fn _predicate
    )
        : m_predicate(static_cast<predicate_fn&&>(_predicate)),
          m_detail(),
          m_poll_interval(std::chrono::milliseconds(1)),
          m_max_violations_recorded(64),
          m_thread(),
          m_stop_flag(false),
          m_running(false),
          m_report(),
          m_report_mutex()
    {}

    DInvariantMonitor(
        const DInvariantMonitor&
    ) = delete;
    DInvariantMonitor& operator=(
        const DInvariantMonitor&
    ) = delete;

    /**
     * @brief Stops the monitor, when it is running.
     */
    ~DInvariantMonitor()
    {
        // still running
        if (m_running.load(std::memory_order_acquire))
        {
            stop();
        }
    }

    /**
     * @brief Sets the predicate each poll evaluates.
     *
     * @warning Allocates.
     *
     * @param[in] _predicate  the predicate, moved in.
     */
    void set_predicate(
        predicate_fn _predicate
    )
    {
        m_predicate = static_cast<predicate_fn&&>(_predicate);

        return;
    }

    /**
     * @brief Sets what, at a violation, gives a line of detail that reads
     *        well for the report.
     *
     * @warning Allocates.
     *
     * @param[in] _detail  the provider, moved in.
     */
    void set_detail_provider(
        detail_fn _detail
    )
    {
        m_detail = static_cast<detail_fn&&>(_detail);

        return;
    }

    /**
     * @brief Sets the pace the predicate is evaluated at: a shorter interval
     *        catches more passing violations but contends more with the
     *        system under test.
     *
     * @tparam    Rep        the duration's representation.
     * @tparam    Period     its period.
     * @param[in] _interval  the interval.
     */
    template<typename Rep,
             typename Period>
    void set_poll_interval(
        const std::chrono::duration<Rep, Period>& _interval
    )
    {
        m_poll_interval = std::chrono::duration_cast<duration_type>(_interval);

        return;
    }

    /**
     * @brief Caps how many violations are recorded in full; the count of
     *        violations itself has no cap.
     *
     * @param[in] _max  the cap.
     */
    void set_max_violations_recorded(
        std::size_t _max
    ) D_NOEXCEPT
    {
        m_max_violations_recorded = _max;

        return;
    }

    /**
     * @brief Makes the monitoring thread, with a fresh report. It does
     *        nothing when already running, or with no predicate.
     */
    void start()
    {
        // already running, or nothing to poll
        if ( (m_running.load(std::memory_order_acquire)) ||
             (!m_predicate) )
        {
            return;
        }

        // the report starts again
        {
            std::lock_guard<std::mutex> lock(m_report_mutex);

            m_report = DInvariantReport();
        }

        m_stop_flag.store(false,
                          std::memory_order_release);
        m_running.store(true,
                        std::memory_order_release);

        m_thread = std::thread([this]()
        {
            this->m_monitor_loop();
        });

        return;
    }

    /**
     * @brief Tells the monitoring thread to stop, and joins it.
     */
    void stop()
    {
        // not running
        if (!m_running.load(std::memory_order_acquire))
        {
            return;
        }

        m_stop_flag.store(true,
                          std::memory_order_release);

        // the thread is there to join
        if (m_thread.joinable())
        {
            m_thread.join();
        }

        m_running.store(false,
                        std::memory_order_release);

        return;
    }

    /**
     * @brief Says whether the monitor is running.
     *
     * @return `true` when it is.
     */
    bool running() const D_NOEXCEPT
    {
        return m_running.load(std::memory_order_acquire);
    }

    /**
     * @brief Evaluates the predicate now, on the calling thread, recording a
     *        violation when it is false.
     *
     * @warning Allocates.
     *
     * @return the predicate's result; `true` with no predicate, and `false`
     *         when it throws.
     */
    bool check_now()
    {
        bool ok = false;

        // nothing to evaluate
        if (!m_predicate)
        {
            return true;
        }

        try
        {
            ok = m_predicate();
        }
        catch (...)
        {
            ok = false;
        }

        m_record_check(ok);

        return ok;
    }

    /**
     * @brief Gives a copy of the report gathered; safe while monitoring.
     *
     * @warning Allocates.
     *
     * @return the report.
     */
    DInvariantReport report() const
    {
        std::lock_guard<std::mutex> lock(m_report_mutex);

        return m_report;
    }

    /**
     * @brief Gives how many violations there were.
     *
     * @return the count.
     */
    std::size_t violation_count() const
    {
        std::lock_guard<std::mutex> lock(m_report_mutex);

        return m_report.violation_count;
    }

    /**
     * @brief Says whether there was no violation.
     *
     * @return `true` when there was none.
     */
    bool success() const
    {
        return (violation_count() == 0);
    }

private:
    /**
     * @brief Polls the predicate until told to stop.
     *
     * @warning Allocates.
     */
    void m_monitor_loop()
    {
        // until the stop
        while (!m_stop_flag.load(std::memory_order_acquire))
        {
            check_now();

            std::this_thread::sleep_for(m_poll_interval);
        }

        return;
    }

    /**
     * @brief Counts a check in the report, under its lock, and records a
     *        violation in full while there is room.
     *
     * @warning Allocates.
     *
     * @param[in] _ok  whether the predicate held.
     */
    void m_record_check(
        bool _ok
    )
    {
        std::lock_guard<std::mutex> lock(m_report_mutex);

        ++m_report.checks_performed;

        // it held
        if (_ok)
        {
            return;
        }

        ++m_report.violation_count;

        // there is room to record it in full
        if (m_report.violations.size() < m_max_violations_recorded)
        {
            std::string detail{};

            // the provider says what it was, if it can
            if (m_detail)
            {
                try
                {
                    detail = m_detail();
                }
                catch (...)
                {
                    // swallowed: the violation is recorded without detail
                }
            }

            m_report.violations.emplace_back(
                clock_type::now(),
                static_cast<std::string&&>(detail));
        }

        return;
    }

    predicate_fn       m_predicate;                // what is polled
    detail_fn          m_detail;                   // what says why it failed
    duration_type      m_poll_interval;            // the pace
    std::size_t        m_max_violations_recorded;  // the cap on records
    std::thread        m_thread;                   // the monitoring thread
    std::atomic<bool>  m_stop_flag;                // raised to stop it
    std::atomic<bool>  m_running;                  // whether it runs
    DInvariantReport   m_report;                   // what it gathered
    mutable std::mutex m_report_mutex;             // guards the report
};


//==============================================================================
// 3.  THE MONOTONIC GUARD
//==============================================================================

// DMonotonicGuard
//   class: holds a value to "it never falls" over time. It has no thread in
// the background: the guard keeps the highest value seen, and observe checks
// each value against it as it moves. It takes concurrent updates through an
// atomic compare and exchange, and a value lower than the highest is a
// violation. Value is an arithmetic type, or any with operator<.
//
//     DMonotonicGuard<re_std::uint64_t> seq;
//
//     // in a worker:
//     re_std::uint64_t my_seq = next_sequence();
//     if (!seq.observe(my_seq)) { /* the sequence went back */ }
template<typename Value = re_std::uint64_t>
class DMonotonicGuard
{
public:
    using value_type = Value;
    using size_type  = std::size_t;

    /**
     * @brief Makes a guard whose highest value so far is the value's
     *        default.
     */
    DMonotonicGuard()
        : m_max_seen(value_type{}),
          m_violations(0),
          m_observations(0)
    {}

    /**
     * @brief Makes a guard whose highest value so far is `_initial`.
     *
     * @param[in] _initial  the starting value.
     */
    explicit
    DMonotonicGuard(
        value_type _initial
    )
        : m_max_seen(_initial),
          m_violations(0),
          m_observations(0)
    {}

    DMonotonicGuard(
        const DMonotonicGuard&
    ) = delete;
    DMonotonicGuard& operator=(
        const DMonotonicGuard&
    ) = delete;

    /**
     * @brief Records a sight of `_value`, raising the highest so far
     *        atomically.
     *
     * @param[in] _value  the value.
     * @return `true` when it is no lower than every value seen before;
     *         `false`, counting a violation, otherwise.
     */
    bool observe(
        value_type _value
    )
    {
        value_type current = m_max_seen.load(std::memory_order_acquire);

        m_observations.fetch_add(1,
                                 std::memory_order_relaxed);

        // until the highest is raised, or the value is found too low
        while (true)
        {
            // it fell
            if (_value < current)
            {
                m_violations.fetch_add(1,
                                       std::memory_order_relaxed);

                return false;
            }

            // no lower: raise the highest; on a failure `current` holds
            // the value there now, and the loop tries again
            if (m_max_seen.compare_exchange_weak(current,
                                                 _value,
                                                 std::memory_order_acq_rel,
                                                 std::memory_order_acquire))
            {
                return true;
            }
        }
    }

    /**
     * @brief Gives the highest value seen.
     *
     * @return the value.
     */
    value_type max_seen() const D_NOEXCEPT
    {
        return m_max_seen.load(std::memory_order_acquire);
    }

    /**
     * @brief Gives how many values were lower than the highest before them.
     *
     * @return the count.
     */
    size_type violations() const D_NOEXCEPT
    {
        return m_violations.load(std::memory_order_relaxed);
    }

    /**
     * @brief Gives how many values were seen.
     *
     * @return the count.
     */
    size_type observations() const D_NOEXCEPT
    {
        return m_observations.load(std::memory_order_relaxed);
    }

    /**
     * @brief Says whether the value never fell.
     *
     * @return `true` when it never did.
     */
    bool success() const D_NOEXCEPT
    {
        return (violations() == 0);
    }

    /**
     * @brief Turns the guard's findings into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "monotonic" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "monotonic"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "value remained monotonic"
                                   : "value decreased at least once");

        return test;
    }

private:
    std::atomic<value_type> m_max_seen;      // the highest seen
    DAtomicSize             m_violations;    // the falls seen
    DAtomicSize             m_observations;  // the values seen
};


//==============================================================================
// 4.  THE BOUNDED GUARD
//==============================================================================

// DBoundedGuard
//   class: holds a value to "it stays within [low, high]" over time. Like
// DMonotonicGuard, it has no thread in the background: callers update it.
//
//     DBoundedGuard<int> usage(0, 0, capacity);
//
//     // in a worker (push):
//     usage.observe(usage.current() + 1);
//
//     // in a worker (pop):
//     usage.observe(usage.current() - 1);
//
//     if (!usage.success()) { /* something left its bounds */ }
template<typename Value = re_std::int64_t>
class DBoundedGuard
{
public:
    using value_type = Value;
    using size_type  = std::size_t;

    /**
     * @brief Makes a guard whose value and bounds are the value's default.
     */
    DBoundedGuard()
        : m_value(value_type{}),
          m_low(value_type{}),
          m_high(value_type{}),
          m_violations(0),
          m_observations(0)
    {}

    /**
     * @brief Makes a guard of `_initial` within [`_low`, `_high`].
     *
     * @param[in] _initial  the starting value.
     * @param[in] _low      the lowest it may be.
     * @param[in] _high     the highest it may be.
     */
    DBoundedGuard(
        value_type _initial,
        value_type _low,
        value_type _high
    )
        : m_value(_initial),
          m_low(_low),
          m_high(_high),
          m_violations(0),
          m_observations(0)
    {}

    DBoundedGuard(
        const DBoundedGuard&
    ) = delete;
    DBoundedGuard& operator=(
        const DBoundedGuard&
    ) = delete;

    /**
     * @brief Stores `_value` atomically, counting a violation when it is
     *        out of bounds.
     *
     * @param[in] _value  the value.
     * @return `true` when it is within them.
     */
    bool observe(
        value_type _value
    )
    {
        const bool in_bounds = ( (_value >= m_low) &&
                                 (_value <= m_high) );

        m_value.store(_value,
                      std::memory_order_release);
        m_observations.fetch_add(1,
                                 std::memory_order_relaxed);

        // it left its bounds
        if (!in_bounds)
        {
            m_violations.fetch_add(1,
                                   std::memory_order_relaxed);
        }

        return in_bounds;
    }

    /**
     * @brief Gives the value now.
     *
     * @return the value.
     */
    value_type current() const D_NOEXCEPT
    {
        return m_value.load(std::memory_order_acquire);
    }

    /**
     * @brief Gives the lowest bound.
     *
     * @return the bound.
     */
    value_type low() const D_NOEXCEPT
    {
        return m_low;
    }

    /**
     * @brief Gives the highest bound.
     *
     * @return the bound.
     */
    value_type high() const D_NOEXCEPT
    {
        return m_high;
    }

    /**
     * @brief Gives how many values were out of bounds.
     *
     * @return the count.
     */
    size_type violations() const D_NOEXCEPT
    {
        return m_violations.load(std::memory_order_relaxed);
    }

    /**
     * @brief Gives how many values were seen.
     *
     * @return the count.
     */
    size_type observations() const D_NOEXCEPT
    {
        return m_observations.load(std::memory_order_relaxed);
    }

    /**
     * @brief Says whether the value never left its bounds.
     *
     * @return `true` when it never did.
     */
    bool success() const D_NOEXCEPT
    {
        return (violations() == 0);
    }

    /**
     * @brief Turns the guard's findings into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "bounded" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "bounded"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "value stayed within bounds"
                                   : "value escaped bounds");

        return test;
    }

private:
    std::atomic<value_type> m_value;         // the value now
    value_type              m_low;           // the lowest it may be
    value_type              m_high;          // the highest it may be
    DAtomicSize             m_violations;    // the values out of bounds
    DAtomicSize             m_observations;  // the values seen
};


//==============================================================================
// 5.  THE SCOPE
//==============================================================================

// DInvariantScope
//   class: starts a DInvariantMonitor when made and stops it when destroyed
// (RAII); the caller reads the report once the scope ends.
//
//     {
//         DInvariantScope scope([&q]() {
//             return q.size() <= q.capacity();
//         }, std::chrono::microseconds(50));
//
//         // ... run the workload ...
//
//     }  // the destructor stops the monitoring
//
//     // assert through scope.report()
class DInvariantScope
{
public:
    using predicate_fn  = DInvariantMonitor::predicate_fn;
    using duration_type = DInvariantMonitor::duration_type;

    /**
     * @brief Starts monitoring `_predicate` at the monitor's default pace.
     *
     * @param[in] _predicate  the predicate, moved in.
     */
    DInvariantScope(
        predicate_fn _predicate
    )
        : m_monitor(static_cast<predicate_fn&&>(_predicate))
    {
        m_monitor.start();
    }

    /**
     * @brief Starts monitoring `_predicate` every `_interval`.
     *
     * @tparam    Rep         the duration's representation.
     * @tparam    Period      its period.
     * @param[in] _predicate  the predicate, moved in.
     * @param[in] _interval   the pace.
     */
    template<typename Rep,
             typename Period>
    DInvariantScope(
        predicate_fn                              _predicate,
        const std::chrono::duration<Rep, Period>& _interval
    )
        : m_monitor(static_cast<predicate_fn&&>(_predicate))
    {
        m_monitor.set_poll_interval(_interval);
        m_monitor.start();
    }

    DInvariantScope(
        const DInvariantScope&
    ) = delete;
    DInvariantScope& operator=(
        const DInvariantScope&
    ) = delete;

    /**
     * @brief Stops the monitoring.
     */
    ~DInvariantScope()
    {
        m_monitor.stop();
    }

    /**
     * @brief Gives the report gathered; once the scope has ended it holds
     *        every check made in its life.
     *
     * @warning Allocates.
     *
     * @return the report.
     */
    DInvariantReport report() const
    {
        return m_monitor.report();
    }

    /**
     * @brief Gives the monitor beneath (to call check_now, or change the
     *        pace, say).
     *
     * @return the monitor.
     */
    DInvariantMonitor& monitor() D_NOEXCEPT
    {
        return m_monitor;
    }

private:
    DInvariantMonitor m_monitor;  // the monitor it runs
};


//==============================================================================
// 6.  THE FACTORY
//==============================================================================

/**
 * @brief Makes a DInvariantMonitor of `_predicate`.
 *
 * @warning Allocates.
 *
 * @tparam    Predicate   the predicate's type.
 * @param[in] _predicate  the predicate.
 * @return the monitor, not started.
 */
template<typename Predicate>
inline
DInvariantMonitor
make_invariant_monitor(
    Predicate&& _predicate
)
{
    return DInvariantMonitor(
        DInvariantMonitor::predicate_fn(
            static_cast<Predicate&&>(_predicate)));
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TEST_SYNC_TEST_INVARIANT_HPP
