/*******************************************************************************
* djinterp [test.sync]                                        test_invariant.hpp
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
*   THE C BENEATH. The monitor is the C's (c/sync/test_invariant.h): its
* polling thread, its counts and the failures it keeps. The C++ adds what C
* cannot say: std::function predicates and details, details of any length,
* reports of std::vector and std::chrono, and exceptions where the C returns
* false. A detail is asked for only for a failure there is room to keep, as
* the C does. The guards stay C++: they are templates on any value with
* operator<, wider than the C's 64-bit guards. Code that uses the monitor
* links djinterp_c_test_sync.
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
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_invariant.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.21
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
    #include <atomic>        // std::atomic, std::memory_order_acquire
    #include <chrono>        // std::chrono::milliseconds
    #include <cstdlib>       // std::free
    #include <functional>    // std::function
    #include <mutex>         // std::mutex, std::lock_guard
    #include <system_error>  // std::system_error
    #include <utility>       // std::move
    #include <vector>        // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"       // framework root
#include "../../../../cpp/sync/atomic.hpp"   // DAtomicSize
#include "../../../../c/util/timer/timer.h"  // d_clock_ns
#include "../../c/sync/test_invariant.h"     // the C monitor
#include "../test_common.hpp"                // DTestTypeId
#include "../test_object.hpp"                // DBasicTest
#include "./test_thread.hpp"                 // DTestThread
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
     *
     * @throw std::system_error when the C's mutex or gate could not be had.
     */
    DInvariantMonitor()
        : DInvariantMonitor(predicate_fn())
    {}

    /**
     * @brief Makes a monitor of `_predicate`, polling each millisecond and
     *        recording 64 violations at most.
     *
     * @param[in] _predicate  the predicate, moved in.
     * @throw std::system_error when the C's mutex or gate could not be had.
     */
    explicit
    DInvariantMonitor(
        predicate_fn _predicate
    )
        : m_predicate(std::move(_predicate)),
          m_detail(),
          m_poll_interval(std::chrono::milliseconds(1)),
          m_max_violations_recorded(64),
          m_monitor(),
          m_details(),
          m_details_mutex(),
          m_details_lost(false),
          m_offset_ns(m_clock_offset())
    {
        // its mutex or its gate could not be made
        if (!d_test_invariant_monitor_init(&m_monitor,
                                           &DInvariantMonitor::m_check_c,
                                           this))
        {
            throw std::system_error(
                std::make_error_code(
                    std::errc::resource_unavailable_try_again));
        }

        m_monitor.detail       = &DInvariantMonitor::m_detail_c;
        m_monitor.max_recorded = m_max_violations_recorded;

        return;
    }

    DInvariantMonitor(
        const DInvariantMonitor&
    ) = delete;
    DInvariantMonitor& operator=(
        const DInvariantMonitor&
    ) = delete;

    /**
     * @brief Stops the monitor, when it is running, and gives back what the
     *        C holds.
     */
    ~DInvariantMonitor()
    {
        d_test_invariant_monitor_destroy(&m_monitor);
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
        m_predicate = std::move(_predicate);

        return;
    }

    /**
     * @brief Sets what, at a violation recorded in full, gives a line of
     *        detail that reads well for the report; of any length.
     *
     * @warning Allocates.
     *
     * @param[in] _detail  the provider, moved in.
     */
    void set_detail_provider(
        detail_fn _detail
    )
    {
        m_detail = std::move(_detail);

        return;
    }

    /**
     * @brief Sets the pace the predicate is evaluated at, from the next
     *        start: a shorter interval catches more passing violations but
     *        contends more with the system under test.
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
     *        violations itself has no cap. It takes effect at once while
     *        none is recorded and the monitor is stopped, else at the next
     *        start.
     *
     * @param[in] _max  the cap.
     */
    void set_max_violations_recorded(
        std::size_t _max
    ) D_NOEXCEPT
    {
        m_max_violations_recorded = _max;

        // the C's room is not made yet: the cap may change now
        if ( (!running()) &&
             (d_test_invariant_monitor_report(&m_monitor)->violations ==
                  NULL) )
        {
            m_monitor.max_recorded = _max;
        }

        return;
    }

    /**
     * @brief Starts the C's monitoring thread, with a fresh report. It does
     *        nothing when already running, or with no predicate.
     *
     * @warning Allocates.
     *
     * @throw std::system_error when the thread could not be had.
     */
    void start()
    {
        const long long interval = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                m_poll_interval).count());

        // already running, or nothing to poll
        if ( (running()) ||
             (!m_predicate) )
        {
            return;
        }

        // the report starts again
        (void)d_test_invariant_monitor_reset(&m_monitor);
        {
            std::lock_guard<std::mutex> lock(m_details_mutex);

            m_details.clear();
            m_details_lost.store(false);
        }

        m_monitor.poll_interval_ns = (interval > 0)
                                         ? static_cast<uint64_t>(interval)
                                         : 0u;
        m_monitor.max_recorded     = m_max_violations_recorded;

        // the thread could not be had
        if (!d_test_invariant_monitor_start(&m_monitor))
        {
            throw std::system_error(
                std::make_error_code(
                    std::errc::resource_unavailable_try_again));
        }

        return;
    }

    /**
     * @brief Stops the monitoring thread at once, and joins it.
     */
    void stop()
    {
        d_test_invariant_monitor_stop(&m_monitor);

        return;
    }

    /**
     * @brief Says whether the monitor is running.
     *
     * @return `true` when it is.
     */
    bool running() const D_NOEXCEPT
    {
        return d_test_invariant_monitor_running(&m_monitor);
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
        // nothing to evaluate
        if (!m_predicate)
        {
            return true;
        }

        return d_test_invariant_monitor_check_now(&m_monitor);
    }

    /**
     * @brief Gives a copy of the report gathered; safe while monitoring.
     *
     * @warning Allocates.
     *
     * @return the report.
     * @throw std::bad_alloc when memory could not be had.
     */
    DInvariantReport report() const
    {
        struct dj_test_invariant_report found = { 0u, 0u, NULL, 0u };
        DInvariantReport                out{};

        // the counts, at least; the failures kept, when they could be copied
        (void)d_test_invariant_monitor_snapshot(&m_monitor,
                                                &found);

        // each failure kept, with its whole detail where there is one
        try
        {
            std::lock_guard<std::mutex> lock(m_details_mutex);
            const bool                  whole = !m_details_lost.load();

            out.checks_performed = found.checks_performed;
            out.violation_count  = found.violation_count;
            out.violations.reserve(found.recorded);

            for (std::size_t i = 0; i < found.recorded; ++i)
            {
                out.violations.emplace_back(
                    m_time(found.violations[i].observed_ns),
                    ( (whole) &&
                      (i < m_details.size()) )
                        ? m_details[i]
                        : std::string(found.violations[i].detail));
            }
        }
        catch (...)
        {
            d_test_invariant_report_free(&found);

            throw;
        }

        d_test_invariant_report_free(&found);

        return out;
    }

    /**
     * @brief Gives how many violations there were.
     *
     * @return the count.
     */
    std::size_t violation_count() const
    {
        return d_test_invariant_monitor_violation_count(&m_monitor);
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
     * @brief The C's predicate: the C++ one; one that throws does not hold.
     *
     * @param[in] _context  the monitor.
     * @return whether it holds.
     */
    static bool m_check_c(
        void* _context
    )
    {
        DInvariantMonitor* const self =
            static_cast<DInvariantMonitor*>(_context);

        // nothing may leave through the C's frames
        try
        {
            return self->m_predicate ? self->m_predicate()
                                     : true;
        }
        catch (...)
        {
            return false;
        }
    }

    /**
     * @brief The C's detail, asked for under its mutex for each failure it
     *        keeps, in order: the C++ provider's line, kept whole for the
     *        report and cut into the C's note; empty with no provider, or
     *        when it throws.
     *
     * @param[in]  _context   the monitor.
     * @param[out] _out       the C's note.
     * @param[in]  _capacity  its room.
     * @return the note's length.
     */
    static size_t m_detail_c(
        void*  _context,
        char*  _out,
        size_t _capacity
    )
    {
        DInvariantMonitor* const self =
            static_cast<DInvariantMonitor*>(_context);
        std::string              detail{};
        std::size_t              length = 0;

        // the provider says what it was, if it can
        try
        {
            if (self->m_detail)
            {
                detail = self->m_detail();
            }
        }
        catch (...)
        {
            detail.clear();
        }

        // the C's note: what fits
        if (_capacity != 0)
        {
            length = (detail.size() < (_capacity - 1)) ? detail.size()
                                                       : (_capacity - 1);
            detail.copy(_out,
                        length);
            _out[length] = '\0';
        }

        // kept whole; without memory, the report falls back on the notes
        try
        {
            std::lock_guard<std::mutex> lock(self->m_details_mutex);

            self->m_details.push_back(std::move(detail));
        }
        catch (...)
        {
            self->m_details_lost.store(true);
        }

        return length;
    }

    /**
     * @brief Gives how far the steady clock is ahead of d_clock_ns, taken
     *        once, so every time of a monitor maps the same way.
     *
     * @return the nanoseconds; negative when behind.
     */
    static long long m_clock_offset()
    {
        const long long steady = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                clock_type::now().time_since_epoch()).count());

        return steady - static_cast<long long>(d_clock_ns());
    }

    /**
     * @brief Gives a time of d_clock_ns on the steady clock.
     *
     * @param[in] _ns  the time.
     * @return the time point.
     */
    time_point m_time(
        uint64_t _ns
    ) const
    {
        return time_point(
            std::chrono::duration_cast<clock_type::duration>(
                std::chrono::nanoseconds(static_cast<long long>(_ns) +
                                         m_offset_ns)));
    }

    // what is polled, and what says why it failed
    predicate_fn                             m_predicate;
    detail_fn                                m_detail;
    // the pace, and the cap on violations recorded in full
    duration_type                            m_poll_interval;
    std::size_t                              m_max_violations_recorded;
    // the C beneath
    mutable struct dj_test_invariant_monitor m_monitor;
    // each detail kept, whole; what guards them; whether memory ran out
    std::vector<std::string>                 m_details;
    mutable std::mutex                       m_details_mutex;
    std::atomic<bool>                        m_details_lost;
    // how far the steady clock is ahead of d_clock_ns
    long long                                m_offset_ns;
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
