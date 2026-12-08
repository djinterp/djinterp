/*******************************************************************************
* djinterp [cpp][test]                                             test_race.hpp
*
* Probing for races, and recording linearization, for DTest's threads.
*   A data race cannot be detected reliably without a tool at run time such
* as TSAN: the standard makes any racing read and write undefined behaviour,
* which may give any result. But three things catch the bugs in practice.
* Race probes: many threads hammer a location that is not atomic for a long
* time, and when the final value that sequential reasoning expects is not the
* one seen, a race occurred; the probe runs many times, to miss fewer. Checks
* of atomicity: whether an operation said to be atomic looks so from outside,
* by taking snapshots of the state from many threads and checking that no
* state in between is ever seen. Recording linearization: threads record the
* start, the end, the operation, its arguments and its result for each
* operation, and afterwards the record can be analysed for serializability:
* is there a sequential order of the operations that agrees with both the
* times and the results seen?
*
*   The parts:
*
*     DRaceProbe          drives N threads against a value that is not
*                         atomic, and reports how often its final value
*                         was wrong
*     DAtomicityObserver  takes snapshots of the states in between
*     DLinearizationLog   a log of operations and their times, only added to
*     DConsistencyCheck   checks a log, afterwards, for sequential
*                         consistency
*
*   It needs C++11.
*
* HOW TO USE
* ----------
*   Probe a suspected race with a DRaceProbe, record operations in a
* DLinearizationLog, and check atomicity with a DAtomicityObserver; each report
* converts to a DBasicTest.
*
* OPTIONS
* -------
*   The probe's operations, iterations and invariant, given to the probe.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_race.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RACE PROBE
    --------------
2.  THE ATOMICITY OBSERVER
    ----------------------
3.  THE LINEARIZATION LOG
    ---------------------
4.  THE CONSISTENCY CHECK
    ---------------------
5.  THE FACTORY
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_RACE_HPP
#define DJINTERP_TEST_SYNC_TEST_RACE_HPP 1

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
    #include <atomic>      // std::memory_order_relaxed
    #include <chrono>      // std::chrono::duration
    #include <functional>  // std::function
    #include <mutex>       // std::mutex, std::lock_guard
    #include <vector>      // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../../../cpp/sync/atomic.hpp"  // DAtomicSize
#include "../test_common.hpp"               // DTestTypeId
#include "../test_object.hpp"               // DBasicTest
#include "./test_thread.hpp"                // DTestThread
#include "./test_concurrent.hpp"            // DConcurrentRunner
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TEST


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// the foundation's counter this module counts with, named in this namespace
using djinterp::DAtomicSize;


//==============================================================================
// 1.  THE RACE PROBE
//==============================================================================

// DRaceProbeReport
//   struct: what a race probe found.
struct DRaceProbeReport
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of no runs.
     */
    DRaceProbeReport()
        : runs_performed(0),
          runs_with_race_evidence(0),
          total_thread_iterations(0),
          any_evidence(false)
    {}

    /**
     * @brief Gives how often the bug showed under this pattern of stress: a
     *        coarse estimate.
     *
     * @return the runs with evidence over the runs made; zero when none was
     *         made.
     */
    double probability_estimate() const D_NOEXCEPT
    {
        // no run to divide by
        if (runs_performed == 0)
        {
            return 0.0;
        }

        return static_cast<double>(runs_with_race_evidence) /
               static_cast<double>(runs_performed);
    }

    /**
     * @brief Says whether no run gave evidence of a race.
     *
     * @return `true` when none did.
     */
    bool success() const D_NOEXCEPT
    {
        return !any_evidence;
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "race_probe" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "race_probe"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "no race evidence observed"
                                   : "race evidence observed");

        return test;
    }

    size_type runs_performed;           // the runs made
    size_type runs_with_race_evidence;  // those that showed a race
    size_type total_thread_iterations;  // the iterations, in all
    bool      any_evidence;             // whether any run showed one
};

// DRaceProbe
//   class: drives a workload many times across many threads, and checks that
// an invariant the caller gives holds at the end of each run; a run that
// breaks it counts as evidence of a race.
//
//   A counter that is not atomic:
//
//     int counter = 0;
//     DRaceProbe probe;
//     probe.set_thread_count(8);
//     probe.set_iterations_per_thread(1000);
//     probe.set_runs(20);
//     probe.set_setup([&counter]() { counter = 0; });
//     probe.set_operation([&counter](std::size_t, std::size_t) {
//         ++counter;  // racy on purpose
//     });
//     probe.set_invariant([&counter]() {
//         return (counter == 8 * 1000);
//     });
//     auto report = probe.run();
//     // a counter that is not atomic should give any_evidence == true
class DRaceProbe
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using setup_fn      = std::function<void()>;
    using operation_fn  = std::function<void(size_type /*tid*/,
                                             size_type /*iter*/)>;
    using invariant_fn  = std::function<bool()>;

    /**
     * @brief Makes a probe of 2 threads, 1000 iterations and 10 runs, with
     *        nothing to run and no timeout.
     */
    DRaceProbe()
        : m_thread_count(2),
          m_iterations(1000),
          m_runs(10),
          m_setup(),
          m_operation(),
          m_invariant(),
          m_join_timeout(duration_type::zero())
    {}

    DRaceProbe(
        const DRaceProbe&
    ) = delete;
    DRaceProbe& operator=(
        const DRaceProbe&
    ) = delete;
    DRaceProbe(
        DRaceProbe&&
    ) = default;
    DRaceProbe& operator=(
        DRaceProbe&&
    ) = default;

    /**
     * @brief Sets how many threads run.
     *
     * @param[in] _count  how many.
     */
    void set_thread_count(
        size_type _count
    ) D_NOEXCEPT
    {
        m_thread_count = _count;

        return;
    }

    /**
     * @brief Sets how many times each thread runs the operation in a run.
     *
     * @param[in] _iterations  how many.
     */
    void set_iterations_per_thread(
        size_type _iterations
    ) D_NOEXCEPT
    {
        m_iterations = _iterations;

        return;
    }

    /**
     * @brief Sets how many runs the probe makes.
     *
     * @param[in] _runs  how many.
     */
    void set_runs(
        size_type _runs
    ) D_NOEXCEPT
    {
        m_runs = _runs;

        return;
    }

    /**
     * @brief Sets what runs before each run.
     *
     * @warning Allocates.
     *
     * @param[in] _setup  the setup, moved in.
     */
    void set_setup(
        setup_fn _setup
    )
    {
        m_setup = static_cast<setup_fn&&>(_setup);

        return;
    }

    /**
     * @brief Sets the operation each iteration runs.
     *
     * @warning Allocates.
     *
     * @param[in] _op  the operation, moved in.
     */
    void set_operation(
        operation_fn _op
    )
    {
        m_operation = static_cast<operation_fn&&>(_op);

        return;
    }

    /**
     * @brief Sets the invariant checked after each run.
     *
     * @warning Allocates.
     *
     * @param[in] _invariant  the invariant, moved in.
     */
    void set_invariant(
        invariant_fn _invariant
    )
    {
        m_invariant = static_cast<invariant_fn&&>(_invariant);

        return;
    }

    /**
     * @brief Sets the join's timeout.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout; zero waits for ever.
     */
    template<typename Rep,
             typename Period>
    void set_join_timeout(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        m_join_timeout = std::chrono::duration_cast<duration_type>(_timeout);

        return;
    }

    /**
     * @brief Makes the runs, checking the invariant after each.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no thread, iteration, run,
     *         operation or invariant.
     */
    DRaceProbeReport run()
    {
        DRaceProbeReport report{};

        // nothing to run
        if ( (m_thread_count == 0) ||
             (m_iterations == 0) ||
             (m_runs == 0) ||
             (!m_operation) ||
             (!m_invariant) )
        {
            return report;
        }

        // each run
        for (size_type r = 0; r < m_runs; ++r)
        {
            ++report.runs_performed;
            report.total_thread_iterations += m_thread_count * m_iterations;

            // a thread that threw, or a broken invariant, is evidence
            if ( (!m_run_once()) ||
                 (!m_invariant_holds()) )
            {
                ++report.runs_with_race_evidence;
                report.any_evidence = true;
            }
        }

        return report;
    }

private:
    /**
     * @brief Makes one run: the setup, then the operation on every thread.
     *
     * @warning Allocates.
     *
     * @return whether every thread finished without throwing.
     */
    bool m_run_once()
    {
        const size_type    iterations = m_iterations;
        const operation_fn op         = m_operation;
        DConcurrentRunner  runner(m_thread_count);

        // the setup, when there is one
        if (m_setup)
        {
            m_setup();
        }

        runner.set_join_timeout(m_join_timeout);

        runner.set_worker([iterations, op](size_type _tid)
        {
            // each iteration
            for (size_type i = 0; i < iterations; ++i)
            {
                op(_tid,
                   i);
            }
        });

        return runner.run().success();
    }

    /**
     * @brief Checks the invariant on the calling thread, where nothing
     *        contends by now.
     *
     * @return whether it holds; an invariant that throws does not.
     */
    bool m_invariant_holds() const
    {
        try
        {
            return m_invariant();
        }
        catch (...)
        {
            return false;
        }
    }

    size_type     m_thread_count;  // how many threads
    size_type     m_iterations;    // how many times on each, a run
    size_type     m_runs;          // how many runs
    setup_fn      m_setup;         // what runs before each run
    operation_fn  m_operation;     // what each iteration runs
    invariant_fn  m_invariant;     // what must hold after each run
    duration_type m_join_timeout;  // zero waits for ever
};


//==============================================================================
// 2.  THE ATOMICITY OBSERVER
//==============================================================================

// DAtomicityObserverReport
//   struct: what an observation of atomicity found.
struct DAtomicityObserverReport
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of no observations.
     */
    DAtomicityObserverReport()
        : total_observations(0),
          allowed_state_observations(0),
          forbidden_state_observations(0)
    {}

    /**
     * @brief Says whether no forbidden state was seen.
     *
     * @return `true` when none was.
     */
    bool success() const D_NOEXCEPT
    {
        return (forbidden_state_observations == 0);
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "atomicity" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "atomicity"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "only allowed states observed"
                                   : "intermediate state observed: not "
                                     "atomic");

        return test;
    }

    size_type total_observations;            // the snapshots taken
    size_type allowed_state_observations;    // those of allowed states
    size_type forbidden_state_observations;  // those of others
};

// DAtomicityObserver
//   class: makes N observer threads that take a snapshot of a value again and
// again through a reader the caller gives, sort each by a predicate the
// caller gives, and count each kind. When the operation under test should be
// atomic, the predicate is true for the states that may be seen (those in
// between that are valid, and the final ones); a false one means a torn read
// or a partial update: the operation is not atomic. Snapshot is the type the
// reader gives.
//
//   Torn writes on a field of 64 bits:
//
//     re_std::uint64_t field = 0;
//     DAtomicityObserver<re_std::uint64_t> obs;
//     obs.set_observer_count(4);
//     obs.set_observation_count(100000);
//     obs.set_reader([&field]() { return field; });
//     obs.set_allowed([](re_std::uint64_t v) {
//         return (v == 0 || v == 0xAAAA'AAAA'AAAA'AAAAull);
//     });
//     // ... a writer thread swaps field between the two values ...
//     auto report = obs.run_observers();
template<typename Snapshot>
class DAtomicityObserver
{
public:
    using size_type     = std::size_t;
    using snapshot_type = Snapshot;
    using reader_fn     = std::function<snapshot_type()>;
    using allowed_fn    = std::function<bool(const snapshot_type&)>;

    /**
     * @brief Makes an observer of 2 threads and 10000 observations each, with
     *        no reader, no predicate and no timeout.
     */
    DAtomicityObserver()
        : m_observer_count(2),
          m_observations(10000),
          m_reader(),
          m_allowed(),
          m_join_timeout(DTestThread::duration_type::zero())
    {}

    DAtomicityObserver(
        const DAtomicityObserver&
    ) = delete;
    DAtomicityObserver& operator=(
        const DAtomicityObserver&
    ) = delete;

    /**
     * @brief Sets how many observer threads run.
     *
     * @param[in] _count  how many.
     */
    void set_observer_count(
        size_type _count
    ) D_NOEXCEPT
    {
        m_observer_count = _count;

        return;
    }

    /**
     * @brief Sets how many snapshots each observer takes.
     *
     * @param[in] _observations  how many.
     */
    void set_observation_count(
        size_type _observations
    ) D_NOEXCEPT
    {
        m_observations = _observations;

        return;
    }

    /**
     * @brief Sets what takes a snapshot.
     *
     * @warning Allocates.
     *
     * @param[in] _reader  the reader, moved in.
     */
    void set_reader(
        reader_fn _reader
    )
    {
        m_reader = static_cast<reader_fn&&>(_reader);

        return;
    }

    /**
     * @brief Sets what says a snapshot's state may be seen.
     *
     * @warning Allocates.
     *
     * @param[in] _allowed  the predicate, moved in.
     */
    void set_allowed(
        allowed_fn _allowed
    )
    {
        m_allowed = static_cast<allowed_fn&&>(_allowed);

        return;
    }

    /**
     * @brief Sets the join's timeout.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout; zero waits for ever.
     */
    template<typename Rep,
             typename Period>
    void set_join_timeout(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        m_join_timeout =
            std::chrono::duration_cast<DTestThread::duration_type>(_timeout);

        return;
    }

    /**
     * @brief Launches the observers, each taking and sorting its snapshots,
     *        and reports. It runs beside a writer the caller sets going.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no observer, observation,
     *         reader or predicate.
     */
    DAtomicityObserverReport run_observers()
    {
        DAtomicityObserverReport report{};

        // nothing to run
        if ( (m_observer_count == 0) ||
             (m_observations == 0) ||
             (!m_reader) ||
             (!m_allowed) )
        {
            return report;
        }

        DAtomicSize       total(0);
        DAtomicSize       allowed(0);
        DAtomicSize       forbidden(0);
        const size_type   observations = m_observations;
        const reader_fn   reader       = m_reader;
        const allowed_fn  is_allowed   = m_allowed;
        DConcurrentRunner runner(m_observer_count);

        runner.set_join_timeout(m_join_timeout);

        runner.set_worker([observations,
                           reader,
                           is_allowed,
                           &total,
                           &allowed,
                           &forbidden](size_type /*tid*/)
        {
            // each snapshot, sorted
            for (size_type i = 0; i < observations; ++i)
            {
                const snapshot_type snap = reader();

                total.fetch_add(1,
                                std::memory_order_relaxed);

                // a state that may be seen
                if (is_allowed(snap))
                {
                    allowed.fetch_add(1,
                                      std::memory_order_relaxed);
                }
                else
                {
                    forbidden.fetch_add(1,
                                        std::memory_order_relaxed);
                }
            }
        });

        runner.run();

        report.total_observations =
            total.load(std::memory_order_relaxed);
        report.allowed_state_observations =
            allowed.load(std::memory_order_relaxed);
        report.forbidden_state_observations =
            forbidden.load(std::memory_order_relaxed);

        return report;
    }

private:
    size_type                  m_observer_count;  // how many observers
    size_type                  m_observations;    // the snapshots each
    reader_fn                  m_reader;          // takes a snapshot
    allowed_fn                 m_allowed;         // sorts it
    DTestThread::duration_type m_join_timeout;    // zero waits for ever
};


//==============================================================================
// 3.  THE LINEARIZATION LOG
//==============================================================================

// DLinearizationEvent
//   struct: one operation recorded in the log.
struct DLinearizationEvent
{
    using size_type  = std::size_t;
    using clock_type = DTestThread::clock_type;
    using time_point = DTestThread::time_point;

    /**
     * @brief Makes an empty event.
     */
    DLinearizationEvent()
        : thread_id(0),
          op_name(),
          args(),
          result(),
          invoked_at(),
          completed_at()
    {}

    size_type   thread_id;     // the thread that ran it
    std::string op_name;       // the operation's name
    std::string args;          // its arguments, in a form the caller picks
    std::string result;        // its result, likewise
    time_point  invoked_at;    // when it began
    time_point  completed_at;  // when it ended
};

// DLinearizationLog
//   class: a log of operations and their times, only added to. Threads call
// begin_event before an operation and end_event after it, and the log keeps
// the interval of each.
//
//   The classic test of linearizability asks whether there is a total order of
// the events, each placed somewhere in its interval, that agrees with the
// results recorded. Checking it in full is NP-hard in general, though well
// studied for particular data structures; this log gives the raw data, and
// DConsistencyCheck below a basic check of sequential consistency.
//
//     DLinearizationLog log;
//
//     // in a worker:
//     auto h = log.begin_event(tid, "push", "42");
//     q.push(42);
//     log.end_event(h, "ok");
//
//     // afterwards:
//     auto events = log.snapshot();
//     // ... to a checker ...
class DLinearizationLog
{
public:
    using size_type  = std::size_t;
    using clock_type = DTestThread::clock_type;
    using time_point = DTestThread::time_point;

    // DEventHandle
    //   struct: the token begin_event gives, for end_event.
    struct DEventHandle
    {
        size_type index;  // the event's place in the log
    };

    /**
     * @brief Makes an empty log.
     */
    DLinearizationLog()
        : m_events(),
          m_mutex()
    {}

    DLinearizationLog(
        const DLinearizationLog&
    ) = delete;
    DLinearizationLog& operator=(
        const DLinearizationLog&
    ) = delete;

    /**
     * @brief Records an operation's start.
     *
     * @warning Allocates.
     *
     * @param[in] _thread_id  the thread running it.
     * @param[in] _op_name    its name.
     * @param[in] _args       its arguments; none by default.
     * @return the handle for end_event.
     */
    DEventHandle begin_event(
        size_type   _thread_id,
        std::string _op_name,
        std::string _args = std::string()
    )
    {
        DLinearizationEvent event{};
        DEventHandle        handle{};

        event.thread_id  = _thread_id;
        event.op_name    = static_cast<std::string&&>(_op_name);
        event.args       = static_cast<std::string&&>(_args);
        event.invoked_at = clock_type::now();

        std::lock_guard<std::mutex> lock(m_mutex);

        m_events.push_back(static_cast<DLinearizationEvent&&>(event));

        handle.index = m_events.size() - 1;

        return handle;
    }

    /**
     * @brief Records the end and the result of an operation that
     *        begin_event opened.
     *
     * @warning Allocates.
     *
     * @param[in] _handle  its handle.
     * @param[in] _result  its result; none by default.
     */
    void end_event(
        DEventHandle _handle,
        std::string  _result = std::string()
    )
    {
        const time_point            now = clock_type::now();
        std::lock_guard<std::mutex> lock(m_mutex);

        // the handle is the log's
        if (_handle.index < m_events.size())
        {
            m_events[_handle.index].completed_at = now;
            m_events[_handle.index].result =
                static_cast<std::string&&>(_result);
        }

        return;
    }

    /**
     * @brief Records an event of no length: both its times are now.
     *
     * @warning Allocates.
     *
     * @param[in] _thread_id  the thread that ran it.
     * @param[in] _op_name    its name.
     * @param[in] _result     its result; none by default.
     */
    void record_event(
        size_type   _thread_id,
        std::string _op_name,
        std::string _result = std::string()
    )
    {
        DLinearizationEvent event{};

        event.thread_id    = _thread_id;
        event.op_name      = static_cast<std::string&&>(_op_name);
        event.result       = static_cast<std::string&&>(_result);
        event.invoked_at   = clock_type::now();
        event.completed_at = event.invoked_at;

        std::lock_guard<std::mutex> lock(m_mutex);

        m_events.push_back(static_cast<DLinearizationEvent&&>(event));

        return;
    }

    /**
     * @brief Gives a copy of the events, in the order they began; safe from
     *        any thread.
     *
     * @warning Allocates.
     *
     * @return the events.
     */
    std::vector<DLinearizationEvent> snapshot() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_events;
    }

    /**
     * @brief Gives how many events the log holds.
     *
     * @return the count.
     */
    size_type size() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_events.size();
    }

    /**
     * @brief Empties the log.
     */
    void clear()
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        m_events.clear();

        return;
    }

private:
    std::vector<DLinearizationEvent> m_events;  // the events, in order
    mutable std::mutex               m_mutex;   // guards them
};


//==============================================================================
// 4.  THE CONSISTENCY CHECK
//==============================================================================

// DConsistencyCheckReport
//   struct: what an analysis of sequential consistency found.
struct DConsistencyCheckReport
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of nothing examined: consistent.
     */
    DConsistencyCheckReport()
        : events_examined(0),
          ordering_violations(0),
          interval_violations(0),
          consistent(true)
    {}

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "consistency" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "consistency"
    ) const
    {
        const bool passed = consistent;
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "events are sequentially consistent"
                                   : "consistency violation observed");

        return test;
    }

    size_type events_examined;      // the events looked at
    size_type ordering_violations;  // those out of their thread's order
    size_type interval_violations;  // those that ended before they began
    bool      consistent;           // whether there were none of either
};

// DConsistencyCheck
//   class: a basic check of sequential consistency on a DLinearizationLog. It
// checks two structural properties. That each interval is valid: each event
// ends no earlier than it begins. That each thread keeps its program order:
// within one thread, an operation begins no earlier than the one before it
// ended; this catches a corrupt log (a handle used twice, say), and is a
// necessary condition of sequential consistency. Checking linearizability in
// full is NP-hard, and particular to each data structure, and is beyond this
// check on purpose; a caller can take the log's snapshot to a checker made
// for it.
class DConsistencyCheck
{
public:
    using size_type = std::size_t;

    /**
     * @brief Checks `_log`.
     *
     * @warning Allocates.
     *
     * @param[in] _log  the log.
     * @return the report.
     *
     * The order of each thread is checked by comparing each event with the
     * last event of its thread before it: a plain O(N*T) scan, fine for
     * diagnosing tests.
     */
    DConsistencyCheckReport check(
        const DLinearizationLog& _log
    ) const
    {
        DConsistencyCheckReport                report{};
        const std::vector<DLinearizationEvent> events = _log.snapshot();

        report.events_examined = events.size();

        // each event, checked
        for (size_type i = 0; i < events.size(); ++i)
        {
            // it ended before it began
            if (events[i].completed_at < events[i].invoked_at)
            {
                ++report.interval_violations;
                report.consistent = false;
            }

            // it began before its thread's last one ended
            if (m_breaks_order(events,
                               i))
            {
                ++report.ordering_violations;
                report.consistent = false;
            }
        }

        return report;
    }

private:
    /**
     * @brief Says whether event `_i` began before the last event of its
     *        thread before it ended.
     *
     * @param[in] _events  the events, in order.
     * @param[in] _i       the event's place.
     * @return `true` when it did; `false` when its thread has no event
     *         before it.
     */
    static
    bool m_breaks_order(
        const std::vector<DLinearizationEvent>& _events,
        size_type                               _i
    )
    {
        // back from the event, to its thread's last one
        for (size_type j = _i; j > 0; --j)
        {
            // the thread's last one before it
            if (_events[j - 1].thread_id == _events[_i].thread_id)
            {
                return (_events[_i].invoked_at < _events[j - 1].completed_at);
            }
        }

        return false;
    }
};


//==============================================================================
// 5.  THE FACTORY
//==============================================================================

/**
 * @brief Makes a DRaceProbe, ready to run.
 *
 * @warning Allocates.
 *
 * @tparam    Op             the operation's type.
 * @tparam    Inv            the invariant's type.
 * @param[in] _thread_count  how many threads.
 * @param[in] _iterations    how many times on each, a run.
 * @param[in] _runs          how many runs.
 * @param[in] _operation     the operation.
 * @param[in] _invariant     the invariant.
 * @return the probe.
 */
template<typename Op,
         typename Inv>
inline
DRaceProbe
make_race_probe(
    std::size_t _thread_count,
    std::size_t _iterations,
    std::size_t _runs,
    Op&&        _operation,
    Inv&&       _invariant
)
{
    DRaceProbe probe{};

    probe.set_thread_count(_thread_count);
    probe.set_iterations_per_thread(_iterations);
    probe.set_runs(_runs);
    probe.set_operation(
        DRaceProbe::operation_fn(static_cast<Op&&>(_operation)));
    probe.set_invariant(
        DRaceProbe::invariant_fn(static_cast<Inv&&>(_invariant)));

    return probe;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TEST_SYNC_TEST_RACE_HPP
